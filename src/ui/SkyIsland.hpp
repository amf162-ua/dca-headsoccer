#pragma once

extern "C" {
    #include <raylib.h>
}

// Animaciones de la Isla Celeste: nubes, islotes, pájaros, banderas, cristal, cascadas y runas.
class SkyIsland
{
    public:
        void init();
        void update(float deltaTime);

        void renderSky() const;                    // Detrás de la isla: no tiembla con ella
        void renderRuins() const;                  // Banderas y cristal
        void renderGround(float quake) const;      // Cascadas, runas y piedras que caen
        void renderForeground() const;             // Nubes y pétalos por delante

    private:
        Texture2D clouds{};
        Texture2D islet{};
        Texture2D bird{};
        Texture2D crystal{};
        Texture2D flag{};
        Texture2D runes{};
        Texture2D waterfall{};
        float time = 0.0f; // Se para con el juego en pausa

        void drawCloud(int shape, float x, float y, float scale, Color tint) const;
        void drawIslet(float x, float y, float scale, float phase) const;
};
