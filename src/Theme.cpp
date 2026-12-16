#include "Theme.hpp"
#include "Screen.hpp"
#include "ResourcesManager.hpp"

#include <cmath>

namespace
{
    const char* const FONT_FILE = "fonts/Jersey10-Regular.ttf";
    constexpr float SPACING = 1.0f;
    constexpr float PIXEL = 4.0f; // Grosor del borde y tamaño del escalón de las esquinas

    const Font& font()
    {
        return ResourcesManager::instance().getFont(FONT_FILE);
    }

    // Rectángulo con las esquinas recortadas, como en pixel art
    void steppedRectangle(Rectangle r, Color color)
    {
        DrawRectangleRec({ r.x + PIXEL, r.y, r.width - 2.0f * PIXEL, PIXEL }, color);
        DrawRectangleRec({ r.x, r.y + PIXEL, r.width, r.height - 2.0f * PIXEL }, color);
        DrawRectangleRec({ r.x + PIXEL, r.y + r.height - PIXEL, r.width - 2.0f * PIXEL, PIXEL }, color);
    }
}

namespace Theme
{
    float textWidth(const std::string& content, float size)
    {
        return MeasureTextEx(font(), content.c_str(), size, SPACING).x;
    }

    void text(const std::string& content, float x, float y, float size, Color color)
    {
        DrawTextEx(font(), content.c_str(), { std::floor(x), std::floor(y) }, size, SPACING, color);
    }

    void textCentered(const std::string& content, float centerX, float y, float size, Color color)
    {
        text(content, centerX - textWidth(content, size) / 2.0f, y, size, color);
    }

    Color textOn(Color background)
    {
        const float brightness = 0.299f * background.r + 0.587f * background.g + 0.114f * background.b;
        return brightness > 150.0f ? NIGHT : WHITE;
    }

    void dimScreen(float amount)
    {
        DrawRectangle(0, 0, Screen::WIDTH, Screen::HEIGHT, Fade(NIGHT, amount));
    }

    void panel(Rectangle bounds, Color edge, Color fill)
    {
        steppedRectangle(bounds, edge);
        steppedRectangle({ bounds.x + PIXEL, bounds.y + PIXEL,
                           bounds.width - 2.0f * PIXEL, bounds.height - 2.0f * PIXEL }, fill);
    }

    void button(Rectangle bounds, const std::string& label, Color accent, bool selected)
    {
        panel(bounds, selected ? WHITE : accent, selected ? accent : PANEL_SOFT);

        const float size = bounds.height * 0.62f;
        textCentered(label, bounds.x + bounds.width / 2.0f, bounds.y + (bounds.height - size) / 2.0f,
                     size, selected ? textOn(accent) : TEXT);
    }
}
