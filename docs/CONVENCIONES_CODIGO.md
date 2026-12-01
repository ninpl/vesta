# Convenciones de código de Vesta

Estas convenciones se aplican al código nuevo y a los archivos que se vayan reorganizando. Los nombres exigidos por C++, Qt, bibliotecas externas, protocolos y formatos de datos se conservan exactamente.

## Idioma y nombres

- Los identificadores propios, comentarios y documentación se escriben en español.
- Los espacios de nombres, tipos y clases utilizan \`PascalCase\`.
- Los métodos y funciones utilizan \`PascalCase\`.
- Los parámetros y variables locales utilizan \`camelCase\`.
- Los miembros privados terminan en guion bajo, por ejemplo, \`segundos_\`.
- Los nombres de archivo coinciden con el tipo principal que declaran.
- No se traducen nombres de la biblioteca estándar, Qt, APIs externas ni contratos de datos.

## Organización de archivos

- Los encabezados utilizan \`#pragma once\`.
- Las declaraciones públicas se colocan en \`.h\`; las implementaciones no triviales, en \`.cpp\`.
- Las funciones pequeñas y las plantillas pueden permanecer definidas en el encabezado cuando sea necesario.
- Cada archivo debe tener una responsabilidad concreta.
- Se evita crear interfaces, fábricas, gestores o capas sin una necesidad funcional demostrada.
- Los archivos nuevos se añaden explícitamente al objetivo correspondiente de CMake. No se utilizan búsquedas globales de fuentes.

## C++ y recursos

- El estándar del proyecto es C++23.
- Se priorizan RAII, propiedad explícita y tipos estándar.
- Se evitan estado global mutable, copias y asignaciones innecesarias.
- Se prefiere la biblioteca estándar antes que incorporar utilidades propias o nuevas dependencias.
- Los errores deben tratarse en el nivel que pueda resolverlos; no se silencian excepciones ni resultados fallidos.
- No se añade \`Q_OBJECT\` si la clase no necesita el sistema de metaobjetos de Qt.

## Qt

- Qt se utiliza directamente como framework de escritorio.
- Las señales y conexiones se escriben con la sintaxis tipada de Qt.
- Los objetos visuales aprovechan la propiedad parental de Qt cuando corresponde.
- La lógica de dominio no se introduce en widgets salvo que exista una razón concreta.

## Comentarios y documentación

- Los métodos públicos o cuyo contrato no resulte evidente pueden documentarse con \`/// <summary>\`.
- Las variables solo reciben comentarios \`///\` cuando su propósito o restricción no se deduce claramente del nombre y del contexto.
- Los comentarios explican intención, contrato o decisiones; no repiten literalmente la instrucción siguiente.
- No se documenta cada getter o variable de forma mecánica.

## Cambios y comprobación

- Los cambios se realizan por pasos pequeños y coherentes.
- Se revisan las referencias de cada símbolo modificado.
- Cada archivo nuevo se incorpora a CMake.
- Se compila el objetivo afectado antes de dar por terminada una sección.
- No se declara una prueba o compilación como realizada si no se ha ejecutado.
