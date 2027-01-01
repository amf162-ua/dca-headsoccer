# Crear el paquete Debian

El paquete se genera con el empaquetado Debian estándar de la carpeta `debian/`
(`control`, `rules`, `changelog`, `copyright`). Internamente compila el juego con
CMake, que descarga Raylib 5.5, y lo instala en una carpeta temporal.

## Requisitos

```bash
sudo apt install build-essential debhelper dpkg-dev fakeroot cmake ninja-build git \
  libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libgl-dev
```

## Generar el paquete

Desde la raíz del repositorio:

```bash
make dist
```

La regla `dist` llama a `dpkg-buildpackage -us -uc -b` y mueve el resultado a
`dist/`:

- `dist/headsoccer_1.0.0-1_amd64.deb`: el paquete instalable.
- `.buildinfo` y `.changes`: información de la compilación.

La versión del paquete se toma de `debian/changelog`. No se instala nada en el
sistema durante la generación.

## Revisar, instalar y desinstalar

```bash
dpkg-deb --info dist/headsoccer_1.0.0-1_amd64.deb
dpkg-deb --contents dist/headsoccer_1.0.0-1_amd64.deb
sudo apt install ./dist/headsoccer_1.0.0-1_amd64.deb
head-soccer-clash
sudo apt remove headsoccer
```

Dentro del paquete:

| Contenido | Ruta |
|---|---|
| Ejecutable | `/usr/bin/head-soccer-clash` |
| Recursos (sprites y fuentes) | `/usr/share/head-soccer-clash/assets` |
| Lanzador del menú | `/usr/share/applications/head-soccer-clash.desktop` |
| Icono | `/usr/share/icons/hicolor/scalable/apps/head-soccer-clash.svg` |

Las dependencias de ejecución (X11, OpenGL, C y C++) se calculan automáticamente
con `dh_shlibdeps`. No se depende de un paquete de Raylib porque se enlaza de forma
estática.

## Generación automática en GitHub Actions

El workflow `.github/workflows/build-deb.yml` se ejecuta en cada `push` y en cada
pull request a `main`:

1. Compila con CMake y ejecuta los tests con CTest.
2. Genera el `.deb` con `dpkg-buildpackage`.
3. Lo instala con `apt` en la máquina de GitHub para comprobar que funciona.
4. Lo sube como artefacto descargable.
5. En `main`, crea o actualiza la release `vX.Y.Z` según la versión de
   `debian/changelog` y adjunta el `.deb`.

Para publicar una versión nueva basta con añadir una entrada en `debian/changelog`
con la nueva versión e integrarla en `main`.

## Instalar sin empaquetar

El Makefile también permite instalar directamente, sin crear un paquete:

```bash
make install PREFIX=/usr/local       # necesita sudo
make install PREFIX=/usr DESTDIR=/tmp/prueba   # en una carpeta, para revisar
make uninstall PREFIX=/usr/local
```

La ruta de los recursos queda fijada al compilar, así que conviene hacer
`make clean` si se cambia `PREFIX`.
