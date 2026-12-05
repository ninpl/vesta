#include "Aplicacion.h"

#include <QApplication>
#include <QCoreApplication>
#include <QDebug>
#include <QMessageBox>

#include "Base/Configuracion.h"
#include "Base/Registro.h"
#include "Base/RutasAplicacion.h"
#include "Localizacion.h"
#include "Tema.h"
#include "VentanaPrincipal.h"

namespace Aplicacion
{
    int Ejecutar(int argc, char* argv[])
    {
        QApplication aplicacion(argc, argv);

        QCoreApplication::setApplicationName(QStringLiteral("Vesta"));
        QCoreApplication::setApplicationVersion(QStringLiteral("0.1.0"));

        QString error;
        if (!Base::RutasAplicacion::Inicializar(&error))
        {
            QMessageBox::critical(nullptr, QStringLiteral("Vesta"), error);
            return 1;
        }

        Base::Registro registro(Base::RutasAplicacion::ArchivoRegistro());
        if (registro.Iniciar(&error))
            qInfo().noquote() << QStringLiteral("Vesta %1 iniciada").arg(QCoreApplication::applicationVersion());
        else
            QMessageBox::warning(nullptr, QStringLiteral("Vesta"), error);

        Base::Configuracion configuracion(Base::RutasAplicacion::ArchivoConfiguracion());
        Tema::Aplicar(
            configuracion.Obtener(QStringLiteral("Aplicacion/EsquemaColor"), QStringLiteral("sistema")).toString());
        if (!Localizacion::Aplicar(
                configuracion.Obtener(QStringLiteral("Aplicacion/Idioma"), QStringLiteral("sistema")).toString()))
            qWarning() << "Vesta continuará en español porque no se pudo cargar el catálogo de traducción.";

        VentanaPrincipal ventana(configuracion);
        ventana.show();

        return aplicacion.exec();
    }
}
