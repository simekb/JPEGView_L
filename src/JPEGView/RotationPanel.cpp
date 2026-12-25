#include "StdAfx.h"
#include "RotationPanel.h"
#include "ImageProcessingPanel.h"
#include "Helpers.h"
#include "NLS.h"
#include "Theme.h"

/////////////////////////////////////////////////////////////////////////////////////////////
// CRotationPanel
/////////////////////////////////////////////////////////////////////////////////////////////

CRotationPanel::CRotationPanel(HWND hWnd, INotifiyMouseCapture* pNotifyMouseCapture, CPanel* pImageProcPanel) 
: CTransformPanel(hWnd, pNotifyMouseCapture, pImageProcPanel, CNLS::GetString(_T("Rotate Image")),
				  CNLS::GetString(_T("Auto crop rotated image (avoids black border)"))) {
	AddUserPaintButton(ID_btnAssistMode, CNLS::GetString(_T("Align image to horizontal or vertical line")), &Theme::PaintIconButton, NULL, (void*)Theme::ICON_ALIGN);
}

