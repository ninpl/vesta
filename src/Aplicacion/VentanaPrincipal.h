#pragma once
#include <QMainWindow>
#include <QString>
#include <QStringList>
#include <QVector>
#include "Anime/ClienteAniList.h"
#include "Anime/ListaAnime.h"
#include "Multimedia/HistorialMultimedia.h"
#include "Multimedia/MonitorMultimedia.h"

namespace Base { class Configuracion; }
class QAction;
class QActionGroup;
class QPoint;
class QComboBox;
class QCloseEvent;
class QLabel;
class QLineEdit;
class QNetworkAccessManager;
class QNetworkReply;
class QPushButton;
class QStackedWidget;
class QGridLayout;
class QTableWidget;
class QTreeWidget;
class QTreeWidgetItem;
class QWidget;

namespace Aplicacion
{
    class VistaBiblioteca;

    class VentanaPrincipal final : public QMainWindow
    {
        enum class CriterioOrdenListaAnime : unsigned char
        {
            Original,
            Titulo,
            Progreso,
            Puntuacion,
            UltimaActualizacion
        };

    public:
        explicit VentanaPrincipal(Base::Configuracion& configuracion, QWidget* padre = nullptr);

    protected:
        void closeEvent(QCloseEvent* evento) override;

    private:
        QTreeWidgetItem* AgregarNavegacion(
            const QString& texto, const QString& identificador, int pagina,
            QTreeWidgetItem* padre = nullptr, int estadoLista = -1, bool disponible = true);
        [[nodiscard]] QTreeWidgetItem* BuscarNavegacion(int pagina, int estadoLista = -1) const;
        [[nodiscard]] QWidget* CrearPaginaInicio();
        [[nodiscard]] QWidget* CrearPaginaBusqueda();
        [[nodiscard]] QWidget* CrearPaginaLista();
        [[nodiscard]] QWidget* CrearPaginaHistorial();
        [[nodiscard]] QWidget* CrearPaginaBiblioteca();
        [[nodiscard]] QWidget* CrearPaginaTorrents();
        [[nodiscard]] QWidget* CrearPaginaPerfil();
        [[nodiscard]] QWidget* CrearPaginaActividad();
        void CambiarPagina(int pagina, int estadoLista = -1, bool registrar = true);
        void IrAtras();
        void IrAdelante();
        void ActualizarHistorial();
        void ActualizarTablaHistorial();
        /// <summary>
        /// Aplica los filtros de texto y fecha al historial sin modificar sus datos persistidos.
        /// </summary>
        void AplicarFiltrosHistorial();
        void ActualizarAccionesHistorial();
        void MostrarMenuHistorial(const QPoint& posicion);
        void MostrarDetallesHistorial();
        void EliminarEntradaHistorial();
        void ExportarHistorial();
        void LimpiarHistorial();
        void AgregarAnimeLista();
        void BuscarAnimeAniList();
        void CompletarBusquedaAniList(bool correcta,
                                      const QString& consulta,
                                      const QVector<Anime::ResultadoBusquedaAniList>& resultados,
                                      const QString& error);
        void AgregarResultadoBusqueda();
        void ActualizarAccionesBusqueda();
        void ActualizarTarjetasBusqueda();
        void OrdenarResultadosBusqueda(int columna, bool descendente);
        void CambiarVistaBusqueda(int vista);
        void RestablecerFiltrosBusqueda();
        void ActualizarFiltrosBusqueda(const QVector<Anime::ResultadoBusquedaAniList>& resultados);
        void AplicarFiltrosBusqueda();
        void EditarAnimeLista();
        void EliminarAnimeLista();
        void ActualizarTablaListaAnime();
        void ActualizarContadoresNavegacion();
        void ActualizarAccionesListaAnime();
        void ExportarListaAnime(bool xml);
        void SincronizarListaAniList();
        void ActualizarEstadoSincronizacion();
        void ActualizarPerfilAniList();
        void DescargarAvatarPerfil(const QString& url, const QString& usuario);
        void RestablecerAvatarPerfil(const QString& usuario);
        void CompletarPerfilAniList(bool correcta, const Anime::PerfilAniList& perfil, const QString& error);
        void AbrirPerfilAniList();
        void CompletarGuardadoAniList(
            const QString& identificadorLocal, bool correcta,
            int identificadorEntradaAniList, const QString& error);
        void CompletarEliminacionAniList(
            const QString& identificadorLocal, bool correcta, const QString& error);
        void ActualizarResumenBiblioteca(const QStringList& directorios);
        void ActualizarInstancia(const QString& aplicacion, const QString& contenido, const QString& errorContenido);
        /// <summary>
        /// Aplica las preferencias persistidas de activación e intervalo del monitor multimedia.
        /// </summary>
        void AplicarConfiguracionMonitor();
        /// <summary>
        /// Actualiza la interfaz cuando el usuario ha desactivado la supervisión multimedia.
        /// </summary>
        void ActualizarDeteccionDesactivada();
        void ActualizarSinInstancias();
        void ActualizarError(const QString& error);

        Base::Configuracion& configuracion_;
        Anime::ClienteAniList clienteAniList_;
        Anime::PerfilAniList _perfilAniList_;
        Multimedia::MonitorMultimedia monitor_;
        Multimedia::HistorialMultimedia historial_;
        Anime::ListaAnime listaAnime_;
        QTreeWidget* navegacion_{};
        QStackedWidget* paginas_{};
        VistaBiblioteca* vistaBiblioteca_{};
        QLineEdit* busquedaGlobal_{};
        QLabel* _etiquetaEstadoBusqueda{};
        QTableWidget* _tablaResultadosBusqueda{};
        QStackedWidget* _vistasResultadosBusqueda_{};
        QWidget* _contenedorTarjetasBusqueda_{};
        QGridLayout* _disposicionTarjetasBusqueda_{};
        QLabel* _estadoVacioTarjetasBusqueda_{};
        QActionGroup* _grupoOrdenBusqueda_{};
        QActionGroup* _grupoVistaBusqueda_{};
        int _columnaOrdenBusqueda_{};
        bool _ordenDescendenteBusqueda_{};
        QPushButton* _botonAgregarResultadoBusqueda{};
        QComboBox* _filtroAnioBusqueda_{};
        QComboBox* _filtroTemporadaBusqueda_{};
        QComboBox* _filtroTipoBusqueda_{};
        QComboBox* _filtroEstadoBusqueda_{};
        QComboBox* _filtroListaBusqueda_{};
        QString _consultaBusqueda_;
        QPushButton* _botonPerfil_{};
        QPushButton* _botonActualizarPerfilAniList_{};
        QPushButton* _botonAbrirPerfilAniList_{};
        QAction* _accionPerfilMenu_{};
        QLabel* _avatarPerfilAniList_{};
        QNetworkAccessManager* _redAvatarPerfil_{};
        QNetworkReply* _solicitudAvatarPerfil_{};
        QLabel* _usuarioPerfilAniList_{};
        QLabel* _biografiaPerfilAniList_{};
        QLabel* _animesPerfilAniList_{};
        QLabel* _episodiosPerfilAniList_{};
        QLabel* _tiempoPerfilAniList_{};
        QLabel* _estadoPerfilAniList_{};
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
        QLabel* etiquetaResumenListaAnime_{};
        QLineEdit* filtroListaAnime_{};
        QTableWidget* tablaListaAnime_{};
        QWidget* contenedorTarjetasListaAnime_{};
        QGridLayout* disposicionTarjetasListaAnime_{};
        QLabel* estadoVacioTarjetasListaAnime_{};
        QPushButton* botonSincronizarAniList_{};
        QPushButton* botonEditarListaAnime_{};
        QPushButton* botonEliminarListaAnime_{};
        QLabel* etiquetaEstadoHistorial_{};
        /// Texto usado para filtrar contenido, reproductor y fecha del historial.
        QLineEdit* _filtroTextoHistorial{};
        /// Período temporal seleccionado para las detecciones del historial.
        QComboBox* _filtroPeriodoHistorial{};
        QTableWidget* tablaHistorial_{};
        QAction* accionSincronizarAniList_{};
        QAction* accionExportarHistorial_{};
        QAction* accionLimpiarHistorial_{};
        QAction* accionEliminarEntradaHistorial_{};
        QAction* accionDetallesHistorial_{};
        QAction* accionExportarListaMarkdown_{};
        QAction* accionExportarListaXml_{};
        QVector<int> historialPaginas_;
        int indiceHistorial_{-1};
        int paginaActual_{};
        int estadoListaActual_{-1};
        CriterioOrdenListaAnime criterioOrdenListaAnime_{CriterioOrdenListaAnime::Original};
        int cantidadVideosBiblioteca_{-1};
        bool sincronizandoNavegacion_{};
        bool sincronizandoAniList_{};
        bool _buscandoAniList{};
        bool _perfilCargadoAniList_{};
        bool _descargandoPerfilAniList_{};

        enum class OperacionListaAniList : unsigned char
        {
            Ninguna,
            Alta,
            Guardar,
            Eliminar
        };

        OperacionListaAniList _operacionListaAniList{OperacionListaAniList::Ninguna};
        Anime::EntradaListaAnime _entradaPendienteAniList;
    };
}
