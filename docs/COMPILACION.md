# Compilar el juego

No hay que instalar Raylib ni EnTT: tanto CMake como Make descargan Raylib 5.5 y
EnTT 3.16 la primera vez, así que esa compilación necesita conexión a Internet.

## Linux

```bash
sudo apt install build-essential git cmake gettext libx11-dev libxrandr-dev \
  libxinerama-dev libxcursor-dev libxi-dev libgl-dev
```

Con CMake, el ejecutable queda en `build/bin/head-soccer-clash`:

```bash
cmake -S . -B build
cmake --build build
```

Con Make, queda en `bin/head-soccer-clash`:

```bash
make -j"$(nproc)"
```

Las descargas de Make se guardan en `vendor/`, que git ignora. Otras reglas:
`make clean`, `make install`, `make uninstall` y `make dist`.

## Windows

### MinGW con MSYS2 (recomendado)

Es lo que usa GitHub Actions para generar el instalador. Instala
[MSYS2](https://www.msys2.org/), abre la terminal **UCRT64** y ejecuta:

```bash
pacman -S --needed git mingw-w64-ucrt-x86_64-{gcc,cmake,ninja,gettext-runtime,gettext-tools,libiconv,nsis}
cmake -S . -B build-mingw -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-mingw
```

El resultado es `build-mingw/bin/head-soccer-clash.exe`, con `assets/` y `locale/` al
lado. Todo se enlaza de forma estática, así que no hace falta repartir ninguna DLL.

### Visual Studio (MSVC)

Con la carga de trabajo **Desarrollo para el escritorio con C++**, desde un
Developer PowerShell:

```powershell
cmake -S . -B build-msvc -A x64
cmake --build build-msvc --config Release --parallel 4
```

El ejecutable queda en `build-msvc/bin/Release/`. Visual Studio no incluye gettext: si
CMake no lo encuentra, avisa y el juego sale solo en español.

![Juego funcionando en Windows](./evidencia-cmake-windows.png)

## Web (WebAssembly con Emscripten)

Hace falta CMake y el [SDK de Emscripten](https://emscripten.org/docs/getting_started/downloads.html):

```bash
git clone https://github.com/emscripten-core/emsdk.git ~/emsdk
~/emsdk/emsdk install latest
~/emsdk/emsdk activate latest
source ~/emsdk/emsdk_env.sh   # en cada terminal nueva
emcmake cmake -S . -B build-web -DCMAKE_BUILD_TYPE=Release
cmake --build build-web
```

En `build-web/bin/` quedan `head-soccer-clash.html`, `.js`, `.wasm` y `.data` (los
recursos). El navegador no puede abrir el `.html` directamente desde el disco, hay que
servirlo:

```bash
cd build-web/bin
python3 -m http.server 8000
```

Y abrir <http://localhost:8000/head-soccer-clash.html>. Para subirlo a Itch.io, renombra
el `.html` a `index.html` y comprime los cuatro ficheros en un `.zip`. La versión web sale
solo en español.

## Tests

```bash
ctest --test-dir build --output-on-failure
```

Algunos abren una ventana. En una máquina sin pantalla, se ejecutan con `xvfb-run -a`.

## Idiomas

El juego usa el idioma del sistema. Se cambia en el menú, con el botón de arriba a la derecha o
la tecla **L**. También se puede elegir al abrirlo:

```bash
LANGUAGE=en ./build/bin/head-soccer-clash
```

En PowerShell: `$env:LANGUAGE = "en"` antes de ejecutarlo. En Linux, gettext necesita
que haya algún idioma instalado además de los genéricos `C` y `C.UTF-8`. Si no, el juego sale en
español y el botón no aparece. Se instala con `sudo locale-gen es_ES.UTF-8`.

Para añadir un texto, escríbelo como `_("texto")` en el código, ejecuta
`scripts/update-po.sh` y rellena los `msgstr` vacíos de `po/en.po` y `po/es.po`.
