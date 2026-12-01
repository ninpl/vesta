---
name: desarrollo-cpp-vesta
description: Convenciones para desarrollar Vesta en español, archivo por archivo, con C++23 y Qt 6.
---

# Desarrollo C++ en Vesta

## Antes de modificar

1. Leer \`AGENTS.md\`, \`docs/DECISIONES.md\`, \`docs/CONVENCIONES_CODIGO.md\` y la procedencia existente en \`docs/ORIGEN_TAIGA.md\`.
2. Revisar los archivos de Vesta relacionados con el cambio.
3. Definir el comportamiento requerido y sus casos límite.
4. Consultar Taiga únicamente como referencia funcional cuando sea necesario; no copiar ni traducir mecánicamente su código.
5. Identificar las dependencias reales y el objetivo CMake que debe incluir el archivo.
6. Limitar cada iteración a un archivo o grupo pequeño y coherente.

## Desarrollo y nomenclatura

- Implementar las funcionalidades nuevas como código propio de Vesta.
- Traducir al español los identificadores propios, nombres de archivo, espacios de nombres, comentarios y documentación.
- Conservar los nombres de C++, STL, Qt y APIs externas.
- No traducir claves JSON, nombres de tablas, protocolos, endpoints ni valores que formen parte de contratos externos.
- No alterar la semántica de funciones existentes sin documentar el motivo.
- Los archivos heredados de terceros mantienen sus avisos y registro de procedencia.
- Registrar en \`docs/ORIGEN_TAIGA.md\` cualquier archivo de terceros que se incorpore realmente; el código nuevo de Vesta no se etiqueta como código de Taiga.

## Implementación

- Utilizar C++23 y Qt 6 directamente.
- Mantener las declaraciones en encabezados y las implementaciones en archivos fuente cuando corresponda.
- Usar \`#pragma once\` en encabezados.
- Evitar estado global mutable y propiedad de memoria ambigua.
- Utilizar contenedores y algoritmos estándar antes de añadir utilidades propias a \`Nstd\`.
- No introducir una abstracción del framework gráfico mientras Qt sea la única implementación.
- Seguir \`docs/CONVENCIONES_CODIGO.md\`.

## Qt

- Conectar señales y slots con conexiones tipadas.
- Utilizar la propiedad parental de Qt para objetos visuales cuando sea adecuada.
- No mezclar lógica de dominio con widgets sin necesidad.
- No añadir \`Q_OBJECT\` si la clase no necesita el sistema de metaobjetos.

## Comprobación

- Revisar todos los símbolos traducidos y sus referencias.
- Compilar con el toolchain MSVC x64 configurado para Vesta.
- Revisar advertencias y errores antes de dar por terminado un cambio.
- Añadir pruebas cuando exista lógica independiente que merezca verificación.
- Declarar expresamente cualquier comprobación que no haya podido ejecutarse.
