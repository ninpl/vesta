#pragma once

#include <QFutureWatcher>
#include <QVector>
#include <QWidget>
#include <QStringList>

#include "Multimedia/IndexadorBiblioteca.h"

namespace Base
{
    class Configuracion;
}

class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;

namespace Aplicacion
{
    class VistaBiblioteca final : public QWidget
    {
        Q_OBJECT

    public:
        explicit VistaBiblioteca(Base::Configuracion& configuracion, QWidget* padre = nullptr);

        [[nodiscard]] const QStringList& Directorios() const noexcept;
        [[nodiscard]] int CantidadArchivos() const noexcept;
        [[nodiscard]] bool EstaIndexando() const noexcept;
        [[nodiscard]] bool AgregarDirectorio(const QString& directorio, QString* error = nullptr);
        [[nodiscard]] bool EliminarDirectorio(const QString& directorio, QString* error = nullptr);

    signals:
        void DirectoriosActualizados(const QStringList& directorios);
        void IndexacionTerminada(int cantidadArchivos);

    private:
        [[nodiscard]] bool GuardarDirectorios(const QStringList& directorios, QString* error);
        void SeleccionarDirectorio();
        void ActualizarLista();
        void MostrarError(const QString& error);
        void SolicitarIndexacion();
        void ProcesarIndexacion();
        void ActualizarListaArchivos();
        void FiltrarArchivos(const QString& filtro);
        void ActualizarEstadoContenido(int visibles);
        void ActualizarAccionesArchivo();
        [[nodiscard]] QString RutaArchivoSeleccionado() const;
        void AbrirArchivo(const QString& ruta);
        void AbrirUbicacion(const QString& ruta);
        void CopiarRuta(const QString& ruta);

        Base::Configuracion& configuracion_;
        QStringList directorios_;
        QStringList directoriosNoDisponibles_;
        QVector<Multimedia::ArchivoMultimediaBiblioteca> archivos_;
        QListWidget* lista_{};
        QListWidget* listaArchivos_{};
        QLineEdit* filtroArchivos_{};
        QLabel* estado_{};
        QLabel* estadoContenido_{};
        QPushButton* botonEliminar_{};
        QPushButton* botonActualizar_{};
        QPushButton* botonAbrirArchivo_{};
        QPushButton* botonAbrirUbicacion_{};
        QPushButton* botonCopiarRuta_{};
        QFutureWatcher<Multimedia::ResultadoIndexacionBiblioteca> observadorIndexacion_;
        bool indexacionEnCurso_{};
        bool indexacionPendiente_{};
    };
}
