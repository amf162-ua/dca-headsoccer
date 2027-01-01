#include "LunarStand.hpp"

extern "C" {
    #include <raylib.h>
}

void LunarStand::render()
{
    // Paleta integrada con los grises azulados y paneles de moon_background.png
    const Color hullDark    = { 28, 34, 48, 255 };
    const Color hullMid     = { 46, 55, 74, 255 };
    const Color hullLight   = { 78, 92, 118, 255 };
    const Color hullTrim    = { 125, 145, 178, 255 };
    const Color domeGlass   = { 70, 165, 235, 32 };
    const Color domeFrame   = { 105, 195, 255, 140 };
    const Color neonCyan    = { 80, 220, 255, 220 };
    const Color stepLight   = { 255, 200, 90, 180 };

    // 1. Cúpula presurizada trasera (techo transparente de la grada espacial)
    DrawRectangle(250, 326, 580, 24, domeGlass);
    DrawLine(250, 326, 830, 326, domeFrame);
    DrawLine(220, 350, 250, 326, domeFrame);
    DrawLine(860, 350, 830, 326, domeFrame);
    // Nervios estructurales de la cúpula
    for (int ribX = 330; ribX <= 750; ribX += 105)
    {
        DrawLine(ribX, 326, ribX, 350, domeFrame);
    }

    // 2. Torres laterales de iluminación y antenas con balizas parpadeantes
    const int towersX[2] = { 92, 968 };
    const bool blink = (static_cast<int>(GetTime() * 2.5) % 2) == 0;
    for (int i = 0; i < 2; ++i)
    {
        int tx = towersX[i];
        // Mástil metálico
        DrawRectangle(tx, 340, 20, 196, hullDark);
        DrawRectangleLines(tx, 340, 20, 196, hullLight);
        // Antena superior
        DrawLine(tx + 10, 314, tx + 10, 340, hullTrim);
        DrawCircle(tx + 10, 312, 4.0f, blink ? RED : MAROON);
        if (blink)
        {
            DrawCircle(tx + 10, 312, 8.0f, Fade(RED, 0.3f));
        }
        // Foco del estadio apuntando al campo
        DrawRectangle(tx + 3, 346, 14, 10, hullTrim);
        DrawRectangle(tx + 5, 348, 10, 6, { 220, 245, 255, 255 });
    }

    // 3. Cuatro niveles escalonados de grada con bisel superior iluminado
    const struct Tier { int x, y, w, h; } tiers[4] = {
        { 215, 350, 650, 40 },
        { 170, 390, 740, 40 },
        { 130, 430, 820, 40 },
        { 98,  470, 884, 46 }
    };

    for (int t = 0; t < 4; ++t)
    {
        const Tier& tr = tiers[t];
        Color body = (t % 2 == 0) ? hullDark : hullMid;
        DrawRectangle(tr.x, tr.y, tr.w, tr.h, body);
        // Borde superior iluminado (efecto 3D pixel-art)
        DrawRectangle(tr.x, tr.y, tr.w, 3, hullTrim);
        // Paneles verticales decorativos
        for (int px = tr.x + 40; px < tr.x + tr.w - 30; px += 70)
        {
            DrawLine(px, tr.y + 4, px, tr.y + tr.h - 2, hullLight);
        }
        // Barandilla de energía cian en el frente de cada nivel
        DrawLine(tr.x, tr.y + tr.h - 10, tr.x + tr.w, tr.y + tr.h - 10, neonCyan);
    }

    // 4. Pasillo central de escaleras (separa Ala Izquierda y Ala Derecha)
    DrawRectangle(522, 350, 36, 166, { 22, 26, 36, 255 });
    DrawLine(522, 350, 522, 516, hullTrim);
    DrawLine(558, 350, 558, 516, hullTrim);
    for (int sy = 358; sy < 512; sy += 10)
    {
        DrawRectangle(525, sy, 30, 3, hullLight);
        // Luces guía en los bordes de los escalones
        DrawPixel(524, sy, stepLight);
        DrawPixel(555, sy, stepLight);
    }

    // 5. Zócalo inferior estilo módulo lunar (a juego con el borde inferior de moon_background.png)
    DrawRectangle(92, 516, 896, 18, hullMid);
    DrawRectangleLines(92, 516, 896, 18, hullTrim);
    for (int bx = 120; bx <= 920; bx += 100)
    {
        DrawRectangle(bx, 522, 48, 6, hullDark);
        DrawLine(bx + 6, 525, bx + 42, 525, neonCyan);
    }
}
