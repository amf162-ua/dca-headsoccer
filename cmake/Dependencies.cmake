include(FetchContent)

# Desactivar ejemplos, juegos y pruebas internas de Raylib para compilar más rápido
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES    OFF CACHE BOOL "" FORCE)

# Configurar la plataforma de Raylib según el destino
if(EMSCRIPTEN)
    set(PLATFORM "Web" CACHE STRING "" FORCE)
else()
    set(PLATFORM "Desktop" CACHE STRING "" FORCE)
endif()

# Declarar y descargar Raylib desde su repositorio oficial en GitHub
FetchContent_Declare(
    raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG        5.5
    GIT_SHALLOW    TRUE
    EXCLUDE_FROM_ALL
)

# EnTT: entidades, componentes y sistemas del partido. Solo son cabeceras.
# La 3.16 es la última versión que funciona con C++17 (la 4 pide C++20).
FetchContent_Declare(
    EnTT
    GIT_REPOSITORY https://github.com/skypjack/entt.git
    GIT_TAG        v3.16.0
    GIT_SHALLOW    TRUE
)

FetchContent_MakeAvailable(raylib EnTT)
