# Decisiones de arquitectura

Este documento recoge decisiones que afectan a la estructura general de Vesta. Se actualiza cuando una decisión cambia, no cada vez que se implementa una clase.

## 001 — Implementación independiente

**Estado:** aceptada.

Vesta se desarrolla desde cero. Taiga sirve como referencia funcional para estudiar comportamientos y requisitos, pero no se toma su repositorio como base de código. No se copian, traducen ni adaptan sus archivos fuente.

Esto mantiene la implementación de Vesta separada y permite decidir su propia organización interna.

## 002 — Qt como framework gráfico directo

**Estado:** aceptada.

Vesta utiliza Qt 6 directamente para la aplicación de escritorio. No se crea una interfaz intermedia para ocultar Qt ni se diseña una sustitución hipotética del framework.

La lógica de dominio se mantendrá separada de los widgets cuando aporte una ventaja real. Si en el futuro aparece una segunda interfaz concreta, se evaluará entonces qué partes necesitan una frontera común.

## 003 — Los seis módulos forman parte de src

**Estado:** aceptada.

Las funcionalidades estudiadas se implementarán como código propio dentro de `src/`:

| Módulo | Responsabilidad |
|---|---|
| `RelacionesAnime` | Resolver relaciones, equivalencias y redirecciones entre episodios o identificadores |
| `DeteccionMultimedia` | Detectar reproductores y contenido multimedia en ejecución |
| `AnalizadorNombres` | Interpretar nombres de archivos y extraer sus datos |
| `Nstd` | Reunir utilidades internas pequeñas que realmente necesite el proyecto |
| `VersionadoSemantico` | Analizar y comparar versiones semánticas |
| `NormalizacionUnicode` | Centralizar la normalización y comparación de texto Unicode |

No se incorporan como dependencias externas ni como submódulos. Los datos que acompañen a una funcionalidad se almacenan en recursos del proyecto.

## 004 — Configuración de compilación

**Estado:** aceptada.

- C++23.
- CMake 3.25 o superior.
- Ninja.
- MSVC 2022 x64 como entorno principal.
- Qt 6.10 o superior.

La ruta de Qt se configura localmente mediante la variable de entorno `VESTA_QT_DIR`; no se guardan rutas específicas de una máquina en el repositorio.
