#pragma once

class DdsReader
{
public:
	// Returns 4-byte BGRA, to be deleted with delete[], or NULL if the image can not be read.
	// Only the largest mipmap is read. The faces of a cube map and the images of an array are frames.
	static void* ReadImage(int& width, // width of the image loaded.
		int& height, // height of the image loaded.
		int frameIndex, // index of the frame to read, is limited to the existing ones
		int& frameCount, // number of frames
		bool& outOfMemory, // set to true when no memory to read image
		const void* buffer, // memory address containing the DDS file
		size_t sizebytes); // size of the DDS file
};
