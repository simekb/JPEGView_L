#pragma once

#include "Panel.h"

class CKeyMap;

// Returns the current zoom factor, 1.0 for 100 %
typedef double ZoomFactorMethod(void* pContext);

// Button on the navigation panel: an antialiased icon (or the current zoom factor) on a rounded rectangle
class CNavButtonCtrl : public CButtonCtrl {
public:
	// sIcon: icon description, see DrawIcon() in NavigationPanel.cpp. If NULL, the zoom factor is displayed as text.
	CNavButtonCtrl(CPanel* pPanel, const char* sIcon, ZoomFactorMethod* zoomFactorMethod = NULL, void* pZoomFactorContext = NULL);

	virtual void OnPaint(CDC & dc, const CPoint& offset);

private:
	const char* m_sIcon;
	ZoomFactorMethod* m_zoomFactorMethod;
	void* m_pZoomFactorContext;
};

// Navigation panel containing buttons for quick access to the most important commands.
// All other commands are accessible with the 'More' button, which opens the context menu.
class CNavigationPanel : public CPanel {
public:
	// IDs of the controls on this panel, the controls are arranged in this order
	enum {
		ID_btnHome,
		ID_btnPrev,
		ID_btnNext,
		ID_btnEnd,
		ID_gap1,
		ID_btnFitToScreen,
		ID_btnZoom,
		ID_gap2,
		ID_btnRotateCW,
		ID_btnAdjust,
		ID_btnShowInfo,
		ID_btnDelete,
		ID_gap3,
		ID_btnMore
	};
public:
	// The panel is on the given window above the image processing panel
	CNavigationPanel(HWND hWnd, INotifiyMouseCapture* pNotifyMouseCapture, CPanel* pImageProcPanel, CKeyMap* keyMap,
		DecisionMethod* isCurrentImageFitToScreen, ZoomFactorMethod* zoomFactorMethod, void* pMethodContext);

	CButtonCtrl* GetBtnHome() { return GetControl<CButtonCtrl*>(ID_btnHome); }
	CButtonCtrl* GetBtnPrev() { return GetControl<CButtonCtrl*>(ID_btnPrev); }
	CButtonCtrl* GetBtnNext() { return GetControl<CButtonCtrl*>(ID_btnNext); }
	CButtonCtrl* GetBtnEnd() { return GetControl<CButtonCtrl*>(ID_btnEnd); }
	CButtonCtrl* GetBtnFitToScreen() { return GetControl<CButtonCtrl*>(ID_btnFitToScreen); }
	CButtonCtrl* GetBtnZoom() { return GetControl<CButtonCtrl*>(ID_btnZoom); }
	CButtonCtrl* GetBtnRotateCW() { return GetControl<CButtonCtrl*>(ID_btnRotateCW); }
	CButtonCtrl* GetBtnAdjust() { return GetControl<CButtonCtrl*>(ID_btnAdjust); }
	CButtonCtrl* GetBtnShowInfo() { return GetControl<CButtonCtrl*>(ID_btnShowInfo); }
	CButtonCtrl* GetBtnDelete() { return GetControl<CButtonCtrl*>(ID_btnDelete); }
	CButtonCtrl* GetBtnMore() { return GetControl<CButtonCtrl*>(ID_btnMore); }

	virtual CRect PanelRect();
	virtual void RequestRepositioning();
	virtual void OnPaint(CDC & dc, const CPoint& offset);

	bool AdjustMaximalWidth(int nMaxWidth); // return if the width has been adjusted

	// Places the panel above the image processing panel instead of covering it
	void SetAboveImageProcPanel(bool bAbove) { m_bAboveImageProcPanel = bAbove; }

protected:
	virtual void RepositionAll();

private:
	static LPCTSTR ZoomFitToggleTooltip(void* pContext);

	CString GetTooltip(LPCTSTR tooltip, int command);
	void AddIconButton(int nID, const char* sIcon, LPCTSTR sTooltip);
	void AddGap(int nID, int nGap);
	int ControlWidth(int nID, CUICtrl* pControl);
	void SetScaledWidth(float fScale);

	CKeyMap* m_keyMap;
	DecisionMethod* m_isCurrentImageFitToScreen;
	void* m_pMethodContext;
	CPanel* m_pImageProcPanel;
	CRect m_clientRect;
	bool m_bAboveImageProcPanel;
	int m_nWidth, m_nHeight;
	int m_nBorder;
	int m_nGap;
	int m_nOptimalWidth;
	float m_fAdditionalScale;
};
