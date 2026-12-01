<div align="center">
  <img src="./res/LogoVesta@512x.png" alt="Vesta" width="160">
</div>

<h1 align="center">Vesta</h1>

<p align="center">Gestor de anime para Windows · C++23 · Qt 6</p>

Vesta es una adaptación en español de Taiga 2.0.0. Su código se está trasladando progresivamente desde la rama `develop`, archivo por archivo, traduciendo identificadores internos, comentarios y documentación.

No es una implementación independiente: conserva la procedencia del código original y sus avisos de licencia. El objetivo es disponer de una versión mantenible, con nomenclatura española y una estructura propia.

> **Estado actual:** base CMake/Qt y primer módulo de fechas y duraciones portado. La aplicación todavía no implementa el flujo completo de biblioteca.

## Origen y licencia

- Proyecto original: [Taiga](https://github.com/erengy/taiga), de Eren Okka.
- Rama de referencia: `develop`.
- Commit inicial de referencia: `6d94369f6d70ffffaabd3a9a1b862db3a44bd1cf`.
- Licencia del código derivado: [GNU GPL versión 3 o posterior](./LICENSE).

Los archivos trasladados conservan los avisos de copyright y señalan las modificaciones de Vesta. Consulta [docs/ORIGEN_TAIGA.md](./docs/ORIGEN_TAIGA.md) para conocer la procedencia archivo por archivo.

Los componentes que en Taiga provienen de proyectos terceros mantienen sus propias licencias y avisos; no se consideran cubiertos automáticamente por la licencia de Taiga.

## Tecnologías

| Tecnología | Uso |
|---|---|
| C++23 | Lenguaje principal |
| CMake 3.25+ | Configuración y generación de la compilación |
| Ninja | Sistema de construcción |
| MSVC 2022 x64 | Compilador principal en Windows |
| Qt 6.10+ | Interfaz, sistema de objetos, red, SQL, concurrencia y SVG |
| CLion | Entorno de desarrollo recomendado |

Componentes Qt previstos: Concurrent, Core, Gui, Network, Sql, Svg y Widgets. LinguistTools proporciona las herramientas para preparar traducciones.

## Módulos previstos

Estas funcionalidades se integrarán como código dentro de `src/`, no como submódulos ni carpetas de dependencias:

| Módulo | Responsabilidad |
|---|---|
| `RelacionesAnime` | Relaciones y equivalencias entre episodios o identificadores |
| `DeteccionMultimedia` | Detección de reproductores y contenido multimedia |
| `AnalizadorNombres` | Análisis de nombres de archivos |
| `Nstd` | Utilidades internas necesarias para Vesta |
| `VersionadoSemantico` | Lectura y comparación de versiones |
| `NormalizacionUnicode` | Normalización y comparación de texto Unicode |

Los datos no ejecutables se guardarán como recursos del proyecto.

## Estructura actual

```text
Vesta/
├── .agents/
│   └── skills/
│       └── desarrollo-cpp/
│           └── SKILL.md
├── docs/
│   ├── DECISIONES.md
│   └── ORIGEN_TAIGA.md
├── res/
│   └── recursos gráficos existentes
├── src/
│   ├── Aplicacion/
│   │   ├── VentanaPrincipal.cpp
│   │   └── VentanaPrincipal.h
│   ├── Base/
│   │   ├── Tiempo.cpp
│   │   └── Tiempo.h
│   └── main.cpp
├── AGENTS.md
├── CMakeLists.txt
├── CMakePresets.json
└── LICENSE
```

La estructura crecerá conforme se porten los módulos y sus dependencias reales.

## Preparar el entorno en Windows

Instalar:

1. Visual Studio 2022 con la carga de trabajo **Desarrollo para el escritorio con C++** y MSVC v143 x64.
2. CLion.
3. Qt 6.10 o superior, compilado para **MSVC 2022 64-bit**, con los componentes indicados arriba.
4. Git for Windows.

No instalar la variante MinGW de Qt para este proyecto.

### Indicar dónde está Qt

Definir la variable de entorno de usuario `VESTA_QT_DIR` con la ruta del kit de Qt para MSVC. Por ejemplo:

```powershell
[Environment]::SetEnvironmentVariable(
    "VESTA_QT_DIR",
    "C:\\Qt\\6.12.1\\msvc2022_64",
    "User"
)
```

Después de definirla, reiniciar CLion para que herede la variable de entorno.

### Abrir y compilar

1. Clonar el repositorio.
2. Abrir la carpeta raíz `Vesta` desde CLion.
3. Seleccionar el toolchain MSVC 2022 x64 con Ninja.
4. Seleccionar el preset `msvc-x64-debug` o el perfil local equivalente.
5. Configurar CMake y compilar el objetivo `Vesta`.

La ruta de Qt se obtiene de `VESTA_QT_DIR` para que cada máquina pueda tener su propia ubicación. No se guardan rutas personales en los archivos compartidos.

## Criterios del proyecto

- Los identificadores internos y comentarios se traducen al español.
- Se conserva la procedencia y licencia de los archivos derivados.
- Qt se integra directamente.
- No se añaden submódulos para las seis funcionalidades previstas.
- Se conservan los recursos gráficos existentes.

Consulta [AGENTS.md](./AGENTS.md), [docs/DECISIONES.md](./docs/DECISIONES.md) y [docs/ORIGEN_TAIGA.md](./docs/ORIGEN_TAIGA.md) antes de modificar la arquitectura.
