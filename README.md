<div align="center">
  <img src="./res/LogoVesta@512x.png" alt="Vesta" width="160">
</div>

<h1 align="center">Vesta</h1>

<p align="center">Gestor de anime para Windows · C++23 · Qt 6</p>

Vesta es un gestor multimedia de escritorio desarrollado en C++23 y Qt 6. Taiga 2.0 se utiliza como referencia funcional para definir las características y el comportamiento esperado, pero las nuevas funcionalidades se diseñan y escriben dentro de Vesta, archivo por archivo y en español.

Los archivos \`src/Base/Tiempo.h\` y \`src/Base/Tiempo.cpp\` ya estaban presentes como adaptaciones heredadas y mantienen su procedencia registrada. No son el punto de partida para desarrollar el resto del proyecto.

> **Estado actual:** navegación de escritorio con Qt, detección en segundo plano de reproductores y contenido, historial local exportable a CSV, biblioteca de vídeos indexada y lista personal de anime con cinco estados, progreso, puntuación y persistencia INI. La conexión OAuth, la importación de listas, la búsqueda del catálogo y las altas desde los resultados están implementadas; la edición y eliminación remotas de entradas vinculadas también están integradas. El apartado Perfil permite consultar la cuenta AniList vinculada, sus estadísticas y su avatar. Torrents ya cuenta con una interfaz preparada, pero todavía no integra un motor de búsqueda ni un cliente BitTorrent.

## Referencia y licencia

- Referencia funcional: [Taiga](https://github.com/erengy/taiga), rama \`develop\`.
- Commit de referencia: \`6d94369f6d70ffffaabd3a9a1b862db3a44bd1cf\`.
- Licencia del repositorio: [GNU GPL versión 3 o posterior](./LICENSE).

Los archivos heredados conservan sus avisos de copyright y licencia. Si se incorpora código de otros proyectos, se mantendrán también sus avisos y licencias propios. Consulta [docs/ORIGEN_TAIGA.md](./docs/ORIGEN_TAIGA.md) para conocer la procedencia registrada.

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

Estas funcionalidades se desarrollarán como código propio dentro de \`src/\`, no como submódulos ni carpetas de dependencias:

| Módulo | Responsabilidad |
|---|---|
| \`RelacionesAnime\` | Relaciones y equivalencias entre episodios e identificadores |
| \`DeteccionMultimedia\` | Detección de reproductores y contenido multimedia en ejecución |
| \`AnalizadorNombres\` | Análisis de nombres de archivos |
| \`Nstd\` | Utilidades internas necesarias para Vesta |
| \`VersionadoSemantico\` | Lectura y comparación de versiones |
| \`NormalizacionUnicode\` | Normalización y comparación de texto Unicode |

Los datos no ejecutables se guardarán como recursos del proyecto.

## Estructura actual

\`\`\`text
Vesta/
├── .agents/skills/desarrollo-cpp/SKILL.md
├── docs/
│   ├── DECISIONES.md
│   ├── CONVENCIONES_CODIGO.md
│   ├── ORIGEN_TAIGA.md
│   └── PROCESO_ITERACION.md
├── res/
│   ├── Datos/
│   └── Licencias/
├── src/
│   ├── Anime/
│   │   ├── ClienteAniList.cpp / .h
│   │   ├── ListaAnime.cpp / .h
│   │   └── RelacionesAnime.cpp / .h
│   ├── Aplicacion/
│   │   ├── Aplicacion.cpp / .h
│   │   ├── DialogoConfiguracion.cpp / .h
│   │   ├── VentanaPrincipal.cpp / .h
│   │   └── VistaBiblioteca.cpp / .h
│   ├── Base/
│   │   ├── Configuracion.cpp / .h
│   │   ├── Registro.cpp / .h
│   │   ├── RutasAplicacion.cpp / .h
│   │   └── Tiempo.cpp / .h
│   ├── Multimedia/
│   │   ├── DeteccionMultimedia.cpp / .h
│   │   ├── HistorialMultimedia.cpp / .h
│   │   ├── IndexadorBiblioteca.cpp / .h
│   │   └── MonitorMultimedia.cpp / .h
│   ├── Texto/
│   │   ├── AnalizadorNombres.cpp / .h
│   │   └── NormalizacionUnicode.cpp / .h
│   └── main.cpp
├── tests/
│   ├── PruebasBase.cpp
│   ├── PruebasListaAnime.cpp
│   ├── PruebasBiblioteca.cpp
│   ├── PruebasHistorialMultimedia.cpp
│   └── otras pruebas de módulo
├── AGENTS.md
├── CMakeLists.txt
├── CMakePresets.json
└── LICENSE
\`\`\`

La estructura crecerá conforme se implementen funcionalidades reales, sin crear capas vacías por adelantado.

## Preparar el entorno en Windows

Instalar:

1. Visual Studio 2022 con la carga de trabajo **Desarrollo para el escritorio con C++** y MSVC v143 x64.
2. CLion.
3. Qt 6.10 o superior, compilado para **MSVC 2022 64-bit**, con los componentes indicados arriba.
4. Git for Windows.

No instalar la variante MinGW de Qt para este proyecto.

### Indicar dónde está Qt

Definir la variable de entorno de usuario \`VESTA_QT_DIR\` con la ruta del kit de Qt para MSVC. Por ejemplo:

\`\`\`powershell
[Environment]::SetEnvironmentVariable(
    "VESTA_QT_DIR",
    "C:\\Qt\\6.12.1\\msvc2022_64",
    "User"
)
\`\`\`

Después de definirla, reiniciar CLion para que herede la variable de entorno.

### Compilar y ejecutar pruebas

1. Abrir la carpeta raíz \`Vesta\` desde CLion.
2. Seleccionar el toolchain MSVC 2022 x64 con Ninja.
3. Configurar CMake y compilar el objetivo \`Vesta\`.
4. Compilar \`PruebasBase\` y ejecutar las pruebas desde la ventana CTest de CLion, o desde la terminal con \`ctest --test-dir <directorio-de-compilacion-del-perfil> --output-on-failure\`.

La ruta de Qt se obtiene de \`VESTA_QT_DIR\` para que cada máquina pueda tener su propia ubicación. No se guardan rutas personales en los archivos compartidos.

## Criterios del proyecto

- El código nuevo se escribe en español.
- Taiga sirve como referencia funcional, no como base de código que se vaya a copiar.
- Se conserva la procedencia y licencia de los archivos heredados.
- Qt se integra directamente.
- No se añaden submódulos para las seis funcionalidades previstas.
- Se conservan los recursos gráficos existentes.
- Se siguen las [convenciones de código](./docs/CONVENCIONES_CODIGO.md).

Consulta [AGENTS.md](./AGENTS.md) y [docs/DECISIONES.md](./docs/DECISIONES.md) antes de modificar la arquitectura.
