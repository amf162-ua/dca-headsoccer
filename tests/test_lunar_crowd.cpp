#include "Stadium.hpp"
#include "Crowd.hpp"
#include "ResourcesManager.hpp"
#include <cassert>
#include <iostream>

int main()
{
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(160, 160, "Prueba grada lunar");

    const StadiumInfo& lunar = Stadiums::get(StadiumId::Lunar);
    assert(lunar.crowdZones != nullptr);
    assert(lunar.crowdZoneCount > 0);
    assert(lunar.crowdShirts != nullptr);
    assert(lunar.crowdAltBaseSprite != nullptr);
    assert(lunar.crowdAltShirtSprite != nullptr);

    // Comprobamos que las 4 texturas tienen el formato 40x15 (4 fotogramas de 10x15)
    ResourcesManager& resources = ResourcesManager::instance();
    for (const char* path : {
        lunar.crowdBaseSprite, lunar.crowdShirtSprite,
        lunar.crowdAltBaseSprite, lunar.crowdAltShirtSprite })
    {
        Texture2D tex = resources.getTexture(path);
        assert(IsTextureValid(tex));
        assert(tex.width == 40);
        assert(tex.height == 15);
    }

    // Inicializamos la grada y simulamos actualización normal y celebración de gol
    Crowd crowd;
    crowd.init(lunar.crowdZones, lunar.crowdZoneCount,
               lunar.crowdShirts, lunar.crowdShirtCount,
               lunar.crowdBaseSprite, lunar.crowdShirtSprite,
               lunar.crowdAltBaseSprite, lunar.crowdAltShirtSprite);
    crowd.update(0.5f, false);
    crowd.update(0.5f, true);

    resources.unloadAll();
    CloseWindow();
    std::cout << "Pruebas de la grada del Estadio Lunar superadas." << std::endl;
    return 0;
}