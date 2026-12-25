#include "StdAfx.h"
#include "NavigationPanel.h"
#include "ImageProcessingPanel.h"
#include "Helpers.h"
#include "HelpersGUI.h"
#include "SettingsProvider.h"
#include "NLS.h"
#include "KeyMap.h"
#include "Theme.h"
#include "resource.h"
#include "MainDlg.h"
#include "ImageProcPanelCtl.h"

#define NAV_PANEL_HEIGHT 50
#define NAV_PANEL_BORDER 5
#define NAV_PANEL_GAP 2
#define NAV_PANEL_SEPARATOR 13
#define NAV_PANEL_CARD_DISTANCE 8
#define NAV_PANEL_BOTTOM_DISTANCE 24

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
	m_zoomFactorMethod = zoomFactorMethod;
	m_isCurrentImageFitToScreen = isCurrentImageFitToScreen;
	m_pMethodContext = pMethodContext;
	m_keyMap = keyMap;

	bool bShowFirstLastButtons = CSettingsProvider::This().ShowNavPanelFirstLastButtons();
	if (bShowFirstLastButtons) {
		AddIconButton(ID_btnHome, Theme::ICON_FIRST, GetTooltip(_T("Show first image in folder"), IDM_FIRST));
	}
	AddIconButton(ID_btnPrev, Theme::ICON_PREV, GetTooltip(_T("Show previous image"), IDM_PREV));
	AddIconButton(ID_btnNext, Theme::ICON_NEXT, GetTooltip(_T("Show next image"), IDM_NEXT));
	if (bShowFirstLastButtons) {
		AddIconButton(ID_btnEnd, Theme::ICON_LAST, GetTooltip(_T("Show last image in folder"), IDM_LAST));
	}
	AddGap(ID_gap1, NAV_PANEL_SEPARATOR);
	AddIconButton(ID_btnFitToScreen, Theme::ICON_FIT, NULL);
	GetBtnFitToScreen()->SetTooltipHandler(&ZoomFitToggleTooltip, this);
	m_controls[ID_btnZoom] = new CButtonCtrl(this, &PaintZoomFactor, NULL, this);
	GetBtnZoom()->SetTooltipHandler(&ZoomFitToggleTooltip, this);
	AddGap(ID_gap2, NAV_PANEL_SEPARATOR);
	AddIconButton(ID_btnRotateCW, Theme::ICON_ROTATE, GetTooltip(_T("Rotate image 90 deg clockwise"), IDM_ROTATE_90));
	AddIconButton(ID_btnAdjust, Theme::ICON_ADJUST, GetTooltip(_T("Adjust image"), IDM_ADJUST_IMAGE));
	AddIconButton(ID_btnShowInfo, Theme::ICON_INFO, GetTooltip(_T("Display image (EXIF) information"), IDM_SHOW_FILEINFO));
	if (CSettingsProvider::This().AllowFileDeletion()) {
		AddIconButton(ID_btnDelete, Theme::ICON_DELETE, GetTooltip(_T("Delete image file"),
			keyMap->GetKeyStringForCommand(IDM_MOVE_TO_RECYCLE_BIN).IsEmpty() ? IDM_MOVE_TO_RECYCLE_BIN_CONFIRM : IDM_MOVE_TO_RECYCLE_BIN));
	}
	AddGap(ID_gap3, NAV_PANEL_SEPARATOR);
	AddIconButton(ID_btnMore, Theme::ICON_MORE, GetTooltip(_T("More"), IDM_CONTEXT_MENU));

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

void CNavigationPanel::AddIconButton(int nID, Theme::Icon icon, LPCTSTR sTooltip) {
	CButtonCtrl* pButton = new CButtonCtrl(this, &Theme::PaintIconButton, NULL, (void*)icon);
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
	bool bAbove = m_bAboveImageProcPanel || (sliderRect.Width() >= CImageProcPanelCtl::MinimalClientWidth() && CSettingsProvider::This().ShowBottomPanel());
	int nBottom = bAbove ? sliderRect.top - HelpersGUI::ScaleToScreen(NAV_PANEL_CARD_DISTANCE) : sliderRect.bottom - HelpersGUI::ScaleToScreen(NAV_PANEL_BOTTOM_DISTANCE);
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

void CNavigationPanel::PaintBackground(CDC & dc, const CPoint& offset) {
	CPanel::PaintBackground(dc, offset);
	ControlsIterator iter;
	for (iter = m_controls.begin( ); iter != m_controls.end( ); iter++ ) {
		if (dynamic_cast<CGapCtrl*>(iter->second) != NULL) {
			CRect gap = iter->second->GetPosition();
			gap.OffsetRect(offset);
			dc.FillSolidRect(gap.CenterPoint().x, gap.top + gap.Height() / 5, max(1, HelpersGUI::ScaleToScreen(1)), gap.Height() * 3 / 5, Theme::BORDER);
		}
	}
}

void CNavigationPanel::PaintZoomFactor(void* pContext, const CRect& rect, CDC& dc) {
	CNavigationPanel* pThis = (CNavigationPanel*)pContext;
	CString sZoom;
	sZoom.Format(_T("%d%%"), Helpers::RoundToInt(100 * pThis->m_zoomFactorMethod(pThis->m_pMethodContext)));
	CFont font;
	font.CreateFont(-(int)(rect.Height() * 0.34f), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_OUTLINE_PRECIS,
		CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, VARIABLE_PITCH, Theme::FontName());
	HFONT hOldFont = dc.SelectFont(font);
	CRect textRect(rect);
	dc.DrawText(sZoom, -1, &textRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
	dc.SelectFont(hOldFont);
}

static CString staticTooltip;

LPCTSTR CNavigationPanel::ZoomFitToggleTooltip(void* pContext) {
	CNavigationPanel* pNavPanel = (CNavigationPanel*)pContext;
	bool bFitToScreen = pNavPanel->m_isCurrentImageFitToScreen(pNavPanel->m_pMethodContext);
	staticTooltip = pNavPanel->GetTooltip(bFitToScreen ? _T("Actual size of image") : _T("Fit image to screen"), IDM_TOGGLE_FIT_TO_SCREEN_100_PERCENTS);
	return staticTooltip;
}
