#include "Aplicacion.h"

#include <QApplication>
#include <QCoreApplication>

#include "VentanaPrincipal.h"

namespace Aplicacion
{
    int Ejecutar(int argc, char* argv[])
    {
        QApplication aplicacion(argc, argv);

        QCoreApplication::setApplicationName(QStringLiteral("Vesta"));
        QCoreApplication::setApplicationVersion(QStringLiteral("0.1.0"));

        VentanaPrincipal ventana;
        ventana.show();

        return aplicacion.exec();
    }
}
