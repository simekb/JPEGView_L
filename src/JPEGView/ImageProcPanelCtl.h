#pragma once

#include "PanelController.h"

class CImageProcessingPanel;
class CImageProcessingParams;

// Implements functionality of the image processing panel
class CImageProcPanelCtl : public CPanelController
{
public:
	// The given image processing parameters are modified by this panel, the same applied to the given boolean values
	CImageProcPanelCtl(CMainDlg* pMainDlg, CImageProcessingParams* pParams, bool* pEnableLDC, bool* pEnableContrastCorr);
	virtual ~CImageProcPanelCtl();

	virtual float DimFactor() { return 0.5f; }

	virtual bool IsVisible() { return m_bVisible && IsActive() && !m_pMainDlg->IsInSlideShowWithTransition() ; }
	virtual bool IsActive() { return m_bEnabled || m_bPinned; }

	virtual void SetVisible(bool bVisible);
	virtual void SetActive(bool bActive) {}  // not possible to set, determined by INI file only

	// A pinned panel stays visible, independent of the mouse position and the INI file setting.
	// SetPinned() returns false if the window is too narrow for the panel.
	bool IsPinned() { return m_bPinned; }
	bool SetPinned(bool bPinned);
	// Minimal width of the client area of the main window for this panel
	static int MinimalClientWidth();

	// When pinned, the panel is shown below the navigation panel, else it replaces the navigation panel
	bool IsCoveringNavPanel() { return IsVisible() && !m_bPinned; }

	virtual void AfterNewImageLoaded();

	virtual bool OnTimer(int nTimerId);
	virtual bool OnMouseMove(int nX, int nY);

	// Called by main dialog e.g. when saving or deleting parameter DB entry
	void ShowHideSaveDBButtons();

	bool EnterRenameCurrentFile();

	CRect GetUnsharpMaskButtonRect();

private:
	bool m_bEnabled; // INI file setting: show when the mouse is at the bottom of the window
	bool m_bPinned;
	bool m_bVisible;
	int m_nOldMouseY;
	CImageProcessingPanel* m_pImageProcPanel;

	bool RenameCurrentFile(LPCTSTR sNewFileTitle);
	bool CanMakeVisible();

	static void OnUnsharpMask(void* pContext, int nParameter, CButtonCtrl & sender);
	static bool OnRenameFile(void* pContext, CTextCtrl & sender, LPCTSTR sChangedText);
};