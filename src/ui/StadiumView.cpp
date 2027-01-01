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
    if (info.standSprite != nullptr)
    {
        stand = ResourcesManager::instance().getTexture(info.standSprite);
    }
    if (id == StadiumId::SkyIsland)
    {
        skyIsland.init();
    }
    crowd.init(info.crowdZones, info.crowdZoneCount, info.crowdShirts, info.crowdShirtCount,
               info.crowdBaseSprite, info.crowdShirtSprite,
               info.crowdAltBaseSprite, info.crowdAltShirtSprite,
               info.crowdOccupancy, info.crowdMinGap, info.crowdMaxGap);
}

void StadiumView::update(float deltaTime, bool celebrating)
{
    crowd.update(deltaTime, celebrating);
    skyIsland.update(deltaTime);
}

// Si el estadio no tiene sprites se usa un dibujo sencillo: fondo claro y suelo verde liso
void StadiumView::renderBackground() const
{
    ClearBackground(RAYWHITE);
    if (IsTextureValid(background))
    {
        drawStretched(background, { 0.0f, 0.0f, PhysicsGeometry::fieldWidth, (float)background.height });
    }
    if (id == StadiumId::SkyIsland)
    {
        skyIsland.renderSky();
    }
}

void StadiumView::renderField(float quake) const
{
    using PhysicsGeometry::fieldWidth;
    using PhysicsGeometry::groundY;

    if (IsTextureValid(stand))
    {
        DrawTexture(stand, 0, 0, WHITE);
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
    if (id == StadiumId::SkyIsland)
    {
        skyIsland.renderRuins();
        skyIsland.renderGround(quake);
    }
    crowd.render();
}

void StadiumView::renderForeground() const
{
    if (id == StadiumId::SkyIsland)
    {
        skyIsland.renderForeground();
    }
}
