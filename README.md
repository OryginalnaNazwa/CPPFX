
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
This is a basic example that will display a text field and a button, both surrounded by a black border, and a label, all around the middle of the window. Pressing the button changes the text on the label to the one from the text field through a callback. Below is a screenshot of the form after being filled and the button pressed.

<img width="800" height="450" alt="quick_example" src="https://github.com/user-attachments/assets/c01c5f27-d1f1-4139-be72-19e9fc51efa4" />

```cpp
#include <CPPFX/CPPFX.hpp>

int main() {
    InitWindow(800, 450, "CPPFX quick example");
    SetTargetFPS(60);
    Camera2D camera = {};
    camera.zoom = 1.0f;

    CPPFX::GUI gui; // creates, updates, draws and destroys the widgets

    auto nameField = gui.AddTextField(); // returns a pointer, the GUI owns the widget
    nameField->SetPromptText("Your name");
    nameField->border.SetThickness(2.0f);

    auto greeting = gui.AddLabel();
    greeting->SetText("Who's there?");

    auto button = gui.AddButton();
    button->SetText("Greet");
    button->border.SetThickness(2.0f);
    button->onClick.Set([nameField, greeting]() {
        greeting->SetText("Hello, " + nameField->GetText() + "!");
    });

    auto column = gui.AddVBox(); // positions its children for you
    column->SetXY(300.0f, 100.0f);
    column->SetPadding(20.0f);
    column->AddItem(nameField);
    column->AddItem(button);
    column->AddItem(greeting);

    while (!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground(RAYWHITE);
        BeginMode2D(camera);

        gui.DoUI(camera); // handles input, runs callbacks and draws everything

        EndMode2D();
        EndDrawing();
    }

    gui.Close(); // before CloseWindow()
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

