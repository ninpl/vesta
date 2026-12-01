#include "Aplicacion.h"

#include <QApplication>
#include <QCoreApplication>
#include <QMessageBox>

#include "Base/RutasAplicacion.h"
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

        VentanaPrincipal ventana;
        ventana.show();

        return aplicacion.exec();
    }
}
