# Optimización de la compilación

Mediciones de las dos formas de acelerar `make`: compilar en paralelo (`-jN`) y reutilizar
resultados con ccache. Son complementarias y se pueden usar a la vez.

| | Compilación paralela | ccache |
|---|---|---|
| Fecha | 25 de noviembre de 2026 | 14 de noviembre de 2026 |
| Sistema | Ubuntu sobre WSL2, x86_64 | Debian, entorno virtualizado |
| Compilador | g++ 13.3.0 | g++ 14.2.0 |
| Procesadores lógicos | 8 | 1 (el que informa el entorno) |
| Archivos `.cpp` | 14 | 13 |
| ccache | Desactivada (`USE_CCACHE=0`) | 4.11.2 |

Son máquinas y versiones del código distintas: los tiempos de una tabla no se pueden
comparar con los de la otra. Además, el proyecto ha crecido desde entonces.

En las dos pruebas se hicieron tres pasadas de cada caso, con `make clean` antes de cada
una, y se comparan las medianas. El tiempo incluye el enlazado, pero no la limpieza.

## Compilación paralela (`-jN`)

`-jN` permite que Make ejecute hasta `N` tareas a la vez. Los valores se midieron
intercalados, para que ninguno fuera siempre el primero o el último.

| Opción | Pasada 1 | Pasada 2 | Pasada 3 | Mediana | Reducción frente a `-j1` |
|---|---:|---:|---:|---:|---:|
| `-j1` | 3,397 s | 3,196 s | 3,219 s | 3,219 s | — |
| `-j2` | 2,117 s | 2,270 s | 2,273 s | 2,270 s | 29,5 % |
| `-j4` | 1,769 s | 1,828 s | 1,834 s | 1,828 s | 43,2 % |
| `-j8` | 1,655 s | 1,587 s | 1,542 s | 1,587 s | 50,7 % |

La mejora no es proporcional al número de tareas, porque el enlazado se hace una sola vez.
Los tiempos sin redondear están en [benchmarks-paralelo.csv](./benchmarks-paralelo.csv).

Como punto de partida, recomendamos un `N` igual al número de procesadores lógicos:

```bash
make -j"$(nproc)"
```

Con demasiadas tareas puede faltar memoria, así que conviene medirlo en cada máquina.

### Condiciones de carrera

Después de cada una de las doce compilaciones se comprobó que cada fuente tuviera su `.o` y
su `.d`, que `make -q` no encontrara trabajo pendiente y que el ejecutable fuera idéntico al
de la primera (mismo SHA-256). No se observó ningún fallo.

## ccache

ccache guarda los objetos compilados. Si no cambian el fichero, sus cabeceras ni las
opciones del compilador, los recupera en vez de volver a compilarlos.

| Caso (con `-j4`) | Pasada 1 | Pasada 2 | Pasada 3 | Mediana |
|---|---:|---:|---:|---:|
| Sin ccache | 4,466 s | 4,385 s | 4,265 s | 4,385 s |
| Caché vacía | 5,646 s | 6,197 s | 7,313 s | 6,197 s |
| Caché llena | 0,512 s | 0,482 s | 0,533 s | 0,512 s |

La primera compilación tarda un 41 % más, porque además hay que guardar los objetos. Las
siguientes tardan un 88 % menos (unas 8,6 veces más rápido).

Las estadísticas de `ccache -s` lo confirman: 39 fallos en las tres pasadas con la caché
vacía (13 ficheros cada una) y 39 aciertos en las tres con la caché llena. El enlazado no se
guarda en caché.

El `Makefile` usa ccache si está instalado. Se desactiva con `USE_CCACHE=0`.

## Repetir las pruebas

```bash
python3 scripts/benchmark_parallel.py   # -jN: deja el CSV y los logs en /tmp/headsoccer-benchmarks

ccache -C && ccache -z                  # ccache: vaciar la caché y las estadísticas
make clean && time make -j4             # caché vacía
make clean && time make -j4             # caché llena
ccache -s
```

El script usa `make clean`, así que no debe ejecutarse a la vez que otro Make en la misma
carpeta.
