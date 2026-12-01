#pragma once

#include <QSettings>
#include <QString>
#include <QVariant>

namespace Base
{
    class Configuracion final
    {
    public:
        explicit Configuracion(QString archivo);

        Configuracion(const Configuracion&) = delete;
        Configuracion& operator=(const Configuracion&) = delete;

        [[nodiscard]] QVariant Obtener(const QString& clave,
                                       const QVariant& valorPorDefecto = {}) const;
        [[nodiscard]] bool Contiene(const QString& clave) const;

        void Establecer(const QString& clave, const QVariant& valor);
        void Eliminar(const QString& clave);

        /// <summary>
        /// Fuerza la escritura de los cambios y comunica cualquier error de acceso.
        /// </summary>
        [[nodiscard]] bool Sincronizar(QString* error = nullptr);

        [[nodiscard]] QString Archivo() const;

    private:
        QSettings ajustes_;
    };
}
