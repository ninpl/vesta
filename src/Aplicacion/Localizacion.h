#pragma once

#include <QString>

namespace Aplicacion
{
    class Localizacion final
    {
    public:
        /// <summary>
        /// <para>Instala la traducción solicitada; el español es el idioma fuente de Vesta.</para>
        /// </summary>
        [[nodiscard]] static bool Aplicar(const QString& idioma);

        /// <summary>
        /// <para>Devuelve el idioma efectivo actualmente instalado.</para>
        /// </summary>
        [[nodiscard]] static QString Idioma();

        /// <summary>
        /// <para>Resuelve el idioma de la interfaz a partir de la configuración regional del sistema.</para>
        /// </summary>
        [[nodiscard]] static QString Resolver(const QString& idioma);

        /// <summary>
        /// <para>Traduce una etiqueta mediante el catálogo general de Vesta.</para>
        /// </summary>
        [[nodiscard]] static QString Texto(const char* texto);
        [[nodiscard]] static QString Texto(const QString& texto);
    };
} // namespace Aplicacion
