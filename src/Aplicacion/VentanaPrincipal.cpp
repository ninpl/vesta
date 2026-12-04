#include "VentanaPrincipal.h"

#include <QCloseEvent>
#include <QDebug>
#include <QLabel>
#include <QStatusBar>
#include <QVBoxLayout>
#include <QWidget>

#include "Base/Configuracion.h"

namespace Aplicacion
{
    VentanaPrincipal::VentanaPrincipal(Base::Configuracion& configuracion, QWidget* padre)
        : QMainWindow(padre), configuracion_(configuracion), monitor_()
    {
        setWindowTitle(QStringLiteral("Vesta"));
        setMinimumSize(800, 500);
        resize(1100, 720);

        const QByteArray geometria = configuracion_.Obtener(
            QStringLiteral("Interfaz/VentanaPrincipal/Geometria")
        ).toByteArray();

        if (!geometria.isEmpty() && !restoreGeometry(geometria))
            qWarning() << "No se pudo restaurar la geometría de la ventana principal.";

        auto* contenedor = new QWidget(this);
        auto* disposicion = new QVBoxLayout(contenedor);

        auto* titulo = new QLabel(QStringLiteral("Vesta"), contenedor);
        titulo->setAlignment(Qt::AlignCenter);
        titulo->setStyleSheet(QStringLiteral("font-size: 32px; font-weight: 600;"));

        auto* descripcion = new QLabel(
            QStringLiteral("Tu biblioteca multimedia, desde un solo lugar."),
            contenedor
        );
        descripcion->setAlignment(Qt::AlignCenter);

        disposicion->addStretch();
        disposicion->addWidget(titulo);
        disposicion->addWidget(descripcion);
        disposicion->addStretch();

        setCentralWidget(contenedor);

        connect(
            &monitor_, &Multimedia::MonitorMultimedia::InstanciaActualizada, this,
            [this](const QString& aplicacion, const QString& contenido, const QString& errorContenido)
            {
                QString detalle = contenido;
                if (!errorContenido.isEmpty())
                    detalle = QStringLiteral("%1 (%2)").arg(contenido, errorContenido);

                statusBar()->showMessage(
                    QStringLiteral("%1 — %2").arg(aplicacion, detalle)
                );
            }
        );
        connect(
            &monitor_, &Multimedia::MonitorMultimedia::SinInstanciasDetectadas, this,
            [this]()
            {
                statusBar()->showMessage(QStringLiteral("No se detectan reproductores multimedia."));
            }
        );
        connect(
            &monitor_, &Multimedia::MonitorMultimedia::ErrorDeteccion, this,
            [this](const QString& error)
            {
                qWarning().noquote() << error;
                statusBar()->showMessage(
                    QStringLiteral("Monitor multimedia: %1").arg(error)
                );
            }
        );

        QString error;
        if (monitor_.Iniciar(2000, &error))
            statusBar()->showMessage(QStringLiteral("Buscando reproductores multimedia..."));
        else
            statusBar()->showMessage(QStringLiteral("No se pudo iniciar el monitor: %1").arg(error));
    }

    void VentanaPrincipal::closeEvent(QCloseEvent* evento)
    {
        monitor_.Detener();

        configuracion_.Establecer(
            QStringLiteral("Interfaz/VentanaPrincipal/Geometria"),
            saveGeometry()
        );

        QString error;
        if (!configuracion_.Sincronizar(&error))
            qWarning().noquote() << error;

        QMainWindow::closeEvent(evento);
    }
}
