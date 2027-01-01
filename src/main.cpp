#include <StateMachine.hpp>
#include <MenuState.hpp>
#include <ResourcesManager.hpp>
#include <I18n.hpp>
#include <Screen.hpp>
#include <SoundManager.hpp>
#include <memory>
#include <chrono>
extern "C" {
    #include <raylib.h>
}

int main()
{ 
    float delta_time = 0.0f;
    I18n::init();

#ifndef __EMSCRIPTEN__
    SetConfigFlags(FLAG_WINDOW_RESIZABLE); // En la web el tamaño lo decide la página
#endif
    InitWindow(Screen::WIDTH, Screen::HEIGHT, "Head Soccer");
    SetWindowMinSize(Screen::WIDTH / 2, Screen::HEIGHT / 2);
    SetTargetFPS(60);
    // Esc se usa para pausar el partido, así que no debe cerrar el juego.
    // La ventana se sigue cerrando con la X (WindowShouldClose).
    SetExitKey(KEY_NULL);
    SoundManager::instance().init();

    {
        StateMachine state_machine = StateMachine();
        state_machine.add_state(std::make_unique<MenuState>(), false);
        state_machine.handle_state_changes(delta_time);

        while (!state_machine.is_game_ending() && !WindowShouldClose())
        {
            delta_time = GetFrameTime();
            state_machine.handle_state_changes(delta_time);
            Screen::updateFullscreen();
            SoundManager::instance().update();
            state_machine.getCurrentState()->handleInput();
            state_machine.getCurrentState()->update(delta_time);
            state_machine.getCurrentState()->render();
        }
    }

    // Liberamos todas las texturas y fuentes de la caché mientras la ventana sigue abierta
    SoundManager::instance().shutdown();
    ResourcesManager::instance().unloadAll();
    CloseWindow();
    return 0;
}