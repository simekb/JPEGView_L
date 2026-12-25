// Does not use the precompiled header: DirectXTex needs the declarations of a newer Windows version than the rest of JPEGView
#ifdef _WIN32
#define _WIN32_WINNT 0x0A00
#define NOMINMAX
#include <windows.h>
#endif
#include <DirectXTex.h>
#include <new>
#include <string.h>
#include "DDSWrapper.h"
#include "MaxImageDef.h"

using namespace DirectX;

void* DdsReader::ReadImage(int& width, int& height, int frameIndex, int& frameCount, bool& outOfMemory, const void* buffer, size_t sizebytes) {
	outOfMemory = false;
	const uint8_t* pFile = (const uint8_t*)buffer;
	DDS_FLAGS flags = DDS_FLAGS_PERMISSIVE | DDS_FLAGS_EXPAND_LUMINANCE | DDS_FLAGS_ALLOW_LARGE_FILES;
	TexMetadata metadata;
	if (FAILED(GetMetadataFromDDSMemory(pFile, sizebytes, flags, metadata))) {
		return NULL;
	}
	if (metadata.width == 0 || metadata.height == 0 || metadata.width > MAX_IMAGE_DIMENSION || metadata.height > MAX_IMAGE_DIMENSION) {
		return NULL;
	}
	const double dPixels = (double)metadata.width * metadata.height;
	if (dPixels > MAX_IMAGE_PIXELS) {
		outOfMemory = true;
		return NULL;
	}
	// The best compression needs half a byte per pixel. Checked here because the memory is allocated for the size in the header.
	if (dPixels * metadata.arraySize * metadata.depth / 2 > (double)sizebytes) {
		return NULL;
	}

	ScratchImage file;
	HRESULT result = LoadFromDDSMemory(pFile, sizebytes, flags, &metadata, file);
	if (FAILED(result) && result != E_OUTOFMEMORY) {
		result = LoadFromDDSMemory(pFile, sizebytes, flags | DDS_FLAGS_IGNORE_MIPS, &metadata, file); // the mipmaps are often incomplete
	}
	if (FAILED(result)) {
		outOfMemory = result == E_OUTOFMEMORY;
		return NULL;
	}

	frameCount = (int)metadata.arraySize;
	const size_t nFrame = frameIndex < 0 ? 0 : frameIndex >= frameCount ? frameCount - 1 : frameIndex;
	const Image* pImage = file.GetImage(0, nFrame, 0);
	if (pImage == NULL) {
		return NULL;
	}
	ScratchImage decompressed;
	if (IsCompressed(pImage->format)) {
		result = Decompress(*pImage, DXGI_FORMAT_UNKNOWN, decompressed);
		if (FAILED(result)) {
			outOfMemory = result == E_OUTOFMEMORY;
			return NULL;
		}
		pImage = decompressed.GetImage(0, 0, 0);
	}

	// Colors are stored as they are displayed, except for floating point numbers, these are linear
	Image image = *pImage;
	image.format = MakeLinear(image.format);
	const DXGI_FORMAT target = FormatDataType(image.format) == FORMAT_TYPE_FLOAT ? DXGI_FORMAT_B8G8R8A8_UNORM_SRGB : DXGI_FORMAT_B8G8R8A8_UNORM;
	ScratchImage converted;
	if (image.format != target) {
		result = Convert(image, target, TEX_FILTER_FORCE_NON_WIC, TEX_THRESHOLD_DEFAULT, converted);
		if (FAILED(result)) {
			outOfMemory = result == E_OUTOFMEMORY;
			return NULL;
		}
		image = *converted.GetImage(0, 0, 0);
	}

	width = (int)image.width;
	height = (int)image.height;
	const size_t nPixels = image.width * image.height;
	uint32_t* pPixels = new(std::nothrow) uint32_t[nPixels];
	if (pPixels == NULL) {
		outOfMemory = true;
		return NULL;
	}
	uint32_t nAllAlpha = 0;
	for (size_t y = 0; y < image.height; y++) {
		uint32_t* pLine = pPixels + y * image.width;
		memcpy(pLine, image.pixels + y * image.rowPitch, image.width * 4);
		for (size_t x = 0; x < image.width; x++) {
			nAllAlpha |= pLine[x];
		}
	}
	// Many programs do not set the alpha channel if it is not used, the image is not meant to be invisible
	if (metadata.GetAlphaMode() == TEX_ALPHA_MODE_OPAQUE || (nAllAlpha & 0xFF000000) == 0) {
		for (size_t i = 0; i < nPixels; i++) {
			pPixels[i] |= 0xFF000000;
		}
	}
	return pPixels;
}
