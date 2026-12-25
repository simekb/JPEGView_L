#pragma once

#include "resource.h"
#include <vector>

// Popup window to search a command by its name and execute it.
// DoModal() returns the ID of the selected command or 0 if the window has been closed without selecting a command.
class CCommandSearchDlg : public CDialogImpl<CCommandSearchDlg>
{
public:
	enum { IDD = IDD_COMMAND_SEARCH };

	// hMenu contains the commands, hMenuEnglish the same commands with untranslated texts.
	// The menus are not needed any more after the constructor has been called.
	CCommandSearchDlg(HMENU hMenu, HMENU hMenuEnglish);

	BEGIN_MSG_MAP(CCommandSearchDlg)
		MESSAGE_HANDLER(WM_INITDIALOG, OnInitDialog)
		MESSAGE_HANDLER(WM_ENABLE_OWNER, OnEnableOwner)
		MESSAGE_HANDLER(WM_ACTIVATE, OnActivate)
		MESSAGE_HANDLER(WM_ERASEBKGND, OnEraseBackground)
		MESSAGE_HANDLER(WM_CTLCOLOREDIT, OnCtlColor)
		MESSAGE_HANDLER(WM_CTLCOLORLISTBOX, OnCtlColor)
		MESSAGE_HANDLER(WM_DRAWITEM, OnDrawItem)
		COMMAND_HANDLER(IDC_CS_EDIT, EN_CHANGE, OnTextChanged)
		COMMAND_HANDLER(IDC_CS_LIST, LBN_SELCHANGE, OnItemClicked)
		COMMAND_HANDLER(IDC_CS_LIST, LBN_SETFOCUS, OnListFocused)
		COMMAND_ID_HANDLER(IDOK, OnOK)
		COMMAND_ID_HANDLER(IDCANCEL, OnCancel)
	ALT_MSG_MAP(1) // edit control
		MESSAGE_HANDLER(WM_KEYDOWN, OnEditKeyDown)
		MESSAGE_HANDLER(WM_PAINT, OnEditPaint)
	END_MSG_MAP()

private:
	enum { WM_ENABLE_OWNER = WM_APP + 1 };

	struct SCommand {
		int nId;
		CString sName;     // translated name
		CString sGroup;    // name of the submenu
		CString sKey;      // keyboard shortcut
		CString sEnglish;  // name as in the English menu
		CString sSearch;   // lower case text that is searched
		bool bEnabled;
		bool bChecked;
	};

	std::vector<SCommand> m_commands;
	std::vector<int> m_matches; // indices into m_commands, in the order of the list box
	CContainedWindowT<CEdit> m_edit;
	CListBox m_list;
	CFont m_editFont, m_font, m_smallFont;
	CBrush m_backgroundBrush, m_fieldBrush;
	bool m_bClosing;

	LRESULT OnInitDialog(UINT, WPARAM, LPARAM, BOOL&);
	LRESULT OnEnableOwner(UINT, WPARAM, LPARAM, BOOL&);
	LRESULT OnActivate(UINT, WPARAM wParam, LPARAM, BOOL& bHandled);
	LRESULT OnEraseBackground(UINT, WPARAM wParam, LPARAM, BOOL&);
	LRESULT OnCtlColor(UINT, WPARAM wParam, LPARAM, BOOL&);
	LRESULT OnDrawItem(UINT, WPARAM, LPARAM lParam, BOOL&);
	LRESULT OnTextChanged(WORD, WORD, HWND, BOOL&);
	LRESULT OnItemClicked(WORD, WORD, HWND, BOOL&);
	LRESULT OnListFocused(WORD, WORD, HWND, BOOL&);
	LRESULT OnOK(WORD, WORD, HWND, BOOL&);
	LRESULT OnCancel(WORD, WORD, HWND, BOOL&);
	LRESULT OnEditKeyDown(UINT, WPARAM wParam, LPARAM, BOOL& bHandled);
	LRESULT OnEditPaint(UINT uMsg, WPARAM wParam, LPARAM lParam, BOOL&);

	void AddCommands(HMENU hMenu, HMENU hMenuEnglish, LPCTSTR sGroup, LPCTSTR sGroupEnglish);
	void UpdateMatches();
	void Close(int nCommand);
};
