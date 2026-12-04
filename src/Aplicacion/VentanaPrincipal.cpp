#include "VentanaPrincipal.h"

#include "VistaBiblioteca.h"

#include <QButtonGroup>
#include <QCloseEvent>
#include <QDebug>
#include <QFormLayout>
#include <QFrame>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSizePolicy>
#include <QStackedWidget>
#include <QStatusBar>
#include <QVBoxLayout>
#include <QWidget>

#include "Base/Configuracion.h"

namespace
{
    constexpr auto ClavePaginaPrincipal = "Interfaz/VentanaPrincipal/Pagina";

    QWidget* CrearEncabezadoPagina(const QString& titulo, const QString& descripcion, QWidget* padre)
    {
        auto* encabezado = new QWidget(padre);
        auto* disposicion = new QVBoxLayout(encabezado);
        disposicion->setContentsMargins(0, 0, 0, 0);
        disposicion->setSpacing(6);

        auto* etiquetaTitulo = new QLabel(titulo, encabezado);
        etiquetaTitulo->setStyleSheet(QStringLiteral("font-size: 26px; font-weight: 600;"));

        auto* etiquetaDescripcion = new QLabel(descripcion, encabezado);
        etiquetaDescripcion->setWordWrap(true);

        disposicion->addWidget(etiquetaTitulo);
        disposicion->addWidget(etiquetaDescripcion);
        return encabezado;
    }

    QGroupBox* CrearPanel(const QString& titulo, QWidget* padre)
    {
        auto* panel = new QGroupBox(titulo, padre);
        panel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        return panel;
    }
}

namespace Aplicacion
{
    VentanaPrincipal::VentanaPrincipal(Base::Configuracion& configuracion, QWidget* padre)
        : QMainWindow(padre), configuracion_(configuracion), monitor_()
    {
        setWindowTitle(QStringLiteral("Vesta"));
        setMinimumSize(900, 560);
        resize(1180, 760);

        const QByteArray geometria = configuracion_.Obtener(
            QStringLiteral("Interfaz/VentanaPrincipal/Geometria")
        ).toByteArray();

        if (!geometria.isEmpty() && !restoreGeometry(geometria))
            qWarning() << "No se pudo restaurar la geometría de la ventana principal.";

        auto* contenedor = new QWidget(this);
        auto* disposicionPrincipal = new QHBoxLayout(contenedor);
        disposicionPrincipal->setContentsMargins(0, 0, 0, 0);
        disposicionPrincipal->setSpacing(0);

        auto* barraNavegacion = new QFrame(contenedor);
        barraNavegacion->setObjectName(QStringLiteral("BarraNavegacion"));
        barraNavegacion->setFixedWidth(220);
        barraNavegacion->setFrameShape(QFrame::NoFrame);

        auto* disposicionNavegacion = new QVBoxLayout(barraNavegacion);
        disposicionNavegacion->setContentsMargins(18, 24, 18, 18);
        disposicionNavegacion->setSpacing(8);

        auto* marca = new QLabel(QStringLiteral("Vesta"), barraNavegacion);
        marca->setStyleSheet(QStringLiteral("font-size: 24px; font-weight: 700;"));
        auto* subtituloMarca = new QLabel(QStringLiteral("CENTRO MULTIMEDIA"), barraNavegacion);
        subtituloMarca->setStyleSheet(QStringLiteral("font-size: 10px; font-weight: 600;"));
        disposicionNavegacion->addWidget(marca);
        disposicionNavegacion->addWidget(subtituloMarca);
        disposicionNavegacion->addSpacing(28);

        auto* etiquetaSeccion = new QLabel(QStringLiteral("ESPACIOS"), barraNavegacion);
        etiquetaSeccion->setStyleSheet(QStringLiteral("font-size: 10px; font-weight: 600;"));
        disposicionNavegacion->addWidget(etiquetaSeccion);

        grupoNavegacion_ = new QButtonGroup(this);
        grupoNavegacion_->setExclusive(true);
        disposicionNavegacion->addWidget(CrearBotonNavegacion(
            QStringLiteral("Inicio"),
            QStringLiteral("NavegacionInicio"),
            0
        ));
        disposicionNavegacion->addWidget(CrearBotonNavegacion(
            QStringLiteral("Biblioteca"),
            QStringLiteral("NavegacionBiblioteca"),
            1
        ));
        disposicionNavegacion->addWidget(CrearBotonNavegacion(
            QStringLiteral("Actividad"),
            QStringLiteral("NavegacionActividad"),
            2
        ));
        disposicionNavegacion->addStretch();

        auto* version = new QLabel(QStringLiteral("Vesta 0.1.0"), barraNavegacion);
        version->setStyleSheet(QStringLiteral("font-size: 11px;"));
        disposicionNavegacion->addWidget(version);

        paginas_ = new QStackedWidget(contenedor);
        paginas_->setObjectName(QStringLiteral("PaginasPrincipales"));
        paginas_->addWidget(CrearPaginaInicio());
        paginas_->addWidget(CrearPaginaBiblioteca());
        paginas_->addWidget(CrearPaginaActividad());

        disposicionPrincipal->addWidget(barraNavegacion);
        disposicionPrincipal->addWidget(paginas_, 1);
        setCentralWidget(contenedor);

        CambiarPagina(configuracion_.Obtener(
            QString::fromLatin1(ClavePaginaPrincipal),
            0
        ).toInt());

        connect(
            vistaBiblioteca_, &VistaBiblioteca::DirectoriosActualizados, this,
            [this](const QStringList& directorios)
            {
                cantidadVideosBiblioteca_ = -1;
                ActualizarResumenBiblioteca(directorios);
            }
        );
        connect(
            vistaBiblioteca_, &VistaBiblioteca::IndexacionTerminada, this,
            [this](const int cantidad)
            {
                cantidadVideosBiblioteca_ = cantidad;
                ActualizarResumenBiblioteca(vistaBiblioteca_->Directorios());
            }
        );
        if (!vistaBiblioteca_->EstaIndexando())
            cantidadVideosBiblioteca_ = vistaBiblioteca_->CantidadArchivos();
        ActualizarResumenBiblioteca(vistaBiblioteca_->Directorios());

        connect(
            &monitor_, &Multimedia::MonitorMultimedia::InstanciaActualizada, this,
            &VentanaPrincipal::ActualizarInstancia
        );
        connect(
            &monitor_, &Multimedia::MonitorMultimedia::SinInstanciasDetectadas, this,
            &VentanaPrincipal::ActualizarSinInstancias
        );
        connect(
            &monitor_, &Multimedia::MonitorMultimedia::ErrorDeteccion, this,
            &VentanaPrincipal::ActualizarError
        );

        QString error;
        if (monitor_.Iniciar(2000, &error))
            statusBar()->showMessage(QStringLiteral("Buscando reproductores multimedia..."));
        else
            ActualizarError(error);
    }

    QPushButton* VentanaPrincipal::CrearBotonNavegacion(
        const QString& texto,
        const QString& nombre,
        const int indice)
    {
        auto* boton = new QPushButton(texto);
        boton->setObjectName(nombre);
        boton->setCheckable(true);
        boton->setFlat(true);
        boton->setMinimumHeight(42);
        boton->setCursor(Qt::PointingHandCursor);
        boton->setAccessibleName(texto);
        boton->setStyleSheet(QStringLiteral(
            "QPushButton { text-align: left; padding: 8px 12px; border: 0; border-radius: 6px; }"
            "QPushButton:hover { background: palette(alternate-base); }"
            "QPushButton:checked { background: palette(highlight); color: palette(highlighted-text); font-weight: 600; }"
        ));

        grupoNavegacion_->addButton(boton, indice);
        connect(boton, &QPushButton::clicked, this, [this, indice]()
        {
            CambiarPagina(indice);
        });
        return boton;
    }

    QWidget* VentanaPrincipal::CrearPaginaInicio()
    {
        auto* pagina = new QWidget;
        pagina->setObjectName(QStringLiteral("PaginaInicio"));
        auto* disposicion = new QVBoxLayout(pagina);
        disposicion->setContentsMargins(36, 30, 36, 30);
        disposicion->setSpacing(20);

        disposicion->addWidget(CrearEncabezadoPagina(
            QStringLiteral("Inicio"),
            QStringLiteral("Tu espacio para organizar y seguir tu contenido multimedia."),
            pagina
        ));

        auto* panelActividad = CrearPanel(QStringLiteral("Actividad multimedia"), pagina);
        auto* disposicionActividad = new QVBoxLayout(panelActividad);
        etiquetaResumenActividad_ = new QLabel(
            QStringLiteral("Todavía no se ha detectado ningún reproductor."),
            panelActividad
        );
        etiquetaResumenActividad_->setObjectName(QStringLiteral("ResumenActividad"));
        etiquetaResumenActividad_->setWordWrap(true);
        etiquetaEstadoResumen_ = new QLabel(
            QStringLiteral("El monitor está buscando aplicaciones compatibles."),
            panelActividad
        );
        etiquetaEstadoResumen_->setObjectName(QStringLiteral("EstadoResumenActividad"));
        etiquetaEstadoResumen_->setWordWrap(true);
        disposicionActividad->addWidget(etiquetaResumenActividad_);
        disposicionActividad->addWidget(etiquetaEstadoResumen_);
        disposicion->addWidget(panelActividad);

        auto* panelBiblioteca = CrearPanel(QStringLiteral("Biblioteca"), pagina);
        auto* disposicionBiblioteca = new QVBoxLayout(panelBiblioteca);
        etiquetaResumenBiblioteca_ = new QLabel(
            QStringLiteral("Tu biblioteca está vacía."),
            panelBiblioteca
        );
        etiquetaResumenBiblioteca_->setObjectName(QStringLiteral("ResumenBiblioteca"));
        etiquetaResumenBiblioteca_->setWordWrap(true);

        auto* abrirBiblioteca = new QPushButton(QStringLiteral("Abrir biblioteca"), panelBiblioteca);
        abrirBiblioteca->setObjectName(QStringLiteral("AbrirBiblioteca"));
        abrirBiblioteca->setCursor(Qt::PointingHandCursor);
        connect(abrirBiblioteca, &QPushButton::clicked, this, [this]()
        {
            CambiarPagina(1);
        });

        disposicionBiblioteca->addWidget(etiquetaResumenBiblioteca_);
        disposicionBiblioteca->addWidget(abrirBiblioteca, 0, Qt::AlignLeft);
        disposicion->addWidget(panelBiblioteca);
        disposicion->addStretch();

        return pagina;
    }

    QWidget* VentanaPrincipal::CrearPaginaBiblioteca()
    {
        vistaBiblioteca_ = new VistaBiblioteca(configuracion_);
        vistaBiblioteca_->setObjectName(QStringLiteral("PaginaBiblioteca"));
        return vistaBiblioteca_;
    }

    QWidget* VentanaPrincipal::CrearPaginaActividad()
    {
        auto* pagina = new QWidget;
        pagina->setObjectName(QStringLiteral("PaginaActividad"));
        auto* disposicion = new QVBoxLayout(pagina);
        disposicion->setContentsMargins(36, 30, 36, 30);
        disposicion->setSpacing(20);

        disposicion->addWidget(CrearEncabezadoPagina(
            QStringLiteral("Actividad multimedia"),
            QStringLiteral("Estado en directo de los reproductores y navegadores compatibles."),
            pagina
        ));

        auto* panel = CrearPanel(QStringLiteral("Reproductor actual"), pagina);
        auto* disposicionPanel = new QVBoxLayout(panel);
        auto* formulario = new QFormLayout;
        formulario->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);

        etiquetaAplicacion_ = new QLabel(QStringLiteral("Buscando reproductores..."), panel);
        etiquetaAplicacion_->setObjectName(QStringLiteral("AplicacionMultimedia"));
        etiquetaContenido_ = new QLabel(QStringLiteral("Esperando el primer resultado."), panel);
        etiquetaContenido_->setObjectName(QStringLiteral("ContenidoMultimedia"));
        etiquetaEstado_ = new QLabel(QStringLiteral("Iniciando monitor..."), panel);
        etiquetaEstado_->setObjectName(QStringLiteral("EstadoMultimedia"));
        etiquetaError_ = new QLabel(panel);
        etiquetaError_->setObjectName(QStringLiteral("ErrorMultimedia"));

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
        disposicion->addWidget(panel);

        auto* nota = new QLabel(
            QStringLiteral("La supervisión se ejecuta en segundo plano mientras Vesta está abierta."),
            pagina
        );
        nota->setWordWrap(true);
        disposicion->addWidget(nota);
        disposicion->addStretch();
        return pagina;
    }

    void VentanaPrincipal::CambiarPagina(const int indice)
    {
        if (!paginas_)
            return;

        const int pagina = indice >= 0 && indice < paginas_->count() ? indice : 0;
        paginaActual_ = pagina;
        paginas_->setCurrentIndex(pagina);
        if (QAbstractButton* boton = grupoNavegacion_->button(pagina))
            boton->setChecked(true);

        configuracion_.Establecer(
            QString::fromLatin1(ClavePaginaPrincipal),
            paginaActual_
        );
    }

    void VentanaPrincipal::ActualizarResumenBiblioteca(const QStringList& directorios)
    {
        QString resumen;
        if (directorios.isEmpty())
            resumen = QStringLiteral("Tu biblioteca está vacía.");
        else if (directorios.size() == 1)
            resumen = QStringLiteral("1 carpeta configurada en tu biblioteca.");
        else
            resumen = QStringLiteral("%1 carpetas configuradas en tu biblioteca.").arg(directorios.size());

        if (cantidadVideosBiblioteca_ >= 0 && !directorios.isEmpty())
        {
            resumen.chop(1);
            if (cantidadVideosBiblioteca_ == 1)
                resumen += QStringLiteral(" · 1 vídeo indexado.");
            else
                resumen += QStringLiteral(" · %1 vídeos indexados.").arg(cantidadVideosBiblioteca_);
        }

        etiquetaResumenBiblioteca_->setText(resumen);
    }

    void VentanaPrincipal::ActualizarInstancia(
        const QString& aplicacion,
        const QString& contenido,
        const QString& errorContenido)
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

        etiquetaResumenActividad_->setText(
            QStringLiteral("%1 · %2").arg(aplicacion, contenido)
        );
        etiquetaEstadoResumen_->setText(
            errorContenido.isEmpty()
                ? QStringLiteral("Reproducción detectada")
                : QStringLiteral("Se han encontrado advertencias al analizar el contenido.")
        );
        statusBar()->showMessage(QStringLiteral("Reproductor detectado: %1").arg(aplicacion));
    }

    void VentanaPrincipal::ActualizarSinInstancias()
    {
        etiquetaAplicacion_->setText(QStringLiteral("Ningún reproductor detectado"));
        etiquetaContenido_->setText(QStringLiteral("Sin contenido multimedia"));
        etiquetaEstado_->setText(QStringLiteral("Esperando actividad"));
        etiquetaError_->clear();
        etiquetaError_->hide();

        etiquetaResumenActividad_->setText(QStringLiteral("No hay ningún reproductor activo."));
        etiquetaEstadoResumen_->setText(QStringLiteral("Vesta sigue buscando aplicaciones compatibles."));
        statusBar()->showMessage(QStringLiteral("No se detectan reproductores multimedia."));
    }

    void VentanaPrincipal::ActualizarError(const QString& error)
    {
        qWarning().noquote() << error;
        etiquetaEstado_->setText(QStringLiteral("Error durante la detección"));
        etiquetaError_->setText(error);
        etiquetaError_->show();

        etiquetaEstadoResumen_->setText(QStringLiteral("No se ha podido completar la consulta multimedia."));
        statusBar()->showMessage(QStringLiteral("Error en el monitor multimedia."));
    }

    void VentanaPrincipal::closeEvent(QCloseEvent* evento)
    {
        monitor_.Detener();

        configuracion_.Establecer(
            QStringLiteral("Interfaz/VentanaPrincipal/Geometria"),
            saveGeometry()
        );

        configuracion_.Establecer(
            QString::fromLatin1(ClavePaginaPrincipal),
            paginaActual_
        );

        QString error;
        if (!configuracion_.Sincronizar(&error))
            qWarning().noquote() << error;

        QMainWindow::closeEvent(evento);
    }
}
