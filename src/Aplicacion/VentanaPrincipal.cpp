#include "VentanaPrincipal.h"

#include <QCloseEvent>
#include <QDebug>
#include <QFormLayout>
#include <QGroupBox>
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
        disposicion->setContentsMargins(40, 36, 40, 36);
        disposicion->setSpacing(24);

        auto* encabezado = new QWidget(contenedor);
        auto* disposicionEncabezado = new QVBoxLayout(encabezado);
        disposicionEncabezado->setContentsMargins(0, 0, 0, 0);
        disposicionEncabezado->setSpacing(6);

        auto* titulo = new QLabel(QStringLiteral("Vesta"), encabezado);
        titulo->setStyleSheet(QStringLiteral("font-size: 30px; font-weight: 600;"));

        auto* descripcion = new QLabel(
            QStringLiteral("Tu biblioteca multimedia, desde un solo lugar."),
            encabezado
        );
        descripcion->setWordWrap(true);

        disposicionEncabezado->addWidget(titulo);
        disposicionEncabezado->addWidget(descripcion);
        disposicion->addWidget(encabezado);

        auto* panelMultimedia = new QGroupBox(QStringLiteral("Actividad multimedia"), contenedor);
        auto* disposicionPanel = new QVBoxLayout(panelMultimedia);
        auto* explicacion = new QLabel(
            QStringLiteral("Vesta busca reproductores y navegadores compatibles mientras permanece abierta."),
            panelMultimedia
        );
        explicacion->setWordWrap(true);
        disposicionPanel->addWidget(explicacion);

        auto* formulario = new QFormLayout();
        formulario->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);

        etiquetaAplicacion_ = new QLabel(QStringLiteral("Buscando reproductores..."), panelMultimedia);
        etiquetaContenido_ = new QLabel(QStringLiteral("Esperando el primer resultado."), panelMultimedia);
        etiquetaEstado_ = new QLabel(QStringLiteral("Iniciando monitor..."), panelMultimedia);
        etiquetaError_ = new QLabel(panelMultimedia);

        etiquetaAplicacion_->setTextInteractionFlags(Qt::TextSelectableByMouse);
        etiquetaContenido_->setTextInteractionFlags(Qt::TextSelectableByMouse);
        etiquetaContenido_->setWordWrap(true);
        etiquetaEstado_->setWordWrap(true);
        etiquetaError_->setTextInteractionFlags(Qt::TextSelectableByMouse);
        etiquetaError_->setWordWrap(true);
        etiquetaError_->setStyleSheet(QStringLiteral("color: #c0392b;"));
        etiquetaError_->hide();

        formulario->addRow(QStringLiteral("Aplicación"), etiquetaAplicacion_);
        formulario->addRow(QStringLiteral("Contenido"), etiquetaContenido_);
        formulario->addRow(QStringLiteral("Estado"), etiquetaEstado_);
        disposicionPanel->addLayout(formulario);
        disposicionPanel->addWidget(etiquetaError_);
        disposicion->addWidget(panelMultimedia);
        disposicion->addStretch();

        setCentralWidget(contenedor);

        connect(
            &monitor_, &Multimedia::MonitorMultimedia::InstanciaActualizada, this,
            [this](const QString& aplicacion, const QString& contenido, const QString& errorContenido)
            {
                etiquetaAplicacion_->setText(aplicacion);
                etiquetaContenido_->setText(contenido);
                etiquetaEstado_->setText(
                    errorContenido.isEmpty()
                        ? QStringLiteral("Reproducción detectada")
                        : QStringLiteral("Contenido identificado con advertencias")
                );

                etiquetaError_->setText(errorContenido);
                etiquetaError_->setVisible(!errorContenido.isEmpty());
                statusBar()->showMessage(QStringLiteral("Reproductor detectado: %1").arg(aplicacion));
            }
        );
        connect(
            &monitor_, &Multimedia::MonitorMultimedia::SinInstanciasDetectadas, this,
            [this]()
            {
                etiquetaAplicacion_->setText(QStringLiteral("Ningún reproductor detectado"));
                etiquetaContenido_->setText(QStringLiteral("Sin contenido multimedia"));
                etiquetaEstado_->setText(QStringLiteral("Esperando actividad"));
                etiquetaError_->clear();
                etiquetaError_->hide();
                statusBar()->showMessage(QStringLiteral("No se detectan reproductores multimedia."));
            }
        );
        connect(
            &monitor_, &Multimedia::MonitorMultimedia::ErrorDeteccion, this,
            [this](const QString& error)
            {
                qWarning().noquote() << error;
                etiquetaEstado_->setText(QStringLiteral("Error durante la detección"));
                etiquetaError_->setText(error);
                etiquetaError_->show();
                statusBar()->showMessage(QStringLiteral("Error en el monitor multimedia."));
            }
        );

        QString error;
        if (monitor_.Iniciar(2000, &error))
            statusBar()->showMessage(QStringLiteral("Buscando reproductores multimedia..."));
        else
        {
            etiquetaEstado_->setText(QStringLiteral("No se pudo iniciar el monitor"));
            etiquetaError_->setText(error);
            etiquetaError_->show();
            statusBar()->showMessage(QStringLiteral("No se pudo iniciar el monitor multimedia."));
        }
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
