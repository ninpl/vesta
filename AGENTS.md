# Instrucciones de trabajo de Vesta

## Identidad del proyecto

Vesta es una implementación nueva de un gestor multimedia de escritorio. Se desarrolla desde cero tomando como referencia los comportamientos que queremos reproducir; no es un fork de Taiga y no se debe copiar, traducir ni adaptar directamente su código fuente.

Las seis piezas analizadas durante la planificación son módulos internos de Vesta. Su código debe vivir bajo `src/`; no se deben añadir como submódulos, paquetes externos ni carpetas de dependencias:

- `RelacionesAnime`
- `DeteccionMultimedia`
- `AnalizadorNombres`
- `Nstd`
- `VersionadoSemantico`
- `NormalizacionUnicode`

Los datos no ejecutables, como tablas de relaciones, deben almacenarse como recursos del proyecto, no mezclarse con los archivos de implementación.

## Tecnologías

- C++23.
- CMake 3.25 o superior.
- Ninja como generador de compilación.
- MSVC 2022 x64 como toolchain principal en Windows.
- Qt 6.10 o superior.

Qt se utiliza directamente. No crear una capa de abstracción para sustituir el framework gráfico hipotéticamente en el futuro. Separar la lógica de dominio de los widgets cuando exista una razón funcional, no para envolver Qt.

Componentes Qt previstos: Concurrent, Core, Gui, Network, Sql, Svg y Widgets. LinguistTools se utiliza para las herramientas de traducción; no se enlaza como biblioteca de ejecución.

## Idioma y nomenclatura

- Los identificadores, comentarios, documentación y nombres de módulos escritos para Vesta deben estar en español.
- Se conservan los nombres oficiales de C++, de la biblioteca estándar y de Qt.
- Tipos y clases en PascalCase.
- Mantener una nomenclatura coherente entre declaraciones, definiciones, archivos y espacios de nombres.
- No traducir ni renombrar APIs de terceros.

## Criterios de implementación

- Priorizar claridad, corrección, RAII y propiedad explícita de los recursos.
- Evitar asignaciones dinámicas, copias y trabajo innecesarios.
- No introducir frameworks, bibliotecas ni dependencias adicionales sin una necesidad demostrada.
- No crear capas, interfaces o fábricas especulativas.
- Preferir componentes pequeños con responsabilidades claras.
- Mantener las opciones del compilador y la configuración de CMake centralizadas.
- Añadir los archivos nuevos al objetivo CMake correspondiente.
- No afirmar que una compilación o prueba se ha ejecutado si no se ha ejecutado realmente.

## Organización del repositorio

- Código C++: `src/`.
- Recursos gráficos y datos de ejecución: `res/`.
- Documentación de decisiones: `docs/`.
- Instrucciones para agentes: `AGENTS.md` y `.agents/skills/`.
- Archivos locales de CLion y directorios de compilación no se versionan.

Conservar los recursos gráficos existentes salvo petición expresa de modificarlos o eliminarlos.
