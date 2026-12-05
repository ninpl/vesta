# Procedencia del código

## Referencia funcional

- Proyecto: Taiga
- Autor original: Eren Okka
- Repositorio: https://github.com/erengy/taiga
- Rama: `develop`
- Versión declarada: 2.0.0
- Commit de referencia: `6d94369f6d70ffffaabd3a9a1b862db3a44bd1cf`

Taiga se utiliza como referencia funcional para conocer los comportamientos que Vesta debe ofrecer. El código nuevo de Vesta se implementa de forma propia y no debe copiarse ni traducirse mecánicamente desde el repositorio de Taiga.

## Archivos heredados registrados

Los siguientes archivos ya formaban parte de la base inicial de Vesta y conservan la procedencia indicada:

| Archivo en Vesta | Archivo de origen | Commit de origen | Estado |
|---|---|---|---|
| `src/Base/Tiempo.h` | `src/base/chrono.hpp` | `6d94369f6d70ffffaabd3a9a1b862db3a44bd1cf` | Adaptación heredada |
| `src/Base/Tiempo.cpp` | `src/base/chrono.cpp` | `6d94369f6d70ffffaabd3a9a1b862db3a44bd1cf` | Adaptación heredada |

Estos archivos conservan sus avisos de copyright y licencia. Su presencia no implica que las nuevas funcionalidades deban desarrollarse mediante traslación de código.

## Incorporación de código de terceros

Si en el futuro se decide incorporar código de Taiga u otro proyecto externo, registrar aquí cada archivo, su ruta y commit de origen, los avisos conservados y su licencia. No atribuir a Taiga el código escrito específicamente para Vesta.

La licencia del repositorio se encuentra en `LICENSE`. Los componentes de terceros pueden tener licencias y avisos independientes.


## Recurso de datos de relaciones de anime

- Proyecto de origen: [anime-relations](https://github.com/erengy/anime-relations).
- Commit incorporado: `e8fe2b20e31beee06d67467abcc2a405742128f2`.
- Archivo original: `anime-relations.txt`.
- Archivo en Vesta: `res/Datos/RelacionesAnime.txt`.
- Versión declarada: `1.3.0`.
- Fecha declarada de actualización de los datos: `2026-10-19`.
- Licencia del conjunto de datos: CC0 1.0 Universal, conservada en `res/Licencias/RelacionesAnime-CC0.txt`.

Solo se incorpora el conjunto de datos, no código fuente de Taiga ni del repositorio anime-relations. El recurso se integra en Qt mediante `res/Recursos.qrc`; la lógica de lectura, validación e indexación está implementada dentro de Vesta.


## Catálogo de aplicaciones multimedia

- Proyecto de origen: [Anisthesia](https://github.com/erengy/anisthesia).
- Commit de referencia: `7d5ac4bc83f223881260bb12dbf823b4ad22b905`.
- Archivo original: `data/players.anisthesia`.
- Recurso adaptado en Vesta: `res/Datos/ReproductoresMultimedia.json`.
- El archivo de datos original declara expresamente que su contenido es de dominio público.

Se ha adaptado únicamente la información declarativa de nombres, clases de ventana, ejecutables, tipo de aplicación y formatos de extracción del título de ventana. No se incorpora código fuente de Anisthesia ni se añade esa biblioteca como dependencia. La enumeración de ventanas y procesos y la validación y aplicación de los patrones son código propio de Vesta.

## Consulta de navegadores mediante UI Automation

- Referencia funcional: Anisthesia, commit 7d5ac4bc83f223881260bb12dbf823b4ad22b905, estrategia ui_automation y archivo src/win_ui_automation.cpp.
- Vesta implementa de forma propia la consulta del nombre accesible de la ventana, el valor del control de dirección y los nombres de las pestañas mediante Windows UI Automation.
- No se incorpora código fuente de Anisthesia. La búsqueda se limita al árbol de controles de la ventana detectada, omite el documento web y aplica límites de profundidad, cantidad de elementos y tiempo de respuesta.


## Sistema visual y tema Vesta

- Proyecto de origen: [Taiga](https://github.com/erengy/taiga).
- Commit de referencia: `6d94369f6d70ffffaabd3a9a1b862db3a44bd1cf`.
- Licencia del código de origen: GPL-3.0-or-later.

| Archivo de Taiga | Adaptación en Vesta | Alcance |
|---|---|---|
| `src/gui/utils/theme.cpp` | `src/Aplicacion/Tema.cpp` | Paletas claro/oscuro, conversión de colores a QSS y sustitución de marcadores `@name`, adaptadas a las preferencias y recursos de Vesta |
| `src/resources/styles/main.qss` | `res/Estilos/main.qss` | Estructura general de menús, barra de herramientas, navegación, tablas y barra de estado, adaptada a los controles de Vesta |
| `src/resources/styles/theme.qss` | `res/Estilos/theme.qss` | Reglas de colores adaptativos para separadores, selección, estados, progreso y reproducción |

El tema base de Vesta se denomina **Vesta**. Sus paletas claro y oscuro conservan los mismos valores de Taiga, incluidos los colores con transparencia usados para bordes, separadores, alternancia, hover y selección. Vesta mantiene su propia integración con la configuración, sus nombres de controles y sus recursos Qt.

Los archivos adaptados conservan la atribución a Eren Okka y la referencia a la licencia GPL-3.0-or-later en sus cabeceras. No se incorpora el resto del sistema de interfaz de Taiga como dependencia.
