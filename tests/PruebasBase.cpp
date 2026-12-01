#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QDebug>

#include "Base/Configuracion.h"
#include "Base/Registro.h"
#include "Base/RutasAplicacion.h"

namespace
{
    int Fallar(const QString& mensaje)
    {
        qCritical().noquote() << mensaje;
        return 1;
    }
}

int main(int argc, char* argv[])
{
    QCoreApplication aplicacion(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("VestaPruebas"));
    QStandardPaths::setTestModeEnabled(true);

    QString error;
    if (!Base::RutasAplicacion::Inicializar(&error))
        return Fallar(QStringLiteral("[ERROR] Rutas: %1").arg(error));

    if (!QDir(Base::RutasAplicacion::DirectorioDatos()).exists() ||
        !QDir(Base::RutasAplicacion::DirectorioConfiguracion()).exists() ||
        !QDir(Base::RutasAplicacion::DirectorioCache()).exists() ||
        !QDir(Base::RutasAplicacion::DirectorioRegistros()).exists())
    {
        return Fallar(QStringLiteral("[ERROR] No se crearon todos los directorios de Vesta."));
    }

    QTemporaryDir temporal;
    if (!temporal.isValid())
        return Fallar(QStringLiteral("[ERROR] No se pudo crear el directorio temporal de pruebas."));

    const QString archivoConfiguracion = QDir(temporal.path()).filePath(QStringLiteral("configuracion.ini"));
    const QByteArray geometria = QByteArray::fromHex("010203040506");

    {
        Base::Configuracion configuracion(archivoConfiguracion);
        configuracion.Establecer(QStringLiteral("Interfaz/Ventana/Geometria"), geometria);
        configuracion.Establecer(QStringLiteral("Biblioteca/Directorio"), QStringLiteral("C:/Biblioteca"));

        if (!configuracion.Sincronizar(&error))
            return Fallar(QStringLiteral("[ERROR] No se pudo guardar la configuración: %1").arg(error));
    }

    {
        Base::Configuracion configuracion(archivoConfiguracion);

        if (configuracion.Obtener(QStringLiteral("Interfaz/Ventana/Geometria")).toByteArray() != geometria)
            return Fallar(QStringLiteral("[ERROR] No se restauró el valor binario de configuración."));

        if (configuracion.Obtener(QStringLiteral("Biblioteca/Directorio")).toString() !=
            QStringLiteral("C:/Biblioteca"))
        {
            return Fallar(QStringLiteral("[ERROR] No se restauró el valor de texto de configuración."));
        }

        configuracion.Eliminar(QStringLiteral("Biblioteca/Directorio"));
        if (!configuracion.Sincronizar(&error))
            return Fallar(QStringLiteral("[ERROR] No se pudo eliminar una clave: %1").arg(error));

        if (configuracion.Contiene(QStringLiteral("Biblioteca/Directorio")))
            return Fallar(QStringLiteral("[ERROR] La clave eliminada sigue presente."));
    }

    const QString archivoRegistro = QDir(temporal.path()).filePath(QStringLiteral("Vesta.log"));
    {
        Base::Registro registro(archivoRegistro);
        if (!registro.Iniciar(&error))
            return Fallar(QStringLiteral("[ERROR] No se pudo iniciar el registro: %1").arg(error));

        qInfo().noquote() << QStringLiteral("Prueba de escritura del registro de Vesta.");
        registro.Detener();
    }

    QFile registro(archivoRegistro);
    if (!registro.open(QIODevice::ReadOnly | QIODevice::Text))
        return Fallar(QStringLiteral("[ERROR] No se pudo abrir el archivo de registro generado."));

    if (!registro.readAll().contains("Prueba de escritura del registro de Vesta."))
        return Fallar(QStringLiteral("[ERROR] El mensaje no se guardó en el archivo de registro."));

    qInfo().noquote() << "[OK] Directorios de aplicación";
    qInfo().noquote() << "[OK] Persistencia de configuración";
    qInfo().noquote() << "[OK] Eliminación de configuración";
    qInfo().noquote() << "[OK] Escritura de registro";

    return 0;
}
