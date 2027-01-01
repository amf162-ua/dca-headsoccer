# Paquetes e instalación

| Sistema | Paquete | Generador |
|---|---|---|
| Debian y Ubuntu | `head-soccer-clash_X.Y.Z_amd64.deb` | CPack (DEB) |
| Windows | `head-soccer-clash-X.Y.Z-win64.exe` (instalador) | CPack (NSIS) |
| Windows | `head-soccer-clash-X.Y.Z-win64.zip` (sin instalar) | CPack (ZIP) |

Antes hay que poder compilar el juego: los requisitos están en
[COMPILACION.md](./COMPILACION.md).

## Debian y Ubuntu

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
(cd build && cpack)
```

Instalar, jugar y desinstalar:

```bash
sudo apt install ./build/head-soccer-clash_1.0.0_amd64.deb
head-soccer-clash
sudo apt remove head-soccer-clash
```

| Contenido | Ruta |
|---|---|
| Ejecutable | `/usr/bin/head-soccer-clash` |
| Recursos | `/usr/share/head-soccer-clash/assets` |
| Traducciones | `/usr/share/locale/<idioma>/LC_MESSAGES/head-soccer-clash.mo` |
| Lanzador del menú | `/usr/share/applications/head-soccer-clash.desktop` |
| Icono | `/usr/share/icons/hicolor/scalable/apps/head-soccer-clash.svg` |

Las dependencias del paquete se calculan solas. Raylib no aparece porque se enlaza de
forma estática.

También se mantiene el empaquetado clásico de la carpeta `debian/`: `make dist` llama a
`dpkg-buildpackage` y deja el paquete `headsoccer` en `dist/`. Además de lo anterior,
necesita `debhelper`, `dpkg-dev`, `fakeroot` y `ninja-build`.

## Windows

Desde la terminal UCRT64 de MSYS2:

```bash
cmake -B build-mingw -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-mingw
(cd build-mingw && cpack)
```

El instalador copia el juego en `Archivos de programa\Head Soccer Clash`, crea accesos
directos en el menú Inicio y en el escritorio, y añade el desinstalador a la lista de
aplicaciones de Windows. Con la opción `/S` se instala sin preguntar nada.

El `.zip` lleva lo mismo sin instalar: se descomprime y se abre `head-soccer-clash.exe`.
La carpeta debe moverse entera, porque el juego busca `assets/` y `locale/` a su lado.

Los ejecutables no están firmados, así que Windows SmartScreen puede mostrar un aviso la
primera vez (**Más información > Ejecutar de todas formas**).

## Instalar sin empaquetar (Linux)

```bash
sudo make install                              # en /usr/local
make install PREFIX=/usr DESTDIR=/tmp/prueba   # en una carpeta, para revisar
sudo make uninstall
```

La ruta de los recursos se fija al compilar: ejecuta `make clean` si cambias `PREFIX`.

## GitHub Actions y publicación

`.github/workflows/build-packages.yml` se ejecuta en cada pull request a `main` y en cada
`push` a `main`. En Linux y en Windows compila, pasa los tests, genera los paquetes, los
instala para comprobar que funcionan y los sube como artefactos.

En `main`, si la versión de `debian/changelog` todavía no tiene release, crea la release
`vX.Y.Z` con los tres paquetes. Para publicar una versión nueva hay que cambiarla en dos
sitios: una entrada nueva en `debian/changelog` y el `VERSION` de `CMakeLists.txt`, que es
la que aparece en el nombre de los paquetes.
