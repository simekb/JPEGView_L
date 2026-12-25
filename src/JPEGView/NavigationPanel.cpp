#include "StdAfx.h"
#include "NavigationPanel.h"
#include "ImageProcessingPanel.h"
#include "Helpers.h"
#include "HelpersGUI.h"
#include "SettingsProvider.h"
#include "NLS.h"
#include "KeyMap.h"
#include "resource.h"
#include <gdiplus.h>

#define NAV_PANEL_HEIGHT 50
#define NAV_PANEL_BORDER 5
#define NAV_PANEL_GAP 2
#define NAV_PANEL_SEPARATOR 13
#define NAV_PANEL_CORNER 12
#define NAV_PANEL_BOTTOM_DISTANCE 24

/////////////////////////////////////////////////////////////////////////////////////////////
// Icons
/////////////////////////////////////////////////////////////////////////////////////////////

// The icons are drawn on a grid of 24 x 24 units. Commands, coordinates separated by blanks:
// M x y: start a new line, L x y: line to, E x y r: circle, D x y r: filled circle, A x y r start sweep: arc (degrees, clockwise)
static const char* const ICON_HOME = "M 18 5 L 11 12 L 18 19 M 6 5 L 6 19";
static const char* const ICON_PREV = "M 15 5 L 8 12 L 15 19";
static const char* const ICON_NEXT = "M 9 5 L 16 12 L 9 19";
static const char* const ICON_END = "M 6 5 L 13 12 L 6 19 M 18 5 L 18 19";
static const char* const ICON_FIT = "M 4 9 L 4 4 L 9 4 M 20 9 L 20 4 L 15 4 M 4 15 L 4 20 L 9 20 M 20 15 L 20 20 L 15 20";
static const char* const ICON_ROTATE = "A 12 12 7.8 25 308 M 19.5 3.5 L 19.5 8.7 L 14.3 8.7";
static const char* const ICON_ADJUST = "M 4 7 L 12.5 7 M 17.5 7 L 20 7 E 15 7 2.5 M 4 17 L 6.5 17 M 11.5 17 L 20 17 E 9 17 2.5";
static const char* const ICON_INFO = "E 12 12 8.5 M 12 11.5 L 12 16.5 D 12 7.9 1.1";
static const char* const ICON_DELETE = "M 4 7 L 20 7 M 9 7 L 9 4 L 15 4 L 15 7 M 6 7 L 7 20 L 17 20 L 18 7 M 10 11 L 10 16 M 14 11 L 14 16";
static const char* const ICON_MORE = "D 5.5 12 1.6 D 12 12 1.6 D 18.5 12 1.6";

static Gdiplus::Color ToGdiplusColor(COLORREF color, int nAlpha = 255) {
	return Gdiplus::Color((BYTE)nAlpha, GetRValue(color), GetGValue(color), GetBValue(color));
}

static void DrawIcon(Gdiplus::Graphics& graphics, const char* sIcon, const Gdiplus::RectF& rect, const Gdiplus::Color& color) {
	const float fScale = rect.Width / 24;
	Gdiplus::Pen pen(color, max(1.0f, 1.6f * fScale));
	pen.SetStartCap(Gdiplus::LineCapRound);
	pen.SetEndCap(Gdiplus::LineCapRound);
	pen.SetLineJoin(Gdiplus::LineJoinRound);
	Gdiplus::SolidBrush brush(color);
	Gdiplus::GraphicsPath path;
	Gdiplus::PointF current;

	const char* p = sIcon;
	while (*p != 0) {
		const char command = *p++;
		float v[5];
		const int nNumValues = (command == 'A') ? 5 : (command == 'E' || command == 'D') ? 3 : 2;
		for (int i = 0; i < nNumValues; i++) {
			char* pEnd;
			v[i] = (float)strtod(p, &pEnd);
			p = pEnd;
		}
		while (*p == ' ') p++;

		const Gdiplus::PointF point(rect.X + v[0] * fScale, rect.Y + v[1] * fScale);
		if (command == 'M') {
			path.StartFigure();
		} else if (command == 'L') {
			path.AddLine(current, point);
		} else {
			const float r = v[2] * fScale;
			const Gdiplus::RectF circle(point.X - r, point.Y - r, 2 * r, 2 * r);
			if (command == 'D') {
				graphics.FillEllipse(&brush, circle);
			} else {
				path.StartFigure();
				if (command == 'A') path.AddArc(circle, v[3], v[4]); else path.AddEllipse(circle);
			}
		}
		current = point;
	}
	graphics.DrawPath(&pen, &path);
}

static void FillRoundedRect(Gdiplus::Graphics& graphics, const CRect& rect, float fRadius, const Gdiplus::Color& color, const Gdiplus::Pen* pBorder = NULL) {
	const float d = 2 * fRadius;
	const float l = (float)rect.left, t = (float)rect.top, r = (float)rect.right - 1, b = (float)rect.bottom - 1;
	Gdiplus::GraphicsPath path;
	path.AddArc(l, t, d, d, 180, 90);
	path.AddArc(r - d, t, d, d, 270, 90);
	path.AddArc(r - d, b - d, d, d, 0, 90);
	path.AddArc(l, b - d, d, d, 90, 90);
	path.CloseFigure();
	Gdiplus::SolidBrush brush(color);
	graphics.FillPath(&brush, &path);
	if (pBorder != NULL) {
		graphics.DrawPath(pBorder, &path);
	}
}

/////////////////////////////////////////////////////////////////////////////////////////////
// CNavButtonCtrl
/////////////////////////////////////////////////////////////////////////////////////////////

CNavButtonCtrl::CNavButtonCtrl(CPanel* pPanel, const char* sIcon, ZoomFactorMethod* zoomFactorMethod, void* pZoomFactorContext)
	: CButtonCtrl(pPanel, _T("")) {
	m_sIcon = sIcon;
	m_zoomFactorMethod = zoomFactorMethod;
	m_pZoomFactorContext = pZoomFactorContext;
}

void CNavButtonCtrl::OnPaint(CDC & dc, const CPoint& offset) {
	CRect rect(m_position);
	rect.OffsetRect(offset);

	CSettingsProvider& sp = CSettingsProvider::This();
	const COLORREF color = m_bActive ? sp.ColorSelected() : sp.ColorGUI();
	{
		Gdiplus::Graphics graphics(dc);
		graphics.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
		graphics.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
		if (m_bHighlight) {
			FillRoundedRect(graphics, rect, rect.Height() * 0.2f, ToGdiplusColor(RGB(255, 255, 255), m_bDragging ? 70 : 36));
		}
		if (m_sIcon != NULL) {
			const float fSize = rect.Height() * 0.5f;
			DrawIcon(graphics, m_sIcon, Gdiplus::RectF(rect.left + (rect.Width() - fSize) / 2, rect.top + (rect.Height() - fSize) / 2, fSize, fSize),
				ToGdiplusColor(color));
		}
	}
	if (m_sIcon == NULL && m_zoomFactorMethod != NULL) {
		CString sZoom;
		sZoom.Format(_T("%d%%"), Helpers::RoundToInt(100 * m_zoomFactorMethod(m_pZoomFactorContext)));
		CFont font;
		font.CreateFont(-(int)(rect.Height() * 0.34f), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_OUTLINE_PRECIS,
			CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, VARIABLE_PITCH, _T("Segoe UI"));
		HFONT hOldFont = dc.SelectFont(font);
		dc.SetBkMode(TRANSPARENT);
		dc.SetTextColor(color);
		dc.DrawText(sZoom, -1, &rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
		dc.SelectFont(hOldFont);
	}
}

/////////////////////////////////////////////////////////////////////////////////////////////
// CNavigationPanel
/////////////////////////////////////////////////////////////////////////////////////////////

CNavigationPanel::CNavigationPanel(HWND hWnd, INotifiyMouseCapture* pNotifyMouseCapture, CPanel* pImageProcPanel, CKeyMap* keyMap,
		DecisionMethod* isCurrentImageFitToScreen, ZoomFactorMethod* zoomFactorMethod, void* pMethodContext) : CPanel(hWnd, pNotifyMouseCapture) {
	m_pImageProcPanel = pImageProcPanel;
	m_clientRect = CRect(0, 0, 0, 0);
	m_bAboveImageProcPanel = false;
	m_fDPIScale *= CSettingsProvider::This().ScaleFactorNavPanel();
	SetScaledWidth(1.0f);
	m_isCurrentImageFitToScreen = isCurrentImageFitToScreen;
	m_pMethodContext = pMethodContext;
	m_keyMap = keyMap;

	bool bShowFirstLastButtons = CSettingsProvider::This().ShowNavPanelFirstLastButtons();
	if (bShowFirstLastButtons) {
		AddIconButton(ID_btnHome, ICON_HOME, GetTooltip(_T("Show first image in folder"), IDM_FIRST));
	}
	AddIconButton(ID_btnPrev, ICON_PREV, GetTooltip(_T("Show previous image"), IDM_PREV));
	AddIconButton(ID_btnNext, ICON_NEXT, GetTooltip(_T("Show next image"), IDM_NEXT));
	if (bShowFirstLastButtons) {
		AddIconButton(ID_btnEnd, ICON_END, GetTooltip(_T("Show last image in folder"), IDM_LAST));
	}
	AddGap(ID_gap1, NAV_PANEL_SEPARATOR);
	AddIconButton(ID_btnFitToScreen, ICON_FIT, NULL);
	GetBtnFitToScreen()->SetTooltipHandler(&ZoomFitToggleTooltip, this);
	m_controls[ID_btnZoom] = new CNavButtonCtrl(this, NULL, zoomFactorMethod, pMethodContext);
	GetBtnZoom()->SetTooltipHandler(&ZoomFitToggleTooltip, this);
	AddGap(ID_gap2, NAV_PANEL_SEPARATOR);
	AddIconButton(ID_btnRotateCW, ICON_ROTATE, GetTooltip(_T("Rotate image 90 deg clockwise"), IDM_ROTATE_90));
	AddIconButton(ID_btnAdjust, ICON_ADJUST, GetTooltip(_T("Adjust image"), IDM_ADJUST_IMAGE));
	AddIconButton(ID_btnShowInfo, ICON_INFO, GetTooltip(_T("Display image (EXIF) information"), IDM_SHOW_FILEINFO));
	if (CSettingsProvider::This().AllowFileDeletion()) {
		AddIconButton(ID_btnDelete, ICON_DELETE, GetTooltip(_T("Delete image file"),
			keyMap->GetKeyStringForCommand(IDM_MOVE_TO_RECYCLE_BIN).IsEmpty() ? IDM_MOVE_TO_RECYCLE_BIN_CONFIRM : IDM_MOVE_TO_RECYCLE_BIN));
	}
	AddGap(ID_gap3, NAV_PANEL_SEPARATOR);
	AddIconButton(ID_btnMore, ICON_MORE, GetTooltip(_T("More"), IDM_CONTEXT_MENU));

	m_nOptimalWidth = PanelRect().Width();
}

CString CNavigationPanel::GetTooltip(LPCTSTR tooltip, int command) {
	CString shortCut = m_keyMap->GetKeyStringForCommand(command);
	if (shortCut.IsEmpty()) {
		return CString(CNLS::GetString(tooltip));
	}
	CString result;
	result.Format(_T("%s (%s)"), CNLS::GetString(tooltip), (LPCTSTR)shortCut);
	return result;
}

void CNavigationPanel::AddIconButton(int nID, const char* sIcon, LPCTSTR sTooltip) {
	CNavButtonCtrl* pButton = new CNavButtonCtrl(this, sIcon);
	if (sTooltip != NULL) {
		pButton->SetTooltip(sTooltip);
	}
	m_controls[nID] = pButton;
}

void CNavigationPanel::AddGap(int nID, int nGap) {
	m_controls[nID] = new CGapCtrl(this, nGap);
}

int CNavigationPanel::ControlWidth(int nID, CUICtrl* pControl) {
	CGapCtrl* pGap = dynamic_cast<CGapCtrl*>(pControl);
	if (pGap != NULL) {
		return (int)(pGap->GapWidth()*m_fDPIScale*m_fAdditionalScale);
	}
	const int nButtonSize = m_nHeight - 2 * m_nBorder;
	return (nID == ID_btnZoom) ? nButtonSize * 5 / 4 : nButtonSize;
}

CRect CNavigationPanel::PanelRect() {
	if (m_nWidth == 0) {
		m_nWidth = 2 * m_nBorder - m_nGap;
		ControlsIterator iter;
		for (iter = m_controls.begin( ); iter != m_controls.end( ); iter++ ) {
			m_nWidth += ControlWidth(iter->first, iter->second) + m_nGap;
		}
	}

	CRect sliderRect = m_pImageProcPanel->PanelRect();
	bool bAbove = m_bAboveImageProcPanel || (sliderRect.Width() >= HelpersGUI::ScaleToScreen(800) && CSettingsProvider::This().ShowBottomPanel());
	int nBottom = bAbove ? sliderRect.top : sliderRect.bottom - HelpersGUI::ScaleToScreen(NAV_PANEL_BOTTOM_DISTANCE);
	m_clientRect = CRect(CPoint((sliderRect.right + sliderRect.left - m_nWidth)/2, nBottom - m_nHeight), CSize(m_nWidth, m_nHeight));
	return m_clientRect;
}

bool CNavigationPanel::AdjustMaximalWidth(int nMaxWidth) {
	int nUsedWidth = PanelRect().Width();
	if (nUsedWidth > nMaxWidth || (nUsedWidth < m_nOptimalWidth && nUsedWidth < nMaxWidth)) {
		float fScale = (float)min(nMaxWidth, m_nOptimalWidth)/m_nOptimalWidth;
		SetScaledWidth(fScale);
		RequestRepositioning();
		return true;
	}
	return false;
}

void CNavigationPanel::RequestRepositioning() {
	RepositionAll();
}

void CNavigationPanel::RepositionAll() {
	m_clientRect = PanelRect();
	int nX = m_clientRect.left + m_nBorder;
	ControlsIterator iter;
	for (iter = m_controls.begin( ); iter != m_controls.end( ); iter++ ) {
		int nWidth = ControlWidth(iter->first, iter->second);
		iter->second->SetPosition(CRect(CPoint(nX, m_clientRect.top + m_nBorder), CSize(nWidth, m_nHeight - 2 * m_nBorder)));
		nX += nWidth + m_nGap;
	}
}

void CNavigationPanel::SetScaledWidth(float fScale) {
	m_fAdditionalScale = fScale;
	m_nWidth = 0;
	m_nHeight = (int)(NAV_PANEL_HEIGHT*m_fDPIScale*fScale);
	m_nBorder = (int)(NAV_PANEL_BORDER*m_fDPIScale*fScale);
	m_nGap = (int)(NAV_PANEL_GAP*m_fDPIScale*fScale);
}

void CNavigationPanel::OnPaint(CDC & dc, const CPoint& offset) {
	RepositionAll();
	CRect rect(m_clientRect);
	rect.OffsetRect(offset);
	{
		Gdiplus::Graphics graphics(dc);
		graphics.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
		graphics.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
		Gdiplus::Pen border(Gdiplus::Color(48, 255, 255, 255), 1.0f);
		FillRoundedRect(graphics, rect, NAV_PANEL_CORNER * m_fDPIScale * m_fAdditionalScale, Gdiplus::Color(236, 24, 25, 28), &border);

		Gdiplus::SolidBrush separator(Gdiplus::Color(48, 255, 255, 255));
		ControlsIterator iter;
		for (iter = m_controls.begin( ); iter != m_controls.end( ); iter++ ) {
			if (dynamic_cast<CGapCtrl*>(iter->second) != NULL) {
				CRect gap = iter->second->GetPosition();
				gap.OffsetRect(offset);
				graphics.FillRectangle(&separator, gap.CenterPoint().x, gap.top + gap.Height() / 5, max(1, HelpersGUI::ScaleToScreen(1)), gap.Height() * 3 / 5);
			}
		}
	}
	CPanel::OnPaint(dc, offset);
}

static CString staticTooltip;

LPCTSTR CNavigationPanel::ZoomFitToggleTooltip(void* pContext) {
	CNavigationPanel* pNavPanel = (CNavigationPanel*)pContext;
	bool bFitToScreen = pNavPanel->m_isCurrentImageFitToScreen(pNavPanel->m_pMethodContext);
	staticTooltip = pNavPanel->GetTooltip(bFitToScreen ? _T("Actual size of image") : _T("Fit image to screen"), IDM_TOGGLE_FIT_TO_SCREEN_100_PERCENTS);
	return staticTooltip;
}
