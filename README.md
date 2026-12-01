<div align="center">
  <img src="./res/LogoVesta@512x.png" alt="Vesta" width="160">
</div>

<h1 align="center">Vesta</h1>

<p align="center">Gestor multimedia de escritorio · C++23 · Qt 6</p>

Vesta es una aplicación de escritorio en desarrollo para organizar una biblioteca de anime y gestionar el seguimiento de episodios y contenido multimedia.

El proyecto se está implementando desde cero. Taiga se utiliza como referencia funcional para definir comportamientos, pero Vesta no parte de su código fuente ni es un fork de su repositorio.

> **Estado actual:** estructura inicial de CMake y Qt. La aplicación todavía no implementa las funciones de gestión de biblioteca.

## Objetivos

- Mantener una biblioteca personal de anime.
- Reconocer información a partir de nombres de archivos.
- Relacionar nombres, identificadores y episodios equivalentes.
- Detectar reproductores y contenido multimedia en ejecución.
- Gestionar datos, versiones y sincronización.
- Ofrecer una interfaz de escritorio integrada.

Estos objetivos describen el alcance previsto, no funciones que ya estén disponibles.

## Tecnologías

| Tecnología | Uso |
|---|---|
| C++23 | Lenguaje principal |
| CMake 3.25+ | Configuración y generación de la compilación |
| Ninja | Sistema de construcción |
| MSVC 2022 x64 | Compilador principal en Windows |
| Qt 6.10+ | Interfaz, sistema de objetos, red, SQL, concurrencia y SVG |
| CLion | Entorno de desarrollo recomendado |

Componentes Qt utilizados o previstos: Concurrent, Core, Gui, Network, Sql, Svg y Widgets. LinguistTools proporciona las herramientas para preparar traducciones.

## Módulos internos

Estas funcionalidades se desarrollarán como código propio dentro de `src/`. No se incorporarán como dependencias, submódulos ni paquetes separados.

| Módulo | Responsabilidad |
|---|---|
| `RelacionesAnime` | Relaciones y equivalencias entre episodios o identificadores |
| `DeteccionMultimedia` | Detección de reproductores y contenido multimedia |
| `AnalizadorNombres` | Análisis de nombres de archivos |
| `Nstd` | Utilidades internas necesarias para Vesta |
| `VersionadoSemantico` | Lectura y comparación de versiones |
| `NormalizacionUnicode` | Normalización y comparación de texto Unicode |

Los archivos de datos que necesiten estos módulos se guardarán como recursos del proyecto.

## Estructura inicial

```text
Vesta/
├── .agents/
│   └── skills/
│       └── desarrollo-cpp/
│           └── SKILL.md
├── docs/
│   └── DECISIONES.md
├── res/
│   └── recursos gráficos existentes
├── src/
│   ├── Aplicacion/
│   │   ├── VentanaPrincipal.cpp
│   │   └── VentanaPrincipal.h
│   └── main.cpp
├── AGENTS.md
├── CMakeLists.txt
├── CMakePresets.json
└── README.md
```

La estructura crecerá a medida que se implementen los módulos; no se crean capas vacías por adelantado.

## Preparar el entorno en Windows

Instalar:

1. Visual Studio 2022 Build Tools con la carga de trabajo **Desarrollo para el escritorio con C++** y el compilador MSVC v143 x64.
2. CLion.
3. Qt 6.10 o superior, compilado para **MSVC 2022 64-bit**, con los componentes indicados arriba.
4. Git for Windows.

No instalar la variante MinGW de Qt para este proyecto.

### Indicar dónde está Qt

Definir la variable de entorno de usuario `VESTA_QT_DIR` con la ruta del kit de Qt para MSVC. Por ejemplo, si el kit está instalado en `C:\Qt\6.x.x\msvc2022_64`, utilizar esa carpeta, sustituyendo `6.x.x` por la versión instalada.

Se puede definir desde PowerShell:

```powershell
[Environment]::SetEnvironmentVariable(
    "VESTA_QT_DIR",
    "C:\Qt\6.x.x\msvc2022_64",
    "User"
)
```

Después de definirla, reiniciar CLion para que herede la variable de entorno.

### Abrir y compilar

1. Clonar el repositorio.
2. Abrir la carpeta raíz `Vesta` desde CLion.
3. Seleccionar el toolchain de Visual Studio 2022 con `cl.exe`, Ninja y el depurador integrado de CLion.
4. Seleccionar el preset `msvc-x64-debug`.
5. Ejecutar la configuración CMake y compilar el objetivo `Vesta`.

También está disponible el preset `msvc-x64-release`.

La ruta de Qt no está fijada en CMake: se obtiene de `VESTA_QT_DIR` para que cada máquina pueda tener su propia ubicación de instalación. El archivo `CMakeUserPresets.json` puede utilizarse para ajustes locales y está excluido de Git.

## Criterios del proyecto

- El código de Vesta se escribe en español.
- Las seis funcionalidades estudiadas forman parte de `src/`.
- Qt se integra directamente; no se añade una capa especulativa para cambiar de framework.
- No se añaden bibliotecas externas sin una necesidad concreta.
- Se conservan los recursos gráficos existentes del repositorio.
- No se añade una licencia hasta que se decida expresamente.

Consulta [AGENTS.md](./AGENTS.md) y [docs/DECISIONES.md](./docs/DECISIONES.md) antes de modificar la arquitectura.
