#include "Screen.hpp"

#include <cassert>
#include <cmath>
#include <iostream>

namespace
{
    bool near(float a, float b)
    {
        return std::fabs(a - b) < 1.01f; // Las franjas se redondean a píxeles enteros
    }

    void checkViewport(int width, int height, Rectangle expected)
    {
        const Rectangle view = Screen::viewportFor(width, height);
        assert(near(view.x, expected.x) && near(view.y, expected.y));
        assert(near(view.width, expected.width) && near(view.height, expected.height));
        assert(std::fabs(view.width / view.height - 1.5f) < 0.001f); // Nunca se deforma

        // Las esquinas y el centro de la zona de juego caen donde deben
        const Vector2 corner = Screen::toGame({ view.x, view.y }, view);
        assert(near(corner.x, 0.0f) && near(corner.y, 0.0f));
        const Vector2 center = Screen::toGame({ view.x + view.width / 2, view.y + view.height / 2 }, view);
        assert(near(center.x, 540.0f) && near(center.y, 360.0f));
    }
}

int main()
{
    checkViewport(1080, 720, { 0, 0, 1080, 720 });       // Tamaño original
    checkViewport(2160, 1440, { 0, 0, 2160, 1440 });     // El doble
    checkViewport(1920, 1080, { 150, 0, 1620, 1080 });   // Panorámica: franjas a los lados
    checkViewport(800, 1000, { 0, 233, 800, 533.3f });   // Vertical: franjas arriba y abajo
    checkViewport(540, 360, { 0, 0, 540, 360 });         // La mitad
    checkViewport(0, 0, { 0, 0, 1080, 720 });            // Minimizada: no divide entre cero

    std::cout << "ScreenTest OK" << std::endl;
    return 0;
}
