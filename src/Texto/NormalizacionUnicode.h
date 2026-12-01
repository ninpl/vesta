#pragma once

#include <QString>

namespace Texto
{
    class NormalizacionUnicode final
    {
    public:
        enum class Forma
        {
            DescomposicionCanonica,
            ComposicionCanonica,
            DescomposicionCompatibilidad,
            ComposicionCompatibilidad
        };

        /// <summary>
        /// Normaliza una cadena usando la forma Unicode solicitada.
        /// </summary>
        [[nodiscard]] static QString Normalizar(
            const QString& texto,
            Forma forma = Forma::ComposicionCanonica
        );

        /// <summary>
        /// Aplica el plegado Unicode de mayúsculas y minúsculas sin eliminar acentos.
        /// </summary>
        [[nodiscard]] static QString PlegarCaso(const QString& texto);

        /// <summary>
        /// Comprueba la equivalencia canónica entre dos cadenas.
        /// </summary>
        [[nodiscard]] static bool SonEquivalentes(
            const QString& primero,
            const QString& segundo
        );

        /// <summary>
        /// Comprueba la equivalencia Unicode sin distinguir mayúsculas y minúsculas.
        /// </summary>
        [[nodiscard]] static bool SonEquivalentesSinDistinguirMayusculas(
            const QString& primero,
            const QString& segundo
        );
    };
}
