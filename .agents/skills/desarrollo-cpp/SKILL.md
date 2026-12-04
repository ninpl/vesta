---
name: desarrollo-cpp-vesta
description: Convenciones para desarrollar Vesta en español, archivo por archivo, con C++23 y Qt 6.
---

# Desarrollo C++ en Vesta

## Antes de modificar

1. Leer `AGENTS.md`, `docs/DECISIONES.md`, `docs/CONVENCIONES_CODIGO.md`, `docs/PROCESO_ITERACION.md` y la procedencia existente en `docs/ORIGEN_TAIGA.md`.
2. Revisar los archivos de Vesta relacionados con el cambio.
3. Definir el comportamiento requerido y sus casos límite.
4. Consultar Taiga únicamente como referencia funcional cuando sea necesario; no copiar ni traducir mecánicamente su código.
5. Identificar las dependencias reales y el objetivo CMake que debe incluir el archivo.
6. Limitar cada iteración a un archivo o grupo pequeño y coherente.
7. No pasar al siguiente archivo hasta completar la lista de comprobación de `docs/PROCESO_ITERACION.md`.

## Desarrollo y nomenclatura

- Implementar las funcionalidades nuevas como código propio de Vesta.
- Traducir al español los identificadores propios, nombres de archivo, espacios de nombres, comentarios y documentación.
- Conservar los nombres de C++, STL, Qt y APIs externas.
- No traducir claves JSON, nombres de tablas, protocolos, endpoints ni valores que formen parte de contratos externos.
- No alterar la semántica de funciones existentes sin documentar el motivo.
- Los archivos heredados de terceros mantienen sus avisos y registro de procedencia.
- Registrar en `docs/ORIGEN_TAIGA.md` cualquier archivo de terceros que se incorpore realmente; el código nuevo de Vesta no se etiqueta como código de Taiga.
- Aplicar obligatoriamente `docs/CONVENCIONES_CODIGO.md` a todo código nuevo y a las partes modificadas.
- Aplicar `.clang-format` al formato C++; no reformatear archivos completos ajenos al cambio.
- Para formatear únicamente líneas modificadas, utilizar `git clang-format <rama-base> -- '*.cpp' '*.h'` con el script oficial de LLVM disponible en el `PATH`.
- Los miembros privados y protegidos utilizan prefijo `_` seguido de `camelCase`; no utilizar el sufijo `_`.

## Implementación

- Utilizar C++23 y Qt 6 directamente.
- Mantener las declaraciones en encabezados y las implementaciones en archivos fuente cuando corresponda.
- Usar `#pragma once` en encabezados.
- Aplicar llaves Allman y cuatro espacios de indentación.
- Utilizar documentación XML `/// <summary>` y `/// <para>` en los elementos declarados, con descripciones reales y sin bloques vacíos.
- Organizar los miembros mediante separadores de comentario; no utilizar `#pragma region` ni extensiones de regiones dependientes del compilador.
- Priorizar instrucciones sencillas inline, retornos anticipados y bucles de una sola operación en una línea.
- Evitar estado global mutable y propiedad de memoria ambigua.
- Utilizar contenedores y algoritmos estándar antes de añadir utilidades propias a `Nstd`.
- No introducir una abstracción del framework gráfico mientras Qt sea la única implementación.
- Seguir `docs/CONVENCIONES_CODIGO.md` como fuente única del estilo.

## Qt

- Conectar señales y slots con conexiones tipadas.
- Utilizar la propiedad parental de Qt para objetos visuales cuando sea adecuada.
- No mezclar lógica de dominio con widgets sin necesidad.
- No añadir `Q_OBJECT` si la clase no necesita el sistema de metaobjetos.
- Al usar `QString::replace` con `QRegularExpression`, pasar el reemplazo como `QStringLiteral(...)`; los literales `u"..."` no resuelven la sobrecarga de Qt 6 para este caso.

## Comprobación obligatoria por iteración

- Aplicar íntegramente `docs/PROCESO_ITERACION.md`; no sustituirlo por una revisión informal.
- Resolver cada `#include` de forma explícita: ruta relativa al archivo y directorios `target_include_directories` del objetivo que compila ese archivo. No asumir que una ruta válida para `Vesta` también lo es para `PruebasBase` u otro objetivo.
- Comprobar que todos los `.cpp`, encabezados, recursos y pruebas nuevos están asociados al objetivo CMake correcto.
- Comprobar que cada módulo Qt usado está declarado en `find_package` y enlazado al objetivo que lo necesita.
- Revisar declaraciones frente a definiciones, espacios de nombres, firmas, referencias, propiedad de recursos y advertencias.
- Configurar/recargar CMake después de cambiar su configuración; compilar `Vesta` y todos los objetivos afectados, incluidas las pruebas.
- Ejecutar CTest y las pruebas específicas afectadas. Una prueba que solo compila no cuenta como ejecutada.
- Revisar el diff completo y `git diff --check` antes de cerrar la iteración.
- No avanzar ni declarar el cambio verificado si una comprobación falla. Si el entorno no permite ejecutarla, indicar exactamente qué queda pendiente.
