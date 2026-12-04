#include "VistaBiblioteca.h"

#include <algorithm>
#include <exception>
#include <utility>

#include <QAbstractItemView>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QListWidgetItem>
#include <QPushButton>
#include <QVBoxLayout>
#include <QtConcurrentRun>

#include "Base/Configuracion.h"

namespace
{
    constexpr auto ClaveDirectoriosBiblioteca = "Biblioteca/Directorios";

    QString NormalizarRuta(const QString& directorio)
    {
        const QFileInfo informacion(directorio);
        QString ruta = informacion.canonicalFilePath();
        if (ruta.isEmpty())
            ruta = informacion.absoluteFilePath();

        return QDir::cleanPath(QDir::fromNativeSeparators(ruta));
    }

    bool CoincideRuta(const QString& primera, const QString& segunda)
    {
#ifdef Q_OS_WIN
        return QString::compare(primera, segunda, Qt::CaseInsensitive) == 0;
#else
        return QString::compare(primera, segunda, Qt::CaseSensitive) == 0;
#endif
    }
}

namespace Aplicacion
{
    VistaBiblioteca::VistaBiblioteca(Base::Configuracion& configuracion, QWidget* padre)
        : QWidget(padre), configuracion_(configuracion)
    {
        directorios_ = configuracion_.Obtener(
            QString::fromLatin1(ClaveDirectoriosBiblioteca),
            QStringList{}
        ).toStringList();

        auto* disposicion = new QVBoxLayout(this);
        disposicion->setContentsMargins(36, 30, 36, 30);
        disposicion->setSpacing(18);

        auto* titulo = new QLabel(QStringLiteral("Biblioteca"), this);
        titulo->setStyleSheet(QStringLiteral("font-size: 26px; font-weight: 600;"));

        auto* descripcion = new QLabel(
            QStringLiteral("Añade las carpetas donde guardas tu colección multimedia. Vesta conservará sus ubicaciones para futuras sesiones."),
            this
        );
        descripcion->setWordWrap(true);
        disposicion->addWidget(titulo);
        disposicion->addWidget(descripcion);

        auto* panel = new QGroupBox(QStringLiteral("Carpetas de la biblioteca"), this);
        auto* disposicionPanel = new QVBoxLayout(panel);

        lista_ = new QListWidget(panel);
        lista_->setObjectName(QStringLiteral("ListaDirectoriosBiblioteca"));
        lista_->setSelectionMode(QAbstractItemView::SingleSelection);
        lista_->setAlternatingRowColors(true);
        lista_->setMinimumHeight(140);
        disposicionPanel->addWidget(lista_);

        auto* disposicionBotones = new QHBoxLayout;
        auto* botonAgregar = new QPushButton(QStringLiteral("Añadir carpeta"), panel);
        botonAgregar->setObjectName(QStringLiteral("AgregarCarpetaBiblioteca"));
        botonAgregar->setMinimumHeight(36);
        botonAgregar->setCursor(Qt::PointingHandCursor);

        botonEliminar_ = new QPushButton(QStringLiteral("Quitar carpeta"), panel);
        botonEliminar_->setObjectName(QStringLiteral("QuitarCarpetaBiblioteca"));
        botonEliminar_->setMinimumHeight(36);
        botonEliminar_->setCursor(Qt::PointingHandCursor);
        botonEliminar_->setEnabled(false);

        disposicionBotones->addWidget(botonAgregar);
        disposicionBotones->addWidget(botonEliminar_);
        disposicionBotones->addStretch();
        disposicionPanel->addLayout(disposicionBotones);

        estado_ = new QLabel(QStringLiteral("Tu biblioteca está vacía"), panel);
        estado_->setObjectName(QStringLiteral("EstadoBiblioteca"));
        estado_->setWordWrap(true);
        disposicionPanel->addWidget(estado_);

        disposicion->addWidget(panel);

        auto* panelContenido = new QGroupBox(QStringLiteral("Contenido multimedia"), this);
        auto* disposicionContenido = new QVBoxLayout(panelContenido);

        auto* disposicionActualizacion = new QHBoxLayout;
        auto* descripcionContenido = new QLabel(
            QStringLiteral("Los vídeos se detectan automáticamente en las carpetas y subcarpetas configuradas."),
            panelContenido
        );
        descripcionContenido->setWordWrap(true);
        botonActualizar_ = new QPushButton(QStringLiteral("Actualizar"), panelContenido);
        botonActualizar_->setObjectName(QStringLiteral("ActualizarBiblioteca"));
        botonActualizar_->setCursor(Qt::PointingHandCursor);
        disposicionActualizacion->addWidget(descripcionContenido, 1);
        disposicionActualizacion->addWidget(botonActualizar_);
        disposicionContenido->addLayout(disposicionActualizacion);

        listaArchivos_ = new QListWidget(panelContenido);
        listaArchivos_->setObjectName(QStringLiteral("ListaArchivosBiblioteca"));
        listaArchivos_->setAlternatingRowColors(true);
        listaArchivos_->setMinimumHeight(160);
        disposicionContenido->addWidget(listaArchivos_, 1);

        estadoContenido_ = new QLabel(
            QStringLiteral("Añade una carpeta para indexar contenido."),
            panelContenido
        );
        estadoContenido_->setObjectName(QStringLiteral("EstadoContenidoBiblioteca"));
        estadoContenido_->setWordWrap(true);
        disposicionContenido->addWidget(estadoContenido_);

        disposicion->addWidget(panelContenido, 1);
        disposicion->addStretch();

        connect(botonActualizar_, &QPushButton::clicked, this, &VistaBiblioteca::SolicitarIndexacion);
        connect(botonAgregar, &QPushButton::clicked, this, &VistaBiblioteca::SeleccionarDirectorio);
        connect(
            &observadorIndexacion_,
            &QFutureWatcher<Multimedia::ResultadoIndexacionBiblioteca>::finished,
            this,
            &VistaBiblioteca::ProcesarIndexacion
        );
        connect(botonEliminar_, &QPushButton::clicked, this, [this]()
        {
            const QListWidgetItem* elemento = lista_->currentItem();
            if (!elemento)
                return;

            QString error;
            if (!EliminarDirectorio(elemento->data(Qt::UserRole).toString(), &error))
                MostrarError(error);
        });
        connect(lista_, &QListWidget::itemSelectionChanged, this, [this]()
        {
            botonEliminar_->setEnabled(lista_->currentItem() != nullptr);
        });

        ActualizarLista();
        SolicitarIndexacion();
    }

    const QStringList& VistaBiblioteca::Directorios() const noexcept
    {
        return directorios_;
    }

    bool VistaBiblioteca::AgregarDirectorio(const QString& directorio, QString* error)
    {
        if (error)
            error->clear();

        const QFileInfo informacion(directorio);
        if (directorio.trimmed().isEmpty() || !informacion.exists() || !informacion.isDir())
        {
            if (error)
                *error = QStringLiteral("La ubicación seleccionada no existe o no es una carpeta.");
            return false;
        }

        const QString ruta = NormalizarRuta(directorio);
        for (const QString& existente : directorios_)
        {
            if (CoincideRuta(existente, ruta))
            {
                if (error)
                    *error = QStringLiteral("Esa carpeta ya forma parte de la biblioteca.");
                return false;
            }
        }

        QStringList nuevosDirectorios = directorios_;
        nuevosDirectorios.append(ruta);
        return GuardarDirectorios(nuevosDirectorios, error);
    }

    bool VistaBiblioteca::EliminarDirectorio(const QString& directorio, QString* error)
    {
        if (error)
            error->clear();

        const QString ruta = NormalizarRuta(directorio);
        QStringList nuevosDirectorios = directorios_;
        const auto encontrado = std::find_if(
            nuevosDirectorios.begin(),
            nuevosDirectorios.end(),
            [&ruta](const QString& existente)
            {
                return CoincideRuta(existente, ruta);
            }
        );

        if (encontrado == nuevosDirectorios.end())
        {
            if (error)
                *error = QStringLiteral("La carpeta indicada ya no está en la biblioteca.");
            return false;
        }

        nuevosDirectorios.erase(encontrado);
        return GuardarDirectorios(nuevosDirectorios, error);
    }

    bool VistaBiblioteca::GuardarDirectorios(const QStringList& directorios, QString* error)
    {
        configuracion_.Establecer(
            QString::fromLatin1(ClaveDirectoriosBiblioteca),
            directorios
        );

        if (!configuracion_.Sincronizar(error))
        {
            configuracion_.Establecer(
                QString::fromLatin1(ClaveDirectoriosBiblioteca),
                directorios_
            );
            return false;
        }

        directorios_ = directorios;
        ActualizarLista();
        emit DirectoriosActualizados(directorios_);
        SolicitarIndexacion();
        return true;
    }

    void VistaBiblioteca::SeleccionarDirectorio()
    {
        const QString directorio = QFileDialog::getExistingDirectory(
            this,
            QStringLiteral("Seleccionar carpeta de la biblioteca"),
            QDir::homePath(),
            QFileDialog::ShowDirsOnly
        );
        if (directorio.isEmpty())
            return;

        QString error;
        if (!AgregarDirectorio(directorio, &error))
            MostrarError(error);
    }

    void VistaBiblioteca::ActualizarLista()
    {
        estado_->setStyleSheet({});
        lista_->clear();
        int directoriosNoDisponibles = 0;

        for (const QString& directorio : directorios_)
        {
            const QFileInfo informacion(directorio);
            QString nombre = informacion.fileName();
            if (nombre.isEmpty())
                nombre = directorio;

            if (!informacion.exists() || !informacion.isDir())
            {
                nombre += QStringLiteral(" — no disponible");
                ++directoriosNoDisponibles;
            }

            auto* elemento = new QListWidgetItem(nombre, lista_);
            elemento->setData(Qt::UserRole, directorio);
            elemento->setToolTip(directorio);
        }

        if (directorios_.isEmpty())
            estado_->setText(QStringLiteral("Tu biblioteca está vacía"));
        else
        {
            const QString cantidad = directorios_.size() == 1
                ? QStringLiteral("1 carpeta configurada")
                : QStringLiteral("%1 carpetas configuradas").arg(directorios_.size());

            if (directoriosNoDisponibles == 0)
                estado_->setText(cantidad);
            else
                estado_->setText(QStringLiteral("%1 · %2 no disponibles")
                    .arg(cantidad)
                    .arg(directoriosNoDisponibles));
        }

        botonEliminar_->setEnabled(false);
    }

    void VistaBiblioteca::MostrarError(const QString& error)
    {
        estado_->setText(error);
        estado_->setStyleSheet(QStringLiteral("color: #c0392b;"));
    }

    void VistaBiblioteca::SolicitarIndexacion()
    {
        if (indexacionEnCurso_)
        {
            indexacionPendiente_ = true;
            return;
        }

        if (directorios_.isEmpty())
        {
            archivos_.clear();
            directoriosNoDisponibles_.clear();
            ActualizarListaArchivos();
            botonActualizar_->setEnabled(true);
            emit IndexacionTerminada(0);
            return;
        }

        estadoContenido_->setStyleSheet({});
        estadoContenido_->setText(QStringLiteral("Explorando las carpetas de la biblioteca..."));
        botonActualizar_->setEnabled(false);
        indexacionEnCurso_ = true;

        const QStringList directorios = directorios_;
        try
        {
            observadorIndexacion_.setFuture(QtConcurrent::run([directorios]()
            {
                return Multimedia::IndexadorBiblioteca::Indexar(directorios);
            }));
        }
        catch (const std::exception& excepcion)
        {
            indexacionEnCurso_ = false;
            botonActualizar_->setEnabled(true);
            estadoContenido_->setText(QStringLiteral("No se pudo iniciar la indexación: %1")
                .arg(QString::fromLocal8Bit(excepcion.what())));
            estadoContenido_->setStyleSheet(QStringLiteral("color: #c0392b;"));
        }
        catch (...)
        {
            indexacionEnCurso_ = false;
            botonActualizar_->setEnabled(true);
            estadoContenido_->setText(QStringLiteral("No se pudo iniciar la indexación."));
            estadoContenido_->setStyleSheet(QStringLiteral("color: #c0392b;"));
        }
    }

    void VistaBiblioteca::ProcesarIndexacion()
    {
        indexacionEnCurso_ = false;

        try
        {
            Multimedia::ResultadoIndexacionBiblioteca resultado = observadorIndexacion_.result();
            archivos_ = std::move(resultado.archivos);
            directoriosNoDisponibles_ = std::move(resultado.directoriosNoDisponibles);
            ActualizarListaArchivos();

            if (!indexacionPendiente_)
            {
                botonActualizar_->setEnabled(true);
                emit IndexacionTerminada(static_cast<int>(archivos_.size()));
            }
        }
        catch (const std::exception& excepcion)
        {
            estadoContenido_->setText(QStringLiteral("No se pudo completar la indexación: %1")
                .arg(QString::fromLocal8Bit(excepcion.what())));
            estadoContenido_->setStyleSheet(QStringLiteral("color: #c0392b;"));
            botonActualizar_->setEnabled(true);
        }
        catch (...)
        {
            estadoContenido_->setText(QStringLiteral("No se pudo completar la indexación."));
            estadoContenido_->setStyleSheet(QStringLiteral("color: #c0392b;"));
            botonActualizar_->setEnabled(true);
        }

        if (indexacionPendiente_)
        {
            indexacionPendiente_ = false;
            SolicitarIndexacion();
        }
    }

    void VistaBiblioteca::ActualizarListaArchivos()
    {
        listaArchivos_->clear();

        for (const Multimedia::ArchivoMultimediaBiblioteca& archivo : archivos_)
        {
            QString titulo = archivo.analisis.titulo;
            if (titulo.isEmpty())
                titulo = QFileInfo(archivo.ruta).completeBaseName();

            QString episodio;
            if (archivo.analisis.episodioInicial)
            {
                const int numeroInicial = *archivo.analisis.episodioInicial;
                const int numeroFinal = archivo.analisis.episodioFinal.value_or(numeroInicial);
                const QString inicial = QString::number(numeroInicial).rightJustified(2, QChar(u'0'));
                const QString final = QString::number(numeroFinal).rightJustified(2, QChar(u'0'));

                if (archivo.analisis.temporada)
                {
                    episodio = QStringLiteral("T%1E%2")
                        .arg(*archivo.analisis.temporada, 2, 10, QChar(u'0'))
                        .arg(inicial);
                }
                else
                    episodio = QStringLiteral("E%1").arg(inicial);

                if (numeroFinal > numeroInicial)
                    episodio += QStringLiteral("-E%1").arg(final);
            }

            const QString texto = episodio.isEmpty()
                ? titulo
                : QStringLiteral("%1 · %2").arg(episodio, titulo);

            auto* elemento = new QListWidgetItem(texto, listaArchivos_);
            elemento->setData(Qt::UserRole, archivo.ruta);
            elemento->setToolTip(QStringLiteral("%1\n%2 bytes")
                .arg(archivo.ruta)
                .arg(archivo.tamanoBytes));
        }

        QString estado;
        if (archivos_.isEmpty())
        {
            estado = directorios_.isEmpty()
                ? QStringLiteral("Añade una carpeta para indexar contenido.")
                : QStringLiteral("No se han encontrado archivos de vídeo en las carpetas configuradas.");
        }
        else
        {
            estado = archivos_.size() == 1
                ? QStringLiteral("1 vídeo encontrado")
                : QStringLiteral("%1 vídeos encontrados").arg(archivos_.size());
        }

        if (directoriosNoDisponibles_.size() == 1)
            estado += QStringLiteral(" · 1 carpeta no disponible");
        else if (!directoriosNoDisponibles_.isEmpty())
            estado += QStringLiteral(" · %1 carpetas no disponibles").arg(directoriosNoDisponibles_.size());

        estadoContenido_->setText(estado);
        estadoContenido_->setStyleSheet({});
    }
}
