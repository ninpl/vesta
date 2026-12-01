#include <QApplication>
#include <QCoreApplication>

#include "Aplicacion/VentanaPrincipal.h"

int main(int argc, char *argv[])
{
    QApplication aplicacion(argc, argv);

    QCoreApplication::setApplicationName(QStringLiteral("Vesta"));
    QCoreApplication::setApplicationVersion(QStringLiteral("0.1.0"));

    Aplicacion::VentanaPrincipal ventana;
    ventana.show();

    return QApplication::exec();
}
