#include "StdAfx.h"
#include "MenuPainter.h"
#include "HelpersGUI.h"
#include "resource.h"
#include "MainDlg.h"
#include "NavigationPanelCtl.h"
#include <commctrl.h>
#include <dwmapi.h>

static const int ITEM_HEIGHT = 30;
static const int SEPARATOR_HEIGHT = 9;
static const int TEXT_START = 42; // icon in front of it
static const int ICON_SIZE = 18;
static const int KEY_GAP = 32;
static const int RIGHT_BORDER = 30; // submenu arrow

CMenuPainter::CMenuPainter(HMENU hMenu) {
	m_background.CreateSolidBrush(Theme::SURFACE);
	PrepareMenu(hMenu);
	m_hHook = ::SetWindowsHookEx(WH_CBT, HookProc, NULL, ::GetCurrentThreadId());
}

CMenuPainter::~CMenuPainter() {
	if (m_hHook != NULL) {
		::UnhookWindowsHookEx(m_hHook);
	}
}

void CMenuPainter::PrepareMenu(HMENU hMenu) {
	MENUINFO menuInfo{ 0 };
	menuInfo.cbSize = sizeof(MENUINFO);
	menuInfo.fMask = MIM_BACKGROUND;
	menuInfo.hbrBack = m_background;
	::SetMenuInfo(hMenu, &menuInfo);

	const int nCount = ::GetMenuItemCount(hMenu);
	for (int i = 0; i < nCount; i++) {
		TCHAR sText[512];
		sText[0] = 0;
		MENUITEMINFO info{ 0 };
		info.cbSize = sizeof(MENUITEMINFO);
		info.fMask = MIIM_FTYPE | MIIM_ID | MIIM_SUBMENU | MIIM_STRING;
		info.dwTypeData = sText;
		info.cch = 512;
		if (!::GetMenuItemInfo(hMenu, i, TRUE, &info)) {
			continue;
		}

		SItem item;
		item.bSeparator = (info.fType & MFT_SEPARATOR) != 0;
		item.bSubMenu = info.hSubMenu != NULL;
		item.icon = NULL;
		item.sText = sText;
		item.sText.Remove(_T('&'));
		int nTab = item.sText.Find(_T('\t'));
		if (nTab >= 0) {
			item.sKey = item.sText.Mid(nTab + 1);
			item.sText = item.sText.Left(nTab);
		}
		if (!item.bSubMenu) {
			item.icon = GetIcon(info.wID);
		} else {
			// The icon of a submenu is the one of the first command in it having an icon
			const int nSubCount = ::GetMenuItemCount(info.hSubMenu);
			for (int j = 0; j < nSubCount && item.icon == NULL; j++) {
				if (::GetSubMenu(info.hSubMenu, j) == NULL) {
					item.icon = GetIcon(::GetMenuItemID(info.hSubMenu, j));
				}
			}
			PrepareMenu(info.hSubMenu);
		}
		m_items.push_back(item);

		// The text remains set, it is used by screen readers
		info.fMask = MIIM_FTYPE | MIIM_DATA;
		info.fType |= MFT_OWNERDRAW;
		info.dwItemData = (ULONG_PTR)&m_items.back();
		::SetMenuItemInfo(hMenu, i, TRUE, &info);
	}
}

Theme::Icon CMenuPainter::GetIcon(UINT nCommandId) {
	if (nCommandId == (UINT)CNavigationPanelCtl::GetDeleteCommandId()) {
		return Theme::ICON_DELETE;
	}
	switch (nCommandId) {
	case IDM_STOP_MOVIE: return Theme::ICON_STOP;
	case IDM_OPEN: return Theme::ICON_OPEN;
	case IDM_FIRST_OPENWITH_CMD: return Theme::ICON_OPEN;
	case IDM_EXPLORE: return Theme::ICON_FOLDER;
	case IDM_COPY: return Theme::ICON_COPY;
	case IDM_SAVE: return Theme::ICON_SAVE;
	case IDM_PRINT: return Theme::ICON_PRINT;
	case IDM_AUTO_CORRECTION: return Theme::ICON_AUTO;
	case IDM_ADJUST_IMAGE: return Theme::ICON_ADJUST;
	case IDM_ROTATE_90: return Theme::ICON_ROTATE;
	case IDM_SHOW_FILEINFO: return Theme::ICON_INFO;
	case IDM_SORT_NAME: return Theme::ICON_SORT;
	case IDM_SLIDESHOW_1: return Theme::ICON_PLAY;
	case IDM_FIRST_USER_CMD: return Theme::ICON_USER_COMMAND;
	case IDM_COMMAND_SEARCH: return Theme::ICON_SEARCH;
	case IDM_RELOAD: return Theme::ICON_MORE; // submenu 'More'
	case IDM_EDIT_USER_CONFIG: return Theme::ICON_SETTINGS;
	case IDM_EXIT: return Theme::ICON_EXIT;
	default: return NULL;
	}
}

void CMenuPainter::OnMeasureItem(MEASUREITEMSTRUCT* pMeasure) {
	const SItem* pItem = (const SItem*)pMeasure->itemData;
	if (pItem == NULL) {
		return;
	}
	if (pItem->bSeparator) {
		pMeasure->itemWidth = 0;
		pMeasure->itemHeight = HelpersGUI::ScaleToScreen(SEPARATOR_HEIGHT);
		return;
	}
	HDC dc = ::GetDC(NULL);
	HGDIOBJ hOldFont = ::GetCurrentObject(dc, OBJ_FONT);
	HelpersGUI::SelectDefaultGUIFont(dc);
	CSize text, key;
	::GetTextExtentPoint32(dc, pItem->sText, pItem->sText.GetLength(), &text);
	::GetTextExtentPoint32(dc, pItem->sKey, pItem->sKey.GetLength(), &key);
	::SelectObject(dc, hOldFont);
	::ReleaseDC(NULL, dc);
	pMeasure->itemWidth = HelpersGUI::ScaleToScreen(TEXT_START + RIGHT_BORDER) + text.cx +
		(pItem->sKey.IsEmpty() ? 0 : HelpersGUI::ScaleToScreen(KEY_GAP) + key.cx) - ::GetSystemMetrics(SM_CXMENUCHECK); // is added by Windows
	pMeasure->itemHeight = HelpersGUI::ScaleToScreen(ITEM_HEIGHT);
}

void CMenuPainter::OnDrawItem(const DRAWITEMSTRUCT* pDraw) {
	const SItem* pItem = (const SItem*)pDraw->itemData;
	if (pItem == NULL) {
		return;
	}
	const CRect target(pDraw->rcItem);
	const CRect rect(0, 0, target.Width(), target.Height());
	CDC dc;
	dc.CreateCompatibleDC(pDraw->hDC);
	CBitmap bitmap;
	bitmap.CreateCompatibleBitmap(pDraw->hDC, rect.Width(), rect.Height());
	HBITMAP hOldBitmap = dc.SelectBitmap(bitmap);
	dc.FillSolidRect(&rect, Theme::SURFACE);

	if (pItem->bSeparator) {
		const int nInset = HelpersGUI::ScaleToScreen(12);
		dc.FillSolidRect(nInset, rect.Height() / 2, rect.Width() - 2 * nInset, 1, Theme::BORDER);
	} else {
		const bool bDisabled = (pDraw->itemState & (ODS_GRAYED | ODS_DISABLED)) != 0;
		const bool bChecked = (pDraw->itemState & ODS_CHECKED) != 0;
		if ((pDraw->itemState & ODS_SELECTED) != 0 && !bDisabled) {
			CRect selection(rect);
			selection.DeflateRect(HelpersGUI::ScaleToScreen(4), HelpersGUI::ScaleToScreen(1));
			Theme::DrawItemBackground(dc, selection, Theme::HOVER);
		}
		const COLORREF text = bDisabled ? Theme::DISABLED_TEXT : Theme::TEXT;
		const COLORREF secondary = bDisabled ? Theme::DISABLED_TEXT : Theme::SECONDARY_TEXT;
		const int nIconSize = HelpersGUI::ScaleToScreen(ICON_SIZE);

		const CRect iconRect(0, 0, HelpersGUI::ScaleToScreen(TEXT_START), rect.bottom);
		if (bChecked) {
			Theme::DrawIcon(dc, Theme::ICON_CHECK, iconRect, nIconSize, bDisabled ? text : Theme::Accent());
		} else if (pItem->icon != NULL) {
			Theme::DrawIcon(dc, pItem->icon, iconRect, nIconSize, secondary);
		}
		const CRect arrowRect(rect.right - HelpersGUI::ScaleToScreen(RIGHT_BORDER), 0, rect.right, rect.bottom);
		if (pItem->bSubMenu) {
			Theme::DrawIcon(dc, Theme::ICON_CHEVRON_RIGHT, arrowRect, HelpersGUI::ScaleToScreen(14), secondary);
		}

		HFONT hOldFont = dc.SelectFont((HFONT)::GetCurrentObject(dc, OBJ_FONT));
		HelpersGUI::SelectDefaultGUIFont(dc);
		dc.SetBkMode(TRANSPARENT);
		CRect textRect(iconRect.right, 0, rect.right - HelpersGUI::ScaleToScreen(16), rect.bottom);
		dc.SetTextColor(text);
		dc.DrawText(pItem->sText, -1, &textRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
		dc.SetTextColor(secondary);
		dc.DrawText(pItem->sKey, -1, &textRect, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
		dc.SelectFont(hOldFont);
	}

	::BitBlt(pDraw->hDC, target.left, target.top, target.Width(), target.Height(), dc, 0, 0, SRCCOPY);
	dc.SelectBitmap(hOldBitmap);
	// Windows draws the submenu arrow after this message, exclude it
	::ExcludeClipRect(pDraw->hDC, target.left, target.top, target.right, target.bottom);
}

// Finds the windows of the menu and its submenus when they are created
LRESULT CALLBACK CMenuPainter::HookProc(int nCode, WPARAM wParam, LPARAM lParam) {
	if (nCode == HCBT_CREATEWND) {
		TCHAR sClassName[16];
		if (::GetClassName((HWND)wParam, sClassName, 16) > 0 && _tcscmp(sClassName, _T("#32768")) == 0) {
			::SetWindowSubclass((HWND)wParam, MenuWindowProc, 1, 0);
		}
	}
	return ::CallNextHookEx(NULL, nCode, wParam, lParam);
}

LRESULT CALLBACK CMenuPainter::MenuWindowProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam, UINT_PTR uIdSubclass, DWORD_PTR /*dwRefData*/) {
	if (uMsg == WM_NCDESTROY) {
		::RemoveWindowSubclass(hWnd, MenuWindowProc, uIdSubclass);
	}
	LRESULT nResult = ::DefSubclassProc(hWnd, uMsg, wParam, lParam);
	if (uMsg == WM_CREATE) {
		// Windows 11, ignored by older versions
		const DWORD CORNER_PREFERENCE = 33, ROUND = 2;
		::DwmSetWindowAttribute(hWnd, CORNER_PREFERENCE, &ROUND, sizeof(ROUND));
		const DWORD BORDER_COLOR = 34;
		::DwmSetWindowAttribute(hWnd, BORDER_COLOR, &Theme::BORDER, sizeof(COLORREF));
	} else if (uMsg == WM_NCPAINT) {
		HDC dc = ::GetWindowDC(hWnd);
		PaintBorder(hWnd, dc);
		::ReleaseDC(hWnd, dc);
	} else if (uMsg == WM_PRINT && (lParam & PRF_NONCLIENT) != 0) {
		PaintBorder(hWnd, (HDC)wParam); // fade in animation
	}
	return nResult;
}

void CMenuPainter::PaintBorder(HWND hWnd, HDC hDC) {
	CRect window, client;
	::GetWindowRect(hWnd, &window);
	::GetClientRect(hWnd, &client);
	const int nBorder = max(1, (window.Width() - client.Width()) / 2);
	CDCHandle dc(hDC);
	window.OffsetRect(-window.left, -window.top);
	// Only the frame, long menus have scroll arrows between the frame and the client area
	dc.FillSolidRect(0, 0, window.right, nBorder, Theme::SURFACE);
	dc.FillSolidRect(0, window.bottom - nBorder, window.right, nBorder, Theme::SURFACE);
	dc.FillSolidRect(0, 0, nBorder, window.bottom, Theme::SURFACE);
	dc.FillSolidRect(window.right - nBorder, 0, nBorder, window.bottom, Theme::SURFACE);
	CBrush brush;
	brush.CreateSolidBrush(Theme::BORDER);
	dc.FrameRect(&window, brush);
}
