#pragma once

#include <QString>

namespace Base
{
    class RutasAplicacion final
    {
    public:
        /// <summary>
        /// Crea los directorios que Vesta necesita para almacenar sus datos.
        /// </summary>
        [[nodiscard]] static bool Inicializar(QString* error = nullptr);

        [[nodiscard]] static QString DirectorioDatos();
        [[nodiscard]] static QString DirectorioConfiguracion();
        [[nodiscard]] static QString DirectorioCache();
        [[nodiscard]] static QString DirectorioRegistros();

        [[nodiscard]] static QString ArchivoConfiguracion();
        [[nodiscard]] static QString ArchivoRegistro();
    };
}
