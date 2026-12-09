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
    const char* backgroundSprite; // Fondo 1080x600 (nullptr = fondo liso clásico)
    const char* grassSprite;      // Césped 1080x120 (nullptr = césped liso clásico)

    // Público animado (opcional): zonas de grada en coordenadas de pantalla
    // y colores de camiseta. Si no se indican, el estadio no tiene público.
    const Rectangle* crowdZones = nullptr;
    int crowdZoneCount = 0;
    const Color* crowdShirts = nullptr;
    int crowdShirtCount = 0;

    // Sprites del público (por defecto, personas). Cambiandolos se puede poner otro público, como los pingüinos del Polar.
    const char* crowdBaseSprite = "sprites/crowd_base.png";   // Cuerpo, 4 fotogramas de 10x15
    const char* crowdShirtSprite = "sprites/crowd_shirt.png"; // Capa blanca que se tiñe con crowdShirts

    bool icyGround = false; // Suelo de HIELO: los jugadores aceleran poco a poco y patinan al soltar la tecla
    bool darkSky = false;   // Cielo oscuro: el marcador y el tiempo se pintan claros para que se lean
};

namespace Stadiums
{
    int count();
    const StadiumInfo& at(int index);  // Por posición en el carrusel
    const StadiumInfo& get(StadiumId id);
}
