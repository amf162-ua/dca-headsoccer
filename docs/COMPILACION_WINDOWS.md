# Compilar en Windows con CMake

El proyecto usa CMake para descargar Raylib automaticamente mediante
`FetchContent`. La primera configuracion necesita conexion a Internet para
clonar Raylib 5.5 en la carpeta de compilacion; no hay que preparar una copia
local de Raylib antes de ejecutar CMake.

## Requisitos

Hace falta tener instalados:

- CMake 3.16 o posterior.
- Git, para que `FetchContent` pueda descargar Raylib.
- Un compilador C++17 para Windows: MinGW-w64 o Visual Studio 2022.

Las cabeceras y la biblioteca de Raylib se compilan durante la configuracion
con el mismo compilador que se usara para el juego.

## MinGW-w64

Abre una terminal donde `cmake` y `mingw32-make` esten disponibles. Desde la
raiz del repositorio ejecuta:

```bash
cmake -S . -B build-mingw -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build-mingw --parallel 4
```

El ejecutable queda en `build-mingw/bin/head-soccer-clash.exe`. CMake copia la carpeta
`assets` junto al ejecutable. El runtime de MinGW se enlaza estaticamente para
que no sea necesario distribuir `libgcc`, `libstdc++` ni `libwinpthread`.

Para empezar de nuevo, borra solamente la carpeta de compilacion y repite los
comandos:

```bash
rm -rf build-mingw
```

## Visual Studio (MSVC)

Instala la carga de trabajo **Desarrollo para el escritorio con C++**, abre un
Developer PowerShell de Visual Studio 2022 y ejecuta:

```powershell
cmake -S . -B build-msvc -G "Visual Studio 17 2022" -A x64
cmake --build build-msvc --config Release --parallel 4
```

El ejecutable queda en `build-msvc/bin/Release/head-soccer-clash.exe`. CMake descargara y
compilara Raylib para MSVC durante la primera configuracion.

## Comprobacion realizada

El 7 de diciembre de 2026 se comprobaron las dos plataformas desde WSL:

| Plataforma | Comando | Resultado |
|---|---|---|
| Linux | `cmake -S . -B build-linux -DCMAKE_BUILD_TYPE=Release` y `cmake --build build-linux --parallel 8` | Ejecutable ELF generado correctamente |
| Windows (MinGW) | `cmake -S . -B build-mingw -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release` y `cmake --build build-mingw --parallel 8` | `game.exe` PE32+ generado correctamente |
| Windows (MinGW) | Ejecucion del `game.exe` en Windows | Ventana iniciada y cerrada correctamente |

La captura muestra una partida en ejecucion con los dos jugadores, el marcador,
la pelota y el power-up:

![Juego funcionando en Windows](./evidencia-cmake-windows.png)

La configuracion de Emscripten se mantiene separada de estas instrucciones.
