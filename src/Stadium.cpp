#include "Stadium.hpp"
#include "GameConfig.hpp"
#include "I18n.hpp"

namespace
{
    // Público de la Cancha clásica: vecinos del barrio en las gradas de madera
    const Rectangle CLASSIC_CROWD_ZONES[] = {
        { 326.0f, 466.0f, 428.0f, 30.0f },   // Dos filas de arriba, más estrechas
        { 306.0f, 496.0f, 468.0f, 45.0f }    // Tres filas de abajo
    };
    const Color CLASSIC_SHIRTS[] = {
        { 92, 220, 126, 255 }, { 245, 245, 245, 255 }, { 226, 54, 62, 255 },
        { 48, 120, 240, 255 }, { 250, 205, 60, 255 }, { 150, 110, 200, 255 }
    };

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

    // Duendes de la Isla Celeste: uno por escalón de sky_ruins.png, a los dos lados de la escalera
    const Rectangle SKY_CROWD_ZONES[] = {
        { 290.0f, 427.0f, 212.0f, 15.0f }, { 578.0f, 427.0f, 212.0f, 15.0f },
        { 264.0f, 447.0f, 238.0f, 15.0f }, { 578.0f, 447.0f, 238.0f, 15.0f },
        { 238.0f, 467.0f, 264.0f, 15.0f }, { 578.0f, 467.0f, 264.0f, 15.0f },
        { 212.0f, 487.0f, 290.0f, 15.0f }, { 578.0f, 487.0f, 290.0f, 15.0f },
        { 186.0f, 507.0f, 316.0f, 15.0f }, { 578.0f, 507.0f, 316.0f, 15.0f },
        { 160.0f, 527.0f, 342.0f, 15.0f }, { 578.0f, 527.0f, 342.0f, 15.0f }
    };
    // Hojas de las que van vestidos
    const Color SKY_LEAVES[] = {
        { 120, 205, 90, 255 }, { 120, 205, 90, 255 }, { 70, 165, 95, 255 },
        { 240, 170, 70, 255 }, { 225, 95, 80, 255 }, { 250, 220, 110, 255 }, { 120, 200, 225, 255 }
    };

// Público del Estadio Lunar: 4 niveles divididos en Ala Izquierda y Ala Derecha
    // con un pasillo central de escaleras (x = 524..556) y dejando libres las porterías.
    const Rectangle LUNAR_CROWD_ZONES[] = {
        // Nivel 1 (superior)
        { 225.0f, 356.0f, 290.0f, 22.0f },
        { 565.0f, 356.0f, 290.0f, 22.0f },
        // Nivel 2
        { 180.0f, 396.0f, 335.0f, 22.0f },
        { 565.0f, 396.0f, 335.0f, 22.0f },
        // Nivel 3
        { 140.0f, 436.0f, 375.0f, 22.0f },
        { 565.0f, 436.0f, 375.0f, 22.0f },
        // Nivel 4 (inferior, junto al suelo lunar)
        { 105.0f, 476.0f, 410.0f, 24.0f },
        { 565.0f, 476.0f, 410.0f, 24.0f }
    };

    const Color LUNAR_SUITS[] = {
        { 95, 245, 115, 255 },  { 95, 245, 115, 255 },  // Verde marciano neón
        { 255, 95, 210, 255 },  { 255, 120, 45, 255 },  // Rosa alien / Naranja NASA
        { 80, 220, 255, 255 },  { 245, 248, 255, 255 }, // Cian eléctrico / Blanco
        { 255, 225, 70, 255 },  { 195, 110, 255, 255 }  // Amarillo / Morado
    };
    
    template <typename T, int N>
    constexpr int lengthOf(const T (&)[N]) { return N; }

    // Orden en el que aparecen en el carrusel del menú.
    const StadiumInfo STADIUMS[] = {
        { StadiumId::Classic, N_("CANCHA CLÁSICA"), N_("El campo de siempre. ¡A jugar!"),
          { 92, 220, 126, 255 }, true,
          "sprites/classic_background.png", "sprites/classic_grass.png",
          CLASSIC_CROWD_ZONES, lengthOf(CLASSIC_CROWD_ZONES),
          CLASSIC_SHIRTS, lengthOf(CLASSIC_SHIRTS) },
        { StadiumId::Turia, N_("ESTADIO DEL TURIA"), N_("Gradas naranjas y ambiente mediterráneo."),
          { 238, 110, 40, 255 }, true,
          "sprites/turia_background.png", "sprites/turia_grass.png",
          TURIA_CROWD_ZONES, lengthOf(TURIA_CROWD_ZONES),
          TURIA_SHIRTS, lengthOf(TURIA_SHIRTS) },
      { StadiumId::Lunar, N_("ESTADIO LUNAR"), N_("Poca gravedad: ¡todo flota más tiempo!"),
          { 180, 195, 220, 255 }, true,
          "sprites/moon_background.png", "sprites/moon_ground.png",
          LUNAR_CROWD_ZONES, lengthOf(LUNAR_CROWD_ZONES),
          LUNAR_SUITS, lengthOf(LUNAR_SUITS),
          "sprites/astronaut_base.png", "sprites/astronaut_suit.png",
          "sprites/martian_base.png", "sprites/martian_suit.png",
          88, 6.5f, 9.5f,
          false, nullptr, false,
          GameConfig::MOON_GRAVITY, GameConfig::MOON_JUMP },
        { StadiumId::Polar, N_("ESTADIO POLAR"), N_("Pista de hielo: ¡cuidado, que se patina!"),
          { 120, 210, 245, 255 }, true,
          "sprites/ice_background.png", "sprites/ice_ground.png",
          POLAR_CROWD_ZONES, lengthOf(POLAR_CROWD_ZONES),
          POLAR_SCARVES, lengthOf(POLAR_SCARVES),
          "sprites/penguin_base.png", "sprites/penguin_scarf.png",
          nullptr, nullptr,
          55, 9.0f, 16.0f,
          true },
        { StadiumId::SkyIsland, N_("ISLA CELESTE"), N_("Ruinas flotantes: ¡agárrate cuando tiemblen!"),
          { 72, 222, 196, 255 }, true,
          "sprites/sky_background.png", "sprites/sky_ground.png",
          SKY_CROWD_ZONES, lengthOf(SKY_CROWD_ZONES),
          SKY_LEAVES, lengthOf(SKY_LEAVES),
          "sprites/spirit_base.png", "sprites/spirit_leaf.png",
          nullptr, nullptr,
          70, 11.0f, 20.0f,
          false,
          "sprites/sky_ruins.png", true },
        { StadiumId::NightCity, N_("CIUDAD NOCTURNA"), N_("Un nuevo escenario llegará pronto."),
          { 93, 150, 255, 255 }, false, nullptr, nullptr },
        { StadiumId::TropicalBeach, N_("PLAYA TROPICAL"), N_("Un nuevo escenario llegará pronto."),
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
