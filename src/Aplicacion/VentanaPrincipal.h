#pragma once
#include <QMainWindow>
#include <QString>
#include <QStringList>
#include <QVector>
#include "Multimedia/MonitorMultimedia.h"

namespace Base { class Configuracion; }
class QCloseEvent;
class QLabel;
class QLineEdit;
class QPushButton;
class QStackedWidget;
class QTreeWidget;
class QTreeWidgetItem;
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
        [[nodiscard]] QTreeWidgetItem* AgregarNavegacion(
            const QString& texto, const QString& identificador, int pagina,
            QTreeWidgetItem* padre = nullptr, int estadoLista = -1, bool disponible = true);
        [[nodiscard]] QTreeWidgetItem* BuscarNavegacion(int pagina, int estadoLista = -1) const;
        [[nodiscard]] QWidget* CrearPaginaInicio();
        [[nodiscard]] QWidget* CrearPaginaBusqueda();
        [[nodiscard]] QWidget* CrearPaginaLista();
        [[nodiscard]] QWidget* CrearPaginaHistorial();
        [[nodiscard]] QWidget* CrearPaginaBiblioteca();
        [[nodiscard]] QWidget* CrearPaginaActividad();
        [[nodiscard]] QWidget* CrearPaginaMarcador(const QString& nombre, const QString& titulo,
            const QString& descripcion, const QStringList& tarjetas);
        void CambiarPagina(int pagina, int estadoLista = -1, bool registrar = true);
        void IrAtras();
        void IrAdelante();
        void ActualizarHistorial();
        void ActualizarResumenBiblioteca(const QStringList& directorios);
        void ActualizarInstancia(const QString& aplicacion, const QString& contenido, const QString& errorContenido);
        void ActualizarSinInstancias();
        void ActualizarError(const QString& error);

        Base::Configuracion& configuracion_;
        Multimedia::MonitorMultimedia monitor_;
        QTreeWidget* navegacion_{};
        QStackedWidget* paginas_{};
        VistaBiblioteca* vistaBiblioteca_{};
        QLineEdit* busquedaGlobal_{};
        QPushButton* botonAtras_{};
        QPushButton* botonAdelante_{};
        QLabel* etiquetaResumenBiblioteca_{};
        QLabel* etiquetaResumenActividad_{};
        QLabel* etiquetaEstadoResumen_{};
        QLabel* etiquetaAplicacion_{};
        QLabel* etiquetaContenido_{};
        QLabel* etiquetaEstado_{};
        QLabel* etiquetaError_{};
        QLabel* etiquetaVideosDashboard_{};
        QLabel* etiquetaCarpetasDashboard_{};
        QLabel* etiquetaActividadDashboard_{};
        QLabel* etiquetaEstadoReproduccion_{};
        QLabel* etiquetaContenidoReproduccion_{};
        QLabel* etiquetaEstadoLista_{};
        QVector<int> historialPaginas_;
        int indiceHistorial_{-1};
        int paginaActual_{};
        int estadoListaActual_{-1};
        int cantidadVideosBiblioteca_{-1};
        bool sincronizandoNavegacion_{};
    };
}
