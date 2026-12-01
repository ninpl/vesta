---
name: desarrollo-cpp-vesta
description: Convenciones para implementar y mantener módulos C++23 y Qt 6 dentro de Vesta.
---

# Desarrollo C++ en Vesta

## Antes de modificar

1. Leer `AGENTS.md` y las decisiones de `docs/DECISIONES.md`.
2. Revisar las declaraciones y usos existentes antes de crear APIs nuevas.
3. Identificar qué objetivo CMake debe incluir cada archivo.
4. Mantener el cambio limitado a la sección solicitada.

## Implementación

- Escribir código nuevo en español, salvo nombres oficiales de C++, Qt o APIs externas.
- Utilizar C++23 y Qt 6 directamente.
- Mantener las declaraciones en encabezados y las implementaciones en archivos fuente cuando corresponda.
- Usar `#pragma once` en encabezados.
- Evitar estado global mutable y propiedad de memoria ambigua.
- Utilizar contenedores y algoritmos estándar antes de añadir utilidades propias a `Nstd`.
- No copiar código de Taiga ni de las seis bibliotecas estudiadas. Implementar el comportamiento de forma independiente.
- No introducir una abstracción del framework gráfico mientras Qt sea la única implementación.

## Qt

- Conectar señales y slots con conexiones tipadas.
- Utilizar la propiedad parental de Qt para objetos visuales cuando sea adecuada.
- No mezclar lógica de dominio con widgets sin necesidad.
- No añadir `Q_OBJECT` si la clase no necesita el sistema de metaobjetos.
- Mantener los componentes Qt enlazados desde el CMake del proyecto.

## Comprobación

- Compilar con el preset disponible de MSVC x64.
- Revisar advertencias y errores antes de dar por terminado un cambio.
- Añadir pruebas cuando exista lógica independiente que merezca verificación.
- Declarar expresamente cualquier comprobación que no haya podido ejecutarse.
