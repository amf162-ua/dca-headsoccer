#pragma once

#include <string>

extern "C" {
    #include <raylib.h>
}

/*
    Apariencia común de todas las pantallas: letra, colores, paneles y botones.
    Para cambiar el aspecto del juego basta con tocar este fichero.
*/
namespace Theme
{
    constexpr float CENTER_X = 540.0f; // Centro de la pantalla

    constexpr Color NIGHT      = { 9, 15, 30, 255 };     // Fondo más oscuro y contornos
    constexpr Color PANEL      = { 14, 23, 43, 255 };    // Fondo de paneles
    constexpr Color PANEL_SOFT = { 28, 42, 72, 255 };    // Fondo de botones sin seleccionar
    constexpr Color EDGE       = { 70, 92, 140, 255 };   // Borde de paneles
    constexpr Color TEXT       = { 235, 240, 250, 255 };
    constexpr Color TEXT_MUTED = { 150, 166, 200, 255 }; // Ayudas y textos secundarios
    constexpr Color PLAYER_1   = { 226, 54, 62, 255 };
    constexpr Color PLAYER_2   = { 48, 120, 240, 255 };

    float textWidth(const std::string& content, float size);
    void text(const std::string& content, float x, float y, float size, Color color);
    void textCentered(const std::string& content, float centerX, float y, float size, Color color);

    Color textOn(Color background); // Claro u oscuro, el que mejor se lea sobre ese fondo

    void dimScreen(float amount); // Oscurece lo ya dibujado (pausa, fin del partido)
    void panel(Rectangle bounds, Color edge = EDGE, Color fill = PANEL);
    void button(Rectangle bounds, const std::string& label, Color accent, bool selected);
}
