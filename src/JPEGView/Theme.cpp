#include "StdAfx.h"
#include "Theme.h"
#include "Helpers.h"
#include "HelpersGUI.h"
#include "SettingsProvider.h"
#include <gdiplus.h>

namespace Theme {

	extern const Icon ICON_FIRST = "M 18 5 L 11 12 L 18 19 M 6 5 L 6 19";
	extern const Icon ICON_PREV = "M 15 5 L 8 12 L 15 19";
	extern const Icon ICON_NEXT = "M 9 5 L 16 12 L 9 19";
	extern const Icon ICON_LAST = "M 6 5 L 13 12 L 6 19 M 18 5 L 18 19";
	extern const Icon ICON_FIT = "M 4 9 L 4 4 L 9 4 M 20 9 L 20 4 L 15 4 M 4 15 L 4 20 L 9 20 M 20 15 L 20 20 L 15 20";
	extern const Icon ICON_ROTATE = "A 12 12 7.8 25 308 M 19.5 3.5 L 19.5 8.7 L 14.3 8.7";
	extern const Icon ICON_ADJUST = "M 4 7 L 12.5 7 M 17.5 7 L 20 7 E 15 7 2.5 M 4 17 L 6.5 17 M 11.5 17 L 20 17 E 9 17 2.5";
	extern const Icon ICON_INFO = "E 12 12 8.5 M 12 11.5 L 12 16.5 D 12 7.9 1.1";
	extern const Icon ICON_DELETE = "M 4 7 L 20 7 M 9 7 L 9 4 L 15 4 L 15 7 M 6 7 L 7 20 L 17 20 L 18 7 M 10 11 L 10 16 M 14 11 L 14 16";
	extern const Icon ICON_MORE = "D 5.5 12 1.6 D 12 12 1.6 D 18.5 12 1.6";
	extern const Icon ICON_OPEN = "M 4 4 L 20 4 L 20 20 L 4 20 L 4 4 M 4 16 L 9 11 L 14 16 L 16.5 13.5 L 20 17 D 15.5 8.5 1.4";
	extern const Icon ICON_FOLDER = "M 3.5 19 L 3.5 5 L 9.5 5 L 11.5 7.5 L 20.5 7.5 L 20.5 19 L 3.5 19";
	extern const Icon ICON_COPY = "M 8 8 L 20 8 L 20 20 L 8 20 L 8 8 M 5 16 L 4 16 L 4 4 L 16 4 L 16 5";
	extern const Icon ICON_SAVE = "M 12 4 L 12 15 M 7.5 10.5 L 12 15 L 16.5 10.5 M 4 16 L 4 20 L 20 20 L 20 16";
	extern const Icon ICON_PRINT = "M 7 9 L 7 4 L 17 4 L 17 9 M 7 17 L 4 17 L 4 9 L 20 9 L 20 17 L 17 17 M 7 14 L 17 14 L 17 20 L 7 20 L 7 14";
	extern const Icon ICON_AUTO = "M 4 20 L 14 10 M 17 3 L 17 8 M 14.5 5.5 L 19.5 5.5 M 19 12 L 19 15 M 17.5 13.5 L 20.5 13.5 M 9 4 L 9 7 M 7.5 5.5 L 10.5 5.5";
	extern const Icon ICON_SORT = "M 4 6 L 20 6 M 4 12 L 15 12 M 4 18 L 10 18";
	extern const Icon ICON_PLAY = "M 7 4.5 L 19 12 L 7 19.5 L 7 4.5";
	extern const Icon ICON_STOP = "M 6 6 L 18 6 L 18 18 L 6 18 L 6 6";
	extern const Icon ICON_SEARCH = "E 10.5 10.5 6 M 15 15 L 20 20";
	extern const Icon ICON_SETTINGS = "E 12 12 3 E 12 12 6.5 M 12 2.5 L 12 5.5 M 12 18.5 L 12 21.5 M 2.5 12 L 5.5 12 M 18.5 12 L 21.5 12 "
		"M 5.3 5.3 L 7.4 7.4 M 16.6 16.6 L 18.7 18.7 M 5.3 18.7 L 7.4 16.6 M 16.6 7.4 L 18.7 5.3";
	extern const Icon ICON_USER_COMMAND = "M 5 7 L 10 12 L 5 17 M 12 18 L 19 18";
	extern const Icon ICON_EXIT = "M 10 4 L 4 4 L 4 20 L 10 20 M 9 12 L 20 12 M 15.5 7.5 L 20 12 L 15.5 16.5";
	extern const Icon ICON_CHECK = "M 5 12.5 L 10 17.5 L 19 7";
	extern const Icon ICON_CHEVRON_RIGHT = "M 9 6 L 15 12 L 9 18";
	extern const Icon ICON_CHEVRON_UP = "M 6 15 L 12 9 L 18 15";
	extern const Icon ICON_CHEVRON_DOWN = "M 6 9 L 12 15 L 18 9";
	extern const Icon ICON_CLOSE = "M 6 6 L 18 18 M 18 6 L 6 18";
	extern const Icon ICON_MINIMIZE = "M 5 13 L 19 13";
	extern const Icon ICON_RESTORE = "M 5 9 L 15 9 L 15 19 L 5 19 L 5 9 M 9 6 L 9 5 L 19 5 L 19 15 L 18 15";
	extern const Icon ICON_GRID = "M 4 4 L 20 4 L 20 20 L 4 20 L 4 4 M 4 9.3 L 20 9.3 M 4 14.7 L 20 14.7 M 9.3 4 L 9.3 20 M 14.7 4 L 14.7 20";
	extern const Icon ICON_CROP = "M 7 3 L 7 17 L 21 17 M 3 7 L 17 7 L 17 21";
	extern const Icon ICON_ASPECT_RATIO = "M 3 5 L 21 5 L 21 19 L 3 19 L 3 5 M 6.5 11 L 6.5 8.5 L 9 8.5 M 17.5 13 L 17.5 15.5 L 15 15.5";
	extern const Icon ICON_ALIGN = "M 4 19 L 20 19 M 4 14 L 19 5";

	static Gdiplus::Color ToColor(COLORREF color, int nAlpha = 255) {
		return Gdiplus::Color((BYTE)nAlpha, GetRValue(color), GetGValue(color), GetBValue(color));
	}

	// Creates the outline of a rounded rectangle whose border pixels are inside of the given rectangle
	static void AddRoundedRect(Gdiplus::GraphicsPath& path, const CRect& rect, float fRadius) {
		const float d = max(1.0f, min(2 * fRadius, (float)min(rect.Width(), rect.Height()) - 1));
		const float l = rect.left + 0.5f, t = rect.top + 0.5f, r = rect.right - 0.5f, b = rect.bottom - 0.5f;
		path.AddArc(l, t, d, d, 180, 90);
		path.AddArc(r - d, t, d, d, 270, 90);
		path.AddArc(r - d, b - d, d, d, 0, 90);
		path.AddArc(l, b - d, d, d, 90, 90);
		path.CloseFigure();
	}

	static void InitGraphics(Gdiplus::Graphics& graphics) {
		graphics.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
		graphics.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
	}

	COLORREF Accent() {
		return CSettingsProvider::This().ColorSelected();
	}

	LPCTSTR FontName() {
		// For Chinese, Segoe UI is only combined with a good font if Windows itself is Chinese
		CString sLanguage(CSettingsProvider::This().Language());
		LANGID nLanguage = ::GetUserDefaultLangID();
		bool bAuto = sLanguage.CompareNoCase(_T("auto")) == 0;
		bool bChinese = bAuto ? PRIMARYLANGID(nLanguage) == LANG_CHINESE : sLanguage.Left(2).CompareNoCase(_T("zh")) == 0;
		if (!bChinese) {
			return _T("Segoe UI");
		}
		bool bTraditional = bAuto ? (SUBLANGID(nLanguage) == SUBLANG_CHINESE_TRADITIONAL || SUBLANGID(nLanguage) == SUBLANG_CHINESE_HONGKONG) :
			sLanguage.CompareNoCase(_T("zh-tw")) == 0;
		return bTraditional ? _T("Microsoft JhengHei UI") : _T("Microsoft YaHei UI");
	}

	void FillRoundedRect(HDC dc, const CRect& rect, float fRadius, COLORREF color, int nAlpha) {
		Gdiplus::Graphics graphics(dc);
		InitGraphics(graphics);
		Gdiplus::GraphicsPath path;
		AddRoundedRect(path, rect, fRadius);
		Gdiplus::SolidBrush brush(ToColor(color, nAlpha));
		graphics.FillPath(&brush, &path);
	}

	void DrawCard(HDC dc, const CRect& rect) {
		Gdiplus::Graphics graphics(dc);
		InitGraphics(graphics);
		Gdiplus::GraphicsPath path;
		AddRoundedRect(path, rect, (float)HelpersGUI::ScaleToScreen(12));
		Gdiplus::SolidBrush brush(ToColor(SURFACE, 240));
		graphics.FillPath(&brush, &path);
		Gdiplus::Pen pen(ToColor(BORDER), 1.0f);
		graphics.DrawPath(&pen, &path);
	}

	void DrawTextCard(CDC& dc, LPCTSTR sText, const CRect& rect) {
		HelpersGUI::SelectDefaultGUIFont(dc);
		CRect card(0, 0, rect.Width(), 0);
		dc.DrawText(sText, -1, &card, DT_CALCRECT | DT_SINGLELINE | DT_NOPREFIX);
		const int nWidth = min(rect.Width(), card.Width() + HelpersGUI::ScaleToScreen(28));
		const int nHeight = min(rect.Height(), card.Height() + HelpersGUI::ScaleToScreen(16));
		card = CRect(CPoint(rect.CenterPoint().x - nWidth / 2, rect.CenterPoint().y - nHeight / 2), CSize(nWidth, nHeight));
		DrawCard(dc, card);
		dc.SetBkMode(TRANSPARENT);
		dc.SetTextColor(TEXT);
		dc.DrawText(sText, -1, &card, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
	}

	void DrawItemBackground(HDC dc, const CRect& rect, COLORREF color) {
		FillRoundedRect(dc, rect, (float)HelpersGUI::ScaleToScreen(6), color);
	}

	void DrawIcon(HDC dc, Icon icon, const CRect& rect, int nSize, COLORREF color) {
		const float fScale = nSize / 24.0f;
		const float fLeft = rect.left + (rect.Width() - nSize) / 2.0f;
		const float fTop = rect.top + (rect.Height() - nSize) / 2.0f;

		Gdiplus::Graphics graphics(dc);
		InitGraphics(graphics);
		Gdiplus::Pen pen(ToColor(color), max(1.2f, 1.6f * fScale));
		pen.SetStartCap(Gdiplus::LineCapRound);
		pen.SetEndCap(Gdiplus::LineCapRound);
		pen.SetLineJoin(Gdiplus::LineJoinRound);
		Gdiplus::SolidBrush brush(ToColor(color));
		Gdiplus::GraphicsPath path;
		Gdiplus::PointF current;

		const char* p = icon;
		while (*p != 0) {
			const char command = *p++;
			float v[5];
			const int nNumValues = (command == 'A') ? 5 : (command == 'E' || command == 'D') ? 3 : 2;
			for (int i = 0; i < nNumValues; i++) {
				char* pEnd;
				v[i] = (float)strtod(p, &pEnd);
				p = pEnd;
			}
			while (*p == ' ') p++;

			const Gdiplus::PointF point(fLeft + v[0] * fScale, fTop + v[1] * fScale);
			if (command == 'M') {
				path.StartFigure();
			} else if (command == 'L') {
				path.AddLine(current, point);
			} else {
				const float r = v[2] * fScale;
				const Gdiplus::RectF circle(point.X - r, point.Y - r, 2 * r, 2 * r);
				if (command == 'D') {
					graphics.FillEllipse(&brush, circle);
				} else {
					path.StartFigure();
					if (command == 'A') path.AddArc(circle, v[3], v[4]); else path.AddEllipse(circle);
				}
			}
			current = point;
		}
		graphics.DrawPath(&pen, &path);
	}

	void PaintIconButton(void* pIcon, const CRect& rect, CDC& dc) {
		DrawIcon(dc, (Icon)pIcon, rect, Helpers::RoundToInt(rect.Height() * 0.54), dc.GetTextColor());
	}
}
