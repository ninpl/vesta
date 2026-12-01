# Procedencia del código

## Referencia funcional

- Proyecto: Taiga
- Autor original: Eren Okka
- Repositorio: https://github.com/erengy/taiga
- Rama: \`develop\`
- Versión declarada: 2.0.0
- Commit de referencia: \`6d94369f6d70ffffaabd3a9a1b862db3a44bd1cf\`

Taiga se utiliza como referencia funcional para conocer los comportamientos que Vesta debe ofrecer. El código nuevo de Vesta se implementa de forma propia y no debe copiarse ni traducirse mecánicamente desde el repositorio de Taiga.

## Archivos heredados registrados

Los siguientes archivos ya formaban parte de la base inicial de Vesta y conservan la procedencia indicada:

| Archivo en Vesta | Archivo de origen | Commit de origen | Estado |
|---|---|---|---|
| \`src/Base/Tiempo.h\` | \`src/base/chrono.hpp\` | \`6d94369f6d70ffffaabd3a9a1b862db3a44bd1cf\` | Adaptación heredada |
| \`src/Base/Tiempo.cpp\` | \`src/base/chrono.cpp\` | \`6d94369f6d70ffffaabd3a9a1b862db3a44bd1cf\` | Adaptación heredada |

Estos archivos conservan sus avisos de copyright y licencia. Su presencia no implica que las nuevas funcionalidades deban desarrollarse mediante traslación de código.

## Incorporación de código de terceros

Si en el futuro se decide incorporar código de Taiga u otro proyecto externo, registrar aquí cada archivo, su ruta y commit de origen, los avisos conservados y su licencia. No atribuir a Taiga el código escrito específicamente para Vesta.

La licencia del repositorio se encuentra en \`LICENSE\`. Los componentes de terceros pueden tener licencias y avisos independientes.
