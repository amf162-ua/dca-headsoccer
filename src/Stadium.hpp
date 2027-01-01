#pragma once

extern "C" {
    #include <raylib.h>
}

// Identificador de cada estadio (cancha) que se puede elegir en el menú.
enum class StadiumId
{
    Classic,
    Turia,
    Lunar,
    Polar,
    SkyIsland,
    NightCity,
    TropicalBeach
};

// Datos de un estadio. Para añadir uno nuevo basta con añadir su StadiumId
// y una entrada en la lista de Stadium.cpp con sus sprites.
struct StadiumInfo
{
    StadiumId id;
    const char* name;
    const char* description;
    Color accent;
    bool available;
    const char* backgroundSprite; // Fondo 1080x600, o 1080x720 si se ve por debajo del suelo (nullptr = fondo liso)
    const char* grassSprite;      // Césped 1080x120 (nullptr = césped liso)

    // Público animado (opcional): zonas de grada en coordenadas de pantalla
    // y colores de camiseta. Si no se indican, el estadio no tiene público.
    const Rectangle* crowdZones = nullptr;
    int crowdZoneCount = 0;
    const Color* crowdShirts = nullptr;
    int crowdShirtCount = 0;

// Sprites del público (por defecto, personas).
    const char* crowdBaseSprite = "sprites/crowd_base.png";
    const char* crowdShirtSprite = "sprites/crowd_shirt.png";

    // Segundo tipo opcional de espectador (astronautas + marcianos)
    const char* crowdAltBaseSprite = nullptr;
    const char* crowdAltShirtSprite = nullptr;

    // Densidad de público
    int crowdOccupancy = 55;
    float crowdMinGap = 9.0f;
    float crowdMaxGap = 16.0f;

    bool icyGround = false;

    // Isla flotante: gradas que se mueven con el suelo (1080x600) y temblores
    const char* standSprite = nullptr;
    bool quakes = false;

    // Gravedad e impulso del salto respecto a los normales
    float gravityScale = 1.0f;
    float jumpScale = 1.0f;
};

namespace Stadiums
{
    int count();
    const StadiumInfo& at(int index);  // Por posición en el carrusel
    const StadiumInfo& get(StadiumId id);
}
