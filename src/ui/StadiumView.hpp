#pragma once

#include "Crowd.hpp"
#include "Stadium.hpp"

// Parte visual del estadio: fondo, césped, gradas y público.
class StadiumView
{
    public:
        void init(const StadiumInfo& info);
        void update(float deltaTime, bool celebrating);
        void render() const;

    private:
        StadiumId id = StadiumId::Classic;
        Texture2D background{}; // Vacías si el estadio no tiene sprites
        Texture2D grass{};
        Crowd crowd;
};
