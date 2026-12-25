#pragma once

#include "resource.h"
#include <vector>

class CMainDlg;

// Window to change the most important settings. Changes are written to the INI file at once and take effect at once,
// except for the settings that are only read at startup, these are marked in their description.
// The settings are defined in the tables in SettingsDlg.cpp.
// DoModal() returns the ID of a command to execute or 0 if the window has been closed.
class CSettingsDlg : public CDialogImpl<CSettingsDlg>
{
public:
	enum { IDD = IDD_SETTINGS };

	CSettingsDlg(CMainDlg* pMainDlg);

	BEGIN_MSG_MAP(CSettingsDlg)
		MESSAGE_HANDLER(WM_INITDIALOG, OnInitDialog)
		MESSAGE_HANDLER(WM_ERASEBKGND, OnEraseBackground)
		MESSAGE_HANDLER(WM_CTLCOLORLISTBOX, OnCtlColor)
		MESSAGE_HANDLER(WM_MEASUREITEM, OnMeasureItem)
		MESSAGE_HANDLER(WM_DRAWITEM, OnDrawItem)
		COMMAND_HANDLER(IDC_ST_CATEGORIES, LBN_SELCHANGE, OnCategoryChanged)
		COMMAND_ID_HANDLER(IDOK, OnOK)
		COMMAND_ID_HANDLER(IDCANCEL, OnCancel)
	ALT_MSG_MAP(1) // list of settings
		MESSAGE_HANDLER(WM_KEYDOWN, OnListKeyDown)
		MESSAGE_HANDLER(WM_CHAR, OnListChar)
		MESSAGE_HANDLER(WM_LBUTTONUP, OnListClicked)
		MESSAGE_HANDLER(WM_SETFOCUS, OnListFocusChanged)
		MESSAGE_HANDLER(WM_KILLFOCUS, OnListFocusChanged)
	END_MSG_MAP()

private:
	struct SChoice {
		CString sValue; // in the INI file
		CString sText;
	};

	CMainDlg* m_pMainDlg;
	int m_nCategory;
	CListBox m_categories;
	CContainedWindowT<CListBox> m_list;
	CFont m_font, m_smallFont;
	CBrush m_backgroundBrush;

	LRESULT OnInitDialog(UINT, WPARAM, LPARAM, BOOL&);
	LRESULT OnEraseBackground(UINT, WPARAM wParam, LPARAM, BOOL&);
	LRESULT OnCtlColor(UINT, WPARAM wParam, LPARAM, BOOL&);
	LRESULT OnMeasureItem(UINT, WPARAM, LPARAM lParam, BOOL& bHandled);
	LRESULT OnDrawItem(UINT, WPARAM, LPARAM lParam, BOOL&);
	LRESULT OnCategoryChanged(WORD, WORD, HWND, BOOL&);
	LRESULT OnOK(WORD, WORD, HWND, BOOL&);
	LRESULT OnCancel(WORD, WORD, HWND, BOOL&);
	LRESULT OnListKeyDown(UINT, WPARAM wParam, LPARAM, BOOL& bHandled);
	LRESULT OnListChar(UINT, WPARAM wParam, LPARAM, BOOL& bHandled);
	LRESULT OnListClicked(UINT, WPARAM, LPARAM lParam, BOOL& bHandled);
	LRESULT OnListFocusChanged(UINT, WPARAM, LPARAM, BOOL& bHandled);

	void DrawCategory(CDCHandle dc, CRect rect, int nIndex, bool bSelected);
	void DrawSetting(CDCHandle dc, CRect rect, int nIndex, bool bSelected);
	void FillList();
	void ActivateSetting(int nIndex);
	void ChangeSetting(int nIndex, LPCTSTR sValue);

	static std::vector<SChoice> GetChoices(const struct SSetting& setting);
	static CString GetValue(const struct SSetting& setting);
	static CString GetValueText(const struct SSetting& setting);
	static CString GetItemText(const struct SSetting& setting);
};
