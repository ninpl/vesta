# Decisiones de arquitectura

Este documento recoge decisiones que afectan a la estructura general de Vesta. Se actualiza cuando una decisión cambia, no cada vez que se implementa una clase.

## 001 — Adaptación de Taiga

**Estado:** aceptada.

Vesta toma Taiga 2.0.0, rama `develop`, como base funcional y de código. La adaptación se realizará archivo por archivo, traduciendo al español identificadores propios, comentarios, documentación y nombres internos.

- Origen: https://github.com/erengy/taiga
- Commit inicial de referencia: `6d94369f6d70ffffaabd3a9a1b862db3a44bd1cf`
- Licencia: GNU GPL versión 3 o posterior.

Se conservarán los avisos de copyright, la licencia y la identificación de los cambios. La procedencia de los archivos se registra en `docs/ORIGEN_TAIGA.md`.

## 002 — Qt como framework gráfico directo

**Estado:** aceptada.

Vesta utiliza Qt 6 directamente para la aplicación de escritorio. No se crea una interfaz intermedia para ocultar Qt ni se diseña una sustitución hipotética del framework.

La lógica de dominio se mantendrá separada de los widgets cuando aporte una ventaja real.

## 003 — Los seis módulos forman parte de src

**Estado:** aceptada.

Las siguientes funcionalidades se integrarán como código dentro de `src/`, traducidas y adaptadas al proyecto:

| Módulo | Responsabilidad |
|---|---|
| `RelacionesAnime` | Resolver relaciones, equivalencias y redirecciones entre episodios o identificadores |
| `DeteccionMultimedia` | Detectar reproductores y contenido multimedia en ejecución |
| `AnalizadorNombres` | Interpretar nombres de archivos y extraer sus datos |
| `Nstd` | Reunir utilidades internas pequeñas que realmente necesite el proyecto |
| `VersionadoSemantico` | Analizar y comparar versiones semánticas |
| `NormalizacionUnicode` | Centralizar la normalización y comparación de texto Unicode |

No se incorporan como submódulos. Los datos que acompañen a una funcionalidad se almacenan como recursos del proyecto. Cuando un módulo proceda de un tercero distinto de Taiga, se respetará su licencia original.

## 004 — Configuración de compilación

**Estado:** aceptada.

- C++23.
- CMake 3.25 o superior.
- Ninja.
- MSVC 2022 x64 como entorno principal.
- Qt 6.10 o superior.

La ruta de Qt se configura localmente mediante la variable de entorno `VESTA_QT_DIR`; no se guardan rutas específicas de una máquina en el repositorio.

## 005 — Traducción y compatibilidad

**Estado:** aceptada.

Los identificadores internos de Taiga se traducen al español junto con sus declaraciones, definiciones y referencias. Los nombres impuestos por Qt, C++, servicios externos, protocolos, formatos y esquemas de datos permanecen intactos para no romper la compatibilidad.

Cada grupo de archivos se revisa y compila antes de continuar con el siguiente.
