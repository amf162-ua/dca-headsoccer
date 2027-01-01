# Compilar y ejecutar el juego

Estas instrucciones son para Linux. Hace falta `g++` con soporte para C++17, `git`
y las cabeceras de desarrollo de X11 y OpenGL:

```bash
sudo apt install build-essential git libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libgl-dev
```

No hace falta instalar Raylib: tanto CMake como Make descargan y compilan
Raylib 5.5 automáticamente la primera vez.

## Con CMake

Desde la raíz del repositorio (CMake descarga Raylib con `FetchContent`):

```bash
cmake -S . -B build
cmake --build build
```

El ejecutable queda en `build/bin/head-soccer-clash`. CMake también instala el juego, la fuente, el icono y el lanzador de escritorio:

```bash
cmake --install build
```

## Con Make

```bash
make -j8
./bin/head-soccer-clash
```

La primera vez, `make` clona Raylib 5.5 en `vendor/raylib-5.5/` (ignorada por
git) y compila `libraylib.a`. Las siguientes compilaciones lo reutilizan.
Otras reglas: `make clean`, `make install`, `make uninstall` y `make dist`.

Para Windows, consulta [COMPILACION_WINDOWS.md](./COMPILACION_WINDOWS.md).
La generación del `.deb` se explica en [EMPAQUETADO.md](./EMPAQUETADO.md).

Pulsa **Enter** para empezar una partida y cierra la ventana para salir.

Si modificas el código, vuelve a compilar antes de ejecutar para ver los cambios.

Para consultar las mediciones de compilación paralela (`-jN`) y ccache, mira
[COMPILACION.md](./COMPILACION.md).
Los resultados actualizados de `-jN` están en
[BENCHMARKS_PARALELO.md](./BENCHMARKS_PARALELO.md).

## Compilar para web (WebAssembly con Emscripten)

Hace falta tener instalados CMake y el [SDK de Emscripten](https://emscripten.org/docs/getting_started/downloads.html):

```bash
git clone https://github.com/emscripten-core/emsdk.git ~/emsdk
~/emsdk/emsdk install latest
~/emsdk/emsdk activate latest
source ~/emsdk/emsdk_env.sh   # en cada terminal nueva (o añádelo a ~/.bashrc)
```

Desde la raíz del repositorio:

```bash
emcmake cmake -S . -B build-web -DCMAKE_BUILD_TYPE=Release
cmake --build build-web
```

La primera configuración descarga y compila Raylib para la plataforma Web, porque la `libraylib.a` de `vendor/lib` solo sirve para Linux. El resultado queda en `build-web/bin/`:

| Fichero | Contenido |
|---|---|
| `head-soccer-clash.html` | Página que carga el juego |
| `head-soccer-clash.js` | Código de arranque generado por Emscripten |
| `head-soccer-clash.wasm` | El juego compilado a WebAssembly |
| `head-soccer-clash.data` | La carpeta `assets/` empaquetada (fuentes, sprites) |

El navegador no permite cargar el `.wasm` abriendo el `.html` directamente desde el disco, así que hay que servirlo con un servidor local:

```bash
cd build-web/bin
python3 -m http.server 8000
```

Y abrir <http://localhost:8000/head-soccer-clash.html>. Para subirlo a Itch.io, renombra `head-soccer-clash.html` a `index.html` y comprime los cuatro ficheros en un `.zip`.
