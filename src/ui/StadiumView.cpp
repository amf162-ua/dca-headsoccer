#include "StadiumView.hpp"

#include "LunarStand.hpp"
#include "ResourcesManager.hpp"
#include "Screen.hpp"
#include "physics/PhysicsGeometry.hpp"

namespace
{
    void drawStretched(const Texture2D& texture, Rectangle destination)
    {
        DrawTexturePro(texture, { 0.0f, 0.0f, (float)texture.width, (float)texture.height },
                       destination, { 0.0f, 0.0f }, 0.0f, WHITE);
    }
}

void StadiumView::init(const StadiumInfo& info)
{
    id = info.id;
    if (info.backgroundSprite != nullptr)
    {
        background = ResourcesManager::instance().getTexture(info.backgroundSprite);
    }
    if (info.grassSprite != nullptr)
    {
        grass = ResourcesManager::instance().getTexture(info.grassSprite);
    }
    crowd.init(info.crowdZones, info.crowdZoneCount, info.crowdShirts, info.crowdShirtCount,
               info.crowdBaseSprite, info.crowdShirtSprite,
               info.crowdAltBaseSprite, info.crowdAltShirtSprite,
               info.crowdOccupancy, info.crowdMinGap, info.crowdMaxGap);
}

void StadiumView::update(float deltaTime, bool celebrating)
{
    crowd.update(deltaTime, celebrating);
}

// Si el estadio no tiene sprites se usa un dibujo sencillo: fondo claro y suelo verde liso
void StadiumView::render() const
{
    using PhysicsGeometry::fieldWidth;
    using PhysicsGeometry::groundY;

    ClearBackground(RAYWHITE);
    if (IsTextureValid(background))
    {
        drawStretched(background, { 0.0f, 0.0f, fieldWidth, groundY });
    }

    if (IsTextureValid(grass))
    {
        drawStretched(grass, { 0.0f, groundY, fieldWidth, Screen::HEIGHT - groundY });
    }
    else
    {
        DrawRectangle(0, (int)groundY, (int)fieldWidth, 120, GREEN);
        DrawLine(0, (int)groundY, (int)fieldWidth, (int)groundY, DARKGREEN);
    }

    if (id == StadiumId::Lunar)
    {
        LunarStand::render();
    }
    crowd.render();
}
