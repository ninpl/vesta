#include "VistaBiblioteca.h"

#include <algorithm>
#include <exception>
#include <utility>

#include <QAbstractItemView>
#include <QApplication>
#include <QClipboard>
#include <QDesktopServices>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QListWidgetItem>
#include <QLineEdit>
#include <QPushButton>
#include <QUrl>
#include <QVBoxLayout>
#include <QtConcurrentRun>

#include "Base/Configuracion.h"
#include "Localizacion.h"

namespace
{
    QString T(const QString& texto)
    {
        return Aplicacion::Localizacion::Texto(texto);
    }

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

        auto* titulo = new QLabel(T(QStringLiteral("Biblioteca")), this);
        titulo->setObjectName(QStringLiteral("TituloBiblioteca"));

        auto* descripcion = new QLabel(T(QStringLiteral("Añade las carpetas donde guardas tu colección multimedia. "
                                                        "Vesta conservará sus ubicaciones para futuras sesiones.")),
                                       this);
        descripcion->setWordWrap(true);
        disposicion->addWidget(titulo);
        disposicion->addWidget(descripcion);

        auto* panel = new QGroupBox(T(QStringLiteral("Carpetas de la biblioteca")), this);
        auto* disposicionPanel = new QVBoxLayout(panel);

        lista_ = new QListWidget(panel);
        lista_->setObjectName(QStringLiteral("ListaDirectoriosBiblioteca"));
        lista_->setProperty("themed", true);
        lista_->setSelectionMode(QAbstractItemView::SingleSelection);
        lista_->setAlternatingRowColors(true);
        lista_->setMinimumHeight(140);
        disposicionPanel->addWidget(lista_);

        auto* disposicionBotones = new QHBoxLayout;
        auto* botonAgregar = new QPushButton(T(QStringLiteral("Añadir carpeta")), panel);
        botonAgregar->setObjectName(QStringLiteral("AgregarCarpetaBiblioteca"));
        botonAgregar->setMinimumHeight(36);
        botonAgregar->setCursor(Qt::PointingHandCursor);

        botonEliminar_ = new QPushButton(T(QStringLiteral("Quitar carpeta")), panel);
        botonEliminar_->setObjectName(QStringLiteral("QuitarCarpetaBiblioteca"));
        botonEliminar_->setMinimumHeight(36);
        botonEliminar_->setCursor(Qt::PointingHandCursor);
        botonEliminar_->setEnabled(false);

        disposicionBotones->addWidget(botonAgregar);
        disposicionBotones->addWidget(botonEliminar_);
        disposicionBotones->addStretch();
        disposicionPanel->addLayout(disposicionBotones);

        estado_ = new QLabel(T(QStringLiteral("Tu biblioteca está vacía")), panel);
        estado_->setObjectName(QStringLiteral("EstadoBiblioteca"));
        estado_->setWordWrap(true);
        disposicionPanel->addWidget(estado_);

        disposicion->addWidget(panel);

        auto* panelContenido = new QGroupBox(T(QStringLiteral("Contenido multimedia")), this);
        auto* disposicionContenido = new QVBoxLayout(panelContenido);

        auto* disposicionActualizacion = new QHBoxLayout;
        auto* descripcionContenido = new QLabel(
            T(QStringLiteral("Los vídeos se detectan automáticamente en las carpetas y subcarpetas configuradas.")),
            panelContenido);
        descripcionContenido->setWordWrap(true);
        botonActualizar_ = new QPushButton(T(QStringLiteral("Actualizar")), panelContenido);
        botonActualizar_->setObjectName(QStringLiteral("ActualizarBiblioteca"));
        botonActualizar_->setCursor(Qt::PointingHandCursor);
        disposicionActualizacion->addWidget(descripcionContenido, 1);
        disposicionActualizacion->addWidget(botonActualizar_);
        disposicionContenido->addLayout(disposicionActualizacion);

        listaArchivos_ = new QListWidget(panelContenido);
        listaArchivos_->setObjectName(QStringLiteral("ListaArchivosBiblioteca"));
        listaArchivos_->setProperty("themed", true);
        listaArchivos_->setAlternatingRowColors(true);
        listaArchivos_->setSelectionMode(QAbstractItemView::SingleSelection);
        listaArchivos_->setMinimumHeight(160);

        filtroArchivos_ = new QLineEdit(panelContenido);
        filtroArchivos_->setObjectName(QStringLiteral("FiltroBiblioteca"));
        filtroArchivos_->setPlaceholderText(T(QStringLiteral("Buscar por título o ubicación...")));
        filtroArchivos_->setClearButtonEnabled(true);
        disposicionContenido->addWidget(filtroArchivos_);
        disposicionContenido->addWidget(listaArchivos_, 1);

        auto* disposicionAcciones = new QHBoxLayout;
        botonAbrirArchivo_ = new QPushButton(T(QStringLiteral("Abrir vídeo")), panelContenido);
        botonAbrirArchivo_->setObjectName(QStringLiteral("AbrirVideoBiblioteca"));
        botonAbrirUbicacion_ = new QPushButton(T(QStringLiteral("Abrir carpeta")), panelContenido);
        botonAbrirUbicacion_->setObjectName(QStringLiteral("AbrirUbicacionBiblioteca"));
        botonCopiarRuta_ = new QPushButton(T(QStringLiteral("Copiar ruta")), panelContenido);
        botonCopiarRuta_->setObjectName(QStringLiteral("CopiarRutaBiblioteca"));
        botonAbrirArchivo_->setCursor(Qt::PointingHandCursor);
        botonAbrirUbicacion_->setCursor(Qt::PointingHandCursor);
        botonCopiarRuta_->setCursor(Qt::PointingHandCursor);
        botonAbrirArchivo_->setEnabled(false);
        botonAbrirUbicacion_->setEnabled(false);
        botonCopiarRuta_->setEnabled(false);
        disposicionAcciones->addWidget(botonAbrirArchivo_);
        disposicionAcciones->addWidget(botonAbrirUbicacion_);
        disposicionAcciones->addWidget(botonCopiarRuta_);
        disposicionAcciones->addStretch();
        disposicionContenido->addLayout(disposicionAcciones);

        estadoContenido_ = new QLabel(T(QStringLiteral("Añade una carpeta para indexar contenido.")), panelContenido);
        estadoContenido_->setObjectName(QStringLiteral("EstadoContenidoBiblioteca"));
        estadoContenido_->setWordWrap(true);
        disposicionContenido->addWidget(estadoContenido_);

        disposicion->addWidget(panelContenido, 1);
        disposicion->addStretch();

        connect(botonActualizar_, &QPushButton::clicked, this, &VistaBiblioteca::SolicitarIndexacion);
        connect(filtroArchivos_, &QLineEdit::textChanged, this, &VistaBiblioteca::FiltrarArchivos);
        connect(listaArchivos_, &QListWidget::currentRowChanged, this, [this]()
        {
            ActualizarAccionesArchivo();
        });
        connect(listaArchivos_, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem* elemento)
        {
            if (elemento)
                AbrirArchivo(elemento->data(Qt::UserRole).toString());
        });
        connect(botonAbrirArchivo_, &QPushButton::clicked, this, [this]()
        {
            AbrirArchivo(RutaArchivoSeleccionado());
        });
        connect(botonAbrirUbicacion_, &QPushButton::clicked, this, [this]()
        {
            AbrirUbicacion(RutaArchivoSeleccionado());
        });
        connect(botonCopiarRuta_, &QPushButton::clicked, this, [this]()
        {
            CopiarRuta(RutaArchivoSeleccionado());
        });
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

    int VistaBiblioteca::CantidadArchivos() const noexcept
    {
        return static_cast<int>(archivos_.size());
    }

    bool VistaBiblioteca::EstaIndexando() const noexcept
    {
        return indexacionEnCurso_;
    }

    bool VistaBiblioteca::AgregarDirectorio(const QString& directorio, QString* error)
    {
        if (error)
            error->clear();

        const QFileInfo informacion(directorio);
        if (directorio.trimmed().isEmpty() || !informacion.exists() || !informacion.isDir())
        {
            if (error) *error = T(QStringLiteral("La ubicación seleccionada no existe o no es una carpeta."));
            return false;
        }

        const QString ruta = NormalizarRuta(directorio);
        for (const QString& existente : directorios_)
        {
            if (CoincideRuta(existente, ruta))
            {
                if (error) *error = T(QStringLiteral("Esa carpeta ya forma parte de la biblioteca."));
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
            if (error) *error = T(QStringLiteral("La carpeta indicada ya no está en la biblioteca."));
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
        const QString directorio =
            QFileDialog::getExistingDirectory(this,
                                              T(QStringLiteral("Seleccionar carpeta de la biblioteca")),
                                              QDir::homePath(),
                                              QFileDialog::ShowDirsOnly);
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
                nombre += T(QStringLiteral(" — no disponible"));
                ++directoriosNoDisponibles;
            }

            auto* elemento = new QListWidgetItem(nombre, lista_);
            elemento->setData(Qt::UserRole, directorio);
            elemento->setToolTip(directorio);
        }

        if (directorios_.isEmpty()) estado_->setText(T(QStringLiteral("Tu biblioteca está vacía")));
        else
        {
            const QString cantidad = directorios_.size() == 1
                                         ? T(QStringLiteral("1 carpeta configurada"))
                                         : T(QStringLiteral("%1 carpetas configuradas")).arg(directorios_.size());

            if (directoriosNoDisponibles == 0)
                estado_->setText(cantidad);
            else
                estado_->setText(
                    T(QStringLiteral("%1 · %2 no disponibles")).arg(cantidad).arg(directoriosNoDisponibles));
        }

        botonEliminar_->setEnabled(false);
    }

    void VistaBiblioteca::MostrarError(const QString& error)
    {
        estado_->setText(error);
        estado_->setProperty("estado", QStringLiteral("error"));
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
        estadoContenido_->setText(T(QStringLiteral("Explorando las carpetas de la biblioteca...")));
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
            estadoContenido_->setText(T(QStringLiteral("No se pudo iniciar la indexación: %1"))
                                          .arg(QString::fromLocal8Bit(excepcion.what())));
            estadoContenido_->setProperty("estado", QStringLiteral("error"));
        }
        catch (...)
        {
            indexacionEnCurso_ = false;
            botonActualizar_->setEnabled(true);
            estadoContenido_->setText(T(QStringLiteral("No se pudo iniciar la indexación.")));
            estadoContenido_->setProperty("estado", QStringLiteral("error"));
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
            estadoContenido_->setText(T(QStringLiteral("No se pudo completar la indexación: %1"))
                                          .arg(QString::fromLocal8Bit(excepcion.what())));
            estadoContenido_->setProperty("estado", QStringLiteral("error"));
            botonActualizar_->setEnabled(true);
        }
        catch (...)
        {
            estadoContenido_->setText(T(QStringLiteral("No se pudo completar la indexación.")));
            estadoContenido_->setProperty("estado", QStringLiteral("error"));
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
            elemento->setToolTip(T(QStringLiteral("%1\n%2 bytes"))
                .arg(archivo.ruta)
                .arg(archivo.tamanoBytes));
        }

        FiltrarArchivos(filtroArchivos_->text());
    }

    void VistaBiblioteca::FiltrarArchivos(const QString& filtro)
    {
        const QString consulta = filtro.trimmed();
        int visibles = 0;

        for (int indice = 0; indice < listaArchivos_->count(); ++indice)
        {
            QListWidgetItem* elemento = listaArchivos_->item(indice);
            const QString ruta = elemento->data(Qt::UserRole).toString();
            const bool coincide = consulta.isEmpty() ||
                elemento->text().contains(consulta, Qt::CaseInsensitive) ||
                ruta.contains(consulta, Qt::CaseInsensitive);

            elemento->setHidden(!coincide);
            if (coincide)
                ++visibles;
        }

        if (const QListWidgetItem* seleccionado = listaArchivos_->currentItem();
            seleccionado && seleccionado->isHidden())
            listaArchivos_->setCurrentRow(-1);

        ActualizarAccionesArchivo();
        ActualizarEstadoContenido(visibles);
    }

    void VistaBiblioteca::ActualizarEstadoContenido(const int visibles)
    {
        QString estado;
        const QString filtro = filtroArchivos_->text().trimmed();

        if (archivos_.isEmpty())
        {
            estado = directorios_.isEmpty()
                         ? T(QStringLiteral("Añade una carpeta para indexar contenido."))
                         : T(QStringLiteral("No se han encontrado archivos de vídeo en las carpetas configuradas."));
        }
        else if (!filtro.isEmpty())
        {
            if (visibles == 0) estado = T(QStringLiteral("No hay vídeos que coincidan con la búsqueda."));
            else estado = T(QStringLiteral("Mostrando %1 de %2 vídeos")).arg(visibles).arg(archivos_.size());
        }
        else
        {
            estado = archivos_.size() == 1 ? T(QStringLiteral("1 vídeo encontrado"))
                                           : T(QStringLiteral("%1 vídeos encontrados")).arg(archivos_.size());
        }

        if (directoriosNoDisponibles_.size() == 1) estado += T(QStringLiteral(" · 1 carpeta no disponible"));
        else if (!directoriosNoDisponibles_.isEmpty())
            estado += T(QStringLiteral(" · %1 carpetas no disponibles")).arg(directoriosNoDisponibles_.size());

        estadoContenido_->setText(estado);
        estadoContenido_->setStyleSheet({});
    }

    void VistaBiblioteca::ActualizarAccionesArchivo()
    {
        const bool haySeleccion = !RutaArchivoSeleccionado().isEmpty();
        botonAbrirArchivo_->setEnabled(haySeleccion);
        botonAbrirUbicacion_->setEnabled(haySeleccion);
        botonCopiarRuta_->setEnabled(haySeleccion);
    }

    QString VistaBiblioteca::RutaArchivoSeleccionado() const
    {
        const QListWidgetItem* elemento = listaArchivos_->currentItem();
        return elemento ? elemento->data(Qt::UserRole).toString() : QString{};
    }

    void VistaBiblioteca::AbrirArchivo(const QString& ruta)
    {
        if (ruta.isEmpty())
            return;

        if (!QDesktopServices::openUrl(QUrl::fromLocalFile(ruta)))
        {
            estadoContenido_->setText(T(QStringLiteral("No se pudo abrir el vídeo con la aplicación predeterminada.")));
            estadoContenido_->setProperty("estado", QStringLiteral("error"));
        }
    }

    void VistaBiblioteca::AbrirUbicacion(const QString& ruta)
    {
        if (ruta.isEmpty())
            return;

        const QString directorio = QFileInfo(ruta).absolutePath();
        if (!QDesktopServices::openUrl(QUrl::fromLocalFile(directorio)))
        {
            estadoContenido_->setText(T(QStringLiteral("No se pudo abrir la carpeta del vídeo.")));
            estadoContenido_->setProperty("estado", QStringLiteral("error"));
        }
    }

    void VistaBiblioteca::CopiarRuta(const QString& ruta)
    {
        if (ruta.isEmpty())
            return;

        QApplication::clipboard()->setText(ruta);
        estadoContenido_->setText(T(QStringLiteral("Ruta copiada al portapapeles.")));
        estadoContenido_->setStyleSheet({});
    }
}
