#include "SkyIsland.hpp"

#include <algorithm>
#include <cmath>

#include "ResourcesManager.hpp"
#include "Screen.hpp"
#include "physics/PhysicsGeometry.hpp"

namespace
{
    constexpr float FIELD_CENTER_X = PhysicsGeometry::fieldWidth / 2.0f;

    constexpr Color RUNE_COLOR = { 96, 255, 226, 255 };
    constexpr Color HAZE = { 205, 222, 240, 255 }; // Lo lejano se ve más azulado

    struct MovingCloud { int shape; float x, y, speed, scale; };
    constexpr MovingCloud BACK_CLOUDS[] = {
        { 0, 60.0f, 168.0f, 9.0f, 1.0f },   { 1, 470.0f, 118.0f, 7.0f, 0.8f },
        { 1, 860.0f, 190.0f, 11.0f, 1.0f }, { 0, 1130.0f, 92.0f, 6.0f, 0.7f },
        { 0, 700.0f, 262.0f, 14.0f, 1.2f }
    };
    constexpr MovingCloud FRONT_CLOUDS[] = {
        { 0, 0.0f, 668.0f, 26.0f, 1.3f },   { 1, 420.0f, 682.0f, 34.0f, 1.5f },
        { 0, 800.0f, 672.0f, 30.0f, 1.2f }, { 1, 1150.0f, 678.0f, 28.0f, 1.4f }
    };

    // Recorre la pantalla y vuelve a entrar por el otro lado
    float wrap(float x, float margin)
    {
        const float length = Screen::WIDTH + 2.0f * margin;
        const float position = std::fmod(x + margin, length);
        return (position < 0.0f ? position + length : position) - margin;
    }

    // Número fijo entre 0 y 1 para cada partícula: así no hay que guardar su estado
    float seed(int index, int salt)
    {
        const float value = std::sin(index * 12.9898f + salt * 78.233f) * 43758.547f;
        return value - std::floor(value);
    }

    void drawFrame(const Texture2D& sheet, int frame, int frameCount, Vector2 position)
    {
        const float width = (float)sheet.width / frameCount;
        DrawTextureRec(sheet, { frame * width, 0.0f, width, (float)sheet.height }, position, WHITE);
    }

    // Piedras que se desprenden de la isla y polvo sobre la hierba
    void renderDebris(float time, float quake)
    {
        const int pebbles = static_cast<int>(30 * quake);
        for (int i = 0; i < pebbles; ++i)
        {
            const float fall = std::fmod(time * (0.9f + 0.6f * seed(i, 1)) + seed(i, 2), 1.0f);
            const float x = 30.0f + seed(i, 3) * 1020.0f;
            const float distance = std::fabs(x - FIELD_CENTER_X) / FIELD_CENTER_X;
            const float top = 700.0f - 55.0f * distance * distance;
            const float size = 4.0f + 2.0f * std::floor(seed(i, 4) * 3.0f);
            DrawRectangleV({ std::floor(x), std::floor(top + 110.0f * fall * fall) }, { size, size },
                           (i % 2 == 0) ? Color{ 104, 84, 80, 255 } : Color{ 150, 124, 102, 255 });
        }

        const int dust = static_cast<int>(22 * quake);
        for (int i = 0; i < dust; ++i)
        {
            const float rise = std::fmod(time * 1.4f + seed(i, 5), 1.0f);
            DrawRectangleV({ std::floor(20.0f + seed(i, 6) * 1040.0f), std::floor(596.0f - 26.0f * rise) },
                           { 6.0f, 6.0f }, Fade({ 236, 222, 190, 255 }, 0.6f * (1.0f - rise)));
        }
    }
}

void SkyIsland::init()
{
    ResourcesManager& resources = ResourcesManager::instance();
    clouds = resources.getTexture("sprites/sky_clouds.png");
    islet = resources.getTexture("sprites/sky_islet.png");
    bird = resources.getTexture("sprites/sky_bird.png");
    crystal = resources.getTexture("sprites/sky_crystal.png");
    flag = resources.getTexture("sprites/sky_flag.png");
    runes = resources.getTexture("sprites/sky_runes.png");
    waterfall = resources.getTexture("sprites/sky_waterfall.png");
    time = 0.0f;
}

void SkyIsland::update(float deltaTime)
{
    time += deltaTime;
}

void SkyIsland::drawCloud(int shape, float x, float y, float scale, Color tint) const
{
    const float width = clouds.width / 2.0f;
    DrawTexturePro(clouds, { shape * width, 0.0f, width, (float)clouds.height },
                   { std::floor(x), y, width * scale, clouds.height * scale }, { 0.0f, 0.0f }, 0.0f, tint);
}

void SkyIsland::drawIslet(float x, float y, float scale, float phase) const
{
    const float floating = std::round(6.0f * std::sin(time * 0.7f + phase));
    DrawTexturePro(islet, { 0.0f, 0.0f, (float)islet.width, (float)islet.height },
                   { x, y + floating, islet.width * scale, islet.height * scale },
                   { 0.0f, 0.0f }, 0.0f, HAZE);
}

void SkyIsland::renderSky() const
{
    for (const MovingCloud& cloud : BACK_CLOUDS)
    {
        drawCloud(cloud.shape, wrap(cloud.x + cloud.speed * time, 300.0f), cloud.y, cloud.scale, Fade(WHITE, 0.85f));
    }

    drawIslet(236.0f, 268.0f, 0.75f, 0.0f);
    drawIslet(792.0f, 226.0f, 1.0f, 2.1f);

    // Bandada: cada pájaro aletea a su ritmo
    for (int i = 0; i < 5; ++i)
    {
        const float x = wrap(-120.0f + 48.0f * time - 44.0f * i, 260.0f);
        const float y = 214.0f + 20.0f * std::abs(i - 2) + 8.0f * std::sin(time * 1.1f + i);
        const int frame = static_cast<int>(time * 7.0f + i * 1.7f) % 4;
        drawFrame(bird, frame, 4, { std::floor(x), std::floor(y) });
    }
}

void SkyIsland::renderRuins() const
{
    const int flagFrame = static_cast<int>(time * 7.0f) % 4;
    drawFrame(flag, flagFrame, 4, { 134.0f, 244.0f });
    drawFrame(flag, (flagFrame + 2) % 4, 4, { 950.0f, 244.0f });

    // Cristal que gira y flota dentro del anillo
    const float y = std::round(336.0f + 6.0f * std::sin(time * 1.8f));
    const float glow = 0.5f + 0.5f * std::sin(time * 2.4f);
    DrawCircleV({ FIELD_CENTER_X, y }, 46.0f + 4.0f * glow, Fade(RUNE_COLOR, 0.10f + 0.06f * glow));
    DrawCircleV({ FIELD_CENTER_X, y }, 32.0f + 3.0f * glow, Fade(RUNE_COLOR, 0.16f + 0.08f * glow));
    drawFrame(crystal, static_cast<int>(time * 8.0f) % 6, 6, { FIELD_CENTER_X - 16.0f, y - 24.0f });
}

void SkyIsland::renderGround(float quake) const
{
    const int waterFrame = static_cast<int>(time * 10.0f) % 4;
    drawFrame(waterfall, waterFrame, 4, { 184.0f, PhysicsGeometry::groundY + 34.0f });
    drawFrame(waterfall, (waterFrame + 1) % 4, 4, { 872.0f, PhysicsGeometry::groundY + 34.0f });

    // Las runas laten despacio y se encienden del todo con el temblor
    const float pulse = 0.35f + 0.25f * std::sin(time * 1.6f);
    DrawTextureV(runes, { 0.0f, PhysicsGeometry::groundY }, Fade(RUNE_COLOR, std::max(pulse, std::min(quake * 3.0f, 1.0f))));

    if (quake > 0.0f)
    {
        renderDebris(time, quake);
    }
}

void SkyIsland::renderForeground() const
{
    for (const MovingCloud& cloud : FRONT_CLOUDS)
    {
        drawCloud(cloud.shape, wrap(cloud.x + cloud.speed * time, 360.0f), cloud.y, cloud.scale, Fade(WHITE, 0.9f));
    }

    // Pétalos que arrastra el viento
    for (int i = 0; i < 14; ++i)
    {
        const float x = wrap(seed(i, 7) * 1080.0f + time * (30.0f + 25.0f * seed(i, 8)), 20.0f);
        const float y = 190.0f + seed(i, 9) * 380.0f + 16.0f * std::sin(time * 1.3f + i);
        DrawRectangleV({ std::floor(x), std::floor(y) }, { 4.0f, 4.0f },
                       Fade((i % 3 == 0) ? Color{ 255, 240, 190, 255 } : Color{ 250, 176, 196, 255 }, 0.75f));
    }
}
