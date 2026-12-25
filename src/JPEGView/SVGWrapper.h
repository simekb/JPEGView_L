#pragma once

class SvgReader
{
public:
	// For Helpers::BlendAlpha(), the images are larger than the screen
	enum { CHECKER_SCALE = 4 };

	// Returns 4-byte BGRA, to be deleted with delete[], or NULL if the image can not be read.
	// Small images are enlarged, so that they stay sharp when they fill the screen or are zoomed.
	static void* ReadImage(int& width, // width of the image loaded.
		int& height, // height of the image loaded.
		bool& outOfMemory, // set to true when no memory to read image
		const void* buffer, // memory address containing the SVG file (UTF-8)
		size_t sizebytes); // size of the SVG file
};
