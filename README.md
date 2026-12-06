# uni — header-only C++17 библиотека

Одна библиотека из пяти частей, всё в `namespace uni`:

|Ветка|Что это|Заголовок|
|-|-|-|
|**core**|векторы, цвет, математика, лог, рандом, UTF-8, парсер манифеста|`<uni/uni.h>`|
|**bmp**|свой `Image` + BMP/FAZE кодеки + 2D/3D растеризация, без сторонних зависимостей|`<uni/uni-bmp.h>`, `<uni/unigraphics.h>`|
|**png**|дополнение на stb: PNG/JPEG/TGA (чтение и запись)|`<uni/uni-png.h>`|
|**sfml**|обёртка SFML 3: окно, vertex-отрисовка, 3D-вывод, ассеты, мост `Image → текстура`|`<uni/uni-sfml.h>`|
|**raylib**|готовые системы для raylib: ассеты по манифесту, спрайт-анимация, HUD-виджеты|`<uni/uni-raylib.h>`|

Подключение — добавить **родительскую папку** папки `uni` в include path и писать
`#include <uni/uni.h>`. Всё header-only; единственный `.cpp` нужен только для PNG
(`uni-render/uni-image/uni\_stb\_impl.cpp`).

\---

## 1\. Что изменилось (кратко)

Было: `uni-core` (почти пустая), `uni-render/` с двумя несовместимыми реализациями
цвета/векторов/лога/рандома/`Image`, ветка raylib с `.cpp` внутри и сломанным
`uniray\_anim.h`, `TODO/` с черновиками, `uni-render/inludes/` с копией stb.

Стало:

* одни на всю библиотеку `Vec2<T>/Vec3<T>/Vec4<T>`, `Color`, `Image`, лог, рандом,
математика, парсер манифеста — дубликаты удалены;
* у каждой ветки один публичный заголовок (`<uni/uni.h>`, `<uni/unigraphics.h>`,
`<uni/uni-png.h>`, `<uni/uni-sfml.h>`, `<uni/uni-raylib.h>`), внутренние заголовки
лежат по папкам и включаются относительно друг друга — папка работает при любом
include path;
* всё `inline`/`template`/`constexpr`: два `.cpp`, включающих одни и те же заголовки,
линкуются без ошибок (проверяется тестом `test\_odr`);
* 3D-конвейер один: `Mesh → Transform → Camera → проекция → ScreenTriangle`, а
CPU-растеризатор и SFML-бэкенд только рисуют готовые треугольники;
* PNG стал настоящим дополнением: пока не подключён stb, `Image::save(".png")`
пишет в лог внятную ошибку, а не падает;
* `TODO/` разобран по местам, `.vs/`, `\*.sqlite`, `\*.vsidx`, копии stb удалены.

\---

## 2\. Структура

```
uni/
├── uni.h                    core: <uni/uni.h>
├── unirender.h              всё для CPU-рендера (без окна и без stb)
├── unigraphics.h            Image + 2D/3D рисование
├── uniimage.h               Image + кодеки BMP/FAZE
├── uni-bmp.h                «чистая» ветка BMP (core + Image + drawing)
├── uni-png.h                дополнение stb: PNG/JPEG/TGA
├── uni-sfml.h               ветка SFML 3
├── uni-raylib.h             ветка raylib
├── CMakeLists.txt           INTERFACE-цель `uni::uni` + тесты/примеры (опционально)
├── build.ps1                сборка тестов/примеров MSVC без CMake
├── README.md
├── uni-core/
│   ├── uni\_core.h           агрегат ядра
│   ├── uni\_meta.h           версия, C++17-проверка, UNI\_NO\_LOG, UNI\_NO\_WINDOWS\_H
│   ├── uni\_vec.h            Vec2/3/4<T>, Rect, пиксельные хелперы
│   ├── uni\_color.h          Color, палитра, композитинг, luma
│   ├── uni\_math.h           константы (uni::pi, uni::tau), clamp/lerp/углы
│   ├── uni\_log.h            уровни логирования, LOG\_FAIL бросает исключение
│   ├── uni\_random.h         mt19937, randomInt/Float/Color/Vec, shuffle
│   ├── uni\_locale.h         UTF-8, алфавиты, initLocale()
│   ├── uni\_manifest.h       парсер манифеста ассетов (общий для бэкендов)
│   └── uni\_faze.h           совместимость: переадресация на кодек в uni-image/
├── uni-render/
│   ├── unirender.h
│   ├── unigraphics.h
│   ├── uniimage.h
│   ├── uni-color/unicolor.h, unicolor-bmp.h     совместимость (→ uni-core/uni\_color.h)
│   ├── uni-image/
│   │   ├── uni\_image.h      класс Image: RGB/RGBA/GRAYSCALE, save/load по расширению
│   │   ├── uni\_bmp.h        BMP: 24 bpp, 8 bpp с палитрой, чтение 24/32/8
│   │   ├── uni\_faze.h       формат FAZE1 (дельта + RLE), чтение старых файлов
│   │   ├── uni\_png.h        stb-дополнение, регистрация кодеков
│   │   └── uni\_stb\_impl.cpp единственный .cpp (реализация stb)
│   ├── uni-graphics/
│   │   ├── uni\_3d.h         Transform, Camera, Face, Mesh, проекция, шейдинг
│   │   └── uni\_draw.h       pixel/line/triangle/rect/circle/polygon/blit/mesh
│   ├── uni-model/uni\_model.h OBJ-загрузчик и класс Model
│   └── uni-sfml/
│       ├── uni\_sfml.h       агрегат ветки
│       ├── uni\_sfml\_window.h окно, dt/FPS, vertex-массивы
│       ├── uni\_sfml\_draw.h  primitives, drawMesh, ImageSprite
│       └── uni\_sfml\_assets.h ассеты SFML по манифесту
├── uni-ray/
│   ├── uniray.h             агрегат ветки + конвертация uni::Color ↔ ::Color
│   ├── assets-manager/uniray\_resources.h  ассеты raylib (header-only)
│   ├── anim/uniray\_anim.h   Animation + AnimatorController<State>
│   └── ui/uniray\_ui.h       HPBar, CenteredBar
├── third\_party/stb/         stb\_image.h, stb\_image\_write.h (без изменений)
├── examples/                core\_demo, bmp\_demo, png\_demo, sfml\_demo, raylib\_demo
└── tests/                   test\_core, test\_image, test\_geometry, test\_png,
                             test\_sfml, test\_raylib, test\_odr\_\*
```

Какие заголовки что тянут:

|Заголовок|core|Image+BMP+FAZE|рисование|OBJ|stb|SFML|raylib|
|-|-|-|-|-|-|-|-|
|`<uni/uni.h>`|✔|||||||
|`<uni/uniimage.h>`|✔|✔||||||
|`<uni/unigraphics.h>`|✔|✔|✔|||||
|`<uni/unirender.h>`|✔|✔|✔|✔||||
|`<uni/uni-bmp.h>`|✔|✔|✔|||||
|`<uni/uni-png.h>`|✔|✔|||✔|||
|`<uni/uni-sfml.h>`|✔|✔|✔|✔||✔||
|`<uni/uni-raylib.h>`|✔||||||✔|

\---

## 3\. Подключение

### 3.1. Visual Studio — «просто добавить папку»

1. `Project → Properties → C/C++ → General → Additional Include Directories` —
добавь **папку, которая содержит `uni`** (например `D:\\Hierarhy\\C++ My Library`),
а не саму `uni`, иначе `#include <uni/uni.h>` не найдётся.
2. `C/C++ → Language → C++ Language Standard` = **ISO C++17** (или новее).
3. Для PNG: добавь в проект файл `uni\\uni-render\\uni-image\\uni\_stb\_impl.cpp`
(либо в одном `.cpp` напиши `#define UNI\_PNG\_IMPLEMENTATION` перед
`#include <uni/uni-png.h>` — но не оба варианта одновременно).
4. Для SFML 3: include-путь на `SFML-3.1.0\\include`, `Linker → Additional Library Directories` на `SFML-3.1.0\\lib`, в `Input` — `sfml-graphics.lib`,
`sfml-window.lib`, `sfml-system.lib` (+ `sfml-audio.lib`, если нужен звук).
DLL из `SFML-3.1.0\\bin` положить рядом с `.exe`.
5. Для raylib: include-путь на `raylib\\include`, `raylib.lib` + системные
`opengl32.lib gdi32.lib winmm.lib shell32.lib user32.lib`. Важно: **`/MD`**
(raylib собран с динамическим CRT).

### 3.2. CMake

```cmake
set(UNI\_WITH\_STB\_IMPL ON)              # до add\_subdirectory, если нужен PNG
add\_subdirectory(path/to/uni)          # или скопируй папку uni в проект
target\_link\_libraries(app PRIVATE uni::uni uni::stb)
```

`uni::uni` — INTERFACE-цель, include-путь уже настроен на родителя `uni/`.
Опции: `UNI\_WITH\_STB\_IMPL`, `UNI\_BUILD\_TESTS`, `UNI\_BUILD\_EXAMPLES`.

### 3.3. Компилятор напрямую

```bash
g++ -std=c++17 -I /path/to/parent app.cpp
cl /std:c++17 /EHsc /MD /I D:\\libs app.cpp
```

\---

## 4\. Быстрый старт

### Core

```cpp
#include <uni/uni.h>

uni::initLocale();

const uni::Vec2f velocity{ 3.0f, 4.0f };
uni::log(uni::LOG\_INFO, "speed = ", velocity.length());          // 5

const uni::Color tint = uni::blend(uni::color::white.withAlpha(0.5f), uni::color::navy);
uni::randomSeed(42);
const uni::Vec2f point = uni::randomPoint(uni::Rect{ 0, 0, 100, 50 });

uni::AssetManifest manifest;
manifest.parse("tex player assets/player.png\\nsfx hit assets/hit.ogg\\n");
```

### Изображения + рисование (BMP/FAZE, без зависимостей)

```cpp
#include <uni/unigraphics.h>

uni::Image canvas(800, 450, uni::color::black);
uni::draw::circleFilled(canvas, { 140.0f, 225.0f }, 80.0f, uni::color::orange);
uni::draw::rectRoundedFilled(canvas, uni::Rect{ 250, 150, 170, 150 }, 26.0f, uni::color::teal);

uni::Camera camera; camera.position = { 0, 0, -5 };
uni::ShadingOptions shading; shading.baseColor = uni::color::gold;
uni::draw::mesh(canvas, uni::Mesh::cube(1.0f), camera, uni::Transform{}, shading);

canvas.save("out.bmp");       // 24 bpp
canvas.save("out.faze");      // свой формат (дельта + RLE)
canvas.setMode(uni::RenderMode::GRAYSCALE);
canvas.save("out\_gray.bmp");  // 8 bpp с палитрой

auto loaded = uni::Image::load("out.bmp");   // std::optional<uni::Image>
```

### PNG/JPEG/TGA

```cpp
// один раз в проекте: uni\_stb\_impl.cpp, или в этом TU:
#define UNI\_PNG\_IMPLEMENTATION
#include <uni/uni-png.h>

image.save("out.png");                 // работает после install() (см. ниже)
uni::png::install();                   // идемпотентно; обычно уже вызвано
uni::png::writeJpg(image, "out.jpg", 92);
auto loaded = uni::Image::load("photo.jpg");   // stb читает png/jpg/bmp/tga/gif/psd
```

### SFML 3

```cpp
#include <uni/uni-sfml.h>

uni::sfml::Window window(1280, 720, "demo");
uni::Mesh cube = uni::Mesh::cube(1.0f);
uni::Camera camera; camera.position = { 0, 0, -4.5f };

uni::Image badgeImage = /\* ... \*/;
uni::sfml::ImageSprite badge(badgeImage);     // Uni::Image -> sf::Texture

while (window.isOpen()) {
    window.update();
    window.clear(uni::color::black);
    uni::sfml::drawMesh(window, cube, camera, uni::Transform{});
    badge.draw(window.raw(), { 24.0f, 24.0f });
    window.display();
}
```

### raylib

```cpp
#include <uni/uni-raylib.h>

uni::ray::AssetsManager assets("assets.txt");          // tex/fnt/sfx/mic по манифесту
uni::ray::Animation idle("assets/idle", 8, ".png");
uni::ray::DefaultAnimator animator{ { uni::ray::AnimState::Move, \&idle } };
uni::ray::HPBar health(5);
uni::ray::CenteredBar stamina(3.0f);

// в цикле кадра:
animator.update(::GetFrameTime());
animator.draw(::Vector2{ 100, 120 }, 4.0f);
health.draw(360, 60);
stamina.draw(360, 110);
```

Примеры в `uni/examples/` собираются и запускаются: `.\\build.ps1 -RunDemos`
(интерактивные `sfml\_demo`/`raylib\_demo` — `build\\uni\_sfml\_demo.exe`,
`build\\uni\_raylib\_demo.exe`).

\---

## 5\. Соглашения

* **Пространство имён** — всё в `uni` (ветки: `uni::draw`, `uni::sfml`, `uni::ray`,
`uni::bmp`, `uni::faze`, `uni::png`, `uni::color`, `uni::detail`).
Глобальных `Color`, `Image`, `Vec2`, `WHITE` больше нет — именно они ломали
сборку с raylib.
* **Имена**: типы `PascalCase`, функции/поля `camelCase`, приватные поля `m\_`.
В raylib-ветке тоже `camelCase` (`getTexture`, а не `GetTexture`) — единый стиль.
* **Векторы**: `Vec2f/Vec2i/Vec2d` (шаблон `Vec2<T>`). Голого `Vec2` нет намеренно:
пиксельные координаты не смогут «незаметно» стать float.
* **Константы** — строчные: `uni::pi`, `uni::tau`, `uni::epsilon`. Заглавный `PI`
объявлен макросом в raylib (и в куче других C-библиотек) и превратил бы
`uni::PI` в мусор на этапе препроцессора.
* **Цвет** — `uni::Color` (4×`uint8\_t`), палитра `uni::color::\*`, без макросов.
`uni::blend(top, bottom)` — корректный source-over с сохранением альфы.
* **`Image`**: `RenderMode::RGB/RGBA/GRAYSCALE`; `set()` проверяет границы и
смешивает по альфе; `save()`/`load()` сами выбирают кодек по расширению.
* **Ошибки**: загрузка/сохранение возвращают `bool`/`std::optional` и пишут в лог;
исключение бросает только `LOG\_FAIL` и устаревший `imageSave()`.
* **Не делай `using namespace uni;` в TU с raylib** — `Color`/`Image` raylib живут
в глобальном пространстве имён. В наших raylib-заголовках raylib-типы всегда
пишутся как `::Color`, `::Texture2D`.
* **Не** добавляй `#include <windows.h>` раньше `raylib.h`: raylib объявляет
`CloseWindow`/`ShowCursor`, а winuser.h — нет. `uni\_locale.h` поэтому включает
`<windows.h>` только когда можно (в raylib-ветке автоматически ставится
`UNI\_NO\_WINDOWS\_H`, и `initLocale()` использует `chcp 65001`).

\---

## 6\. Что было объединено

|Было (дубликаты)|Стало|
|-|-|
|`TODO/uni-bpm/univec.h` (int-векторы) и `TODO/uni-renderer-png-sfml/univec.h` (float-векторы)|`uni-core/uni\_vec.h`|
|`uni-render/uni-color/unicolor.h` (`Color{u8}` + макросы) и `unicolor-bmp.h` (`Color{int}` + `colors::`)|`uni-core/uni\_color.h`|
|`TODO/uni-bpm/unilog.h` (не-inline `Log`) и `png-sfml/unilog.h` (`log(LogType)`)|`uni-core/uni\_log.h`|
|`TODO/uni-bpm/unirandom.h` и `png-sfml/unirandom.h` (тянул SFML ради `sf::Color`)|`uni-core/uni\_random.h`|
|`uni-bpm/unimath.h` (`#define uni\_PI`) и `png-sfml/unimath.h` (`projectPoint`/`transformVertex`)|`uni-core/uni\_math.h` + `uni-graphics/uni\_3d.h`|
|`uni-bpm/uniimage.h` (`Image` + BMP) и `png-sfml/uniimage.h` (`Image` + stb)|`uni-render/uni-image/uni\_image.h` + `uni\_bmp.h` + `uni\_png.h`|
|`uni-bpm/unigraphics.h` и `uni-graphics/unifunctions.h`|`uni-graphics/uni\_draw.h` (CPU) и `uni-sfml/uni\_sfml\_draw.h` (SFML)|
|`uni-bpm/unicompress.h` (`faze`)|`uni-render/uni-image/uni\_faze.h`|
|`uni-graphics/unimodel.h`|`uni-render/uni-model/uni\_model.h`|
|`png-sfml/uni.h` (`AssetsManager` на `std::any`) и `uni-ray/assets-manager`|`uni-core/uni\_manifest.h` + `uni::ray::AssetsManager` + `uni::sfml::AssetsManager`|
|`uni-ray/anim/uniray\_anim.h` (свой `AssetsManager` + `Animation`)|`uni-ray/anim/uniray\_anim.h` (только `Animation`/`AnimatorController`)|
|`uni-render/inludes/stb\_\*` и копия в `TODO/`|`uni/third\_party/stb/`|
|`.vs/`, `\*.sqlite`, `\*.vsidx`, `Browse.VC.db`, `TODO/uni-ray/\*` (побайтовые копии `uni/uni-ray/\*`)|удалено|

\---

## 7\. Исправленные ошибки

1. **ODR/линковка**: `Log`, `blendColors`, `blendColorsInt`, `setAlfa`,
`drawPixel/drawLine/...`, `faze/fazeLoad`, `randomInt/...` были не-inline
функциями в заголовках — любой второй TU давал duplicate symbol. Всё стало
`inline`/`template` (тест `test\_odr` линкует два TU).
2. **Выход за границы**: `Image::set(int x, int y, Color)` в BMP-ветке не проверял
границы (запись в чужую память). Теперь проверяют и `set`, и `setRaw`.
3. **`drawFillTriangle`**: отсечение по `frame.width()` вместо `height()`.
4. **`drawFillRectangle`**: собирался из двух треугольников с перепутанными
вершинами (дубликат точки), заменён на прямую заливку.
5. **`drawFillRectangleRounded`**: магические `pow(nx,rn)+pow(ny,rn)` и константы
`0.4/0.5`. Теперь настоящий радиус скругления (SDF).
6. **Faze**: не было магии формата; первый пиксель писался как `r/g/b`, а читатель
ждал буквы каналов → первый пиксель всегда чёрный. Появился заголовок
`FAZE1 w:h:channels;`, поддержка альфы, чтение старых файлов (включая
безбуквенный первый пиксель) сохранено.
7. **`randomColor()`** из png-ветки возвращал `sf::Color` и просил `randomInt(0,256)`
(на единицу больше байта). Теперь `uni::Color`, диапазон 0..255,
`randomColorWithAlpha()` — прежнее поведение.
8. **`uniray\_anim.h`**: переопределял `AssetsManager` (конфликт с
`uniray\_resources.h`), использовал `Animation` до объявления, `getCurrentFrame()`
возвращал ссылку из const-метода и бросал `at()` при пустом состоянии.
9. **`uniray\_resources`**: был `.cpp` (ломает header-only), дубликаты имён утекали
GPU-ресурсы, `s.frameCount`/`m.ctxData` заменены на `IsSoundValid`/`IsMusicValid`.
10. **`unimodel.h`**: `Model` хранил ссылку на `std::any`-хранилище, в котором лежал
сам (ломкая копируемость); `std::stoi` бросал из парсера; отсутствующий файл
молча давал пустую модель. Теперь `Model` — обычное value-тип, ошибки через
`bool`/`error()`.
11. **SFML-3D**: `drawModel` рисовал случайный цвет на грань **каждый кадр**
(мерцание) и был прибит к 720×480 / scale 800. Теперь стабильное ламберт-
освещение и реальный размер окна + FOV.
12. **`uni\_locale.h`**: макросы `EN\_ALPHABET(int)`/`RU\_ALPHABET(int)` (затирали
ключевое слово `int`), незащищённый `#pragma execution\_character\_set`,
`isLetter()` считал `'-'` буквой. Теперь `uni::isLetter`/`isNameChar`,
`toUpper`, `filterName`, алфавиты как `const char\*`.
13. **`unimath.h`**: `uni\_PI 3.14159265258` (неверные цифры, и макрос `PI` конфликтует
с raylib). Заменено на `uni::pi`.
14. **`Image::save`/`imageSave`**: сохранение бросало исключение из середины
(и печатало `Log` уже после `throw` — недостижимый код); теперь `bool` +
`imageSave()` как обёртка с исключением.
15. **`Color::scaled()`** (новый код): использовал нормализованный `toByte`, из-за
чего любой shade превращался в 255 — нашёл тест `test\_geometry`, исправлено.
16. **raylib + windows.h**: `uni\_locale.h` тянул `<windows.h>` и ломал сборку
raylib-ветки (`CloseWindow`/`ShowCursor`, C2733). В raylib-ветке включается
`UNI\_NO\_WINDOWS\_H`.

\---

## 8\. Миграция: старый вызов → новый

### Заголовки

|Было|Стало|
|-|-|
|`#include "univec.h"`, `"unicolor.h"`, `"unilog.h"`, `"unimath.h"`, `"unirandom.h"`, `"uniimage.h"`, `"unigraphics.h"`, `"unicompress.h"`|`#include <uni/uni.h>` (ядро) или `<uni/unirender.h>` (всё для картинок)|
|`#include "uniwindow.h"`, `"unifunctions.h"`, `"unimodel.h"`|`#include <uni/uni-sfml.h>`|
|`#include "uniray\_\*"`|`#include <uni/uni-raylib.h>`|
|`#include "stb\_image.h"`|ничего, `<uni/uni-png.h>` сам подключает `uni/third\_party/stb/`|

### Типы и значения

|Было|Стало|
|-|-|
|`Vec2{int}`, `fVec2`, `dVec2`, `Vec3{int}`, `uint8Vec4`…|`uni::Vec2i`, `uni::Vec2f`, `uni::Vec2d`, `uni::Vec3i`, `uni::Vec4b`|
|`Vec2{float}` (png/sfml-ветка)|`uni::Vec2f`|
|`Color{uint8}` / `Color{int}`|`uni::Color`|
|`WHITE`, `RED`, `BLUE`, … (макросы)|`uni::color::white`, `uni::color::red`, …|
|`colors::red`|`uni::color::red` (алиас `uni::colors` тоже работает)|
|`setAlfa(c, 0.5f)`|`c.withAlpha(0.5f)`|
|`blendColors(top, bottom)`, `blendColorsInt`|`uni::blend(top, bottom)`|
|`RenderMode::RGB/RGBA/GRAYSCALE`|без изменений (но теперь в `uni::`)|
|`uni\_PI`|`uni::pi`|
|`EN\_ALPHABET(i)` / `RU\_ALPHABET(i)`|`uni::EN\_ALPHABET\[i]` / `uni::RU\_ALPHABET\[i]` (`const char\*`)|
|`initLocate()`|`uni::initLocale()` (`initLocate` оставлен)|
|`clear(word)`|`uni::filterName(word)` (`clear` оставлен)|
|`Log("\[TAG]", " : msg")`|работает; лучше `uni::log(uni::LOG\_INFO, "msg")`|
|`log(LOG\_INFO, "x = ", 5)`|работает (аргументы склеиваются через `<<`)|
|`LOG\_FAIL`|работает (бросает `std::runtime\_error`)|

### Изображения и рисование

|Было|Стало|
|-|-|
|`Image(w, h, RenderMode)` / `Image(w, h, channels)`|`uni::Image(w, h, mode)` — оба варианта конструктора есть|
|`image.set(Vec2, color)` / `set(x, y, color)`|`image.set(...)` (границы теперь проверяются)|
|`image.getPixel(Vec2)`|`image.getPixel(Vec2i)` (то же `std::optional`)|
|`image.getColor(x, y)`|`image.at(x, y)` (`getColor` оставлен)|
|`image.setColor(...)`|`image.set(...)` (`setColor` оставлен)|
|`image.imageSave("x.bmp")`|`image.save("x.bmp")` (`imageSave` оставлен, бросает)|
|`faze(frame, "x.faze")`|`image.save("x.faze")` или `uni::faze::write(image, path)`|
|`fazeLoad("x.faze")`|`uni::Image::load("x.faze")` или `uni::faze::read(path, image)`|
|`image.save("x.png")` (stb-ветка)|`uni::png::write(image, path)` либо `image.save("x.png")` после `uni::png::install()`|
|`drawPixel(pos, frame, color)`|`uni::draw::pixel(frame, pos, color)`|
|`drawLine(a, b, frame, color)`|`uni::draw::line(frame, a, b, color)`|
|`drawFillTriangle(a,b,c, frame, color)`|`uni::draw::triangleFilled(frame, a, b, c, color)`|
|`drawFillRectangle(pos, w, h, frame, color)`|`uni::draw::rectFilled(frame, uni::Rect{ pos, {w, h} }, color)`|
|`drawFillCircle(pos, r, frame, color)`|`uni::draw::circleFilled(frame, pos, r, color)`|
|`drawFillRectangleRounded(...)`|`uni::draw::rectRoundedFilled(frame, rect, radius, color)`|
|`drawPreview(count, frame)`|`uni::draw::preview(frame, count)`|
|`projectPoint(view, scale, cx, cy)`|`uni::projectPoint(...)` (та же сигнатура)|
|`transformVertex(v, pos, rot, scale)`|`uni::transformVertex(...)` (та же сигнатура) или `uni::Transform`|
|`Camera{pos,target,up}`|`uni::Camera` (+ `fovDegrees`, `nearPlane`, корректный view-трансформ)|
|`drawModel(model, cam, pos, rot, scale, window)`|`uni::sfml::drawMesh(window, mesh, camera, transform)`|
|`Model(name, path, storage)`|`uni::Model(name, path)` (или `uni::Model(path)`)|

### raylib-ветка

|Было|Стало|
|-|-|
|`AssetsManager::LoadFromManifest(path)`|`loadFromManifest(path)`|
|`LoadTexture(name, path)`, `LoadFont`, `LoadSound`, `LoadMusic`|`loadTexture`, `loadFont`, `loadSound`, `loadMusic` (возвращают `bool`)|
|`GetTexture`, `GetFont`, `GetSound`, `GetMusic`|`getTexture`, `getFont`, `getSound`, `getMusic`|
|`HasTexture`, `Names`, `UnloadAll`|`hasTexture`, `names`, `unloadAll`|
|`Animation(pfx, count, ext, reversible)`|без изменений|
|`AnimatorController({...})`|`AnimatorController<State>` (по умолчанию `uni::ray::AnimState`)|
|`getCurrentFrame()`|`currentFrame()` → `const ::Texture2D\*` (nullptr вместо исключения)|
|`HPBar::SetSegments/AddSegments/GetSegments/GetMaxSegments`|`setSegments/addSegments/segments/maxSegments`|
|`HPBar::Reset/Show/Hide/Draw`|`reset/show/hide/draw`|
|`CenteredBar::SetValue/Decrease/GetValue/GetMax/GetPercent/IsEmpty`|`setValue/decrease/value/max/percent/isEmpty`|
|`isVisiable` (опечатка)|`isVisible`|

\---

## 9\. Ограничения (это заготовки, а не забытые баги)

* **3D**: нет отсечения по near-plane — треугольник, задевший камеру, просто
отбрасывается; нет z-buffer (алгоритм художника), нет текстурных координат,
нет матриц (`Mat4`) — камера хранит position/target/up/fov.
* **2D**: нет сглаживания (AA), нет текста/шрифтов, нет поворота/масштабирования
готового `Image` (есть `sampleBilinear` и `blit` как основа).
* **FAZE** — текстовый формат «дельта + RLE»: быстрый и простой, но PNG сжимает
лучше; формат не претендует на замену PNG.
* **PNG-дополнение** требует один TU с реализацией stb (это ограничение stb, а не
библиотеки).
* **SFML** — только 3.x (в 3.0 поменялись `pollEvent`, `sf::Event`, `Font::openFromFile`).
* **raylib-ветка** не оборачивает 3D raylib: для 3D бери raylib напрямую, ветка
добавляет ассеты/анимацию/UI.
* **Потоки**: `Image`, `Model`, рендеринг — не потокобезопасны; лог имеет мьютекс;
RNG — `thread\_local`.
* `enum class AnimState { None, Move, Attack }` — лишь удобный дефолт,
`AnimatorController` шаблонный, можно подставить свой enum.

\---

## 10\. Тесты

```powershell
cd uni
.\\build.ps1                 # 7 тестов: 455 проверок
.\\build.ps1 -RunDemos       # + запуск core/bmp/png демо
.\\build.ps1 -SkipGpu        # без SFML/raylib
```

Что покрыто:

* `test\_core` — векторы, `Rect`, цвет/композитинг/luma, математика, UTF-8 и
алфавиты (байты UTF-8 проверяются), RNG с детерминированным seed, манифест
(комментарии, дубликаты, неизвестные теги), уровни лога, `LOG\_FAIL`.
* `test\_image` — границы/клиппинг, alpha source-over, режимы RGB/RGBA/GRAYSCALE,
`fillRect`, `flipVertical`, `sampleBilinear`, round-trip BMP (24 bpp и 8 bpp с
палитрой), round-trip FAZE с альфой и RLE, чтение старого формата FAZE,
`save`/`load` по расширению, обработка ошибок.
* `test\_geometry` — `Mesh::cube/plane`, нормали, `transformVertex` (порядок
поворотов), камера/`toView`/`focalLength`, `projectMesh` (12 треугольников,
сортировка по глубине, отбрасывание за камерой, разный шейдинг граней),
OBJ-парсер (квады, отрицательные индексы, `v/vt/vn`, битые индексы, пустой файл),
`Model` (файл/текст/ошибки), растеризация меша.
* `test\_png` — PNG round-trip с альфой, grayscale PNG, JPEG/TGA, чтение нашего BMP
через stb, ошибки.
* `test\_sfml` — конвертация цветов, `projectMesh`, ассеты; вся оконная/рисующая
API-поверхность компилируется (окно в тесте не создаётся: нет дисплея в CI).
* `test\_raylib` — `HPBar`/`CenteredBar` (включая клиппинг значений), `Animation`
(move-семантика, пустые состояния), `AnimatorController` без устройства,
`AssetsManager`, конвертация цветов; вызовы отрисовки только компилируются.
* `test\_odr` — два TU со всеми заголовками линкуются вместе.

Все 39 заголовков дополнительно проверены на самостоятельную компиляцию
(каждый — единственный include в TU, `/W4`, без предупреждений).

\---

## 11\. Требования и лицензии

* C++17 (MSVC 2019+, GCC 8+, Clang 7+). Проверено MSVC 14.5x, `/W4` — без
предупреждений.
* SFML 3.1 (ветка `uni-sfml`), raylib 6.0 (ветка `uni-raylib`).
* stb — public domain/MIT, файлы не изменены (см. `uni/third\_party/stb/README.md`).

