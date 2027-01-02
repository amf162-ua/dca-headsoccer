# Head Soccer Clash

Juego arcade de fútbol 1 contra 1 en C++17, con Raylib para los gráficos y EnTT
para las entidades del partido.

## Empezar rápido

```bash
cmake -S . -B build
cmake --build build
./build/bin/head-soccer-clash
```

Las dependencias del sistema y los pasos para Windows y web están en
[COMPILACION.md](./COMPILACION.md). Si solo quieres jugar, descarga el `.deb`, el
instalador `.exe` o el `.zip` de la página de releases.

## Controles

| Acción | Jugador 1 | Jugador 2 |
|---|---|---|
| Moverse | A / D | Flechas izquierda / derecha |
| Saltar | W | Flecha arriba |
| Chutar | Espacio | L |

En el menú, **L** cambia el idioma. **Esc** abre el menú de pausa, **F11** cambia a pantalla completa y **F1** activa el
modo depuración (con **F2** se ve la trayectoria prevista de la pelota).

## Documentación

Cada tema se explica en un único fichero:

| Fichero | Contenido |
|---|---|
| [COMPILACION.md](./COMPILACION.md) | Compilar en Linux, Windows y web, tests e idiomas |
| [EMPAQUETADO.md](./EMPAQUETADO.md) | Generar e instalar el `.deb`, el `.exe` y el `.zip`, y publicar versiones |
| [OPTIMIZACION_COMPILACION.md](./OPTIMIZACION_COMPILACION.md) | Mediciones de `make -jN` y ccache |
| [ARQUITECTURA.md](./ARQUITECTURA.md) | Organización del código y sistema de entidades |
| [GDD.md](./GDD.md) | Diseño del juego |
| [SPRITES_JUGADORES.md](./SPRITES_JUGADORES.md) | Sprites de los jugadores |
| [GESTION_RAMAS.md](./GESTION_RAMAS.md) | Cómo usamos GitHub Flow |
| [BUGTRACKING.md](./BUGTRACKING.md) | Issues y triaje automático |
