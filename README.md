# CPPFX
A retained mode GUI library for raylib, inspired by JavaFX, written in C++.

You create widgets once, before the main loop, and CPPFX updates and draws them every frame. Each widget keeps its own state, such as the text in a field or the value of a slider, so you don't have to store it yourself. You react to clicks and changes with callbacks, and containers like VBox and HBox position widgets for you.

It runs inside an ordinary raylib window, so you can add it to an existing project and keep drawing everything else with raylib.

## Based on raylib
https://www.raylib.com/
https://github.com/raysan5/raylib

## Requirements
raylib 6.0, mingw-w64 64bit or GNU C++ Compiler (those were tested), C++20

## Setup

### CMake (3.23 or newer)
```cmake
cmake_minimum_required(VERSION 3.23)
project(my_app LANGUAGES CXX)

include(FetchContent)
FetchContent_Declare(CPPFX
    GIT_REPOSITORY https://github.com/OryginalnaNazwa/CPPFX.git
    GIT_TAG        v0.46.0)
FetchContent_MakeAvailable(CPPFX)

add_executable(my_app main.cpp)
target_link_libraries(my_app PRIVATE CPPFX::CPPFX)
```

If raylib 6.0 isn't installed, it's downloaded and built automatically. On Linux, that needs raylib's build dependencies:

```sh
sudo apt-get install libasound2-dev libx11-dev libxrandr-dev libxi-dev libgl1-mesa-dev libglu1-mesa-dev libxcursor-dev libxinerama-dev libwayland-dev libxkbcommon-dev
```

### Without CMake
Download a release and set these in your compiler or IDE:
Compiler path: ../CPPFX/include (append /CPPFX if you're sure there won't be include conflicts with files named the same. Then in the code just #include <CPPFX.hpp>)

Linker path: ../CPPFX/lib

Linker flags:

Windows:      -lCPPFX -lraylib -lopengl32 -lgdi32 -lwinmm

Linux Ubuntu: -lCPPFX -lraylib -lGL -lm -lpthread -ldl -lrt -lX11

"CPPFX" is the outermost folder here, adjust paths accordingly.

Remember to also link raylib!
raylib's paths should be after CPPFX's

## Quick example
This is a basic example that will display a label surrounded by a black border, containing the text "Hello world!" around the middle of the window.

```cpp
#include <CPPFX/CPPFX.hpp>

int main() {
  //raylib initialisation
  InitWindow(800, 800, "CPPFX basic example");
  Camera2D camera = {};
  camera.zoom = 1.0f;

  CPPFX::GUI gui; // this is used for managing widgets

  auto helloLabel = gui.AddLabel(); // returns a pointer
  helloLabel->SetXY(400.0f, 400.0f); // or use SetX and SetY
  helloLabel->SetText("Hello world!");
  helloLabel->border.SetThickness(10.0f); // border draws only if the thickness is greater than 0.0f

  while (!WindowShouldClose()) {
    BeginDrawing();
    ClearBackground(RAYWHITE);
    BeginMode2D(camera); // you should wrap it. You must if you're using screen based anything (widgets or GUI)

    gui.DoUI(camera); //this renders items in the gui and handles interaction; you can also split it with UpdateUI() and DrawUI()

    EndMode2D();
    EndDrawing();
  }

  gui.Close();
  CloseWindow();
  return 0;
}
```

See raylib for full explanation of how main loop works.

Check out the examples provided in the `examples` folder for more.

## Widget list
- Label
- TextField
- PasswordField
- NumericField
- Button
- PressedButton
- VBox
- HBox
- Workspace
- AnchorPane
- Spinner
- EditableSpinner
- ProgressIndicator
- ProgressBar
- DropDown
- ComboBox
- SearchableDropDown
- CheckBox (RadioButton)
- RadioGroup
- List
- PieChart
- Line
- Square
- Rectangle
- Circle
- Sprite
- Slider

You can also create your own:
- make sure they derive from `Item`
- they must call `Item("YourWidgetName")` in the constructor
- define static `GetClassID()` for proper error reports if something goes wrong
- every widget must implement `DrawMyself()` and `DoFocusAction(float)` at the very least
- animations should add the time passed to `timer` in `DoPassiveAction(float)` or `DoFocusAction(float)` - `DrawMyself()` only reads it
- custom Containers require definition of `SetPositionsOfItems()`
- new callbacks need to be hooked up by overriding `GetCallbacks(std::vector<Callback*>&)`
- callbacks added at runtime need to dirty the callback cache

## Properties in some widgets
- Border
- Font
- Colour
- Alignment
- NumberFormat
- Callback

You can create your own, compose them into your widgets.
They also have lots of static methods that should be useful for other things!
New properties need to be hooked up by overriding `GetProperties(std::vector<Property*>&)`, and embedded widgets by overriding `GetParts(std::vector<Item*>&)`.

## License
CPPFX is licensed under zlib license, same as raylib. See raylib and LICENSE for more information.

