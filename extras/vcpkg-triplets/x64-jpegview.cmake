set(VCPKG_TARGET_ARCHITECTURE x64)
set(VCPKG_CRT_LINKAGE static)
set(VCPKG_LIBRARY_LINKAGE static)

# Control Flow Guard, as for JPEGView itself
set(VCPKG_C_FLAGS "/guard:cf")
set(VCPKG_CXX_FLAGS "/guard:cf")
set(VCPKG_LINKER_FLAGS "/guard:cf")

# bit7z loads 7-Zip at runtime, so this one has to be a DLL
if(PORT STREQUAL "7zip")
	set(VCPKG_LIBRARY_LINKAGE dynamic)
endif()

# libwebp 1.6.0 does not use SSE2, SSE4.1 and AVX2 when it is built with CMake and Visual C++, which makes it a lot slower.
# Fixed in src/dsp/cpu.h after that version, remove this when there is a newer one.
if(PORT STREQUAL "libwebp")
	string(APPEND VCPKG_C_FLAGS " /DWEBP_MSC_SSE2 /DWEBP_MSC_SSE41 /DWEBP_MSC_AVX2")
endif()

# Only used for writing files, but would need vcomp140.dll
if(PORT STREQUAL "directxtex")
	set(VCPKG_CMAKE_CONFIGURE_OPTIONS -DBC_USE_OPENMP=OFF)
endif()

# Remove this line to be able to link the Debug configuration. It doubles the build time.
set(VCPKG_BUILD_TYPE release)
