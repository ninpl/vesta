# Decisiones de arquitectura

Este documento recoge decisiones que afectan a la estructura general de Vesta. Se actualiza cuando una decisión cambia, no cada vez que se implementa una clase.

## 001 — Taiga como referencia funcional

**Estado:** aceptada.

Taiga 2.0, rama \`develop\`, sirve como referencia funcional para definir el comportamiento y el alcance de Vesta. El código nuevo se diseña e implementa dentro de Vesta, archivo por archivo y en español; no se parte del código fuente de Taiga ni se traducen sus archivos mecánicamente.

- Referencia: https://github.com/erengy/taiga
- Commit de referencia: \`6d94369f6d70ffffaabd3a9a1b862db3a44bd1cf\`

Los archivos \`src/Base/Tiempo.h\` y \`src/Base/Tiempo.cpp\` son adaptaciones heredadas que ya estaban presentes en la base inicial. Su origen se conserva documentado en \`docs/ORIGEN_TAIGA.md\`. No se utilizarán como plantilla para el desarrollo de nuevas funcionalidades.

## 002 — Qt como framework gráfico directo

**Estado:** aceptada.

Vesta utiliza Qt 6 directamente para la aplicación de escritorio. No se crea una interfaz intermedia para ocultar Qt ni se diseña una sustitución hipotética del framework.

La lógica de dominio se mantendrá separada de los widgets cuando aporte una ventaja real.

## 003 — Los seis módulos forman parte de src

**Estado:** aceptada.

Las siguientes funcionalidades se desarrollarán como código propio dentro de \`src/\`:

| Módulo | Responsabilidad |
|---|---|
| \`RelacionesAnime\` | Resolver relaciones, equivalencias y redirecciones entre episodios o identificadores |
| \`DeteccionMultimedia\` | Detectar reproductores y contenido multimedia en ejecución |
| \`AnalizadorNombres\` | Interpretar nombres de archivos y extraer sus datos |
| \`Nstd\` | Reunir utilidades internas pequeñas que realmente necesite el proyecto |
| \`VersionadoSemantico\` | Analizar y comparar versiones semánticas |
| \`NormalizacionUnicode\` | Centralizar la normalización y comparación de texto Unicode |

No se incorporan como submódulos. Los datos que acompañen a estos módulos se almacenarán como recursos del proyecto. Si se incorpora código de terceros, se respetan sus licencias y avisos originales.

## 004 — Configuración de compilación

**Estado:** aceptada.

- C++23.
- CMake 3.25 o superior.
- Ninja.
- MSVC 2022 x64 como entorno principal.
- Qt 6.10 o superior.

La ruta de Qt se configura localmente mediante la variable de entorno \`VESTA_QT_DIR\`; no se guardan rutas específicas de una máquina en el repositorio.

## 005 — Idioma y compatibilidad

**Estado:** aceptada.

Los identificadores internos del código nuevo se escriben en español. Los nombres impuestos por Qt, C++, servicios externos, protocolos, formatos y esquemas de datos permanecen intactos para no romper la compatibilidad.

Cada grupo de archivos se revisa y compila antes de continuar con el siguiente.

## 006 — Rutas persistentes de la aplicación

**Estado:** aceptada.

Vesta obtiene las ubicaciones de datos, configuración y caché mediante \`QStandardPaths\`. No construye rutas a partir del perfil de Windows ni presupone que los datos estén junto al ejecutable.

Los directorios necesarios se crean durante el arranque. Los recursos distribuidos con la aplicación permanecen separados de los datos modificables del usuario.

## 007 — Registro centralizado

**Estado:** aceptada.

El registro utiliza el mecanismo de mensajes de Qt para guardar información, advertencias y errores en un archivo dentro del directorio de datos de Vesta. El receptor anterior de Qt se conserva y se restaura al detener el registro.

El registro no debe impedir el arranque de la aplicación si el archivo no puede abrirse; en ese caso se notifica al usuario y se mantiene la salida de depuración disponible.

## 008 — Configuración persistente

**Estado:** aceptada.

La configuración utiliza un archivo INI en el directorio de configuración del usuario. La clase de configuración expone operaciones explícitas de lectura, escritura, eliminación y sincronización; no entrega el objeto interno de Qt al resto de la aplicación.

La geometría de la ventana principal se guarda al cerrarse y se restaura al iniciar.


## 009 — Correspondencia visual con Taiga

**Estado:** aceptada.

La estructura y la experiencia visual de cada apartado de Vesta deben corresponderse con su equivalente en Taiga 2.0, usando el commit de referencia fijado en \`AGENTS.md\`. La revisión incluye navegación, barras contextuales, paneles, tablas, menús, controles y estados.

La implementación sigue siendo código propio de Vesta. Se permite preparar con placeholders las zonas de funciones todavía no implementadas, siempre que indiquen su estado pendiente y las acciones permanezcan desactivadas. No se muestran resultados ni actividad inventados.
