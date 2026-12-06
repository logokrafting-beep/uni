#include"/Projects/Visual/Visual Projects/uni-library/unirender.h"
#include "/Projects/Visual/Visual Projects/uni-library/uni-sfml.h"

using namespace uni;

int main() {
    Image frame(256, 256, color::transparent, RenderMode::RGBA);
    draw::circleFilled(frame, { 128, 128 }, 127, color::navy);
    draw::circleOutline(frame, { 128, 128 }, 127, color::blue);

    setLogLevel(LOG_INFO);
    sfml::Window win(1920, 1080, "uni");
    
    sfml::ImageSprite sprite;
    sprite.setImage(frame);

    Vec2f pos = { 100,100 };
    Vec2f size = { 1,1 };

    while (!win.isWindowClosed()) {
        win.update();
        // update
        pos = (Vec2f)win.getMousePosition();

        // draw
        win.clear(color::unidark);

        sprite.draw(win.raw(), pos, size);
        sfml::drawLine(win, { 0,0 }, pos + (Vec2f)sprite.size() / 2, color::red);

        win.display();
    }
    win.close();

    return 0;
}