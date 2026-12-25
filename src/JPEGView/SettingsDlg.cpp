#include "StdAfx.h"
#include "SettingsDlg.h"
#include "MainDlg.h"
#include "SettingsProvider.h"
#include "HelpersGUI.h"
#include "MenuPainter.h"
#include "NLS.h"
#include "Theme.h"
#include "DarkMode.h"
#include <uxtheme.h>

/////////////////////////////////////////////////////////////////////////////////////////////
// Definition of the settings
/////////////////////////////////////////////////////////////////////////////////////////////

// Value in the INI file and its text
struct SOption {
	LPCTSTR sValue;
	LPCTSTR sText;
};

// sKey:         Name in the INI file, NULL for a command
// sDefault:     Must be the default in CSettingsProvider
// pOptions:     Possible values, the last one is NULL. No options: the setting is true or false
// nCommand:     Command to execute instead of changing a setting
// A changed setting is read by CSettingsProvider::ReadChangeableSettings() and applied by CMainDlg::ApplySetting()
struct SSetting {
	LPCTSTR sKey;
	LPCTSTR sName;
	LPCTSTR sDescription;
	LPCTSTR sDefault;
	const SOption* pOptions;
	int nCommand;
};

struct SCategory {
	LPCTSTR sName;
	Theme::Icon icon;
	const SSetting* pSettings;
	int nCount;
};

static const TCHAR RESTART[] = _T("Takes effect the next time JPEGView is started");
static const TCHAR STARTUP[] = _T("Applies when JPEGView is started");

static const SOption LANGUAGES[] = { { _T("auto"), _T("Same as Windows") }, { NULL } }; // the other ones are added by GetChoices()
static const SOption DARK_MODES[] = { { _T("true"), _T("Dark") }, { _T("false"), _T("Light") }, { _T("auto"), _T("Same as Windows") }, { NULL } };
static const SOption COLORS[] = { { _T("0 0 0"), _T("Black") }, { _T("32 32 32"), _T("Dark gray") }, { _T("128 128 128"), _T("Gray") },
	{ _T("255 255 255"), _T("White") }, { NULL } };
static const SOption SORT_ORDERS[] = { { _T("FileName"), _T("File name") }, { _T("LastModDate"), _T("Modification date") },
	{ _T("CreationDate"), _T("Creation date") }, { _T("FileSize"), _T("File size") }, { _T("Random"), _T("Random") }, { NULL } };
static const SOption DIRECTIONS[] = { { _T("true"), _T("Ascending") }, { _T("false"), _T("Descending") }, { NULL } };
static const SOption NAVIGATION_MODES[] = { { _T("LoopFolder"), _T("Only this folder") }, { _T("LoopSubFolders"), _T("Also subfolders") },
	{ _T("LoopSameFolderLevel"), _T("Also neighboring folders") }, { NULL } };
static const SOption WHEEL_MODES[] = { { _T("false"), _T("Zoom") }, { _T("true"), _T("Next or previous image") }, { NULL } };
static const SOption WHEEL_SPEEDS[] = { { _T("0.5"), _T("Slow") }, { _T("1.0"), _T("Normal") }, { _T("1.5"), _T("Fast") }, { _T("2.0"), _T("Very fast") }, { NULL } };
static const SOption ZOOM_MODES[] = { { _T("Fit"), _T("Fit to screen") }, { _T("FitNoZoom"), _T("Fit to screen (no zoom)") },
	{ _T("Fill"), _T("Fill with crop") }, { _T("FillNoZoom"), _T("Fill with crop (no zoom)") }, { _T("None"), _T("Original size") }, { NULL } };
static const SOption TRANSITIONS[] = { { _T("None"), _T("None") }, { _T("Blend"), _T("Blend") },
	{ _T("SlideRL"), _T("Slide from right") }, { _T("SlideLR"), _T("Slide from left") }, { _T("SlideTB"), _T("Slide from top") }, { _T("SlideBT"), _T("Slide from bottom") },
	{ _T("RollRL"), _T("Roll from right") }, { _T("RollLR"), _T("Roll from left") }, { _T("RollTB"), _T("Roll from top") }, { _T("RollBT"), _T("Roll from bottom") },
	{ _T("ScrollRL"), _T("Scroll from right") }, { _T("ScrollLR"), _T("Scroll from left") }, { _T("ScrollTB"), _T("Scroll from top") }, { _T("ScrollBT"), _T("Scroll from bottom") }, { NULL } };
static const SOption TRANSPARENCY_MODES[] = { { _T("Checkerboard"), _T("Checkerboard") }, { _T("Blend"), _T("Single color") },
	{ _T("BlendInverse"), _T("Inverse single color") }, { NULL } };
static const SOption RAW_MODES[] = { { _T("3"), _T("Full size, else preview") }, { _T("1"), _T("Only full size") },
	{ _T("2"), _T("Preview, else full size") }, { _T("0"), _T("Only preview") }, { NULL } };
static const SOption START_MODES[] = { { _T("false"), _T("Window") }, { _T("true"), _T("Full screen") }, { _T("auto"), _T("Depending on the image size") }, { NULL } };
static const SOption WINDOW_SIZES[] = { { _T("sticky"), _T("Same as last time") }, { _T("image"), _T("Same as image") }, { _T("max"), _T("Maximized") },
	{ _T("auto"), _T("Two thirds of the screen") }, { NULL } };
static const SOption INSTANCES[] = { { _T("Always"), _T("Use the open window") }, { _T("PerFolder"), _T("One window per folder") }, { _T("Never"), _T("Always a new window") }, { NULL } };
static const SOption FORMATS[] = { { _T("jpg"), _T("JPEG") }, { _T("png"), _T("PNG") }, { _T("webp"), _T("WebP") }, { _T("tif"), _T("TIFF") }, { _T("bmp"), _T("BMP") }, { NULL } };
static const SOption QUALITIES[] = { { _T("70"), _T("70") }, { _T("80"), _T("80") }, { _T("85"), _T("85") }, { _T("90"), _T("90") }, { _T("95"), _T("95") }, { _T("100"), _T("100") }, { NULL } };
static const SOption CONFIRMATIONS[] = { { _T("OnlyWhenNoRecycleBin"), _T("Only without recycle bin") }, { _T("Always"), _T("Always") }, { _T("Never"), _T("Never") }, { NULL } };

static const SSetting APPEARANCE[] = {
	{ _T("Language"), _T("Language"), RESTART, _T("auto"), LANGUAGES },
	{ _T("DarkMode"), _T("Title bar and dialogs"), RESTART, _T("true"), DARK_MODES },
	{ _T("BackgroundColor"), _T("Background color"), _T("Color of the area around the image"), _T("0 0 0"), COLORS },
	{ _T("ShowNavPanel"), _T("Navigation bar"), _T("Shown at the bottom of the window when the mouse is moved"), _T("true") },
	{ _T("ShowBottomPanel"), _T("Adjustment panel at the bottom"), _T("Also open it by moving the mouse to the bottom of the window"), _T("true") },
	{ _T("ShowFileName"), _T("File name"), _T("Shown in the upper left corner"), _T("false") },
	{ _T("ShowFileInfo"), _T("Image information"), _T("Size, date and camera data of the image"), _T("false") },
	{ _T("ShowZoomNavigator"), _T("Overview when zooming"), _T("Small image showing the visible part"), _T("true") }
};
static const SSetting BROWSING[] = {
	{ _T("FileDisplayOrder"), _T("Sort images by"), NULL, _T("LastModDate"), SORT_ORDERS },
	{ _T("FileSortAscending"), _T("Sort direction"), NULL, _T("true"), DIRECTIONS },
	{ _T("FolderNavigation"), _T("Folders to browse"), NULL, _T("LoopFolder"), NAVIGATION_MODES },
	{ _T("WrapAroundFolder"), _T("Start over after the last image"), NULL, _T("true") },
	{ _T("NavigateWithMouseWheel"), _T("Mouse wheel"), _T("Zoom with Ctrl+Shift if the wheel changes the image"), _T("false"), WHEEL_MODES },
	{ _T("MouseWheelZoomSpeed"), _T("Zoom speed of the mouse wheel"), NULL, _T("1.0"), WHEEL_SPEEDS },
	{ _T("ExchangeXButtons"), _T("Swap the side buttons of the mouse"), _T("The back button shows the next image"), _T("true") },
	{ _T("SlideShowTransitionEffect"), _T("Slide show transition"), _T("Only in full screen mode"), _T("None"), TRANSITIONS }
};
static const SSetting IMAGE[] = {
	{ _T("AutoZoomMode"), _T("Image size in a window"), NULL, _T("FitNoZoom"), ZOOM_MODES },
	{ _T("AutoZoomModeFullscreen"), _T("Image size in full screen mode"), NULL, NULL, ZOOM_MODES }, // default: AutoZoomMode
	{ _T("HighQualityResampling"), _T("High quality scaling"), _T("Sharper images when their size is changed"), _T("true") },
	{ _T("AutoRotateEXIF"), _T("Rotate photos automatically"), _T("Uses the orientation stored by the camera"), _T("true") },
	{ _T("UseEmbeddedColorProfiles"), _T("Color management"), _T("Uses the color profile stored in the image"), _T("false") },
	{ _T("TransparencyMode"), _T("Transparent areas"), NULL, _T("Checkerboard"), TRANSPARENCY_MODES },
	{ _T("DisplayFullSizeRAW"), _T("Camera RAW files"), _T("The preview is faster, the full size has more details"), _T("0"), RAW_MODES },
	{ _T("ReloadWhenDisplayedImageChanged"), _T("Reload changed images"), _T("When another program has changed the file"), _T("true") }
};
static const SSetting WINDOW[] = {
	{ _T("ShowFullScreen"), _T("Start in"), STARTUP, _T("true"), START_MODES },
	{ _T("DefaultWindowRect"), _T("Window size"), STARTUP, _T("auto"), WINDOW_SIZES },
	{ _T("SingleInstance"), _T("Opening another image"), RESTART, _T("PerFolder"), INSTANCES },
	{ _T("SkipFileOpenDialogOnStartup"), _T("Start without asking for a file"), _T("When JPEGView is started without an image"), _T("false") }
};
static const SSetting FILES[] = {
	{ _T("DefaultSaveFormat"), _T("Format for new files"), _T("For images without a file, such as pasted ones"), _T("jpg"), FORMATS },
	{ _T("JPEGSaveQuality"), _T("JPEG quality"), _T("Higher values result in larger files"), _T("85"), QUALITIES },
	{ _T("WEBPSaveQuality"), _T("WebP quality"), _T("Higher values result in larger files"), _T("85"), QUALITIES },
	{ _T("OverwriteOriginalFileWithoutSaveDialog"), _T("Ctrl+S overwrites the original"), _T("Without asking. The original image cannot be restored!"), _T("false") },
	{ _T("DeleteConfirmation"), _T("Ask before deleting"), _T("For the button and the menu, the Del key is defined in KeyMap.txt"), _T("OnlyWhenNoRecycleBin"), CONFIRMATIONS }
};
static const SSetting ADVANCED[] = {
	{ NULL, _T("Set as default viewer..."), _T("Choose the file types that are opened with JPEGView"), NULL, NULL, IDM_SET_AS_DEFAULT_VIEWER },
	{ NULL, _T("Manage 'Open image with' menu..."), _T("Programs for opening the current image"), NULL, NULL, IDM_MANAGE_OPEN_WITH_MENU },
	{ NULL, _T("Set current parameters as default values..."), _T("Brightness, colors, sorting and zoom of the current image"), NULL, NULL, IDM_SAVE_PARAMETERS },
	{ NULL, _T("Edit user settings..."), _T("Text file with all settings, changes take effect after a restart"), NULL, NULL, IDM_EDIT_USER_CONFIG }
};

#define CATEGORY(sName, icon, settings) { _T(sName), icon, settings, _countof(settings) }
static const SCategory CATEGORIES[] = {
	CATEGORY("Appearance", Theme::ICON_ADJUST, APPEARANCE),
	CATEGORY("Browsing", Theme::ICON_FOLDER, BROWSING),
	CATEGORY("Image", Theme::ICON_OPEN, IMAGE),
	CATEGORY("Window", Theme::ICON_RESTORE, WINDOW),
	CATEGORY("Files", Theme::ICON_SAVE, FILES),
	CATEGORY("Advanced", Theme::ICON_SETTINGS, ADVANCED)
};

static const int WINDOW_WIDTH = 760;
static const int CATEGORIES_WIDTH = 170;
static const int BORDER = 12;
static const int CATEGORY_HEIGHT = 38;
static const int SETTING_HEIGHT = 56;
static const int VISIBLE_SETTINGS = 8;

/////////////////////////////////////////////////////////////////////////////////////////////
// Values
/////////////////////////////////////////////////////////////////////////////////////////////

CString CSettingsDlg::GetValue(const SSetting& setting) {
	CSettingsProvider& sp = CSettingsProvider::This();
	CString sValue = sp.GetSettingValue(setting.sKey);
	if (!sValue.IsEmpty()) {
		return sValue;
	}
	return setting.sDefault != NULL ? CString(setting.sDefault) : GetValue(IMAGE[0]); // full screen zoom mode, same as in a window
}

// Different spelling of the same value, e.g. 1 and 1.0
static bool IsSameValue(const CString& sValue1, const CString& sValue2) {
	if (sValue1.CompareNoCase(sValue2) == 0) {
		return true;
	}
	LPTSTR pEnd1, pEnd2;
	double dValue1 = _tcstod(sValue1, &pEnd1), dValue2 = _tcstod(sValue2, &pEnd2);
	return pEnd1 != (LPCTSTR)sValue1 && pEnd2 != (LPCTSTR)sValue2 && *pEnd1 == 0 && *pEnd2 == 0 && dValue1 == dValue2;
}

// Name of the language in this language, the language code if it is not known
static CString GetLanguageName(LPCTSTR sLanguage) {
	// Not declared in the Windows headers, because JPEGView is compiled for an older Windows version
	typedef int (WINAPI *GetLocaleInfoExFunc)(LPCWSTR, LCTYPE, LPWSTR, int);
	static const GetLocaleInfoExFunc pGetLocaleInfoEx = (GetLocaleInfoExFunc)::GetProcAddress(::GetModuleHandle(_T("kernel32.dll")), "GetLocaleInfoEx");
	const LCTYPE NATIVE_DISPLAY_NAME = 0x73;
	TCHAR sName[128];
	return pGetLocaleInfoEx != NULL && pGetLocaleInfoEx(sLanguage, NATIVE_DISPLAY_NAME, sName, 128) > 0 ? sName : sLanguage;
}

std::vector<CSettingsDlg::SChoice> CSettingsDlg::GetChoices(const SSetting& setting) {
	std::vector<SChoice> choices;
	for (const SOption* pOption = setting.pOptions; pOption->sValue != NULL; pOption++) {
		choices.push_back({ pOption->sValue, CNLS::GetString(pOption->sText) });
	}
	if (setting.pOptions == LANGUAGES) {
		// One file for each language, English does not need one
		std::vector<CString> languages(1, CString(_T("en")));
		WIN32_FIND_DATA findData;
		HANDLE hFind = ::FindFirstFile(CString(CSettingsProvider::This().GetEXEPath()) + _T("strings_*.txt"), &findData);
		if (hFind != INVALID_HANDLE_VALUE) {
			do {
				CString sName(findData.cFileName);
				const int nStart = 8; // strings_
				languages.push_back(sName.Mid(nStart, sName.GetLength() - nStart - 4));
			} while (::FindNextFile(hFind, &findData));
			::FindClose(hFind);
		}
		for (const CString& sLanguage : languages) {
			choices.push_back({ sLanguage, GetLanguageName(sLanguage) });
		}
	}
	// A value which has been set in the INI file
	const CString sValue = GetValue(setting);
	for (const SChoice& choice : choices) {
		if (IsSameValue(choice.sValue, sValue)) {
			return choices;
		}
	}
	choices.push_back({ sValue, sValue });
	return choices;
}

CString CSettingsDlg::GetValueText(const SSetting& setting) {
	const CString sValue = GetValue(setting);
	if (setting.pOptions == NULL) {
		return CNLS::GetString(sValue.CompareNoCase(_T("true")) == 0 ? _T("On") : _T("Off"));
	}
	for (const SChoice& choice : GetChoices(setting)) {
		if (IsSameValue(choice.sValue, sValue)) {
			return choice.sText;
		}
	}
	return sValue;
}

// Text of the list item, only used by screen readers
CString CSettingsDlg::GetItemText(const SSetting& setting) {
	CString sText(CNLS::GetString(setting.sName));
	if (setting.sKey != NULL) {
		sText += _T(": ") + GetValueText(setting);
	}
	if (setting.sDescription != NULL) {
		sText += CString(_T(". ")) + CNLS::GetString(setting.sDescription);
	}
	return sText;
}

/////////////////////////////////////////////////////////////////////////////////////////////
// CSettingsDlg
/////////////////////////////////////////////////////////////////////////////////////////////

CSettingsDlg::CSettingsDlg(CMainDlg* pMainDlg) : m_list(this, 1) {
	m_pMainDlg = pMainDlg;
	m_nCategory = 0;
}

LRESULT CSettingsDlg::OnInitDialog(UINT /*uMsg*/, WPARAM /*wParam*/, LPARAM /*lParam*/, BOOL& /*bHandled*/) {
	DarkMode::SetSelfPainting(m_hWnd); // always uses the colors of the theme
	SetWindowText(CNLS::GetString(_T("Settings")));
	SetIcon(::LoadIcon(_Module.GetResourceInstance(), MAKEINTRESOURCE(IDR_MAINFRAME)), FALSE);
	m_categories = GetDlgItem(IDC_ST_CATEGORIES);
	m_list.SubclassWindow(GetDlgItem(IDC_ST_LIST));

	auto createFont = [](CFont& font, int nSize) {
		font.CreateFont(-HelpersGUI::ScaleToScreen(nSize), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_OUTLINE_PRECIS,
			CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, VARIABLE_PITCH, Theme::FontName());
	};
	createFont(m_font, 14);
	createFont(m_smallFont, 12);
	m_categories.SetFont(m_font);
	m_list.SetFont(m_font);
	m_categories.SetItemHeight(0, HelpersGUI::ScaleToScreen(CATEGORY_HEIGHT));
	m_list.SetItemHeight(0, HelpersGUI::ScaleToScreen(SETTING_HEIGHT));
	m_backgroundBrush.CreateSolidBrush(Theme::SURFACE);
	::SetWindowTheme(m_list, L"DarkMode_Explorer", NULL); // scroll bar

	CRect window, client;
	GetWindowRect(&window);
	GetClientRect(&client);
	MONITORINFO monitor{ sizeof(MONITORINFO) };
	::GetMonitorInfo(::MonitorFromWindow(GetParent(), MONITOR_DEFAULTTONEAREST), &monitor);
	const CRect work(monitor.rcWork);
	const int nBorder = HelpersGUI::ScaleToScreen(BORDER);
	const int nWidth = HelpersGUI::ScaleToScreen(WINDOW_WIDTH) + window.Width() - client.Width();
	const int nHeight = 2 * nBorder + VISIBLE_SETTINGS * HelpersGUI::ScaleToScreen(SETTING_HEIGHT) + window.Height() - client.Height();
	SetWindowPos(NULL, 0, 0, min(nWidth, work.Width()), min(nHeight, work.Height()), SWP_NOZORDER | SWP_NOMOVE);
	CenterWindow(GetParent());

	GetClientRect(&client);
	const int nCategoriesWidth = HelpersGUI::ScaleToScreen(CATEGORIES_WIDTH);
	const int nListLeft = 2 * nBorder + nCategoriesWidth;
	m_categories.SetWindowPos(NULL, nBorder, nBorder, nCategoriesWidth, client.Height() - 2 * nBorder, SWP_NOZORDER);
	m_list.SetWindowPos(NULL, nListLeft, nBorder, client.Width() - nListLeft - nBorder, client.Height() - 2 * nBorder, SWP_NOZORDER);

	for (const SCategory& category : CATEGORIES) {
		m_categories.AddString(CNLS::GetString(category.sName));
	}
	m_categories.SetCurSel(m_nCategory);
	FillList();
	m_categories.SetFocus();
	return FALSE; // focus has been set
}

LRESULT CSettingsDlg::OnEraseBackground(UINT /*uMsg*/, WPARAM wParam, LPARAM /*lParam*/, BOOL& /*bHandled*/) {
	CRect rect;
	GetClientRect(&rect);
	::FillRect((HDC)wParam, &rect, m_backgroundBrush);
	return TRUE;
}

LRESULT CSettingsDlg::OnCtlColor(UINT /*uMsg*/, WPARAM wParam, LPARAM /*lParam*/, BOOL& /*bHandled*/) {
	::SetBkColor((HDC)wParam, Theme::SURFACE);
	return (LRESULT)(HBRUSH)m_backgroundBrush;
}

LRESULT CSettingsDlg::OnMeasureItem(UINT /*uMsg*/, WPARAM /*wParam*/, LPARAM lParam, BOOL& bHandled) {
	MEASUREITEMSTRUCT* pMeasure = (MEASUREITEMSTRUCT*)lParam;
	bHandled = pMeasure->CtlType == ODT_MENU;
	if (bHandled) CMenuPainter::OnMeasureItem(pMeasure);
	return TRUE;
}

LRESULT CSettingsDlg::OnDrawItem(UINT /*uMsg*/, WPARAM /*wParam*/, LPARAM lParam, BOOL& /*bHandled*/) {
	const DRAWITEMSTRUCT& item = *(const DRAWITEMSTRUCT*)lParam;
	if (item.CtlType == ODT_MENU) {
		CMenuPainter::OnDrawItem(&item);
		return TRUE;
	}
	const CRect target(item.rcItem);
	const CRect rect(0, 0, target.Width(), target.Height());
	CDC dc;
	dc.CreateCompatibleDC(item.hDC);
	CBitmap bitmap;
	bitmap.CreateCompatibleBitmap(item.hDC, rect.Width(), rect.Height());
	HBITMAP hOldBitmap = dc.SelectBitmap(bitmap);
	HFONT hOldFont = dc.SelectFont(m_font);
	dc.FillSolidRect(&rect, Theme::SURFACE);
	dc.SetBkMode(TRANSPARENT);
	const bool bSelected = (item.itemState & ODS_SELECTED) != 0;
	if (item.CtlID == IDC_ST_CATEGORIES) {
		if (item.itemID < _countof(CATEGORIES)) DrawCategory(dc.m_hDC, rect, item.itemID, bSelected);
	} else {
		if (item.itemID < (UINT)CATEGORIES[m_nCategory].nCount) DrawSetting(dc.m_hDC, rect, item.itemID, bSelected);
	}
	::BitBlt(item.hDC, target.left, target.top, target.Width(), target.Height(), dc, 0, 0, SRCCOPY);
	dc.SelectFont(hOldFont);
	dc.SelectBitmap(hOldBitmap);
	return TRUE;
}

void CSettingsDlg::DrawCategory(CDCHandle dc, CRect rect, int nIndex, bool bSelected) {
	const SCategory& category = CATEGORIES[nIndex];
	rect.DeflateRect(0, HelpersGUI::ScaleToScreen(1));
	if (bSelected) {
		Theme::DrawItemBackground(dc, rect, Theme::HOVER);
		CRect mark(rect.left, rect.top + rect.Height() / 4, rect.left + HelpersGUI::ScaleToScreen(3), rect.bottom - rect.Height() / 4);
		Theme::FillRoundedRect(dc, mark, mark.Width() / 2.0f, Theme::Accent());
	}
	const int nIconWidth = HelpersGUI::ScaleToScreen(42);
	Theme::DrawIcon(dc, category.icon, CRect(rect.left, rect.top, rect.left + nIconWidth, rect.bottom), HelpersGUI::ScaleToScreen(18),
		bSelected ? Theme::TEXT : Theme::SECONDARY_TEXT);
	rect.left += nIconWidth;
	dc.SetTextColor(Theme::TEXT);
	dc.DrawText(CNLS::GetString(category.sName), -1, &rect, DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
}

void CSettingsDlg::DrawSetting(CDCHandle dc, CRect rect, int nIndex, bool bSelected) {
	const SSetting& setting = CATEGORIES[m_nCategory].pSettings[nIndex];
	const UINT nFormat = DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS;
	rect.DeflateRect(0, HelpersGUI::ScaleToScreen(2));
	Theme::DrawItemBackground(dc, rect, bSelected && ::GetFocus() == m_list.m_hWnd ? Theme::HOVER : Theme::FIELD);
	rect.DeflateRect(HelpersGUI::ScaleToScreen(14), HelpersGUI::ScaleToScreen(6));

	// Value on the right
	const int nGap = HelpersGUI::ScaleToScreen(12);
	if (setting.sKey != NULL && setting.pOptions == NULL) {
		const bool bOn = GetValue(setting).CompareNoCase(_T("true")) == 0;
		const int nHeight = HelpersGUI::ScaleToScreen(20);
		CRect track(CPoint(rect.right - 2 * nHeight, rect.CenterPoint().y - nHeight / 2), CSize(2 * nHeight, nHeight));
		Theme::FillRoundedRect(dc, track, nHeight / 2.0f, bOn ? Theme::Accent() : Theme::PRESSED);
		CRect knob(CPoint(bOn ? track.right - nHeight : track.left, track.top), CSize(nHeight, nHeight));
		knob.DeflateRect(HelpersGUI::ScaleToScreen(4), HelpersGUI::ScaleToScreen(4));
		Theme::FillRoundedRect(dc, knob, knob.Width() / 2.0f, bOn ? Theme::SURFACE : Theme::TEXT);
		rect.right = track.left - nGap;
	} else {
		const int nIconSize = HelpersGUI::ScaleToScreen(16);
		Theme::DrawIcon(dc, setting.sKey != NULL ? Theme::ICON_CHEVRON_DOWN : Theme::ICON_CHEVRON_RIGHT,
			CRect(rect.right - nIconSize, rect.top, rect.right, rect.bottom), nIconSize, Theme::SECONDARY_TEXT);
		rect.right -= nIconSize + nGap / 2;
		if (setting.sKey != NULL) {
			const CString sValue = GetValueText(setting);
			CRect text(rect);
			dc.DrawText(sValue, -1, &text, nFormat | DT_CALCRECT);
			const int nWidth = min(text.Width(), rect.Width() / 2);
			CRect value(rect.right - nWidth, rect.top, rect.right, rect.bottom);
			dc.SetTextColor(Theme::SECONDARY_TEXT);
			dc.DrawText(sValue, -1, &value, nFormat | DT_RIGHT);
			rect.right -= nWidth + nGap;
		}
	}

	// Name and description
	CRect name(rect);
	if (setting.sDescription != NULL) {
		name.bottom = rect.top + rect.Height() * 55 / 100;
		CRect description(rect.left, name.bottom, rect.right, rect.bottom);
		dc.SelectFont(m_smallFont);
		dc.SetTextColor(Theme::SECONDARY_TEXT);
		dc.DrawText(CNLS::GetString(setting.sDescription), -1, &description, nFormat);
		dc.SelectFont(m_font);
	}
	dc.SetTextColor(Theme::TEXT);
	dc.DrawText(CNLS::GetString(setting.sName), -1, &name, nFormat);
}

void CSettingsDlg::FillList() {
	m_list.SetRedraw(FALSE);
	m_list.ResetContent();
	for (int i = 0; i < CATEGORIES[m_nCategory].nCount; i++) {
		m_list.AddString(GetItemText(CATEGORIES[m_nCategory].pSettings[i]));
	}
	m_list.SetCurSel(0);
	m_list.SetRedraw(TRUE);
	m_list.Invalidate();
}

LRESULT CSettingsDlg::OnCategoryChanged(WORD /*wNotifyCode*/, WORD /*wID*/, HWND /*hWndCtl*/, BOOL& /*bHandled*/) {
	const int nCategory = m_categories.GetCurSel();
	if (nCategory >= 0 && nCategory != m_nCategory) {
		m_nCategory = nCategory;
		FillList();
	}
	return 0;
}

LRESULT CSettingsDlg::OnOK(WORD /*wNotifyCode*/, WORD /*wID*/, HWND /*hWndCtl*/, BOOL& /*bHandled*/) {
	if (::GetFocus() == m_list.m_hWnd) {
		ActivateSetting(m_list.GetCurSel());
	} else {
		m_list.SetFocus();
	}
	return 0;
}

LRESULT CSettingsDlg::OnCancel(WORD /*wNotifyCode*/, WORD /*wID*/, HWND /*hWndCtl*/, BOOL& /*bHandled*/) {
	EndDialog(0);
	return 0;
}

LRESULT CSettingsDlg::OnListKeyDown(UINT /*uMsg*/, WPARAM wParam, LPARAM /*lParam*/, BOOL& bHandled) {
	bHandled = wParam == VK_SPACE;
	if (bHandled) {
		ActivateSetting(m_list.GetCurSel());
	}
	return 0;
}

LRESULT CSettingsDlg::OnListChar(UINT /*uMsg*/, WPARAM wParam, LPARAM /*lParam*/, BOOL& bHandled) {
	bHandled = wParam == VK_SPACE; // otherwise the list searches for an item starting with a space
	return 0;
}

LRESULT CSettingsDlg::OnListClicked(UINT uMsg, WPARAM wParam, LPARAM lParam, BOOL& /*bHandled*/) {
	const LRESULT nResult = m_list.DefWindowProc(uMsg, wParam, lParam); // releases the mouse
	const CPoint point(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
	const int nIndex = m_list.GetCurSel();
	CRect item;
	if (nIndex >= 0 && m_list.GetItemRect(nIndex, &item) != LB_ERR && item.PtInRect(point)) {
		ActivateSetting(nIndex);
	}
	return nResult;
}

LRESULT CSettingsDlg::OnListFocusChanged(UINT /*uMsg*/, WPARAM /*wParam*/, LPARAM /*lParam*/, BOOL& bHandled) {
	m_list.Invalidate(FALSE);
	bHandled = FALSE;
	return 0;
}

void CSettingsDlg::ActivateSetting(int nIndex) {
	if (nIndex < 0 || nIndex >= CATEGORIES[m_nCategory].nCount) {
		return;
	}
	const SSetting& setting = CATEGORIES[m_nCategory].pSettings[nIndex];
	if (setting.sKey == NULL) {
		EndDialog(setting.nCommand);
		return;
	}
	const CString sValue = GetValue(setting);
	if (setting.pOptions == NULL) {
		ChangeSetting(nIndex, sValue.CompareNoCase(_T("true")) == 0 ? _T("false") : _T("true"));
		return;
	}

	const UINT FIRST_ID = 1;
	const std::vector<SChoice> choices = GetChoices(setting);
	CMenu menu;
	menu.CreatePopupMenu();
	for (size_t i = 0; i < choices.size(); i++) {
		menu.AppendMenu(MF_STRING | (IsSameValue(choices[i].sValue, sValue) ? MF_CHECKED : 0), FIRST_ID + i, choices[i].sText);
	}
	CRect item;
	m_list.GetItemRect(nIndex, &item);
	m_list.ClientToScreen(&item);
	int nChoice;
	{
		CMenuPainter menuPainter(menu);
		TPMPARAMS exclude{ sizeof(TPMPARAMS) };
		exclude.rcExclude = item;
		nChoice = ::TrackPopupMenuEx(menu, TPM_RIGHTALIGN | TPM_VERTICAL | TPM_RETURNCMD, item.right, item.bottom, m_hWnd, &exclude);
	}
	if (nChoice >= (int)FIRST_ID) {
		ChangeSetting(nIndex, choices[nChoice - FIRST_ID].sValue);
	}
}

void CSettingsDlg::ChangeSetting(int nIndex, LPCTSTR sValue) {
	const SSetting& setting = CATEGORIES[m_nCategory].pSettings[nIndex];
	if (CSettingsProvider::This().ChangeSetting(setting.sKey, sValue)) {
		m_pMainDlg->ApplySetting(setting.sKey);
	} else {
		::MessageBox(m_hWnd, CString(CNLS::GetString(_T("The setting could not be saved to this file:"))) + _T("\n") +
			CSettingsProvider::This().GetUserINIFileName(), CNLS::GetString(_T("Settings")), MB_OK | MB_ICONWARNING);
	}
	// Changes the text for screen readers
	const int nTopIndex = m_list.GetTopIndex();
	m_list.SetRedraw(FALSE);
	m_list.DeleteString(nIndex);
	m_list.InsertString(nIndex, GetItemText(setting));
	m_list.SetTopIndex(nTopIndex);
	m_list.SetCurSel(nIndex);
	m_list.SetRedraw(TRUE);
	m_list.Invalidate(FALSE); // the default of another setting may depend on this one
}
