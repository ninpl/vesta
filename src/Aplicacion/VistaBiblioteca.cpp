#include "VistaBiblioteca.h"

#include <utility>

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
        lista_->setMinimumHeight(220);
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
        disposicion->addStretch();

        connect(botonAgregar, &QPushButton::clicked, this, &VistaBiblioteca::SeleccionarDirectorio);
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
}
