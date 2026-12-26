//======================================================================
//  uni/uni-render/uni-image/uni_stb_impl.cpp
//----------------------------------------------------------------------
//  The only .cpp file in the library. Add it to your project (or to a
//  small static library) when you want the PNG/JPEG/TGA codec.
//
//  Alternative, no extra .cpp: in exactly one translation unit write
//
//      #define UNI_PNG_IMPLEMENTATION
//      #include <uni/uni-png.h>
//
//  Do not use both at once: stb's implementation symbols would be defined
//  twice and the linker would complain.
//======================================================================

#define UNI_PNG_IMPLEMENTATION
#include "uni_png.h"
