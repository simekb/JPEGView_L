#include "StdAfx.h"
#include "GUIControls.h"
#include "Panel.h"
#include "HelpersGUI.h"
#include "SettingsProvider.h"
#include "Theme.h"
#include <math.h>

#define WINPROP_THIS _T("JV_THIS")

/////////////////////////////////////////////////////////////////////////////////////////////
// Helpers
/////////////////////////////////////////////////////////////////////////////////////////////

static CSize GetTextRect(HWND hWnd, LPCTSTR sText) {
	CPaintDC dc(hWnd);
	HelpersGUI::SelectDefaultGUIFont(dc);
	CSize textlen;
	dc.GetTextExtent(sText, (int)_tcslen(sText), &textlen);
	return textlen;
}

static CSize GetTextRect(CDC & dc, LPCTSTR sText) {
	HelpersGUI::SelectDefaultGUIFont(dc);
	CSize textlen;
	dc.GetTextExtent(sText, (int)_tcslen(sText), &textlen);
	return textlen;
}

/////////////////////////////////////////////////////////////////////////////////////////////
// CUICtrl
/////////////////////////////////////////////////////////////////////////////////////////////

CUICtrl::CUICtrl(CPanel* pPanel) { 
	m_pPanel = pPanel; 
	m_bShow = true; 
	m_bHighlight = false; 
	m_position = CRect(0, 0, 0, 0);
	m_pos2Screen = CPoint(0, 0);
}

void CUICtrl::OnPaint(CDC & dc, const CPoint& offset) {
	HelpersGUI::SelectDefaultGUIFont(dc);
	dc.SetBkMode(TRANSPARENT);

	m_pos2Screen = CPoint(-offset.x, -offset.y);

	CRect pos(m_position);
	pos.OffsetRect(offset);
	Draw(dc, pos);
}

void CUICtrl::SetShow(bool bShow, bool bInvalidate) { 
	if (bShow != m_bShow) {
		m_bShow = bShow;
		if (m_pPanel != NULL && bInvalidate) {
			CRect pos(m_position);
			pos.InflateRect(1, 1);
			::InvalidateRect(m_pPanel->GetHWND(), &pos, FALSE); // trigger redraw of area
		}
	}
}

void CUICtrl::SetTooltip(LPCTSTR sTooltipText) {
	m_pPanel->GetTooltipMgr().AddTooltip(this, sTooltipText);
}

void CUICtrl::SetTooltipHandler(TooltipHandler ttHandler, void* pContext) {
	m_pPanel->GetTooltipMgr().AddTooltipHandler(this, ttHandler, pContext);
}

/////////////////////////////////////////////////////////////////////////////////////////////
// CTextCtrl
/////////////////////////////////////////////////////////////////////////////////////////////

CTextCtrl::CTextCtrl(CPanel* pPanel, LPCTSTR sTextInit, bool bEditable, 
					 TextChangedHandler* textChangedHandler, void* pContext) : CUICtrl(pPanel) {
	 m_bEditable = bEditable;
	 m_bRightAligned = false;
	 m_bBold = false;
	 m_bAllowMultiline = false;
	 m_textChangedHandler = textChangedHandler;
	 m_pContext = pContext;
	 m_textSize = CSize(0, 0);
	 m_nMaxTextWidth = HelpersGUI::ScaleToScreen(200);
	 m_pEdit = NULL;
	 m_hBoldFont = NULL;
	 m_highlightOnMouseOver = false;
	 SetText((sTextInit == NULL) ? _T("") : sTextInit);
}

CTextCtrl::~CTextCtrl() {
	if (m_hBoldFont != NULL) {
		::DeleteObject(m_hBoldFont);
	}
}

void CTextCtrl::SetText(LPCTSTR sText) {
	m_sText = sText;
	m_textSize = GetTextRectangle(m_pPanel->GetHWND(), m_sText);
	m_pPanel->RequestRepositioning();
	TerminateEditMode(false);
}

void CTextCtrl::SetEditable(bool bEditable) {
	m_bEditable = bEditable;
	TerminateEditMode(false);
}

void CTextCtrl::SetBold(bool bValue) {
	m_bBold = bValue;
	m_textSize = GetTextRectangle(m_pPanel->GetHWND(), m_sText);
	m_pPanel->RequestRepositioning();
}

bool CTextCtrl::EnterEditMode() {
	if (!IsShown() || !m_bEditable) return false;
	if (m_pEdit != NULL) return true; // already in edit mode

	CRect rectEdit = m_position;
	int nDiff = m_position.Height() / 6;
	rectEdit.left -= 2;
	rectEdit.right = rectEdit.left + m_nMaxTextWidth;
	rectEdit.top += nDiff + 1;
	rectEdit.bottom -= nDiff - 1;
	m_pEdit = new CEdit();
	m_pEdit->Create(m_pPanel->GetHWND(), _U_RECT(&rectEdit), 0, WS_BORDER | WS_CHILD | ES_AUTOHSCROLL, 0);

	// Subclass edit control to capture the ESC and ENTER keys
	// ms-help://MS.VSExpressCC.v80/MS.VSIPCC.v80/MS.PSDKSVR2003R2.1033/winui/winui/windowsuserinterface/windowing/windowprocedures/usingwindowprocedures.htm
	m_OrigEditProc = (WNDPROC) ::SetWindowLongPtr(m_pEdit->m_hWnd, GWLP_WNDPROC, (LONG_PTR)EditSubclassProc);
	SetProp(m_pEdit->m_hWnd, WINPROP_THIS, (HANDLE) this);

	m_pEdit->SetFont((HFONT)::GetStockObject(DEFAULT_GUI_FONT));
	m_pEdit->SetWindowText(m_sText);
	m_pEdit->LimitText(256);
	m_pEdit->ShowWindow(SW_SHOW);
	m_pEdit->SetFocus();
	int last_dot_pos = m_sText.ReverseFind(_T('.'));
	if (last_dot_pos == -1) {
		// this selects the whole box
		m_pEdit->SetSelAll();
	} else {
		// select up till the extension
		m_pEdit->SetSel(0, last_dot_pos, FALSE);
	}
	return true;
}

void CTextCtrl::TerminateEditMode(bool bAcceptNewText) {
	if (m_pEdit) {
		// CString: a fixed MAX_PATH buffer would silently cut off long (file) names, e.g. when renaming
		CString newName;
		m_pEdit->GetWindowText(newName);
		::RemoveProp(m_pEdit->m_hWnd, WINPROP_THIS);
		::SetWindowLongPtr(m_pEdit->m_hWnd, GWLP_WNDPROC, (LONG_PTR)m_OrigEditProc);
		m_pEdit->DestroyWindow();
		delete m_pEdit;
		::SetFocus(m_pPanel->GetHWND());
		m_pEdit = NULL;
		if (bAcceptNewText) {
			if (_tcscmp(newName, m_sText) != 0) {
				bool bSetNewName = true;
				if (m_textChangedHandler != NULL) {
					bSetNewName = m_textChangedHandler(m_pContext, *this, newName);
				}
				if (bSetNewName) SetText(newName);
			}
		}
		CRect rect(m_position);
		rect.right = rect.left + m_textSize.cx + HelpersGUI::ScaleToScreen(20);
		::InvalidateRect(m_pPanel->GetHWND(), &rect, FALSE);
	}
}

bool CTextCtrl::OnMouseLButton(EMouseEvent eMouseEvent, int nX, int nY) {
	if (m_bEditable) {
		CPoint mousePos(nX, nY);
		if (m_position.PtInRect(mousePos)) {
			if (eMouseEvent == MouseEvent_BtnDown) {
				EnterEditMode();
			}
			return true;
		} else {
			TerminateEditMode(true);
		}
	}
	return false;
}

bool CTextCtrl::OnMouseMove(int nX, int nY) {
	if (m_highlightOnMouseOver || (m_bEditable && m_pEdit == NULL)) {
		CPoint mousePos(nX, nY);
		if (m_position.PtInRect(mousePos)) {
			if (!m_bHighlight) {
				m_bHighlight = true;
				::InvalidateRect(m_pPanel->GetHWND(), &m_position, FALSE);
			}
		} else if (m_bHighlight) {
			m_bHighlight = false;
			::InvalidateRect(m_pPanel->GetHWND(), &m_position, FALSE);
		}
	}

	return m_pEdit != NULL;
}

void CTextCtrl::CreateBoldFont(CDC & dc) {
	if (m_hBoldFont == NULL) {
		HelpersGUI::SelectDefaultGUIFont(dc);
		m_hBoldFont = HelpersGUI::CreateBoldFontOfSelectedFont(dc.m_hDC);
	}
}

int CTextCtrl::GetTextRectangleHeight(HWND hWnd, int nWidth) {
	if (m_bAllowMultiline) {
		CPaintDC dc = CPaintDC(hWnd);
		if (m_bBold) {
			CreateBoldFont(dc);
			dc.SelectFont(m_hBoldFont);
		} else {
			HelpersGUI::SelectDefaultGUIFont(dc);
		}
		CRect textRect(0, 0, nWidth, 1);
		dc.DrawText(m_sText, m_sText.GetLength(), &textRect, DT_WORDBREAK | DT_CALCRECT | DT_VCENTER | DT_LEFT);
		dc.SelectStockFont(DEFAULT_GUI_FONT);
		return textRect.Height();
	} else {
		return GetTextRectangle(hWnd, m_sText).cy;
	}
}

CSize CTextCtrl::GetTextRectangle(HWND hWnd, LPCTSTR sText) {
	if (m_bBold) {
		CPaintDC dc = CPaintDC(hWnd);
		CreateBoldFont(dc);
		dc.SelectFont(m_hBoldFont);
		CSize textlen;
		dc.GetTextExtent(sText, (int)_tcslen(sText), &textlen);
		dc.SelectStockFont(DEFAULT_GUI_FONT);
		return CSize(textlen.cx + 1, textlen.cy);
	} else {
		return GetTextRect(hWnd, sText);
	}
}

void CTextCtrl::Draw(CDC & dc, CRect position) {
	if (m_bBold) {
		CreateBoldFont(dc);
		dc.SelectFont(m_hBoldFont);
	} else {
		HelpersGUI::SelectDefaultGUIFont(dc);
	}
	dc.SetBkMode(TRANSPARENT);
	dc.SetTextColor(m_bHighlight ? CSettingsProvider::This().ColorHighlight() : CSettingsProvider::This().ColorGUI());
	unsigned int nAlignment = m_bRightAligned ? DT_RIGHT : DT_LEFT;
	unsigned int nMultiline = m_bAllowMultiline ? DT_WORDBREAK : DT_SINGLELINE | DT_WORD_ELLIPSIS;
	unsigned int nFlags = nAlignment | DT_VCENTER | nMultiline | DT_NOPREFIX;
	if (m_bAllowMultiline) {
		CRect pos(position);
		int nHeight = dc.DrawText(m_sText, m_sText.GetLength(), &pos, nFlags | DT_CALCRECT);
		position.OffsetRect(0, (position.Height() - nHeight) / 2);
	}
	dc.DrawText(m_sText, m_sText.GetLength(), &position, nFlags);
	dc.SelectStockFont(DEFAULT_GUI_FONT);
}

// Subclass procedure 
LRESULT APIENTRY CTextCtrl::EditSubclassProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
	CTextCtrl* pThis = (CTextCtrl*)::GetProp(hwnd, WINPROP_THIS);
	if (uMsg == WM_GETDLGCODE) {
		return DLGC_WANTALLKEYS; // else we never get the ESC key...
	} else if (uMsg == WM_KEYDOWN) {
		if (wParam == VK_ESCAPE) {
			pThis->TerminateEditMode(false);
			return TRUE;
		} else if (wParam == VK_RETURN) {
			pThis->TerminateEditMode(true);
			return TRUE;
		}
	}

	return ::CallWindowProc(pThis->m_OrigEditProc, hwnd, uMsg, 
		wParam, lParam); 
} 

/////////////////////////////////////////////////////////////////////////////////////////////
// CURLCtrl
/////////////////////////////////////////////////////////////////////////////////////////////

CURLCtrl::CURLCtrl(CPanel* pPanel, LPCTSTR sText, LPCTSTR sURL, void* pContext) : CTextCtrl(pPanel, sText, false, NULL, pContext)
{
	m_sURL = sURL;
	m_highlightOnMouseOver = true;
	m_handCursorSet = false;
}

void CURLCtrl::SetURL(LPCTSTR sURL) {
	m_sURL = sURL;
}

bool CURLCtrl::OnMouseLButton(EMouseEvent eMouseEvent, int nX, int nY) {
	CPoint mousePos(nX, nY);
	if (m_position.PtInRect(mousePos)) {
		if (eMouseEvent == MouseEvent_BtnDown) {
			NavigateToURL();
		}
		return true;
	}
	return false;
}

bool CURLCtrl::OnMouseMove(int nX, int nY) {
	bool result = CTextCtrl::OnMouseMove(nX, nY);
	CPoint mousePos(nX, nY);
	if (m_position.PtInRect(mousePos)) {
		if (!m_handCursorSet) {
			::SetCursor(::LoadCursor(NULL, IDC_HAND));
			m_handCursorSet = true;
		}
	}
	else if (m_handCursorSet) {
		m_handCursorSet = false;
	}
	return result;
}

bool CURLCtrl::MouseCursorCaptured() {
	return m_handCursorSet;
}

void CURLCtrl::NavigateToURL() {
	if (!m_sURL.IsEmpty())
		::ShellExecute(m_pPanel->GetHWND(), _T("open"), m_sURL, NULL, NULL, SW_SHOW);
}

/////////////////////////////////////////////////////////////////////////////////////////////
// CButtonCtrl
/////////////////////////////////////////////////////////////////////////////////////////////

CButtonCtrl::CButtonCtrl(CPanel* pPanel, LPCTSTR sButtonText, 
						 ButtonPressedHandler* buttonPressedHandler, void* pContext, int nParameter) : CUICtrl(pPanel) {
	m_sText = sButtonText;
	m_paintHandler = NULL;
	m_pPaintContext = NULL;
	m_buttonPressedHandler = buttonPressedHandler;
	m_pContext = pContext;
	m_nParameter = nParameter;
	m_textSize = GetTextRect(m_pPanel->GetHWND(), m_sText);
	m_bDragging = false;
	m_bActive = false;
	m_extendedArea = CRect(0, 0, 0, 0);
}

CButtonCtrl::CButtonCtrl(CPanel* pPanel, PaintHandler* paintHandler, ButtonPressedHandler* buttonPressedHandler,
						 void* pPaintContext, void* pContext, int nParameter) : CUICtrl(pPanel) {
	m_paintHandler = paintHandler;
	m_pPaintContext = pPaintContext;
	m_buttonPressedHandler = buttonPressedHandler;
	m_pContext = pContext;
	m_nParameter = nParameter;
	m_textSize = CSize(0, 0);
	m_bDragging = false;
	m_bActive = false;
	m_extendedArea = CRect(0, 0, 0, 0);
}

void CButtonCtrl::SetActive(bool bActive) {
	if (bActive != m_bActive) {
		m_bActive = bActive;
		if (this->m_bShow) {
			::InvalidateRect(m_pPanel->GetHWND(), &m_position, FALSE);
		}
	}
}

CSize CButtonCtrl::GetMinSize() {
	return CSize(m_textSize.cx + HelpersGUI::ScaleToScreen(28), m_textSize.cy + HelpersGUI::ScaleToScreen(10));
}

bool CButtonCtrl::OnMouseLButton(EMouseEvent eMouseEvent, int nX, int nY) {
	bool bRetVal = false;
	CPoint mousePos(nX, nY);
	CRect extendedPosition(m_position.left + m_extendedArea.left, m_position.top + m_extendedArea.top,
		m_position.right + m_extendedArea.right, m_position.bottom + m_extendedArea.bottom);
	if (extendedPosition.PtInRect(mousePos)) {
		if (eMouseEvent == MouseEvent_BtnDown) {
			m_pPanel->CaptureMouse(this);
			m_bDragging = true;
			::InvalidateRect(m_pPanel->GetHWND(), &m_position, FALSE);
			return true;
		}
		if (eMouseEvent == MouseEvent_BtnUp && m_buttonPressedHandler != NULL) {
			m_buttonPressedHandler(m_pContext, m_nParameter, *this);
			bRetVal = true;
		}
	}
	
	if (m_bDragging) {
		m_pPanel->ReleaseMouse(this);
		m_bDragging = false;
		::InvalidateRect(m_pPanel->GetHWND(), &m_position, FALSE);
		bRetVal = true; // eat this event when the mouse was captured
	}
	return bRetVal;
}

bool CButtonCtrl::OnMouseMove(int nX, int nY) {
	CPoint mousePos(nX, nY);
	CRect extendedPosition(m_position.left + m_extendedArea.left, m_position.top + m_extendedArea.top,
		m_position.right + m_extendedArea.right, m_position.bottom + m_extendedArea.bottom);
	if (extendedPosition.PtInRect(mousePos)) {
		if (!m_bHighlight) {
			m_bHighlight = true;
			::InvalidateRect(m_pPanel->GetHWND(), &m_position, FALSE);
		}
	} else if (m_bHighlight) {
		m_bHighlight = false;
		::InvalidateRect(m_pPanel->GetHWND(), &m_position, FALSE);
	}

	return false;
}

void CButtonCtrl::Draw(CDC & dc, CRect position) {
	CSettingsProvider& sp = CSettingsProvider::This();
	const bool bPressed = m_bDragging && m_bHighlight;
	// Text buttons always have a background, icons only below the mouse
	if (m_bHighlight || m_paintHandler == NULL) {
		Theme::DrawItemBackground(dc, position, bPressed || (m_bHighlight && m_paintHandler == NULL) ? Theme::PRESSED : Theme::HOVER);
	}
	dc.SetBkMode(TRANSPARENT);
	dc.SetTextColor(m_bActive ? sp.ColorSelected() : sp.ColorGUI());
	if (m_paintHandler != NULL) {
		m_paintHandler(m_pPaintContext, position, dc);
	} else {
		HelpersGUI::SelectDefaultGUIFont(dc);
		dc.DrawText(m_sText, m_sText.GetLength(), &position, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_WORD_ELLIPSIS | DT_NOPREFIX);
	}
}

/////////////////////////////////////////////////////////////////////////////////////////////
// CSliderDouble
/////////////////////////////////////////////////////////////////////////////////////////////

CSliderDouble::CSliderDouble(CPanel* pPanel, LPCTSTR sName, int nSliderLen, double* pdValue, bool* pbEnable,
	double dMin, double dMax, double dDefaultValue, bool bAllowPreviewAndReset, bool bLogarithmic, bool bInvert) : CUICtrl(pPanel) {
	m_sName = sName;
	m_nSliderLen = nSliderLen;
	m_pValue = pdValue;
	m_pEnable = pbEnable;
	m_dMin = bLogarithmic ? log10(dMin) : dMin;;
	m_dMax = bLogarithmic ? log10(dMax) : dMax;
	m_dDefaultValue = dDefaultValue;
	m_sliderRect = CRect(0, 0, 0, 0);
	m_checkRect = CRect(0, 0, 0, 0);
	m_checkRectFull = CRect(0, 0, 0, 0);
	m_bLogarithmic = bLogarithmic;
	m_nSign = bInvert ? -1 : +1;
	m_bDragging = false;
	m_bHighlightCheck = false;
	m_bHighlight = false;
	m_bHighlightNumber = false;
	m_bNumberClicked = false;
	m_bAllowPreviewAndReset = bAllowPreviewAndReset;

	CPaintDC dc(m_pPanel->GetHWND());
	m_nNumberWidth = GetTextRect(dc, _T("--X.XX")).cx;
	m_textSize = GetTextRect(dc, sName);
	m_nSliderHeight = HelpersGUI::ScaleToScreen(7);
	m_nCheckHeight = pbEnable ? HelpersGUI::ScaleToScreen(15) : 0;
	m_nNameWidth = pbEnable ? m_textSize.cx + m_nCheckHeight + m_nCheckHeight/2 : m_textSize.cx;
}

CSize CSliderDouble::GetMinSize() {
	return CSize(m_nNumberWidth + m_nNameWidth + m_nSliderLen + m_nNumberWidth / 4, m_nSliderHeight + m_textSize.cy);
}

bool CSliderDouble::OnMouseLButton(EMouseEvent eMouseEvent, int nX, int nY) {
	CPoint mousePos(nX, nY);

	m_bNumberClicked = false;
	bool bEatEvent = false;

	if (eMouseEvent == MouseEvent_BtnDown) {
		if (m_position.PtInRect(mousePos) || m_sliderRect.PtInRect(mousePos)) m_pPanel->CaptureMouse(this);
	} else if (eMouseEvent == MouseEvent_BtnUp) {
		m_pPanel->ReleaseMouse(this);
		bEatEvent = true;
	}

	if (eMouseEvent == MouseEvent_BtnUp && m_bDragging) {
		m_bDragging = false;
		return true;
	} else if (eMouseEvent == MouseEvent_BtnDown && m_sliderRect.PtInRect(mousePos) && !(m_pEnable && !*m_pEnable)) {
		m_bDragging = true;
		OnMouseMove(nX, nY);
		return true;
	} else if (m_pEnable && eMouseEvent == MouseEvent_BtnUp && m_checkRectFull.PtInRect(mousePos)) {
		*m_pEnable = !(*m_pEnable);
		::InvalidateRect(m_pPanel->GetHWND(), NULL, FALSE); // trigger redraw of window
	} else if (eMouseEvent == MouseEvent_BtnDblClk) {
		if ((!m_pEnable || *m_pEnable) && m_sliderRect.PtInRect(mousePos)) {
			m_dSavedValue = m_dDefaultValue;
			SetValue(m_dDefaultValue);
		}
	} else if (m_bHighlightNumber) {
		OnMouseMove(nX, nY);
		m_bNumberClicked = eMouseEvent == MouseEvent_BtnDown && m_bHighlightNumber;
		if (m_bNumberClicked) m_dSavedValue = *m_pValue;
		SetValue(m_bNumberClicked ? m_dDefaultValue : m_dSavedValue);
		return true;
	}

	return bEatEvent;
}

bool CSliderDouble::OnMouseMove(int nX, int nY) {
	CPoint mousePos(nX, nY);

	if (m_pEnable && !m_bDragging) {
		if (m_checkRectFull.PtInRect(mousePos)) {
			if (!m_bHighlightCheck) {
				m_bHighlightCheck = true;
				::InvalidateRect(m_pPanel->GetHWND(), &m_checkRectFull, FALSE);
			}
		} else if (m_bHighlightCheck) {
			m_bHighlightCheck = false;
			::InvalidateRect(m_pPanel->GetHWND(), &m_checkRectFull, FALSE);
		}
	}

	if (m_pEnable && !*m_pEnable) { return false; }

	if (m_bDragging) {
		SetValue(SliderPosToValue(nX - m_pos2Screen.x, m_nSliderStart, m_nSliderStart + m_nSliderLen));
		return true;
	} else {
		if (m_sliderRect.PtInRect(mousePos) && !m_bNumberClicked) {
			if (!m_bHighlight) {
				m_bHighlight = true;
				::InvalidateRect(m_pPanel->GetHWND(), &m_sliderRect, FALSE);
			}
		} else if (m_bHighlight) {
			m_bHighlight = false;
			::InvalidateRect(m_pPanel->GetHWND(), &m_sliderRect, FALSE);
		}
		CRect numberRect(m_sliderRect.right + HelpersGUI::ScaleToScreen(2), m_position.top, m_position.right, m_position.bottom);
		if (numberRect.PtInRect(mousePos)) {
			if (!m_bHighlightNumber && abs(*m_pValue - m_dDefaultValue) > 5e-3) {
				m_bHighlightNumber = true;
				::InvalidateRect(m_pPanel->GetHWND(), &numberRect, FALSE);
			}
		} else if (m_bHighlightNumber && !m_bNumberClicked) {
			m_bHighlightNumber = false;
			::InvalidateRect(m_pPanel->GetHWND(), &numberRect, FALSE);
		}
	}

	return m_bNumberClicked;
}

void CSliderDouble::OnPaint(CDC & dc, const CPoint& offset)  {
	if (m_pEnable && !*m_pEnable) { m_bHighlight = false; m_bHighlightNumber = false; }
	CUICtrl::OnPaint(dc, offset);
}

void CSliderDouble::Draw(CDC & dc, CRect position) {
	CSettingsProvider& sp = CSettingsProvider::This();
	const bool bEnabled = m_pEnable == NULL || *m_pEnable;

	TCHAR buff[16]; _stprintf_s(buff, 16, _T("%.2f"), *m_pValue);
	dc.SetTextColor(m_bHighlightNumber ? sp.ColorHighlight() : bEnabled ? Theme::SECONDARY_TEXT : Theme::DISABLED_TEXT);
	dc.DrawText(buff, (int)_tcslen(buff), &position, DT_VCENTER | DT_SINGLELINE | DT_RIGHT | DT_NOPREFIX);

	if (m_pEnable != NULL) {
		m_checkRect = CRect(CPoint(position.left, position.top + ((position.Height() - m_nCheckHeight) >> 1)),
			CSize(m_nCheckHeight, m_nCheckHeight));
		m_checkRectFull = CRect(m_checkRect.left, m_checkRect.top, 
			m_checkRect.right + m_nCheckHeight/2 + m_nNameWidth, m_checkRect.bottom);
		m_checkRectFull.OffsetRect(m_pos2Screen.x, m_pos2Screen.y);
		DrawCheck(dc, m_checkRect);
		position.left += m_nCheckHeight + m_nCheckHeight/2;
	}
	dc.SetTextColor(sp.ColorGUI());
	dc.DrawText(m_sName, (int)_tcslen(m_sName), &position, DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
	
	int nYMid = position.top + ((position.bottom - position.top) >> 1);
	int nXPos = position.right - m_nNumberWidth;
	m_nSliderStart = nXPos - m_nSliderLen;
	DrawTrack(dc, m_nSliderStart, nXPos, nYMid, bEnabled);
	const int nHalfHeight = HelpersGUI::ScaleToScreen(10);
	m_sliderRect = CRect(m_nSliderStart - m_nSliderHeight, nYMid - nHalfHeight, nXPos + m_nSliderHeight, nYMid + nHalfHeight);
	m_sliderRect.OffsetRect(m_pos2Screen.x, m_pos2Screen.y);
}

// Line with a round knob. The part between the default value and the current value is colored.
void CSliderDouble::DrawTrack(CDC & dc, int nXStart, int nXEnd, int nY, bool bEnabled) {
	const int nHalf = max(1, HelpersGUI::ScaleToScreen(3) / 2);
	const float fRadius = (float)nHalf;
	Theme::FillRoundedRect(dc, CRect(nXStart, nY - nHalf, nXEnd, nY + nHalf + 1), fRadius, Theme::PRESSED);
	if (!bEnabled) {
		return;
	}
	const int nKnobPos = ValueToSliderPos(*m_pValue, nXStart, nXEnd);
	const int nDefaultPos = max(nXStart, min(nXEnd, ValueToSliderPos(m_dDefaultValue, nXStart, nXEnd)));
	if (nKnobPos != nDefaultPos) {
		Theme::FillRoundedRect(dc, CRect(min(nKnobPos, nDefaultPos), nY - nHalf, max(nKnobPos, nDefaultPos), nY + nHalf + 1), fRadius,
			CSettingsProvider::This().ColorSlider());
	}
	const int nKnob = m_bHighlight || m_bDragging ? m_nSliderHeight : m_nSliderHeight - 1;
	Theme::FillRoundedRect(dc, CRect(nKnobPos - nKnob, nY - nKnob, nKnobPos + nKnob + 1, nY + nKnob + 1), (float)nKnob + 1,
		m_bHighlight || m_bDragging ? CSettingsProvider::This().ColorHighlight() : Theme::TEXT);
}

void CSliderDouble::DrawCheck(CDC & dc, CRect position) {
	const float fRadius = position.Height() * 0.25f;
	if (*m_pEnable) {
		Theme::FillRoundedRect(dc, position, fRadius, Theme::Accent());
		Theme::DrawIcon(dc, Theme::ICON_CHECK, position, position.Height(), Theme::SURFACE);
	} else {
		Theme::FillRoundedRect(dc, position, fRadius, m_bHighlightCheck ? Theme::TEXT : Theme::DISABLED_TEXT);
		position.DeflateRect(1, 1);
		Theme::FillRoundedRect(dc, position, fRadius, Theme::SURFACE);
	}
}

void CSliderDouble::SetValue(double dValue) {
	double dOldValue = *m_pValue;
	*m_pValue = dValue;
	if (dOldValue != *m_pValue) {
		::InvalidateRect(m_pPanel->GetHWND(), NULL, FALSE);
	}
}

int CSliderDouble::ValueToSliderPos(double dValue, int nSliderStart, int nSliderEnd) {
	double dVal = m_bLogarithmic ? m_nSign*log10(dValue) : m_nSign*dValue;
	int nSliderPos = nSliderStart + (int)((nSliderEnd - nSliderStart)*(dVal - m_dMin)/(m_dMax - m_dMin) + 0.5);
	return nSliderPos;
}

double CSliderDouble::SliderPosToValue(int nSliderPos, int nSliderStart, int nSliderEnd) {
	nSliderPos = max(nSliderStart, min(nSliderEnd, nSliderPos));
	double dValLog = m_dMin + (nSliderPos - nSliderStart)*(m_dMax - m_dMin)/(nSliderEnd - nSliderStart);
	return m_bLogarithmic ? pow(10, m_nSign*dValLog) : m_nSign*dValLog;
}
