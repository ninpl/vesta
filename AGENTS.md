# Instrucciones de trabajo de Vesta

## Identidad y origen

Vesta es una adaptación de Taiga 2.0.0, rama `develop`, desarrollada archivo por archivo para disponer de una versión en español y con identidad propia.

- Repositorio de origen: https://github.com/erengy/taiga
- Rama de referencia: `develop`
- Commit de referencia inicial: `6d94369f6d70ffffaabd3a9a1b862db3a44bd1cf`
- Licencia del código de Taiga: GNU GPL versión 3 o posterior.

No se debe presentar el código trasladado como una implementación independiente. Hay que conservar los avisos de copyright y licencia de los autores originales, señalar las modificaciones y mantener la licencia aplicable.

## Método de migración

- Portar los archivos de Taiga de forma progresiva, respetando sus dependencias y orden lógico.
- Traducir al español nombres de archivos, espacios de nombres, clases, métodos, variables, comentarios y documentación cuando pertenezcan al código de Taiga.
- Mantener intactos los nombres oficiales de C++, la biblioteca estándar, Qt, protocolos, formatos y APIs externas.
- Preservar el comportamiento original salvo que se documente y justifique expresamente una corrección.
- No traducir identificadores de servicios externos, campos JSON, nombres de tablas, claves de configuración o elementos de protocolos que deban coincidir exactamente con sus especificaciones.
- No hacer traducciones mecánicas a ciegas: revisar llamadas, sobrecargas, macros, plantillas, serialización y todos los usos de los símbolos renombrados.
- Mantener en cada archivo derivado el aviso de copyright del original y añadir una nota visible de adaptación y fecha.
- Registrar en `docs/ORIGEN_TAIGA.md` los archivos trasladados, sus rutas de origen y el commit de referencia.
- No declarar una sección terminada hasta revisar todas sus referencias y actualizar CMake.

## Módulos internos

Las seis piezas estudiadas forman parte del código de Vesta bajo `src/`; no deben organizarse como submódulos ni como carpetas de dependencias externas:

- `RelacionesAnime`
- `DeteccionMultimedia`
- `AnalizadorNombres`
- `Nstd`
- `VersionadoSemantico`
- `NormalizacionUnicode`

Al trasladar código de proyectos terceros distintos de Taiga, comprobar y conservar sus avisos y licencias propios. La licencia de Taiga no sustituye las licencias independientes de sus submódulos.

Los datos no ejecutables, como tablas de relaciones, deben almacenarse como recursos del proyecto, no mezclarse con los archivos de implementación.

## Tecnologías

- C++23.
- CMake 3.25 o superior.
- Ninja como generador de compilación.
- MSVC 2022 x64 como toolchain principal en Windows.
- Qt 6.10 o superior.

Qt se utiliza directamente. No crear una capa de abstracción para sustituir el framework gráfico hipotéticamente en el futuro. Separar la lógica de dominio de los widgets cuando exista una razón funcional.

Componentes Qt previstos: Concurrent, Core, Gui, Network, Sql, Svg y Widgets. LinguistTools se utiliza para las herramientas de traducción; no se enlaza como biblioteca de ejecución.

## Idioma y nomenclatura

- El código portado se escribe en español: identificadores propios, comentarios y documentación.
- Tipos y clases en PascalCase.
- Mantener una nomenclatura coherente entre declaraciones, definiciones, archivos y espacios de nombres.
- Conservar exactamente los identificadores exigidos por APIs, protocolos, formatos de datos y bibliotecas externas.
- No traducir nombres oficiales de C++, de la biblioteca estándar ni de Qt.

## Criterios de implementación

- Priorizar claridad, corrección, RAII y propiedad explícita de los recursos.
- Evitar asignaciones dinámicas, copias y trabajo innecesarios.
- No introducir frameworks o dependencias adicionales sin una necesidad demostrada.
- No crear capas, interfaces o fábricas especulativas.
- Preferir componentes pequeños con responsabilidades claras.
- Mantener las opciones del compilador y la configuración de CMake centralizadas.
- Añadir los archivos nuevos al objetivo CMake correspondiente.
- No afirmar que una compilación o prueba se ha ejecutado si no se ha ejecutado realmente.

## Organización del repositorio

- Código C++: `src/`.
- Recursos gráficos y datos de ejecución: `res/`.
- Documentación de decisiones y procedencia: `docs/`.
- Instrucciones para agentes: `AGENTS.md` y `.agents/skills/`.
- Archivos locales de CLion y directorios de compilación no se versionan.

Conservar los recursos gráficos existentes salvo petición expresa de modificarlos o eliminarlos.
