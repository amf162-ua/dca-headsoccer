#include "GameConfig.hpp"
#include "PowerUp.hpp"
#include "ecs/MatchEntities.hpp"
#include "systems/AnimationSystem.hpp"
#include "systems/PlayerSystem.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
#include <set>
#include <vector>

// Pruebas de la animación de los jugadores. No abren ventana.
const float FRAME = 1.0f / 60.0f;

entt::entity player(const entt::registry& registry, int number)
{
    return MatchEntities::players(registry)[number - 1];
}

// Un fotograma de partido, en el mismo orden que MainGameState. Devuelve el sprite del jugador.
int step(entt::registry& registry, int number, PlayerIntent intent)
{
    registry.get<PlayerIntent>(player(registry, number)) = intent;
    PlayerSystem::applyIntents(registry, FRAME);
    AnimationSystem::update(registry, FRAME);
    PlayerSystem::move(registry, FRAME);
    return registry.get<PlayerAnimation>(player(registry, number)).frame;
}

bool isRun(int frame)
{
    return frame >= AnimationSystem::RUN_START && frame < AnimationSystem::RUN_START + AnimationSystem::RUN_FRAMES;
}

void testIdleMoves()
{
    entt::registry registry;
    MatchEntities::create(registry);
    std::set<int> frames;
    for (int i = 0; i < 90; ++i)
    {
        frames.insert(step(registry, 1, {}));
    }
    assert(frames == std::set<int>({ 0, 1, 2, 3 }));
}

void testRunUsesEveryFrameAndReverses()
{
    for (const int direction : { 1, -1 })
    {
        entt::registry registry;
        MatchEntities::create(registry);
        registry.get<Body>(player(registry, 1)).getPosition().x = 400.0f;
        std::vector<int> frames;
        for (int i = 0; i < 40; ++i)
        {
            const int frame = step(registry, 1, { direction, false, false });
            assert(isRun(frame));
            if (frames.empty() || frames.back() != frame)
            {
                frames.push_back(frame);
            }
        }
        assert(std::set<int>(frames.begin(), frames.end()).size() == 8);
        // El Jugador 1 mira a la derecha: hacia la izquierda los fotogramas van al revés
        for (std::size_t i = 1; i < frames.size(); ++i)
        {
            assert((frames[i] - frames[i - 1] + 8) % 8 == (direction == 1 ? 1 : 7));
        }
        assert(!isRun(step(registry, 1, {}))); // Al soltar la tecla se para
    }
}

void testJump()
{
    entt::registry registry;
    MatchEntities::create(registry);
    assert(step(registry, 1, { 0, true, false }) == AnimationSystem::JUMP_UP);
    int last = AnimationSystem::JUMP_UP;
    while (!registry.get<Player>(player(registry, 1)).grounded)
    {
        last = step(registry, 1, { 1, false, false });
    }
    assert(last == AnimationSystem::JUMP_DOWN);
    assert(isRun(step(registry, 1, { 1, false, false })));
}

void testKickFinishesAfterHittingTheBall()
{
    entt::registry registry;
    MatchEntities::create(registry);
    std::set<int> frames = { step(registry, 1, { 0, false, true }) };
    registry.get<Kick>(player(registry, 1)).timer = 0.0f; // Como si hubiera tocado la pelota
    for (int i = 0; i < 30; ++i)
    {
        frames.insert(step(registry, 1, {}));
    }
    for (int i = 0; i < 4; ++i)
    {
        assert(frames.count(AnimationSystem::KICK_START + i) == 1);
    }
    assert(step(registry, 1, {}) < AnimationSystem::IDLE_FRAMES);
}

void testFrozenPlayerStaysStill()
{
    entt::registry registry;
    MatchEntities::create(registry);
    PowerUp& powerUp = registry.ctx().get<PowerUp>();
    powerUp.setType(PowerUpType::FreezeOpponent);
    Body collector = registry.get<Body>(player(registry, 2));
    collector.setPosition(powerUp.getPosition().x, powerUp.getPosition().y);
    assert(powerUp.tryCollect(collector, 2));
    const int before = registry.get<PlayerAnimation>(player(registry, 1)).frame;
    for (int i = 0; i < 60; ++i)
    {
        assert(step(registry, 1, { 1, true, true }) == before);
    }
}

void testFeetStayOnTheGround()
{
    entt::registry registry;
    MatchEntities::create(registry);
    const Rectangle drawn = AnimationSystem::destination(registry.get<Body>(player(registry, 1)));
    assert(std::fabs(drawn.y + drawn.height - PhysicsGeometry::groundY) < 0.01f);
    assert(drawn.width == AnimationSystem::FRAME_WIDTH);
}

int main()
{
    testIdleMoves();
    testRunUsesEveryFrameAndReverses();
    testJump();
    testKickFinishesAfterHittingTheBall();
    testFrozenPlayerStaysStill();
    testFeetStayOnTheGround();
    std::cout << "Pruebas de la animación superadas." << std::endl;
    return 0;
}
