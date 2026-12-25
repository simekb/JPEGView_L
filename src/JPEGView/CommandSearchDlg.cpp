#include "StdAfx.h"
#include "CommandSearchDlg.h"
#include "HelpersGUI.h"
#include "SettingsProvider.h"
#include "NLS.h"
#include "Theme.h"
#include "DarkMode.h"
#include <algorithm>
#include <dwmapi.h>
#include <uxtheme.h>

#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "uxtheme.lib")

static CString GetMenuText(HMENU hMenu, int nPos) {
	TCHAR sText[512];
	sText[0] = 0;
	::GetMenuString(hMenu, nPos, sText, 512, MF_BYPOSITION);
	CString sResult(sText);
	sResult.Remove(_T('&'));
	return sResult;
}

CCommandSearchDlg::CCommandSearchDlg(HMENU hMenu, HMENU hMenuEnglish) : m_edit(this, 1) {
	m_bClosing = false;
	AddCommands(hMenu, hMenuEnglish, _T(""), _T(""));
}

void CCommandSearchDlg::AddCommands(HMENU hMenu, HMENU hMenuEnglish, LPCTSTR sGroup, LPCTSTR sGroupEnglish) {
	int nCount = ::GetMenuItemCount(hMenu);
	for (int i = 0; i < nCount; i++) {
		CString sText = GetMenuText(hMenu, i);
		CString sEnglish = GetMenuText(hMenuEnglish, i);
		UINT nState = ::GetMenuState(hMenu, i, MF_BYPOSITION);
		HMENU hSubMenu = ::GetSubMenu(hMenu, i);
		if (hSubMenu != NULL) {
			// for submenus, the high byte of the state is the number of items
			if ((nState & MF_GRAYED) == 0) {
				AddCommands(hSubMenu, ::GetSubMenu(hMenuEnglish, i), sText, sEnglish);
			}
			continue;
		}
		int nId = ::GetMenuItemID(hMenu, i);
		if ((nState & MF_SEPARATOR) != 0 || nId == IDM_COMMAND_SEARCH || nId == IDM_SLIDESHOW_START || nId == IDM_MOVIE_START_FPS) {
			continue; // the last two are headings
		}

		SCommand command;
		command.nId = nId;
		command.sGroup = sGroup;
		command.bEnabled = (nState & MF_GRAYED) == 0;
		command.bChecked = (nState & MF_CHECKED) != 0;
		int nTab = sText.Find(_T('\t'));
		command.sName = (nTab < 0) ? sText : sText.Left(nTab);
		CString sRight = (nTab < 0) ? CString() : sText.Mid(nTab + 1);
		// The text after the tab is a shortcut, except for items like "Waiting time\t5 sec". A user defined item is not
		// contained in the resource, its text is the same in both menus and contains the shortcut.
		int nTabEnglish = sEnglish.Find(_T('\t'));
		CString sRightEnglish = (nTabEnglish < 0) ? CString() : sEnglish.Mid(nTabEnglish + 1);
		command.sEnglish = (nTabEnglish < 0) ? sEnglish : sEnglish.Left(nTabEnglish);
		bool bUserDefined = nId >= IDM_FIRST_USER_CMD && nId <= IDM_LAST_OPENWITH_CMD;
		if (!bUserDefined && !sRightEnglish.IsEmpty() && sRightEnglish.Left(2) != _T("0x")) {
			command.sName += _T(" ") + sRight;
			command.sEnglish += _T(" ") + sRightEnglish;
		} else {
			command.sKey = sRight;
		}
		command.sSearch = command.sName + _T('\n') + command.sEnglish + _T('\n') + command.sGroup + _T('\n') + sGroupEnglish + _T('\n') + command.sKey;
		command.sSearch.MakeLower();
		m_commands.push_back(command);
	}
}

LRESULT CCommandSearchDlg::OnInitDialog(UINT /*uMsg*/, WPARAM /*wParam*/, LPARAM /*lParam*/, BOOL& /*bHandled*/) {
	DarkMode::SetSelfPainting(m_hWnd); // always uses the colors of the theme
	SetWindowText(CNLS::GetString(_T("Search commands")));
	m_edit.SubclassWindow(GetDlgItem(IDC_CS_EDIT));
	m_list = GetDlgItem(IDC_CS_LIST);

	const int nBorder = HelpersGUI::ScaleToScreen(10);
	const int nEditHeight = HelpersGUI::ScaleToScreen(36); // of the field containing the edit control
	const int nItemHeight = HelpersGUI::ScaleToScreen(36);
	auto createFont = [](CFont& font, int nSize) {
		font.CreateFont(-HelpersGUI::ScaleToScreen(nSize), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_OUTLINE_PRECIS,
			CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, VARIABLE_PITCH, Theme::FontName());
	};
	createFont(m_editFont, 17);
	createFont(m_font, 14);
	createFont(m_smallFont, 12);
	m_edit.SetFont(m_editFont);
	m_list.SetFont(m_font);
	m_list.SetItemHeight(0, nItemHeight);
	m_backgroundBrush.CreateSolidBrush(Theme::SURFACE);
	m_fieldBrush.CreateSolidBrush(Theme::FIELD);
	::SetWindowTheme(m_list, L"DarkMode_Explorer", NULL); // scroll bar

	const int DWMWA_CORNERS = 33, DWMWCP_ROUNDED = 2; // Windows 11, ignored by older versions
	::DwmSetWindowAttribute(m_hWnd, DWMWA_CORNERS, &DWMWCP_ROUNDED, sizeof(DWMWCP_ROUNDED));

	// Centered at the top of the image, but always completely visible on the monitor
	CRect owner;
	::GetClientRect(GetParent(), &owner);
	::MapWindowPoints(GetParent(), NULL, (LPPOINT)&owner, 2);
	MONITORINFO monitor{ sizeof(MONITORINFO) };
	::GetMonitorInfo(::MonitorFromWindow(GetParent(), MONITOR_DEFAULTTONEAREST), &monitor);
	const CRect work(monitor.rcWork);
	const int nWidth = min(HelpersGUI::ScaleToScreen(640), work.Width());
	const int nHeight = min(3 * nBorder + nEditHeight + 10 * nItemHeight + 2, work.Height());
	const int nX = max((int)work.left, min((int)work.right - nWidth, (int)(owner.left + owner.right - nWidth) / 2));
	const int nY = max((int)work.top, min((int)work.bottom - nHeight, (int)owner.top + owner.Height() / 9));
	SetWindowPos(NULL, nX, nY, nWidth, nHeight, SWP_NOZORDER);

	CRect client;
	GetClientRect(&client);
	const int nListTop = 2 * nBorder + nEditHeight;
	const int nInsetX = HelpersGUI::ScaleToScreen(10), nInsetY = HelpersGUI::ScaleToScreen(5);
	m_edit.SetWindowPos(NULL, nBorder + nInsetX, nBorder + nInsetY, client.Width() - 2 * (nBorder + nInsetX), nEditHeight - 2 * nInsetY, SWP_NOZORDER);
	m_list.SetWindowPos(NULL, nBorder, nListTop, client.Width() - 2 * nBorder, client.Height() - nListTop - nBorder, SWP_NOZORDER);

	UpdateMatches();
	m_edit.SetFocus();
	PostMessage(WM_ENABLE_OWNER);
	return FALSE; // focus has been set
}

LRESULT CCommandSearchDlg::OnEnableOwner(UINT /*uMsg*/, WPARAM /*wParam*/, LPARAM /*lParam*/, BOOL& /*bHandled*/) {
	// A click on the main window shall close this window, therefore the main window must be able to get active
	::EnableWindow(GetParent(), TRUE);
	return 0;
}

LRESULT CCommandSearchDlg::OnActivate(UINT /*uMsg*/, WPARAM wParam, LPARAM /*lParam*/, BOOL& bHandled) {
	if (LOWORD(wParam) == WA_INACTIVE) {
		Close(0);
	}
	bHandled = FALSE;
	return 0;
}

LRESULT CCommandSearchDlg::OnEraseBackground(UINT /*uMsg*/, WPARAM wParam, LPARAM /*lParam*/, BOOL& /*bHandled*/) {
	CRect rect;
	GetClientRect(&rect);
	::FillRect((HDC)wParam, &rect, m_backgroundBrush);
	CRect field;
	m_edit.GetWindowRect(&field);
	ScreenToClient(&field);
	field.InflateRect(HelpersGUI::ScaleToScreen(10), HelpersGUI::ScaleToScreen(5));
	Theme::DrawItemBackground((HDC)wParam, field, Theme::FIELD);
	return TRUE;
}

LRESULT CCommandSearchDlg::OnCtlColor(UINT uMsg, WPARAM wParam, LPARAM /*lParam*/, BOOL& /*bHandled*/) {
	const bool bEdit = uMsg == WM_CTLCOLOREDIT;
	::SetTextColor((HDC)wParam, Theme::TEXT);
	::SetBkColor((HDC)wParam, bEdit ? Theme::FIELD : Theme::SURFACE);
	return (LRESULT)(HBRUSH)(bEdit ? m_fieldBrush : m_backgroundBrush);
}

LRESULT CCommandSearchDlg::OnDrawItem(UINT /*uMsg*/, WPARAM /*wParam*/, LPARAM lParam, BOOL& /*bHandled*/) {
	const DRAWITEMSTRUCT& item = *(const DRAWITEMSTRUCT*)lParam;
	CDCHandle dc(item.hDC);
	CRect rect(item.rcItem);
	if (item.itemID >= m_matches.size()) {
		dc.FillSolidRect(&rect, Theme::SURFACE);
		if (item.itemID == 0) { // no matches, the list contains a hint
			HFONT hOldFont = dc.SelectFont(m_font);
			dc.SetBkMode(TRANSPARENT);
			dc.SetTextColor(Theme::SECONDARY_TEXT);
			rect.DeflateRect(HelpersGUI::ScaleToScreen(12), 0);
			dc.DrawText(CNLS::GetString(_T("No matching command")), -1, &rect, DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
			dc.SelectFont(hOldFont);
		}
		return TRUE;
	}

	const SCommand& command = m_commands[m_matches[item.itemID]];
	const bool bSelected = (item.itemState & ODS_SELECTED) != 0;
	dc.FillSolidRect(&rect, Theme::SURFACE);
	if (bSelected) {
		Theme::DrawItemBackground(dc, rect, Theme::HOVER);
		// The selection must be visible at a glance, the keyboard controls it
		CRect mark(rect.left, rect.top + rect.Height() / 4, rect.left + HelpersGUI::ScaleToScreen(3), rect.bottom - rect.Height() / 4);
		Theme::FillRoundedRect(dc, mark, mark.Width() / 2.0f, Theme::Accent());
	}
	dc.SetBkMode(TRANSPARENT);
	const int nGap = HelpersGUI::ScaleToScreen(12);
	const UINT nFormat = DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS;
	const COLORREF secondary = command.bEnabled ? Theme::SECONDARY_TEXT : Theme::DISABLED_TEXT;
	rect.DeflateRect(nGap, 0);

	// shortcut on the right
	HFONT hOldFont = dc.SelectFont(m_smallFont);
	CRect text(rect);
	dc.SetTextColor(secondary);
	dc.DrawText(command.sKey, -1, &text, nFormat | DT_CALCRECT);
	const int nKeyWidth = command.sKey.IsEmpty() ? 0 : text.Width() + nGap;
	dc.DrawText(command.sKey, -1, &rect, nFormat | DT_RIGHT);
	rect.right -= nKeyWidth;

	// name, followed by the group
	dc.SelectFont(m_font);
	CString sName = command.bChecked ? CString(L"\x2713 ") + command.sName : command.sName;
	dc.SetTextColor(command.bEnabled ? Theme::TEXT : secondary);
	text = rect;
	dc.DrawText(sName, -1, &text, nFormat | DT_CALCRECT);
	dc.DrawText(sName, -1, &rect, nFormat);
	rect.left += text.Width() + nGap;
	if (rect.left < rect.right) {
		dc.SelectFont(m_smallFont);
		dc.SetTextColor(secondary);
		dc.DrawText(command.sGroup, -1, &rect, nFormat);
	}
	dc.SelectFont(hOldFont);
	return TRUE;
}

LRESULT CCommandSearchDlg::OnTextChanged(WORD /*wNotifyCode*/, WORD /*wID*/, HWND /*hWndCtl*/, BOOL& /*bHandled*/) {
	m_edit.Invalidate(); // the hint of the empty field
	UpdateMatches();
	return 0;
}

LRESULT CCommandSearchDlg::OnItemClicked(WORD /*wNotifyCode*/, WORD /*wID*/, HWND /*hWndCtl*/, BOOL& bHandled) {
	return OnOK(0, 0, NULL, bHandled);
}

LRESULT CCommandSearchDlg::OnListFocused(WORD /*wNotifyCode*/, WORD /*wID*/, HWND /*hWndCtl*/, BOOL& /*bHandled*/) {
	PostMessage(WM_NEXTDLGCTL, (WPARAM)m_edit.m_hWnd, TRUE); // the keyboard always controls the edit field
	return 0;
}

LRESULT CCommandSearchDlg::OnOK(WORD /*wNotifyCode*/, WORD /*wID*/, HWND /*hWndCtl*/, BOOL& /*bHandled*/) {
	int nIndex = m_list.GetCurSel();
	if (nIndex >= 0 && nIndex < (int)m_matches.size() && m_commands[m_matches[nIndex]].bEnabled) {
		Close(m_commands[m_matches[nIndex]].nId);
	}
	return 0;
}

LRESULT CCommandSearchDlg::OnCancel(WORD /*wNotifyCode*/, WORD /*wID*/, HWND /*hWndCtl*/, BOOL& /*bHandled*/) {
	Close(0);
	return 0;
}

LRESULT CCommandSearchDlg::OnEditKeyDown(UINT /*uMsg*/, WPARAM wParam, LPARAM /*lParam*/, BOOL& bHandled) {
	const int nPage = 9;
	int nDelta = (wParam == VK_DOWN) ? 1 : (wParam == VK_UP) ? -1 : (wParam == VK_NEXT) ? nPage : (wParam == VK_PRIOR) ? -nPage : 0;
	if (nDelta == 0) {
		bHandled = FALSE;
	} else if (!m_matches.empty()) {
		m_list.SetCurSel(max(0, min((int)m_matches.size() - 1, m_list.GetCurSel() + nDelta)));
	}
	return 0;
}

LRESULT CCommandSearchDlg::OnEditPaint(UINT uMsg, WPARAM wParam, LPARAM lParam, BOOL& /*bHandled*/) {
	LRESULT nResult = m_edit.DefWindowProc(uMsg, wParam, lParam);
	if (m_edit.GetWindowTextLength() == 0) {
		// EM_SETCUEBANNER is not used, its color is fixed and not readable on the dark background
		CClientDC dc(m_edit);
		CRect rect;
		m_edit.GetRect(&rect);
		rect.left += HelpersGUI::ScaleToScreen(2); // do not cover the cursor
		HFONT hOldFont = dc.SelectFont(m_editFont);
		dc.SetBkMode(TRANSPARENT);
		dc.SetTextColor(Theme::SECONDARY_TEXT);
		dc.DrawText(CNLS::GetString(_T("Search commands")), -1, &rect, DT_SINGLELINE | DT_NOPREFIX);
		dc.SelectFont(hOldFont);
	}
	return nResult;
}

void CCommandSearchDlg::UpdateMatches() {
	CString sText;
	m_edit.GetWindowText(sText);
	sText.Trim();
	sText.MakeLower();

	// All words must be contained. Commands starting with the text come first, then the ones containing it in the name.
	std::vector<std::pair<int, int>> ranked;
	for (int i = 0; i < (int)m_commands.size(); i++) {
		const SCommand& command = m_commands[i];
		bool bMatches = true;
		int nPos = 0;
		for (CString sWord = sText.Tokenize(_T(" "), nPos); nPos >= 0 && bMatches; sWord = sText.Tokenize(_T(" "), nPos)) {
			bMatches = command.sSearch.Find(sWord) >= 0;
		}
		if (bMatches) {
			CString sName(command.sName), sEnglish(command.sEnglish);
			int nFound = sName.MakeLower().Find(sText), nFoundEnglish = sEnglish.MakeLower().Find(sText);
			int nRank = (nFound == 0 || nFoundEnglish == 0) ? 0 : (nFound > 0 || nFoundEnglish > 0) ? 1 : 2;
			ranked.push_back(std::make_pair(command.bEnabled ? nRank : nRank + 3, i));
		}
	}
	std::sort(ranked.begin(), ranked.end());

	m_matches.clear();
	m_list.SetRedraw(FALSE);
	m_list.ResetContent();
	for (const auto& match : ranked) {
		m_matches.push_back(match.second);
	}
	for (int nMatch : m_matches) {
		m_list.AddString(m_commands[nMatch].sName); // the texts are read by screen readers
	}
	if (m_matches.empty()) {
		m_list.AddString(CNLS::GetString(_T("No matching command")));
	} else {
		m_list.SetCurSel(0);
	}
	m_list.SetRedraw(TRUE);
	m_list.Invalidate();
}

void CCommandSearchDlg::Close(int nCommand) {
	if (!m_bClosing) { // closing the window also deactivates it
		m_bClosing = true;
		EndDialog(nCommand);
	}
}
