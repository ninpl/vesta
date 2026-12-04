#pragma once

#include <QMainWindow>
#include <QString>
#include <QStringList>

#include "Multimedia/MonitorMultimedia.h"

namespace Base
{
    class Configuracion;
}

class QButtonGroup;
class QCloseEvent;
class QLabel;
class QPushButton;
class QStackedWidget;
class QWidget;

namespace Aplicacion
{
    class VistaBiblioteca;

    class VentanaPrincipal final : public QMainWindow
    {
    public:
        explicit VentanaPrincipal(Base::Configuracion& configuracion, QWidget* padre = nullptr);

    protected:
        void closeEvent(QCloseEvent* evento) override;

    private:
        [[nodiscard]] QPushButton* CrearBotonNavegacion(
            const QString& texto,
            const QString& nombre,
            int indice
        );
        [[nodiscard]] QWidget* CrearPaginaInicio();
        [[nodiscard]] QWidget* CrearPaginaBiblioteca();
        [[nodiscard]] QWidget* CrearPaginaActividad();
        void CambiarPagina(int indice);
        void ActualizarResumenBiblioteca(const QStringList& directorios);
        void ActualizarInstancia(
            const QString& aplicacion,
            const QString& contenido,
            const QString& errorContenido
        );
        void ActualizarSinInstancias();
        void ActualizarError(const QString& error);

        Base::Configuracion& configuracion_;
        Multimedia::MonitorMultimedia monitor_;
        QButtonGroup* grupoNavegacion_{};
        QStackedWidget* paginas_{};
        VistaBiblioteca* vistaBiblioteca_{};
        QLabel* etiquetaResumenBiblioteca_{};
        QLabel* etiquetaResumenActividad_{};
        QLabel* etiquetaEstadoResumen_{};
        QLabel* etiquetaAplicacion_{};
        QLabel* etiquetaContenido_{};
        QLabel* etiquetaEstado_{};
        QLabel* etiquetaError_{};
        int paginaActual_{};
        int cantidadVideosBiblioteca_{-1};
    };
}
