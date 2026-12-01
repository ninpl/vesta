# Procedencia del código

## Proyecto de referencia

- Proyecto: Taiga
- Autor original: Eren Okka
- Repositorio: https://github.com/erengy/taiga
- Rama: `develop`
- Versión declarada: 2.0.0
- Commit de referencia inicial: `6d94369f6d70ffffaabd3a9a1b862db3a44bd1cf`
- Licencia del código de Taiga: GNU GPL versión 3 o posterior.

Vesta adapta código de Taiga. Los archivos se trasladan progresivamente, con traducción de identificadores propios, comentarios y documentación al español. Los cambios funcionales deben identificarse y documentarse.

## Registro de archivos trasladados

| Archivo en Vesta | Archivo de origen | Commit de origen | Estado |
|---|---|---|---|
| `src/Base/Tiempo.h` | `src/base/chrono.hpp` | `6d94369f6d70ffffaabd3a9a1b862db3a44bd1cf` | Portado; compilación pendiente |
| `src/Base/Tiempo.cpp` | `src/base/chrono.cpp` | `6d94369f6d70ffffaabd3a9a1b862db3a44bd1cf` | Portado; compilación pendiente |

Los siguientes archivos se añadirán a esta tabla a medida que se porten.

## Avisos de licencia

El código derivado de Taiga conserva los avisos de copyright y se distribuye bajo GNU GPL versión 3 o posterior. La copia de la licencia se encuentra en el archivo `LICENSE` de este repositorio.

Las dependencias que Taiga obtiene de otros proyectos mantienen sus propias licencias y avisos. La GPL de Taiga no sustituye las licencias independientes de esos componentes.
