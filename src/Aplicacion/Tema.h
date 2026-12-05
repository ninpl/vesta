#pragma once

#include <QColor>
#include <QIcon>
#include <QString>

namespace Aplicacion
{
    class Tema final
    {
    public:
        /// <summary>
        /// <para>Aplica el esquema visual solicitado y actualiza la hoja de estilos global.</para>
        /// </summary>
        static void Aplicar(const QString& esquema);

        /// <summary>
        /// <para>Devuelve el nombre del tema base de Vesta.</para>
        /// </summary>
        [[nodiscard]] static QString Nombre();

        /// <summary>
        /// <para>Devuelve el esquema seleccionado: sistema, claro u oscuro.</para>
        /// </summary>
        [[nodiscard]] static QString Esquema();

        /// <summary>
        /// <para>Color de error utilizado por los componentes de la interfaz.</para>
        /// </summary>
        [[nodiscard]] static QColor ColorError();

        /// <summary>
        /// <para>Crea un icono SVG que adopta el color de texto del esquema activo.</para>
        /// </summary>
        [[nodiscard]] static QIcon Icono(const QString& nombre);

    private:
        static void AplicarEstilos();
    };
} // namespace Aplicacion
