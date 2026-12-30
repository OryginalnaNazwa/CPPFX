#include <CPPFX/CPPFX.hpp>

/**
 *  This is the same example as in README.
 *  Kept here to catch if it stops compiling after updates in the library.
 */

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
