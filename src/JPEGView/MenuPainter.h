#pragma once

#include "Theme.h"

// Gives a popup menu the look of the panels, see Theme.h. It is still a menu of Windows: keyboard, screen readers and
// submenus work as usual, only the painting of the items and of the border is replaced.
// The object must exist as long as the menu is shown and the window owning the menu must forward WM_MEASUREITEM and WM_DRAWITEM.
class CMenuPainter
{
public:
	CMenuPainter(HMENU hMenu);
	~CMenuPainter();

	static void OnMeasureItem(MEASUREITEMSTRUCT* pMeasure);
	static void OnDrawItem(const DRAWITEMSTRUCT* pDraw);

private:
	struct SItem {
		CString sText;
		CString sKey;
		Theme::Icon icon;
		bool bSeparator;
		bool bSubMenu;
	};

	std::list<SItem> m_items; // the menu items have pointers to the elements
	CBrush m_background;
	HHOOK m_hHook;

	void PrepareMenu(HMENU hMenu);

	static Theme::Icon GetIcon(UINT nCommandId);
	static LRESULT CALLBACK HookProc(int nCode, WPARAM wParam, LPARAM lParam);
	static LRESULT CALLBACK MenuWindowProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam, UINT_PTR uIdSubclass, DWORD_PTR dwRefData);
	static void PaintBorder(HWND hWnd, HDC dc);

	CMenuPainter(const CMenuPainter&);
	CMenuPainter& operator=(const CMenuPainter&);
};
