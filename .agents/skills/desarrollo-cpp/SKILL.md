---
name: desarrollo-cpp-vesta
description: Convenciones para portar Taiga a Vesta en español, archivo por archivo, con C++23 y Qt 6.
---

# Desarrollo C++ en Vesta

## Antes de modificar

1. Leer `AGENTS.md`, `docs/DECISIONES.md` y `docs/ORIGEN_TAIGA.md`.
2. Consultar el archivo original de Taiga en el commit de referencia antes de portarlo.
3. Revisar declaraciones, referencias y usos existentes en Vesta.
4. Identificar las dependencias del archivo y el objetivo CMake que debe incluirlo.
5. Limitar cada iteración a un archivo o grupo pequeño y coherente.

## Portabilidad y traducción

- Portar el comportamiento de Taiga sin convertir el trabajo en una reimplementación independiente.
- Traducir identificadores propios, nombres de archivos, espacios de nombres, comentarios y documentación al español.
- Conservar los nombres de C++, STL, Qt y APIs externas.
- No traducir claves JSON, nombres de tablas, protocolos, endpoints ni valores que formen parte de contratos externos.
- Mantener la semántica original y documentar cualquier cambio funcional.
- Conservar el copyright y el aviso GPL del archivo de origen; añadir una nota de adaptación y fecha.
- Registrar el archivo de origen y el commit en `docs/ORIGEN_TAIGA.md`.
- No trasladar un archivo aislado si depende de tipos o utilidades que aún no existen: avanzar primero por sus prerrequisitos.

## Implementación

- Utilizar C++23 y Qt 6 directamente.
- Mantener las declaraciones en encabezados y las implementaciones en archivos fuente cuando corresponda.
- Usar `#pragma once` en encabezados.
- Evitar estado global mutable y propiedad de memoria ambigua.
- Utilizar contenedores y algoritmos estándar antes de añadir utilidades propias a `Nstd`.
- No introducir una abstracción del framework gráfico mientras Qt sea la única implementación.

## Qt

- Conectar señales y slots con conexiones tipadas.
- Utilizar la propiedad parental de Qt para objetos visuales cuando sea adecuada.
- No mezclar lógica de dominio con widgets sin necesidad.
- No añadir `Q_OBJECT` si la clase no necesita el sistema de metaobjetos.
- Mantener los componentes Qt enlazados desde CMake.

## Comprobación

- Revisar todos los símbolos traducidos y sus referencias.
- Compilar con el toolchain MSVC x64 configurado para Vesta.
- Revisar advertencias y errores antes de dar por terminado un cambio.
- Añadir pruebas cuando exista lógica independiente que merezca verificación.
- Declarar expresamente cualquier comprobación que no haya podido ejecutarse.
