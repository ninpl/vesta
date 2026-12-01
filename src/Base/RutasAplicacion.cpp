#include "RutasAplicacion.h"

#include <QDir>
#include <QStandardPaths>

namespace
{
    bool CrearDirectorio(const QString& ruta, QString* error)
    {
        if (ruta.isEmpty())
        {
            if (error)
                *error = QStringLiteral("Qt no ha proporcionado una ruta de escritura para Vesta.");

            return false;
        }

        if (QDir().mkpath(ruta))
            return true;

        if (error)
            *error = QStringLiteral("No se pudo crear el directorio: %1").arg(ruta);

        return false;
    }
}

namespace Base
{
    bool RutasAplicacion::Inicializar(QString* error)
    {
        const QString directorios[] = {
            DirectorioDatos(),
            DirectorioConfiguracion(),
            DirectorioCache(),
            DirectorioRegistros()
        };

        for (const QString& directorio : directorios)
        {
            if (!CrearDirectorio(directorio, error))
                return false;
        }

        if (error)
            error->clear();

        return true;
    }

    QString RutasAplicacion::DirectorioDatos()
    {
        return QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    }

    QString RutasAplicacion::DirectorioConfiguracion()
    {
        return QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    }

    QString RutasAplicacion::DirectorioCache()
    {
        return QStandardPaths::writableLocation(QStandardPaths::CacheLocation);
    }

    QString RutasAplicacion::DirectorioRegistros()
    {
        return QDir(DirectorioDatos()).filePath(QStringLiteral("Registros"));
    }

    QString RutasAplicacion::ArchivoConfiguracion()
    {
        return QDir(DirectorioConfiguracion()).filePath(QStringLiteral("configuracion.ini"));
    }

    QString RutasAplicacion::ArchivoRegistro()
    {
        return QDir(DirectorioRegistros()).filePath(QStringLiteral("Vesta.log"));
    }
}
