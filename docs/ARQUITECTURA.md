# Organización del código

| Carpeta | Contenido |
|---|---|
| `src/` | Pantallas (`MenuState`, `MainGameState`, `GameOverState`), reglas, power-ups y gestores de recursos y sonido |
| `src/ecs/` | Componentes y creación de las entidades del partido |
| `src/systems/` | Sistemas: la lógica y el dibujo de esas entidades |
| `src/ui/` | Marcador, menú de pausa y estadio |
| `src/engine/` | Máquina de estados, físicas y dibujo de depuración |
| `tests/` | Pruebas, que se ejecutan con CTest |

## Entidades, componentes y sistemas

El partido usa [EnTT](https://github.com/skypjack/entt). Una **entidad** es solo un
identificador, los **componentes** guardan sus datos y los **sistemas** son funciones que
recorren las entidades que tienen ciertos componentes. Usamos la versión 3.16 porque la 4
necesita C++20 y el proyecto es C++17.

| Entidad | Componentes |
|---|---|
| Jugador (2) | `Player`, `Body`, `Controls`, `PlayerIntent`, `Kick`, `Sprite` |
| Pelota (1, o 2 con Multibalón) | `Ball`, `Body` y, en la original, `Sprite` |
| Portería (2) | `Goal`, `Body` (el larguero), `GoalSprites` |

El power-up y el tipo de suelo son únicos en el partido, así que se guardan en el contexto
del registro (`registry.ctx()`).

| Sistema | Qué hace |
|---|---|
| `PlayerSystem` | Teclado, movimiento, saltos, choques entre jugadores y Cabeza gigante |
| `BallSystem` | Movimiento, rebotes, goles, patadas y Multibalón |
| `RenderSystem` | Dibuja porterías, power-up, jugadores y pelotas |
| `DebugSystem` | Cajas de colisión y trayectoria prevista (F1 y F2) |

`MainGameState` guarda el registro y decide el orden. En cada fotograma,
`MainGameState::simulate` hace lo siguiente:

1. Mueve a los jugadores y resuelve sus choques.
2. Comprueba si alguien recoge el power-up y actualiza sus efectos.
3. Mueve las pelotas y resuelve sus rebotes. Si la isla tiembla, las del suelo saltan.
4. Comprueba si hay gol. Si lo hay, el fotograma acaba aquí.
5. Resuelve los choques y las patadas de los jugadores a las pelotas.

Las velocidades, tamaños y coeficientes de rebote están en `src/GameConfig.hpp`.

## Añadir cosas

- **Un power-up**: los pasos están en `src/PowerUp.hpp`.
- **Un estadio**: una entrada nueva en `src/Stadium.cpp`. Si tiene animaciones propias, van en
  `src/ui/` y las llama `StadiumView`, como `SkyIsland`. Los temblores se activan con `quakes`
  y se ajustan con los valores `QUAKE_*` de `src/GameConfig.hpp`.
- **Un comportamiento de las entidades**: un componente en `src/ecs/Components.hpp` con sus
  datos y una función en el sistema que corresponda, llamada desde `simulate`.
