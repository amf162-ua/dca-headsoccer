# Sprites de los jugadores

Los sprites son PNG con fondo transparente, dibujados para el proyecto. El Jugador 1 mira a
la derecha y el 2 a la izquierda:

- `assets/sprites/player_1_sheet.png` y `player_2_sheet.png`: los fotogramas del partido.
- `assets/sprites/player_1.png` y `player_2.png`: retrato de 50 x 80 para el final del partido.

Cada hoja es una fila de 18 fotogramas de 122 x 96 pixeles. El cuerpo ocupa 50 x 80, centrado
y apoyado abajo; el resto es espacio para la pierna y los brazos.

| Fotogramas | Movimiento |
|---|---|
| 0-3 | Reposo: respira y parpadea |
| 4-11 | Carrera. Avanza con la distancia recorrida y, hacia atras, va al reves |
| 12-13 | Salto: subida y caida |
| 14-17 | Patada: impulso, golpe, final y recogida |

`AnimationSystem` elige el fotograma. `ResourcesManager::getPlayerSheet` carga la hoja y
`getPlayerTexture` el retrato, con la misma caché que el resto de texturas.

`MatchEntities::loadSprites` carga los sprites al iniciar la partida y `RenderSystem` los
dibuja alrededor del rectangulo del cuerpo. Se liberan al cerrar el juego con
`ResourcesManager::instance().unloadAll()`. Las cajas de colision, los controles
y el pie de la patada mantienen su funcionamiento. F1 permite ver las cajas.

## Probar la carga

```bash
ctest --test-dir build -R ResourcesManagerTest --output-on-failure
```

La prueba necesita una sesion grafica: abre una ventana oculta, carga los sprites y
comprueba sus dimensiones, su transparencia y el rechazo de un numero de jugador invalido.
