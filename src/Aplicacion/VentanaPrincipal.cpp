#include "VentanaPrincipal.h"

#include <QLabel>
#include <QStatusBar>
#include <QVBoxLayout>
#include <QWidget>

namespace Aplicacion
{
    VentanaPrincipal::VentanaPrincipal(QWidget *padre)
        : QMainWindow(padre)
    {
        setWindowTitle(QStringLiteral("Vesta"));
        resize(1100, 720);
        setMinimumSize(800, 500);

        auto *contenedor = new QWidget(this);
        auto *disposicion = new QVBoxLayout(contenedor);

        auto *titulo = new QLabel(QStringLiteral("Vesta"), contenedor);
        titulo->setAlignment(Qt::AlignCenter);
        titulo->setStyleSheet(QStringLiteral("font-size: 32px; font-weight: 600;"));

        auto *descripcion = new QLabel(
            QStringLiteral("Tu biblioteca multimedia, desde un solo lugar."),
            contenedor
        );
        descripcion->setAlignment(Qt::AlignCenter);

        disposicion->addStretch();
        disposicion->addWidget(titulo);
        disposicion->addWidget(descripcion);
        disposicion->addStretch();

        setCentralWidget(contenedor);
        statusBar()->showMessage(QStringLiteral("Proyecto inicializado"));
    }
}
