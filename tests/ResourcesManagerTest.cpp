#include "ResourcesManager.hpp"
#include "systems/AnimationSystem.hpp"
#include <cassert>
#include <iostream>
#include <stdexcept>

void checkPlayerTexture(Texture2D texture)
{
    assert(IsTextureValid(texture));
    assert(texture.width == 50);
    assert(texture.height == 80);

    // Comprobamos que el PNG conserva el fondo transparente al cargarlo en la GPU.
    Image image = LoadImageFromTexture(texture);
    Color* pixels = LoadImageColors(image);
    assert(pixels != nullptr);
    bool hasTransparentPixels = false;
    bool hasVisiblePixels = false;
    for (int index = 0; index < image.width * image.height; index++)
    {
        if (pixels[index].a == 0)
        {
            hasTransparentPixels = true;
        }
        if (pixels[index].a == 255)
        {
            hasVisiblePixels = true;
        }
    }
    assert(hasTransparentPixels && hasVisiblePixels);
    UnloadImageColors(pixels);
    UnloadImage(image);
}

int main()
{
    // Raylib necesita un contexto grafico para crear texturas, aunque no se vea.
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(160, 160, "Prueba de texturas");

    ResourcesManager& resources = ResourcesManager::instance();

    // Singleton: dos llamadas a instance() tienen que dar el mismo objeto
    assert(&resources == &ResourcesManager::instance());

    Texture2D player1 = resources.getPlayerTexture(1);
    Texture2D player2 = resources.getPlayerTexture(2);
    checkPlayerTexture(player1);
    checkPlayerTexture(player2);

    // Las hojas de animación tienen que coincidir con lo que espera AnimationSystem
    for (int number = 1; number <= 2; ++number)
    {
        const Texture2D& sheet = resources.getPlayerSheet(number);
        assert(sheet.width == AnimationSystem::FRAME_COUNT * (int)AnimationSystem::FRAME_WIDTH);
        assert(sheet.height == (int)AnimationSystem::FRAME_HEIGHT);
    }

    bool rejectedInvalidPlayer = false;
    try
    {
        resources.getPlayerTexture(3);
    }
    catch (const std::invalid_argument&)
    {
        rejectedInvalidPlayer = true;
    }
    assert(rejectedInvalidPlayer);

    // Caché: pedir otra vez la misma textura no la vuelve a leer del disco,
    // devuelve la misma (mismo id de GPU y misma direccion en el mapa)
    assert(resources.isTextureCached("sprites/player_1.png"));
    const Texture2D& again = resources.getPlayerTexture(1);
    assert(again.id == player1.id);
    assert(&again == &resources.getTexture("sprites/player_1.png"));

    // La fuente del juego tiene que incluir los caracteres del español
    const Font& font = resources.getFont("fonts/Jersey10-Regular.ttf");
    for (int codepoint : { 0xE1, 0xE9, 0xED, 0xF3, 0xFA, 0xFC, 0xF1, 0xD1, 0xA1, 0xBF }) // áéíóúüñÑ¡¿
    {
        assert(font.glyphs[GetGlyphIndex(font, codepoint)].value == codepoint);
    }

    // unloadAll() libera todo y vacia la caché
    resources.unloadAll();
    assert(!resources.isTextureCached("sprites/player_1.png"));
    CloseWindow();
    std::cout << "Pruebas de texturas superadas." << std::endl;
    return 0;
}
