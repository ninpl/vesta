# Instrucciones de trabajo de Vesta

## Identidad y referencia funcional

Vesta es un gestor multimedia de escritorio desarrollado en C++23 y Qt 6. Taiga 2.0 se utiliza como referencia funcional para conocer el comportamiento y el alcance que debe alcanzar Vesta.

- Referencia funcional: https://github.com/erengy/taiga
- Rama de referencia: `develop`
- Commit de referencia: `6d94369f6d70ffffaabd3a9a1b862db3a44bd1cf`

**Vesta no debe construirse copiando el código fuente de Taiga ni traduciendo sus archivos mecánicamente.** Las nuevas funcionalidades se diseñan e implementan dentro de Vesta, archivo por archivo, a partir de sus requisitos y del comportamiento que se pretende reproducir.

Los archivos `src/Base/Tiempo.h` y `src/Base/Tiempo.cpp` ya existían en la base inicial y constan como adaptaciones de Taiga en `docs/ORIGEN_TAIGA.md`. Deben conservar sus avisos y procedencia mientras permanezcan en el proyecto; no establecen el método para desarrollar los módulos nuevos.

## Correspondencia visual con Taiga

- Cada sección de Vesta debe reproducir la interfaz de su equivalente en Taiga: navegación, distribución, barra contextual, paneles, tablas, menús, controles y estados.
- Antes de modificar una página, inspeccionar su implementación en el commit de referencia fijado en este documento. Mantener la jerarquía y el comportamiento visual; adaptar únicamente lo necesario para la arquitectura y las funciones propias de Vesta.
- Cuando Taiga deje un apartado como \`TODO\` o una función aún no tenga backend en Vesta, crear los paneles y zonas que puedan definirse con fundamento. Identificarlos como pendientes y mantener desactivadas las acciones sin implementación.
- No simular resultados, transferencias, estadísticas ni estados funcionales que no procedan de datos reales.

## Método de desarrollo

- Avanzar por secciones pequeñas y coherentes, sin generar de golpe módulos completos.
- Antes de implementar una funcionalidad, definir qué debe hacer, sus entradas, salidas, errores y casos límite.
- Consultar Taiga como referencia de comportamiento cuando sea necesario, pero escribir una implementación propia para Vesta.
- Revisar los símbolos y usos existentes antes de modificar archivos.
- Mantener la compatibilidad con Qt, C++, servicios externos, protocolos y formatos de datos.
- No alterar comportamientos ya implementados sin una razón documentada.
- Seguir obligatoriamente `docs/PROCESO_ITERACION.md` en cada cambio: análisis previo, revisión de inclusiones y CMake, compilación y pruebas afectadas.
- No empezar la siguiente iteración hasta superar las comprobaciones de la iteración actual. Si alguna no puede ejecutarse, dejarla marcada como pendiente y no presentar el cambio como verificado.
- Registrar en `docs/ORIGEN_TAIGA.md` cualquier código de terceros que se incorpore realmente. No atribuir a Taiga el código nuevo escrito para Vesta.

## Módulos internos

Las seis funcionalidades estudiadas forman parte del código de Vesta bajo `src/`; no deben organizarse como submódulos ni como carpetas de dependencias externas:

- `RelacionesAnime`
- `DeteccionMultimedia`
- `AnalizadorNombres`
- `Nstd`
- `VersionadoSemantico`
- `NormalizacionUnicode`

Los datos no ejecutables, como tablas de relaciones, deben almacenarse como recursos del proyecto, no mezclarse con los archivos de implementación.

Al incorporar código de terceros distinto de los archivos heredados ya registrados, comprobar y conservar sus avisos y licencias propios. La licencia de un proyecto no sustituye las licencias independientes de sus componentes.

## Tecnologías

- C++23.
- CMake 3.25 o superior.
- Ninja como generador de compilación.
- MSVC 2022 x64 como toolchain principal en Windows.
- Qt 6.10 o superior.

Qt se utiliza directamente. No crear una capa de abstracción para sustituir el framework gráfico hipotéticamente en el futuro. Separar la lógica de dominio de los widgets cuando exista una razón funcional.

Componentes Qt previstos: Concurrent, Core, Gui, Network, Sql, Svg y Widgets. LinguistTools se utiliza para las herramientas de traducción; no se enlaza como biblioteca de ejecución.

## Idioma y nomenclatura

- El código nuevo se escribe en español: identificadores propios, comentarios y documentación.
- Tipos y clases: `PascalCase`.
- Métodos y funciones: `PascalCase`.
- Variables locales y parámetros: `camelCase`.
- Miembros privados y protegidos: prefijo `_` seguido de `camelCase`, por ejemplo, `_segundos`.
- Variables públicas: `camelCase`; evitar estado público mutable salvo necesidad justificada.
- Constantes: `MAYUSCULAS_CON_GUION_BAJO`.
- Valores de enums: `PascalCase`.
- Conservar exactamente los identificadores exigidos por APIs, protocolos, formatos de datos y bibliotecas externas.
- Seguir `docs/CONVENCIONES_CODIGO.md` como fuente única del estilo de código.
- Aplicar `.clang-format` al formatear C++. No reformatear archivos completos ni modificar código ajeno al cambio únicamente para imponer el estilo nuevo.

## Criterios de implementación

- Priorizar claridad, corrección, RAII y propiedad explícita de los recursos.
- Evitar asignaciones dinámicas, copias y trabajo innecesarios.
- No introducir frameworks o dependencias adicionales sin una necesidad demostrada.
- En CI, comprobar la compatibilidad real entre las versiones de Qt y sus instaladores; para Qt 6.11+ aplicar el criterio documentado en `docs/PROCESO_ITERACION.md`.
- No crear capas, interfaces o fábricas especulativas.
- Preferir componentes pequeños con responsabilidades claras.
- Mantener las opciones del compilador y la configuración de CMake centralizadas.
- Añadir los archivos nuevos al objetivo CMake correspondiente y comprobar explícitamente que todas las rutas `#include` se resuelven desde los directorios de inclusión de cada objetivo.
- No afirmar que una compilación o prueba se ha ejecutado si no se ha ejecutado realmente.

## Organización del repositorio

- Código C++: `src/`.
- Recursos gráficos y datos de ejecución: `res/`.
- Documentación de decisiones y procedencia: `docs/`.
- Instrucciones para agentes: `AGENTS.md` y `.agents/skills/`.
- Archivos locales de CLion y directorios de compilación no se versionan.

Conservar los recursos gráficos existentes salvo petición expresa de modificarlos o eliminarlos.
