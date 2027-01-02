#include <MenuState.hpp>
#include <MainGameState.hpp>
#include <StateMachine.hpp>
#include <ResourcesManager.hpp>
#include <Screen.hpp>
#include <SoundManager.hpp>
#include <Stadium.hpp>
#include <Theme.hpp>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <memory>
#include <I18n.hpp>

namespace
{
    // Los estadios (nombre, descripción, color, disponibilidad y sprites) están en Stadium.cpp
    const int MAP_COUNT = Stadiums::count();
    constexpr float SCREEN_CENTER_X = 540.0f;
    constexpr float FIELD_HEIGHT = 600.0f; // Alto de los fondos hasta el suelo
    constexpr Rectangle START_BUTTON = {390.0f, 558.0f, 300.0f, 58.0f};
    constexpr Rectangle LEFT_BUTTON = {20.0f, 311.0f, 76.0f, 82.0f};
    constexpr Rectangle RIGHT_BUTTON = {984.0f, 311.0f, 76.0f, 82.0f};
    constexpr Rectangle LANGUAGE_BUTTON = {876.0f, 20.0f, 184.0f, 46.0f};

    Rectangle getCardBounds(int mapIndex, float position)
    {
        const float distance = static_cast<float>(mapIndex) - position;
        const float scale = 1.0f - std::min(std::abs(distance) * 0.28f, 0.34f);
        const float width = 420.0f * scale;
        const float height = 278.0f * scale;

        return {
            SCREEN_CENTER_X + distance * 340.0f - width / 2.0f,
            218.0f + (1.0f - scale) * 45.0f,
            width,
            height};
    }

}

MenuState::MenuState()
    : selectedMap(0), carouselPosition(0.0f)
{
}

void MenuState::init()
{
    SoundManager::instance().stopCrowd();
    showLanguageButton = I18n::canChangeLanguage();

    // Cargamos una vez las miniaturas de los estadios que tienen sprites propios
    previewBackgrounds.assign(MAP_COUNT, Texture2D{});
    previewGrass.assign(MAP_COUNT, Texture2D{});
    previewStands.assign(MAP_COUNT, Texture2D{});
    for (int mapIndex = 0; mapIndex < MAP_COUNT; ++mapIndex)
    {
        const StadiumInfo &stadium = Stadiums::at(mapIndex);
        if (stadium.backgroundSprite != nullptr)
        {
            previewBackgrounds[mapIndex] = ResourcesManager::instance().getTexture(stadium.backgroundSprite);
        }
        if (stadium.standSprite != nullptr)
        {
            previewStands[mapIndex] = ResourcesManager::instance().getTexture(stadium.standSprite);
        }
        if (stadium.grassSprite != nullptr)
        {
            previewGrass[mapIndex] = ResourcesManager::instance().getTexture(stadium.grassSprite);
        }
    }
}

void MenuState::drawMapPreview(Rectangle area, int mapIndex) const
{
    const StadiumId id = Stadiums::at(mapIndex).id;

    // Estadios con sprites: la miniatura es el propio fondo del estadio
    if (IsTextureValid(previewBackgrounds[mapIndex]))
    {
        const Texture2D background = previewBackgrounds[mapIndex];
        const float grassHeight = area.height * 0.18f;
        // Recortamos parte del cielo para que la grada se vea más grande en la tarjeta
        const float skyCut = FIELD_HEIGHT * 0.28f;
        const float scaleY = (area.height - grassHeight) / (FIELD_HEIGHT - skyCut);
        // Los fondos más altos que el campo se ven también por debajo del suelo
        const float visibleHeight = std::min(background.height - skyCut, area.height / scaleY);
        DrawTexturePro(background, {0.0f, skyCut, (float)background.width, visibleHeight},
                       {area.x, area.y, area.width, visibleHeight * scaleY},
                       {0.0f, 0.0f}, 0.0f, WHITE);
        if (IsTextureValid(previewStands[mapIndex]))
        {
            const Texture2D stand = previewStands[mapIndex];
            DrawTexturePro(stand, {0.0f, skyCut, (float)stand.width, stand.height - skyCut},
                           {area.x, area.y, area.width, area.height - grassHeight},
                           {0.0f, 0.0f}, 0.0f, WHITE);
        }
        if (IsTextureValid(previewGrass[mapIndex]))
        {
            const Texture2D grass = previewGrass[mapIndex];
            DrawTexturePro(grass, {0.0f, 0.0f, (float)grass.width, (float)grass.height},
                           {area.x, area.y + area.height - grassHeight, area.width, grassHeight},
                           {0.0f, 0.0f}, 0.0f, WHITE);
        }
        return;
    }

    // Estadios que todavía no existen: un dibujo sencillo de cómo serán
    const bool night = id == StadiumId::NightCity;
    const Color skyTop = night ? Color{18, 27, 68, 255} : Color{59, 190, 211, 255};
    const Color skyBottom = night ? Color{63, 54, 117, 255} : Color{255, 217, 134, 255};
    const int x = static_cast<int>(area.x);
    const int y = static_cast<int>(area.y);
    const int width = static_cast<int>(area.width);
    const int height = static_cast<int>(area.height);

    DrawRectangleGradientV(x, y, width, height, skyTop, skyBottom);

    if (night)
    {
        const int buildingWidths[] = {38, 52, 33, 61, 42, 55, 36};
        int buildingX = x + 8;
        for (int i = 0; i < 7; ++i)
        {
            const int buildingHeight = 28 + (i * 19 % 54);
            DrawRectangle(buildingX, y + height - 28 - buildingHeight,
                          buildingWidths[i], buildingHeight, {21, 28, 64, 255});
            DrawRectangle(buildingX + buildingWidths[i] / 2 - 2,
                          y + height - 24 - buildingHeight,
                          4, buildingHeight, Fade(Stadiums::at(mapIndex).accent, 0.75f));
            buildingX += buildingWidths[i] + 8;
        }
        DrawRectangle(x, y + height - 28, width, 28, {45, 54, 90, 255});
        DrawLine(x, y + height - 28, x + width, y + height - 28, Stadiums::at(mapIndex).accent);
    }
    else
    {
        DrawCircle(x + width - 56, y + 40, 23.0f, {255, 229, 139, 255});
        DrawRectangle(x, y + height - 56, width, 56, {54, 184, 202, 255});
        DrawRectangle(x, y + height - 30, width, 30, {237, 195, 110, 255});
        DrawTriangle({static_cast<float>(x + 45), static_cast<float>(y + height - 48)},
                     {static_cast<float>(x + 76), static_cast<float>(y + height - 48)},
                     {static_cast<float>(x + 60), static_cast<float>(y + 85)},
                     {32, 132, 79, 255});
        DrawRectangle(x + 58, y + height - 72, 5, 28, {117, 76, 43, 255});
    }
}

void MenuState::drawMapCard(int mapIndex, float position) const
{
    const StadiumInfo &stadium = Stadiums::at(mapIndex);
    const float distance = static_cast<float>(mapIndex) - position;
    if (std::abs(distance) > 1.15f)
    {
        return;
    }

    const Rectangle card = getCardBounds(mapIndex, position);
    const bool selected = mapIndex == static_cast<int>(std::round(position));
    const float scale = card.width / 420.0f;

    Theme::panel(card, selected ? stadium.accent : Theme::EDGE);

    const Rectangle preview = {
        card.x + 8.0f,
        card.y + 8.0f,
        card.width - 16.0f,
        card.height * 0.62f};
    drawMapPreview(preview, mapIndex);

    const float textY = preview.y + preview.height + 8.0f * scale;
    Theme::text(_(stadium.name), card.x + 18.0f, textY, 38.0f * scale,
                selected ? Theme::TEXT : Theme::TEXT_MUTED);
    Theme::text(stadium.available ? _("DISPONIBLE") : _("PRÓXIMAMENTE"),
                card.x + 18.0f, textY + 42.0f * scale, 26.0f * scale,
                stadium.available ? stadium.accent : Theme::TEXT_MUTED);

    // Las tarjetas de los lados quedan en segundo plano
    if (!selected)
    {
        DrawRectangleRec(card, Fade(Theme::NIGHT, 0.35f));
    }
}

void MenuState::changeLanguage()
{
    I18n::setLanguage(std::strcmp(I18n::language(), "es") == 0 ? "en" : "es");
    SoundManager::instance().play(SoundId::MenuSelect);
}

void MenuState::handleInput()
{
    const int previousMap = selectedMap;

    if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A))
    {
        selectedMap = std::max(0, selectedMap - 1);
    }
    if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D))
    {
        selectedMap = std::min(MAP_COUNT - 1, selectedMap + 1);
    }

    const Vector2 mouse = Screen::mousePosition();
    if (showLanguageButton &&
        (IsKeyPressed(KEY_L) ||
         (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(mouse, LANGUAGE_BUTTON))))
    {
        changeLanguage();
    }

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        if (CheckCollisionPointRec(mouse, LEFT_BUTTON))
        {
            selectedMap = std::max(0, selectedMap - 1);
        }
        else if (CheckCollisionPointRec(mouse, RIGHT_BUTTON))
        {
            selectedMap = std::min(MAP_COUNT - 1, selectedMap + 1);
        }
        else
        {
            for (int mapIndex = 0; mapIndex < MAP_COUNT; ++mapIndex)
            {
                if (std::abs(static_cast<float>(mapIndex) - carouselPosition) <= 1.15f &&
                    CheckCollisionPointRec(mouse, getCardBounds(mapIndex, carouselPosition)))
                {
                    selectedMap = mapIndex;
                    break;
                }
            }

            if (CheckCollisionPointRec(mouse, START_BUTTON) && Stadiums::at(selectedMap).available)
            {
                SoundManager::instance().play(SoundId::MenuSelect);
                this->state_machine->add_state(
                    std::make_unique<MainGameState>(Stadiums::at(selectedMap).id), true);
            }
        }
    }

    // La partida empieza en el estadio seleccionado en el carrusel
    if ((IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) && Stadiums::at(selectedMap).available)
    {
        SoundManager::instance().play(SoundId::MenuSelect);
        this->state_machine->add_state(
            std::make_unique<MainGameState>(Stadiums::at(selectedMap).id), true);
    }

    if (selectedMap != previousMap)
    {
        SoundManager::instance().play(SoundId::MenuMove);
    }
}

void MenuState::update(float deltaTime)
{
    const float easing = 1.0f - std::exp(-10.0f * deltaTime);
    carouselPosition += (static_cast<float>(selectedMap) - carouselPosition) * easing;
}

void MenuState::render()
{
    const StadiumInfo &selected = Stadiums::at(selectedMap);

    Screen::begin();
    DrawRectangleGradientV(0, 0, Screen::WIDTH, Screen::HEIGHT, Theme::PANEL, Theme::PANEL_SOFT);

    for (int y = 30; y < 720; y += 86)
    {
        DrawLine(0, y, 1080, y, Fade(SKYBLUE, 0.07f));
    }

    if (showLanguageButton)
    {
        // El nombre del idioma actual
        Theme::button(LANGUAGE_BUTTON, _("L: ESPAÑOL"), selected.accent, false);
    }

    Theme::textCentered("HEAD SOCCER CLASH", SCREEN_CENTER_X, 36.0f, 92.0f, Theme::TEXT);
    Theme::textCentered(_("SELECCIONA TU CANCHA"), SCREEN_CENTER_X, 136.0f, 40.0f, selected.accent);

    // La tarjeta elegida se dibuja la última, para que quede por encima de las demás
    const int frontMap = static_cast<int>(std::round(carouselPosition));
    for (int mapIndex = 0; mapIndex < MAP_COUNT; ++mapIndex)
    {
        if (mapIndex != frontMap)
        {
            drawMapCard(mapIndex, carouselPosition);
        }
    }
    drawMapCard(frontMap, carouselPosition);

    Theme::panel(LEFT_BUTTON, selectedMap > 0 ? Theme::TEXT : Theme::EDGE, Theme::PANEL_SOFT);
    DrawTriangle({67.0f, 335.0f}, {48.0f, 352.0f}, {67.0f, 369.0f},
                 selectedMap > 0 ? Theme::TEXT : Theme::EDGE);
    const bool hasNext = selectedMap < MAP_COUNT - 1;
    Theme::panel(RIGHT_BUTTON, hasNext ? Theme::TEXT : Theme::EDGE, Theme::PANEL_SOFT);
    DrawTriangle({1013.0f, 335.0f}, {1013.0f, 369.0f}, {1032.0f, 352.0f},
                 hasNext ? Theme::TEXT : Theme::EDGE);

    for (int mapIndex = 0; mapIndex < MAP_COUNT; ++mapIndex)
    {
        const bool current = mapIndex == selectedMap;
        const float dotSize = current ? 12.0f : 8.0f;
        const float dotX = SCREEN_CENTER_X + (mapIndex - (MAP_COUNT - 1) / 2.0f) * 24.0f;
        DrawRectangleRec({dotX - dotSize / 2.0f, 510.0f - dotSize / 2.0f, dotSize, dotSize},
                         current ? selected.accent : Theme::EDGE);
    }

    Theme::textCentered(_(selected.description), SCREEN_CENTER_X, 522.0f, 30.0f, Theme::TEXT);

    if (selected.available)
    {
        Theme::button(START_BUTTON, _("JUGAR"), selected.accent, true);
    }
    else
    {
        Theme::button(START_BUTTON, _("PRÓXIMAMENTE"), Theme::EDGE, false);
    }

    Theme::textCentered(_("FLECHAS / A-D: ELEGIR     ENTER: JUGAR     RATÓN: NAVEGAR"),
                    SCREEN_CENTER_X, 652.0f, 26.0f, Theme::TEXT_MUTED);
    Screen::end();
}
