# Sprites de los jugadores

Los dos sprites son PNG de 50 x 80 pixeles con fondo transparente, dibujados
para el proyecto:

- `assets/sprites/player_1.png`: jugador rojo mirando a la derecha.
- `assets/sprites/player_2.png`: jugador azul mirando a la izquierda.

`ResourcesManager::instance().getPlayerTexture` elige la imagen de cada jugador y utiliza
la misma caché de texturas que los estadios y las porterias.

`MatchEntities::loadSprites` carga los sprites al iniciar la partida y `RenderSystem` los
dibuja sobre el rectangulo del cuerpo. Se liberan al cerrar el juego con
`ResourcesManager::instance().unloadAll()`. Las cajas de colision, los controles
y el pie de la patada mantienen su funcionamiento. F1 permite ver las cajas.

## Probar la carga

```bash
ctest --test-dir build -R ResourcesManagerTest --output-on-failure
```

La prueba necesita una sesion grafica: abre una ventana oculta, carga ambos sprites y
comprueba sus dimensiones, su transparencia y el rechazo de un numero de jugador invalido.
