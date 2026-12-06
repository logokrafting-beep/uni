#pragma once
//======================================================================
//  uni/uni-render/uni-sfml/uni_sfml.h -- SFML 3 backend umbrella
//----------------------------------------------------------------------
//  Pulls in the render-independent part of the library plus the SFML
//  window, drawing and asset helpers. Include this instead of the
//  individual headers:
//
//      #include <uni/uni-sfml.h>
//
//      uni::sfml::Window window(1280, 720, "demo");
//      while (window.isOpen()) {
//          window.update();
//          window.clear(uni::color::black);
//          uni::sfml::drawMesh(window, mesh, camera, transform);
//          window.display();
//      }
//
//  Requires SFML 3.x and links: sfml-graphics, sfml-window, sfml-system
//  (plus sfml-audio if you use the asset manager's sound/music helpers).
//======================================================================

#include "../unigraphics.h"  // core + image + 3d + raster draw
#include "../uni-model/uni_model.h"
#include "uni_sfml_assets.h"
#include "uni_sfml_draw.h"
#include "uni_sfml_window.h"
