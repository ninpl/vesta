#include "Configuracion.h"

#include <utility>

namespace Base
{
    Configuracion::Configuracion(QString archivo)
        : ajustes_(std::move(archivo), QSettings::IniFormat)
    {
        ajustes_.setFallbacksEnabled(false);
    }

    QVariant Configuracion::Obtener(const QString& clave, const QVariant& valorPorDefecto) const
    {
        return ajustes_.value(clave, valorPorDefecto);
    }

    bool Configuracion::Contiene(const QString& clave) const
    {
        return ajustes_.contains(clave);
    }

    void Configuracion::Establecer(const QString& clave, const QVariant& valor)
    {
        ajustes_.setValue(clave, valor);
    }

    void Configuracion::Eliminar(const QString& clave)
    {
        ajustes_.remove(clave);
    }

    bool Configuracion::Sincronizar(QString* error)
    {
        ajustes_.sync();

        switch (ajustes_.status())
        {
            case QSettings::NoError:
                if (error)
                    error->clear();
                return true;

            case QSettings::AccessError:
                if (error)
                    *error = QStringLiteral("No se pudo acceder al archivo de configuración: %1")
                        .arg(ajustes_.fileName());
                return false;

            case QSettings::FormatError:
                if (error)
                    *error = QStringLiteral("El archivo de configuración tiene un formato no válido: %1")
                        .arg(ajustes_.fileName());
                return false;
        }

        if (error)
            *error = QStringLiteral("Se produjo un error desconocido al guardar la configuración.");

        return false;
    }

    QString Configuracion::Archivo() const
    {
        return ajustes_.fileName();
    }
}
