#pragma once

#include "Crowd.hpp"
#include "SkyIsland.hpp"
#include "Stadium.hpp"

// Parte visual del estadio: fondo, césped, gradas y público.
class StadiumView
{
    public:
        void init(const StadiumInfo& info);
        void update(float deltaTime, bool celebrating);

        // De atrás hacia delante. El campo se mueve con los temblores; el fondo y el frente, no.
        void renderBackground() const;
        void renderField(float quake) const; // quake: intensidad del temblor, de 0 a 1
        void renderForeground() const;       // Por delante de los jugadores

    private:
        StadiumId id = StadiumId::Classic;
        Texture2D background{}; // Vacías si el estadio no tiene sprites
        Texture2D grass{};
        Texture2D stand{};
        Crowd crowd;
        SkyIsland skyIsland;
};
