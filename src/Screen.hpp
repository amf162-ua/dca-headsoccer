#pragma once

extern "C" {
    #include <raylib.h>
}

/*
    Escalado a la ventana. El juego se dibuja siempre como si la pantalla midiera WIDTH x HEIGHT
    y aquí se agranda o se encoge hasta llenar la ventana sin deformarse. Si la ventana tiene otra
    proporción, se dejan franjas a los lados (o arriba y abajo).
    Todas las pantallas usan begin()/end() en lugar de BeginDrawing()/EndDrawing().
*/
namespace Screen
{
    constexpr int WIDTH = 1080;
    constexpr int HEIGHT = 720;

    // Zona de la ventana que ocupa el juego, centrada y con su proporción original
    Rectangle viewportFor(int windowWidth, int windowHeight);

    // Pasa un punto de la ventana a coordenadas del juego
    Vector2 toGame(Vector2 windowPoint, Rectangle viewport);

    void begin();
    void end();

    // Desplaza lo que se dibuje entre las dos llamadas (temblores)
    void pushOffset(Vector2 offset);
    void popOffset();

    Vector2 mousePosition();   // Usar en lugar de GetMousePosition()
    void updateFullscreen();   // F11 cambia entre ventana y pantalla completa
}
