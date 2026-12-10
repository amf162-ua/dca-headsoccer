#pragma once

#include "PowerUp.hpp"
#include "physics/body.hpp"

/*
    Segunda pelota del power-up Multibalón. Aparece al recogerlo, dura lo que dura
    el efecto y desaparece; la pelota original no cambia.
*/
class MultiBall
{
    public:
        void update(const PowerUp& powerUp); // Crea o quita la pelota extra según el power-up
        void reset();                        // La quita (saque de centro)

        bool isActive() const;
        Body& getBall();

    private:
        void spawn(int owner);

        bool active = false;
        Body ball;
};
