#include "Stadium.hpp"

namespace
{
    // Público del Estadio del Turia: anillo superior, anillo inferior, grada baja y laterales.
    // Coinciden con las filas de asientos de turia_background.png.
    const Rectangle TURIA_CROWD_ZONES[] = {
        { 180.0f, 254.0f, 720.0f, 80.0f },   // Anillo superior
        { 150.0f, 356.0f, 780.0f, 128.0f },  // Anillo inferior
        { 0.0f, 506.0f, 1080.0f, 50.0f },    // Grada baja, junto al césped
        { 0.0f, 318.0f, 172.0f, 228.0f },    // Grada lateral izquierda
        { 908.0f, 318.0f, 172.0f, 228.0f }   // Grada lateral derecha
    };
    // Afición local: sobre todo blanco, negro y naranja
    const Color TURIA_SHIRTS[] = {
        { 245, 245, 245, 255 }, { 245, 245, 245, 255 }, { 245, 245, 245, 255 },
        { 35, 35, 40, 255 }, { 35, 35, 40, 255 },
        { 238, 110, 40, 255 }, { 238, 110, 40, 255 },
        { 250, 205, 60, 255 }, { 70, 110, 190, 255 }, { 150, 150, 155, 255 }
    };

    // Pingüinos del Estadio Polar: uno por fila de bloques de cada piso de la grada de hielo.
    // Coinciden con los pisos de ice_background.png.
    const Rectangle POLAR_CROWD_ZONES[] = {
        { 240.0f, 386.0f, 600.0f, 45.0f },  // Piso alto
        { 190.0f, 438.0f, 700.0f, 45.0f },  // Piso medio
        { 140.0f, 498.0f, 800.0f, 60.0f }   // Piso bajo, junto al hielo
    };
    // Colores de las bufandas de los pingüinos
    const Color POLAR_SCARVES[] = {
        { 220, 50, 60, 255 }, { 220, 50, 60, 255 },
        { 70, 200, 160, 255 }, { 70, 200, 160, 255 },
        { 80, 130, 230, 255 }, { 250, 205, 60, 255 }, { 245, 245, 245, 255 }
    };

    template <typename T, int N>
    constexpr int lengthOf(const T (&)[N]) { return N; }

    // Orden en el que aparecen en el carrusel del menú.
    const StadiumInfo STADIUMS[] = {
        { StadiumId::Classic, "CANCHA CLÁSICA", "El campo de siempre. ¡A jugar!",
          { 92, 220, 126, 255 }, true, nullptr, nullptr },
        { StadiumId::Turia, "ESTADIO DEL TURIA", "Gradas naranjas y ambiente mediterráneo.",
          { 238, 110, 40, 255 }, true,
          "sprites/turia_background.png", "sprites/turia_grass.png",
          TURIA_CROWD_ZONES, lengthOf(TURIA_CROWD_ZONES),
          TURIA_SHIRTS, lengthOf(TURIA_SHIRTS) },
        { StadiumId::Lunar, "ESTADIO LUNAR", "Partido espacial sobre la superficie lunar.",
          { 180, 195, 220, 255 }, true,
          "sprites/moon_background.png", "sprites/moon_ground.png",
          nullptr, 0, nullptr, 0,                                  // Sin público
          "sprites/crowd_base.png", "sprites/crowd_shirt.png",     // (no se usan sin público)
          false, true },                                           // Suelo normal, cielo oscuro: marcador en blanco
        { StadiumId::Polar, "ESTADIO POLAR", "Pista de hielo: ¡cuidado, que se patina!",
          { 120, 210, 245, 255 }, true,
          "sprites/ice_background.png", "sprites/ice_ground.png",
          POLAR_CROWD_ZONES, lengthOf(POLAR_CROWD_ZONES),
          POLAR_SCARVES, lengthOf(POLAR_SCARVES),
          "sprites/penguin_base.png", "sprites/penguin_scarf.png",
          true, true },
        { StadiumId::NightCity, "CIUDAD NOCTURNA", "Un nuevo escenario llegará pronto.",
          { 93, 150, 255, 255 }, false, nullptr, nullptr },
        { StadiumId::TropicalBeach, "PLAYA TROPICAL", "Un nuevo escenario llegará pronto.",
          { 255, 190, 75, 255 }, false, nullptr, nullptr }
    };
    constexpr int STADIUM_COUNT = sizeof(STADIUMS) / sizeof(STADIUMS[0]);
}

namespace Stadiums
{
    int count()
    {
        return STADIUM_COUNT;
    }

    const StadiumInfo& at(int index)
    {
        if (index < 0 || index >= STADIUM_COUNT)
        {
            return STADIUMS[0];
        }
        return STADIUMS[index];
    }

    const StadiumInfo& get(StadiumId id)
    {
        for (const StadiumInfo& stadium : STADIUMS)
        {
            if (stadium.id == id)
            {
                return stadium;
            }
        }
        return STADIUMS[0];
    }
}
