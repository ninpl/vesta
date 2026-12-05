# Proceso obligatorio de iteración y comprobación

Este proceso se aplica a cada cambio de Vesta, incluidos los cambios pequeños. Su objetivo es detectar errores de integración antes de continuar con el siguiente archivo o funcionalidad.

## 1. Antes de editar

1. Leer las instrucciones de \`AGENTS.md\` y esta skill.
2. Inspeccionar los archivos que se van a modificar y sus dependencias reales.
3. Identificar los objetivos CMake afectados: aplicación, pruebas u otros ejecutables/bibliotecas.
4. Anotar qué comportamiento debe conservarse y qué comprobaciones demostrarán que el cambio funciona.
5. No editar basándose únicamente en un fragmento aislado: comprobar las declaraciones, definiciones y usos reales.

## 2. Durante la implementación

### Correspondencia de interfaz

- Contrastar cada página con su widget equivalente en el commit de Taiga fijado en \`AGENTS.md\` antes de editarla.
- Mantener la barra contextual superior, sus controles y la separación del contenido como en \`PageWidget\`; respetar la distribución específica de cada página.
- Crear zonas placeholder solo para componentes previstos y sin backend, marcando el estado pendiente y desactivando acciones no disponibles.
- Añadir pruebas que comprueben las zonas de la interfaz y el estado de los controles todavía no implementados.


### Archivos e inclusiones

- Añadir cada archivo nuevo al objetivo CMake que realmente lo compila.
- Para cada \`#include\`, comprobar la ruta exacta desde el archivo que incluye y los directorios de búsqueda configurados para ese objetivo.
- No asumir que una cabecera se encuentra por estar dentro de \`src/\`: CMake debe exponer el directorio raíz correcto mediante \`target_include_directories\`.
- Revisar las inclusiones de todos los objetivos afectados por separado. Una ruta puede resolver en \`Vesta\` y fallar en \`PruebasBase\`.
- Incluir directamente las cabeceras de los símbolos utilizados; no depender accidentalmente de inclusiones transitivas.
- Verificar que las declaraciones de los \`.h\` coinciden exactamente con las definiciones de los \`.cpp\`, incluidos espacio de nombres, parámetros, calificadores y tipos de retorno.

**Caso de prevención concreto:** si \`src/Aplicacion/Aplicacion.cpp\` contiene \`#include "Base/Configuracion.h"\`, esa forma de inclusión necesita que el directorio \`src\` esté en las rutas de inclusión del objetivo que compila \`Aplicacion.cpp\`. No basta con que el archivo exista en el repositorio. Repetir la comprobación para cada objetivo, no copiar a ciegas la configuración de otro.

### CMake y dependencias

- Mantener explícita la lista de fuentes, encabezados, recursos y pruebas de cada objetivo.
- Revisar \`target_include_directories\` por objetivo; no añadir rutas globales indiscriminadamente.
- Si se utiliza una biblioteca Qt, comprobar tanto su componente en \`find_package(Qt6 ...)\` como el enlace \`Qt6::...\` en el objetivo correspondiente, cuando proceda.
- Comprobar que las opciones de compilación y el estándar C++ se aplican a todos los objetivos afectados.
- Tras modificar CMake, recargar o volver a configurar el proyecto antes de compilar.

### Integridad del cambio

- Revisar todos los usos de los símbolos creados, renombrados o eliminados.
- Comprobar propiedad y duración de vida de objetos, RAII, rutas de error y casos límite.
- Mantener intactos los comportamientos existentes que no formen parte del cambio.
- Añadir o ampliar pruebas para lógica que pueda verificarse de forma aislada.

### Instaladores de Qt en CI

- No asumir que la última versión de `aqtinstall` publicada es compatible con la versión de Qt fijada en el proyecto. Comprobar el formato real del repositorio Qt y las incidencias upstream antes de fijar la herramienta.
- Qt 6.11+ cambió la ubicación de `Updates.xml` a subdirectorios específicos por arquitectura. `aqtinstall` 3.3.0 no resuelve esa estructura; para Qt 6.12.1, el flujo fija la corrección integrada en `miurahr/aqtinstall` mediante el commit `8c3695d4a4e1ceabf6a74dc6c79681656dc6b74b`.
- Mantener `archives` limitado a los paquetes realmente requeridos por los componentes Qt del proyecto. No instalar todos los módulos por comodidad ni quitar dependencias necesarias para compilar.

## 3. Puerta de verificación antes de avanzar

La iteración no se considera terminada hasta completar todos los puntos aplicables:

1. **Configuración:** CMake configura correctamente con el perfil MSVC x64 de Vesta.
2. **Compilación:** compilar \`Vesta\` y todos los objetivos afectados. Compilar también \`PruebasBase\` cuando esté habilitado \`BUILD_TESTING\`.
3. **Pruebas:** ejecutar CTest en el directorio de compilación utilizado, con salida de errores:
   \`ctest --test-dir <directorio-de-compilacion> --output-on-failure -C Debug\`.
4. **Advertencias:** revisar el resultado completo de compilación; no ignorar advertencias nuevas ni ocultar errores.
5. **Diff:** revisar el diff completo y comprobar espacios/conflictos con \`git diff --check\`.
6. **Coherencia:** confirmar que no falta ningún archivo en CMake y que los cambios de documentación/instrucciones corresponden al código real.
7. **CI:** cuando exista una ejecución de integración continua para el commit, comprobar que ha terminado correctamente; no asumir que el mero envío del commit equivale a una compilación correcta.

En CLion, utilizar el perfil de Vesta ya configurado. No crear un perfil alternativo para esquivar un fallo. Construir explícitamente todos los objetivos afectados y ejecutar las pruebas desde el mismo directorio de compilación.

## 4. Regla de iteración

- Completar y verificar una unidad pequeña antes de empezar la siguiente.
- Si falla una comprobación, detener el avance, localizar la causa y corregirla en esa misma iteración.
- Después de corregir, repetir desde la comprobación afectada y volver a revisar el diff.
- No declarar «compilado», «probado» o «correcto» algo que solo se haya inspeccionado en GitHub.
- Si el entorno de trabajo no permite ejecutar una comprobación, indicar qué comando o prueba queda pendiente y qué evidencia sí se ha obtenido.
- No trasladar al usuario errores de integración evitables mediante inspección estática, configuración de CMake o CI disponible.
- Si una solución nueva resulta correcta y generalizable, incorporar la regla a esta documentación o a la skill en la misma iteración, evitando duplicados.

## 5. Cierre

Una iteración solo se cierra cuando el cambio está integrado, las comprobaciones aplicables pasan y el resultado se resume con:
- archivos modificados;
- comportamiento añadido o corregido;
- compilación y pruebas realmente ejecutadas;
- cualquier limitación o comprobación pendiente.
