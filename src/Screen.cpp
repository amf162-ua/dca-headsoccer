#include "Screen.hpp"

#include <algorithm>
#include <cmath>
#include <rlgl.h>

namespace Screen
{
    Rectangle viewportFor(int windowWidth, int windowHeight)
    {
        if (windowWidth <= 0 || windowHeight <= 0) // Ventana minimizada
        {
            return { 0.0f, 0.0f, (float)WIDTH, (float)HEIGHT };
        }

        const float scale = std::min((float)windowWidth / WIDTH, (float)windowHeight / HEIGHT);
        const float width = WIDTH * scale;
        const float height = HEIGHT * scale;
        return { std::floor((windowWidth - width) / 2.0f),
                 std::floor((windowHeight - height) / 2.0f), width, height };
    }

    Vector2 toGame(Vector2 windowPoint, Rectangle viewport)
    {
        const float scale = viewport.width / WIDTH;
        return { (windowPoint.x - viewport.x) / scale, (windowPoint.y - viewport.y) / scale };
    }

    void begin()
    {
        const Rectangle view = viewportFor(GetScreenWidth(), GetScreenHeight());

        Camera2D camera{};
        camera.offset = { view.x, view.y };
        camera.zoom = view.width / WIDTH;

        BeginDrawing();
        ClearBackground(BLACK);
        BeginMode2D(camera);
    }

    void end()
    {
        EndMode2D();

        // Franjas: tapan también lo que se haya dibujado fuera del campo
        const int windowWidth = GetScreenWidth();
        const int windowHeight = GetScreenHeight();
        const Rectangle view = viewportFor(windowWidth, windowHeight);
        const int right = (int)std::ceil(view.x + view.width);
        const int bottom = (int)std::ceil(view.y + view.height);
        DrawRectangle(0, 0, (int)view.x, windowHeight, BLACK);
        DrawRectangle(right, 0, windowWidth - right, windowHeight, BLACK);
        DrawRectangle(0, 0, windowWidth, (int)view.y, BLACK);
        DrawRectangle(0, bottom, windowWidth, windowHeight - bottom, BLACK);

        EndDrawing();
    }

    void pushOffset(Vector2 offset)
    {
        rlPushMatrix();
        rlTranslatef(offset.x, offset.y, 0.0f);
    }

    void popOffset()
    {
        rlPopMatrix();
    }

    Vector2 mousePosition()
    {
        return toGame(GetMousePosition(), viewportFor(GetScreenWidth(), GetScreenHeight()));
    }

    void updateFullscreen()
    {
#ifndef __EMSCRIPTEN__ // En la web la pantalla completa la gestiona el navegador
        if (IsKeyPressed(KEY_F11))
        {
            ToggleBorderlessWindowed();
        }
#endif
    }
}
