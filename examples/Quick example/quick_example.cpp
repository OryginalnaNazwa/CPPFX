#include <CPPFX/CPPFX.hpp>

/**
 *  This is the same example as in README.
 *  Kept here to catch if it stops compiling after updates in the library.
 */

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
    BeginMode2D(camera); // you should wrap it. You must if using screen based widgets or GUI

    gui.DoUI(camera); //this renders items in the gui and handles interaction; you can also split it with UpdateUI() and DrawUI()

    EndMode2D();
    EndDrawing();
  }

  gui.Close();
  CloseWindow();
  return 0;
}
