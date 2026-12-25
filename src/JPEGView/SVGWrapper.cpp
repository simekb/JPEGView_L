#include "stdafx.h"
#include "SVGWrapper.h"
#include <lunasvg/lunasvg.h>
#include <new>

// The larger one of width and height is between these values
static const double MIN_SIZE = 4096;
static const double MAX_SIZE = 8192;

// NOTE: lunasvg is patched, see extras/vcpkg-ports/lunasvg. The original opens any file which is named in the SVG file.
void* SvgReader::ReadImage(int& width, int& height, bool& outOfMemory, const void* buffer, size_t sizebytes) {
	outOfMemory = false;
	const char* pText = (const char*)buffer;
	if (sizebytes >= 3 && memcmp(pText, "\xEF\xBB\xBF", 3) == 0) {
		pText += 3;
		sizebytes -= 3;
	}
	std::unique_ptr<lunasvg::Document> document = lunasvg::Document::loadFromData(pText, sizebytes);
	if (document == nullptr) {
		return NULL;
	}
	const double dWidth = document->width();
	const double dHeight = document->height();
	if (!(dWidth > 0 && dHeight > 0 && dWidth < 1e9 && dHeight < 1e9)) { // also refuses NaN
		return NULL;
	}
	const double dSize = max(dWidth, dHeight);
	const double dScale = min(MAX_SIZE, max(MIN_SIZE, dSize)) / dSize;
	width = max(1, (int)(dWidth * dScale + 0.5));
	height = max(1, (int)(dHeight * dScale + 0.5));

	lunasvg::Bitmap bitmap = document->renderToBitmap(width, height);
	if (bitmap.isNull()) {
		return NULL;
	}
	uint32* pPixels = new(std::nothrow) uint32[(size_t)width * height];
	if (pPixels == NULL) {
		outOfMemory = true;
		return NULL;
	}
	uint32* pTarget = pPixels;
	for (int y = 0; y < height; y++) {
		const uint32* pSource = (const uint32*)(bitmap.data() + (size_t)y * bitmap.stride());
		for (int x = 0; x < width; x++) {
			// The colors are multiplied by alpha
			uint32 nPixel = *pSource++;
			const uint32 nAlpha = nPixel >> 24;
			if (nAlpha != 0 && nAlpha != 255) {
				const uint32 nRed = min(255u, (((nPixel >> 16) & 0xFF) * 255 + nAlpha / 2) / nAlpha);
				const uint32 nGreen = min(255u, (((nPixel >> 8) & 0xFF) * 255 + nAlpha / 2) / nAlpha);
				const uint32 nBlue = min(255u, ((nPixel & 0xFF) * 255 + nAlpha / 2) / nAlpha);
				nPixel = nAlpha << 24 | nRed << 16 | nGreen << 8 | nBlue;
			}
			*pTarget++ = nPixel;
		}
	}
	return pPixels;
}
