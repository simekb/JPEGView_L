#pragma once

// The common look of everything that JPEGView paints itself: colors, font, icons and basic shapes.
// Panels, menus, tooltips and the command search only use this file, so that they always match.
namespace Theme {

	const COLORREF SURFACE = RGB(24, 25, 28);         // background of panels, menus and dialogs
	const COLORREF FIELD = RGB(38, 39, 43);           // background of edit fields
	const COLORREF BORDER = RGB(62, 63, 67);          // borders and separators
	const COLORREF HOVER = RGB(49, 50, 54);           // item or button below the mouse
	const COLORREF PRESSED = RGB(74, 75, 80);
	const COLORREF TEXT = RGB(242, 242, 240);
	const COLORREF SECONDARY_TEXT = RGB(170, 172, 177);
	const COLORREF DISABLED_TEXT = RGB(110, 112, 118);
	COLORREF Accent();                                // INI setting SelectionColor

	// Name of the GUI font for the language of the user interface
	LPCTSTR FontName();

	void FillRoundedRect(HDC dc, const CRect& rect, float fRadius, COLORREF color, int nAlpha = 255);

	// Background of panels, nearly opaque with a thin border
	void DrawCard(HDC dc, const CRect& rect);

	// Text on a small card. The card is centered in the rectangle and as large as needed.
	void DrawTextCard(CDC& dc, LPCTSTR sText, const CRect& rect);

	// Background of a button or list item
	void DrawItemBackground(HDC dc, const CRect& rect, COLORREF color);

	// Icons are drawn on a grid of 24 x 24 units. Commands, coordinates separated by blanks:
	// M x y: start a new line, L x y: line to, E x y r: circle, D x y r: filled circle,
	// A x y r start sweep: arc (degrees, clockwise)
	typedef const char* Icon;
	extern const Icon ICON_FIRST, ICON_PREV, ICON_NEXT, ICON_LAST, ICON_FIT, ICON_ROTATE, ICON_ADJUST, ICON_INFO, ICON_DELETE, ICON_MORE,
		ICON_OPEN, ICON_FOLDER, ICON_COPY, ICON_SAVE, ICON_PRINT, ICON_AUTO, ICON_SORT, ICON_PLAY, ICON_STOP, ICON_SEARCH, ICON_SETTINGS,
		ICON_USER_COMMAND, ICON_EXIT, ICON_CHECK, ICON_CHEVRON_RIGHT, ICON_CHEVRON_UP, ICON_CHEVRON_DOWN, ICON_CLOSE, ICON_MINIMIZE,
		ICON_RESTORE, ICON_GRID, ICON_CROP, ICON_ASPECT_RATIO, ICON_ALIGN;

	// Draws the icon with the given size in the center of the rectangle
	void DrawIcon(HDC dc, Icon icon, const CRect& rect, int nSize, COLORREF color);

	// PaintHandler for buttons. The context is the icon, the color is the text color of the DC.
	void PaintIconButton(void* pIcon, const CRect& rect, CDC& dc);
}
