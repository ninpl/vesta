# Convenciones de código Nineplus para Vesta

Estas convenciones definen el estilo de código del proyecto. Se aplican obligatoriamente a los archivos nuevos y a las partes que se modifiquen. Los nombres exigidos por C++, Qt, bibliotecas externas, protocolos y formatos de datos se conservan exactamente.

## Identidad y referencia de los archivos

- Los archivos de código `.h` y `.cpp` nuevos comienzan con una cabecera identificativa.
- Utilizar el nombre del archivo sin extensión, la fecha de creación, el autor y el proyecto.
- Formato:

```cpp
//-------------------------------------------------
//                    NombreArchivo
// 04/12/2026 ▪ Nineplus ▪ Nerve Link :: Vesta
//-------------------------------------------------
```

- La fecha debe corresponder a la creación del archivo. No actualizarla por cambios menores.
- No añadir una barra invertida al final de las líneas de la cabecera: en C++ una barra invertida al final de línea puede provocar la continuación de línea del preprocesador.
- No insertar cabeceras nuevas en archivos heredados o ajenos al cambio solo para uniformarlos.

## Organización de archivos e inclusiones

- Los encabezados utilizan `#pragma once`.
- Las declaraciones de una clase se colocan en `.h`; las implementaciones no triviales, en `.cpp`.
- Las funciones pequeñas y las plantillas pueden permanecer definidas en el encabezado cuando exista una razón técnica.
- Cada archivo debe tener una responsabilidad concreta.
- El archivo `.cpp` incluye primero su encabezado correspondiente para comprobar que este es autocontenido.
- Agrupar las inclusiones en bloques separados: biblioteca estándar, Qt y archivos propios del proyecto.
- Mantener las inclusiones ordenadas dentro de cada bloque.
- No depender de inclusiones transitivas: incluir directamente los encabezados de los símbolos utilizados.
- Se evita crear interfaces, fábricas, gestores o capas sin una necesidad funcional demostrada.
- Los archivos nuevos se añaden explícitamente al objetivo correspondiente de CMake. No se utilizan búsquedas globales de fuentes.

## Idioma y nomenclatura

- Los identificadores propios, comentarios y documentación se escriben en español.
- Espacios de nombres, tipos, clases, structs y enums: `PascalCase`.
- Métodos y funciones: `PascalCase`.
- Parámetros y variables locales: `camelCase`.
- Miembros privados y protegidos: prefijo `_` seguido de `camelCase`, por ejemplo, `_segundos`.
- Variables públicas: `camelCase`; evitar exponer estado mutable salvo necesidad justificada.
- Constantes: `MAYUSCULAS_CON_GUION_BAJO`.
- Valores de enumeraciones: `PascalCase`.
- Los nombres de archivo coinciden con el tipo principal que declaran.
- No utilizar identificadores reservados por la implementación, como los que contienen doble guion bajo o comienzan por guion bajo seguido de mayúscula.
- No traducir nombres de la biblioteca estándar, Qt, APIs externas ni contratos de datos.

## Estructura y formato

- Utilizar cuatro espacios de indentación. No utilizar tabuladores.
- Aplicar llaves Allman: la llave de apertura se coloca en una línea independiente.
- Mantener la misma disposición en namespaces, clases, structs, enums, funciones y bloques de control.
- No compactar declaraciones de tipos ni bloques complejos.
- Utilizar separadores de comentario para distinguir grupos de miembros dentro de clases. No utilizar `#pragma region` ni otras extensiones de regiones dependientes de un compilador.
- Los separadores deben identificar grupos reales, no decorar cada declaración aislada.
- Mantener los miembros organizados, cuando correspondan, en este orden:
  1. Constantes.
  2. Variables públicas.
  3. Variables privadas y protegidas.
  4. Propiedades conceptuales (métodos de lectura y escritura).
  5. Enums.
  6. Inicializadores y constructores.
  7. Actualizadores.
  8. Métodos públicos.
  9. Métodos privados y protegidos.
- Utilizar las etiquetas de acceso `public:`, `protected:` y `private:` donde corresponda sin sacrificar la agrupación lógica.
- En Qt, agrupar señales y slots en sus secciones específicas cuando existan.

Ejemplo de separador:

```cpp
//-------------------- Constantes --------------------
```

## Expresiones inline

- Priorizar expresiones inline cuando representen una única operación sencilla y sigan siendo legibles.
- Utilizar retornos anticipados para evitar anidamientos.
- Mantener condiciones sencillas en una línea, por ejemplo, `if (!correcto) return false;`.
- Mantener bucles cortos en una línea cuando su cuerpo sea una única operación, por ejemplo, `for (int i = 0; i < cantidad; i++) Procesar(i);`.
- Utilizar funciones inline dentro de la clase para getters triviales cuando resulte apropiado.
- No introducir bloques, saltos de línea ni llaves innecesarias en instrucciones sencillas.
- Los bloques con varias operaciones, lógica compleja, ramas extensas o efectos secundarios relevantes deben conservarse en varias líneas.
- No encadenar varias instrucciones independientes en una misma línea.
- No sacrificar legibilidad, depuración o seguridad de flujo para reducir líneas.
- El formateo automático debe seguir `.clang-format`; las decisiones que el formateador no pueda representar se rigen por este documento.

## Formateo automatizado

`.clang-format` es la configuración única del formateador. La comprobación de GitHub Actions utiliza clang-format 23.1.5 para que todos los PR a `main` se validen con la misma versión.

Para formatear únicamente las líneas modificadas de los archivos existentes, ejecutar desde la raíz del repositorio:

```bash
git clang-format main -- '*.cpp' '*.h'
```

Este comando necesita que el script oficial `git-clang-format` de LLVM esté disponible en el `PATH`. Sustituir `main` por la rama base correspondiente cuando se trabaje sobre otra rama.

Para previsualizar los cambios sin modificar los archivos:

```bash
git clang-format --diff main -- '*.cpp' '*.h'
```

En archivos nuevos o cuando se haya solicitado expresamente reformatear un archivo completo, se puede utilizar:

```bash
clang-format -i --style=file ruta/Archivo.cpp ruta/Archivo.h
```

No ejecutar el formateo completo sobre archivos heredados como parte de un cambio ordinario. La validación de CI revisa solo las líneas añadidas o modificadas en el PR y no reescribe commits automáticamente.

## Propiedades y acceso a datos

C++ no dispone de propiedades nativas equivalentes a las de C#. Para mantener la misma organización conceptual:

- Agrupar los getters y setters bajo la sección `Propiedades`.
- Los getters sencillos pueden ser inline y devolver directamente el miembro.
- Los setters sencillos pueden ser inline si no requieren validaciones o efectos adicionales.
- Utilizar `const` en getters que no modifican el estado.
- Utilizar `[[nodiscard]]` cuando ignorar el resultado pueda provocar un error de uso.
- No crear getters o setters mecánicos si no aportan encapsulación ni forman parte de una API necesaria.

## Enums y tipos

- Preferir `enum class` para enumeraciones propias, salvo que exista una razón de compatibilidad para utilizar otra forma.
- Declarar los valores de enum en líneas separadas.
- Utilizar `PascalCase` para los valores.
- Mantener Allman en la declaración y cierre de enums.

## Documentación y comentarios

Utilizar documentación XML con comentarios `///`, siguiendo el formato preferido de Nineplus:

```cpp
/// <summary>
/// <para>Descripción concreta del elemento.</para>
/// </summary>
```

- Documentar clases, constantes, variables miembro, enums y métodos.
- Documentar los parámetros mediante `<param name="nombre">` y los valores de retorno mediante `<returns>` cuando corresponda.
- Documentar también los miembros privados cuando su responsabilidad, significado o restricciones no sean evidentes.
- Las descripciones deben ser concretas y aportar información real.
- No dejar bloques de documentación vacíos ni utilizar etiquetas `<para>` sin contenido.
- No repetir literalmente el nombre o la implementación en la descripción.
- Las variables locales no necesitan documentación XML individual; utilizar comentarios normales solo para explicar intención o decisiones no evidentes.
- Los comentarios explican intención, contrato o decisiones; no narran línea por línea lo que ya expresa el código.

## C++ y recursos

- El estándar del proyecto es C++23.
- Priorizar RAII, propiedad explícita, tipos adecuados y duración de vida clara.
- Evitar estado global mutable, copias, asignaciones y trabajo innecesarios.
- Preferir la biblioteca estándar antes que incorporar utilidades propias o nuevas dependencias.
- Los errores deben tratarse en el nivel que pueda resolverlos; no se silencian excepciones ni resultados fallidos.
- No añadir `Q_OBJECT` si la clase no necesita el sistema de metaobjetos de Qt.

## Qt

- Qt se utiliza directamente como framework de escritorio.
- Las señales y conexiones se escriben con la sintaxis tipada de Qt.
- Los objetos visuales aprovechan la propiedad parental de Qt cuando corresponde.
- La lógica de dominio no se introduce en widgets salvo que exista una razón funcional.

## Cambios y compatibilidad

- Aplicar el estilo completo a los archivos nuevos.
- En archivos existentes, mantener el formato histórico fuera de las líneas directamente afectadas.
- No realizar reformateos globales ni renombrados masivos como consecuencia de esta guía.
- Los cambios de nomenclatura en código existente deben limitarse al alcance solicitado y revisar todas las referencias afectadas.
- Conservar los avisos y la procedencia de código heredado o de terceros.
- Cada archivo nuevo se incorpora a CMake y se comprueba en todos los objetivos que lo utilizan.
- Se compila el objetivo afectado antes de dar por terminada una sección.
- No se declara una prueba o compilación como realizada si no se ha ejecutado realmente.
