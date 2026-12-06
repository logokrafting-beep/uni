# stb (third-party)

`stb_image.h` and `stb_image_write.h` are vendored verbatim from the official
[stb repository](https://github.com/nothings/stb) and are **not modified** by
this library.

They back the optional PNG/JPEG/TGA add-on (`uni/uni-png.h`):

* include `<uni/uni-png.h>` and either
  * define `UNI_PNG_IMPLEMENTATION` in exactly one translation unit, or
  * add `uni/uni-render/uni-image/uni_stb_impl.cpp` to the project.

Licence: public domain / MIT (dual), see the header of each file.
