#pragma once

extern "C" {
    #include <raylib.h>
}

// Menú de pausa (Esc): continuar o que abandone uno de los jugadores.
class PauseMenu
{
    public:
        enum Option { CONTINUE = 0, FORFEIT_P1, FORFEIT_P2, OPTION_COUNT, NONE = -1 };

        void open();
        void close();
        bool isOpen() const { return opened; }

        // Teclado (flechas o W/S + Enter/Espacio) o ratón. Devuelve la opción aceptada, o NONE.
        Option handleInput();
        void render(Color accent) const;

    private:
        void setOpened(bool value); // Para o reanuda también el sonido del público

        bool opened = false;
        int selection = CONTINUE;
};
