#include <cstdio>
#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QDateTime>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QEventLoop>
#include <QFile>
#include <QFrame>
#include <QLabel>
#include <QLayout>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QSplitter>
#include <QStackedWidget>
#include <QTabWidget>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTimer>
#include <QToolBar>
#include <QToolButton>
#include <QTreeWidget>
#include <QTreeWidgetItem>

#include "Anime/ListaAnime.h"
#include "Aplicacion/Localizacion.h"
#include "Aplicacion/VentanaPrincipal.h"
#include "Aplicacion/VistaBiblioteca.h"
#include "Base/Configuracion.h"
#include "Multimedia/HistorialMultimedia.h"

namespace
{
    bool Comprobar(const bool condicion, const char* nombre)
    {
        std::fprintf(condicion ? stdout : stderr, "[%s] %s\n", condicion ? "OK" : "ERROR", nombre);
        return condicion;
    }

    bool EsperarIndexacion(Aplicacion::VistaBiblioteca& biblioteca, const int cantidad)
    {
        const auto terminada = [&]() { return !biblioteca.EstaIndexando() && biblioteca.CantidadArchivos() == cantidad; };
        if (terminada()) return true;
        QEventLoop bucle;
        QTimer comprobacion;
        comprobacion.setInterval(10);
        QTimer limite;
        limite.setSingleShot(true);
        QObject::connect(&comprobacion, &QTimer::timeout, &bucle, [&]() { if (terminada()) bucle.quit(); });
        QObject::connect(&limite, &QTimer::timeout, &bucle, &QEventLoop::quit);
        comprobacion.start();
        limite.start(5000);
        bucle.exec();
        return terminada();
    }

    QTreeWidgetItem* BuscarItem(QTreeWidget* arbol, const QString& id)
    {
        if (!arbol) return nullptr;
        const auto recorrer = [&id](auto&& self, QTreeWidgetItem* item) -> QTreeWidgetItem*
        {
            if (item->data(0, Qt::UserRole).toString() == id) return item;
            for (int i = 0; i < item->childCount(); ++i)
                if (auto* resultado = self(self, item->child(i))) return resultado;
            return nullptr;
        };
        for (int i = 0; i < arbol->topLevelItemCount(); ++i)
            if (auto* resultado = recorrer(recorrer, arbol->topLevelItem(i))) return resultado;
        return nullptr;
    }
}

int main(int argc, char* argv[])
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication aplicacion(argc, argv);
    (void)Aplicacion::Localizacion::Aplicar(QStringLiteral("es"));
    QTemporaryDir temporal;
    if (!temporal.isValid())
    {
        std::fprintf(stderr, "[ERROR] No se pudo crear el directorio temporal.\n");
        return 1;
    }
    const QString directorio = temporal.filePath(QStringLiteral("Biblioteca"));
    if (!QDir().mkpath(directorio))
    {
        std::fprintf(stderr, "[ERROR] No se pudo crear la carpeta de biblioteca.\n");
        return 1;
    }
    const QString archivo = QDir(directorio).filePath(QStringLiteral("Frieren - S01E01.mkv"));
    QFile video(archivo);
    if (!video.open(QIODevice::WriteOnly))
    {
        std::fprintf(stderr, "[ERROR] No se pudo crear el vídeo de prueba.\n");
        return 1;
    }
    video.write("video", 5);
    video.close();

    Base::Configuracion configuracion(temporal.filePath(QStringLiteral("configuracion.ini")));
    configuracion.Establecer(QStringLiteral("Multimedia/DeteccionActivada"), false);
    configuracion.Establecer(QStringLiteral("Multimedia/IntervaloConsultaSegundos"), 5);
    QString errorConfiguracion;
    if (!configuracion.Sincronizar(&errorConfiguracion))
    {
        std::fprintf(stderr, "[ERROR] No se pudo preparar la configuración: %s\n",
                     qPrintable(errorConfiguracion));
        return 1;
    }
    bool correcto = true;
    Multimedia::HistorialMultimedia historialPruebas(configuracion);
    const QDateTime fechaActual = QDateTime::currentDateTime();
    correcto &=
        Comprobar(historialPruebas.Registrar(QStringLiteral("VLC"), QStringLiteral("Frieren - S01E01"), fechaActual),
                  "Preparar una detección del día para la interfaz");
    correcto &= Comprobar(historialPruebas.Registrar(
                              QStringLiteral("mpv"), QStringLiteral("Spy x Family - S01E05"), fechaActual.addDays(-4)),
                          "Preparar una detección de hace cuatro días");
    correcto &=
        Comprobar(historialPruebas.Registrar(
                      QStringLiteral("MPC-HC"), QStringLiteral("Cowboy Bebop - S01E01"), fechaActual.addDays(-10)),
                  "Preparar una detección de hace diez días");
    Anime::ListaAnime listaPruebas(configuracion);
    const QStringList titulosLista{
        QStringLiteral("Anime de prueba 0"), QStringLiteral("Anime de prueba 1"),
        QStringLiteral("Anime de prueba 2"), QStringLiteral("Anime de prueba 3"),
        QStringLiteral("Anime de prueba 4")
    };
    for (int indice = 0; indice < titulosLista.size(); ++indice)
    {
        Anime::EntradaListaAnime entrada;
        entrada.titulo = titulosLista.at(indice);
        entrada.estado = static_cast<Anime::EstadoListaAnime>(indice);
        entrada.episodiosVistos = indice;
        entrada.episodiosTotales = 12;
        entrada.puntuacion = indice * 2;
        correcto &= Comprobar(listaPruebas.Agregar(entrada),
            "Preparar una entrada local para cada estado de la lista");
    }
    {
        Aplicacion::VentanaPrincipal ventana(configuracion);
        auto* paginas = ventana.findChild<QStackedWidget*>(QStringLiteral("PaginasPrincipales"));
        auto* navegacion = ventana.findChild<QTreeWidget*>(QStringLiteral("NavegacionPrincipal"));
        auto* busqueda = ventana.findChild<QLineEdit*>(QStringLiteral("BusquedaGlobal"));
        auto* menuPrincipal = ventana.findChild<QToolButton*>(QStringLiteral("MenuPrincipal"));
        auto* barraHerramientas = ventana.findChild<QToolBar*>(QStringLiteral("toolbar"));
        auto* divisor = ventana.findChild<QSplitter*>(QStringLiteral("splitter"));
        auto* paginaLista = ventana.findChild<QWidget*>(QStringLiteral("PaginaListaAnime"));
        auto* barraPaginaLista =
            paginaLista ? paginaLista->findChild<QWidget*>(QStringLiteral("BarraPaginaListaAnime")) : nullptr;
        auto* separadorPaginaLista =
            paginaLista ? paginaLista->findChild<QFrame*>(QStringLiteral("pageSeparator")) : nullptr;
        auto* contenidoPaginaLista =
            paginaLista ? paginaLista->findChild<QWidget*>(QStringLiteral("ContenidoPaginaListaAnime")) : nullptr;
        auto* barraAccionesLista =
            paginaLista ? paginaLista->findChild<QToolBar*>(QStringLiteral("BarraAccionesListaAnime")) : nullptr;
        auto* ordenarLista = ventana.findChild<QToolButton*>(QStringLiteral("OrdenarListaAnime"));
        auto* vistaLista = ventana.findChild<QToolButton*>(QStringLiteral("VistaListaAnime"));
        auto* masLista = ventana.findChild<QToolButton*>(QStringLiteral("MasListaAnime"));
        auto* contenidoVistasLista = ventana.findChild<QStackedWidget*>(QStringLiteral("ContenidoListaAnime"));
        auto* vistaTarjetasLista = ventana.findChild<QWidget*>(QStringLiteral("VistaTarjetasListaAnime"));
        auto* avisoTarjetasLista = ventana.findChild<QLabel*>(QStringLiteral("EstadoVacioTarjetasListaAnime"));
        auto tarjetasLista =
            paginaLista ? paginaLista->findChildren<QFrame*>(QStringLiteral("TarjetaAnimeLista")) : QList<QFrame*>{};
        auto* accionVistaLista =
            vistaLista && vistaLista->menu()
                ? vistaLista->menu()->findChild<QAction*>(QStringLiteral("AccionVistaListaAnimeLista"))
                : nullptr;
        auto* accionVistaTarjetas =
            vistaLista && vistaLista->menu()
                ? vistaLista->menu()->findChild<QAction*>(QStringLiteral("AccionVistaTarjetasAnimeLista"))
                : nullptr;
        auto* exportarMarkdown = masLista && masLista->menu()
                                     ? masLista->menu()->findChild<QAction*>(QStringLiteral("ExportarListaMarkdown"))
                                     : nullptr;
        auto* exportarXml = masLista && masLista->menu()
                                ? masLista->menu()->findChild<QAction*>(QStringLiteral("ExportarListaXml"))
                                : nullptr;
        auto* tablaListaAnime = ventana.findChild<QTableWidget*>(QStringLiteral("TablaListaAnime"));
        auto* filtroListaAnime = ventana.findChild<QLineEdit*>(QStringLiteral("FiltroTextoListaAnime"));
        auto* agregarAnime = ventana.findChild<QPushButton*>(QStringLiteral("AgregarAnimeLista"));
        auto* editarAnime = ventana.findChild<QPushButton*>(QStringLiteral("EditarAnimeLista"));
        auto* eliminarAnime = ventana.findChild<QPushButton*>(QStringLiteral("EliminarAnimeLista"));
        auto* abrirMonitorReproduccion = ventana.findChild<QPushButton*>(QStringLiteral("AbrirMonitorReproduccion"));
        auto* configuracionBoton = ventana.findChild<QPushButton*>(QStringLiteral("AbrirConfiguracion"));
        auto* sincronizar = ventana.findChild<QPushButton*>(QStringLiteral("SincronizarCuenta"));
        auto* accionSincronizar = ventana.findChild<QAction*>(QStringLiteral("AccionSincronizarMenu"));
        auto* resumen = ventana.findChild<QLabel*>(QStringLiteral("ResumenBiblioteca"));
        auto* estadoBiblioteca = ventana.findChild<QLabel*>(QStringLiteral("EstadoBiblioteca"));
        auto* aplicacionMonitor = ventana.findChild<QLabel*>(QStringLiteral("AplicacionMultimedia"));
        auto* estadoMonitor = ventana.findChild<QLabel*>(QStringLiteral("EstadoMultimedia"));
        auto* tablaHistorial = ventana.findChild<QTableWidget*>(QStringLiteral("TablaHistorial"));
        auto* filtroTextoHistorial = ventana.findChild<QLineEdit*>(QStringLiteral("FiltroTextoHistorial"));
        auto* filtroPeriodoHistorial = ventana.findChild<QComboBox*>(QStringLiteral("FiltroPeriodoHistorial"));
        auto* etiquetaEstadoHistorial = ventana.findChild<QLabel*>(QStringLiteral("EstadoHistorial"));
        auto* botonExportarHistorial = ventana.findChild<QToolButton*>(QStringLiteral("ExportarHistorial"));
        auto* botonMasHistorial = ventana.findChild<QToolButton*>(QStringLiteral("MasHistorial"));
        auto* accionEliminarHistorial = ventana.findChild<QAction*>(QStringLiteral("AccionEliminarEntradaHistorial"));
        auto* accionDetallesHistorial = ventana.findChild<QAction*>(QStringLiteral("AccionDetallesHistorial"));
        correcto &= Comprobar(paginas && paginas->count() == 8,
            "Crear las páginas principales de Taiga y el monitor de Vesta");
        auto* inicio = BuscarItem(navegacion, QStringLiteral("NavegacionInicio"));
        auto* busquedaNavegacion = BuscarItem(navegacion, QStringLiteral("NavegacionBusqueda"));
        correcto &=
            Comprobar(barraHerramientas && !barraHerramientas->isMovable() && divisor && divisor->count() == 2 &&
                          navegacion && navegacion->property("themed").toBool() && navegacion->width() == 200 &&
                          navegacion->indentation() == 0 && inicio && inicio->text(0) == QStringLiteral("Inicio") &&
                          !inicio->icon(0).isNull() && busquedaNavegacion && !busquedaNavegacion->icon(0).isNull(),
                      "Reproducir la estructura Taiga: barra de herramientas, separador e iconos adaptativos");
        bool contadoresCorrectos = true;
        const QStringList identificadoresEstados{QStringLiteral("NavegacionListaViendo"),
                                                 QStringLiteral("NavegacionListaCompletado"),
                                                 QStringLiteral("NavegacionListaEnEspera"),
                                                 QStringLiteral("NavegacionListaAbandonado"),
                                                 QStringLiteral("NavegacionListaPorVer")};
        for (const QString& identificador : identificadoresEstados)
        {
            const auto* elemento = BuscarItem(navegacion, identificador);
            contadoresCorrectos &= elemento && elemento->data(0, Qt::UserRole + 6).toInt() == 1;
        }
        correcto &=
            Comprobar(contadoresCorrectos, "Mostrar el recuento correcto de cada estado de la lista en la navegación");
        correcto &= Comprobar(navegacion && busqueda && configuracionBoton && sincronizar &&
            accionSincronizar && !sincronizar->isEnabled() && !accionSincronizar->isEnabled() &&
            resumen && estadoBiblioteca,
            "Crear las acciones de sincronización de AniList y mantenerlas desactivadas sin una cuenta conectada");
        correcto &= Comprobar(
            aplicacionMonitor && aplicacionMonitor->text() == QStringLiteral("Detección desactivada") &&
                estadoMonitor && estadoMonitor->text() == QStringLiteral("Monitor detenido"),
            "Respetar la preferencia persistida y mostrar el monitor detenido sin detección activa");
        auto* accionCarpeta = menuPrincipal && menuPrincipal->menu()
                                  ? menuPrincipal->menu()->findChild<QAction*>(QStringLiteral("AccionAgregarCarpeta"))
                                  : nullptr;
        correcto &=
            Comprobar(accionCarpeta && !accionCarpeta->icon().isNull(), "Cargar el icono SVG de añadir carpeta");
        correcto &= Comprobar(
            paginaLista && barraPaginaLista && separadorPaginaLista && contenidoPaginaLista && barraAccionesLista &&
                ordenarLista && ordenarLista->menu() && vistaLista && vistaLista->menu() && masLista &&
                masLista->menu() && contenidoVistasLista && contenidoVistasLista->count() == 2 &&
                contenidoVistasLista->currentIndex() == 0 && vistaTarjetasLista && avisoTarjetasLista &&
                avisoTarjetasLista->isHidden() && tarjetasLista.size() == 5 && accionVistaLista &&
                accionVistaLista->isEnabled() && accionVistaLista->isCheckable() && accionVistaLista->isChecked() &&
                accionVistaTarjetas && accionVistaTarjetas->isEnabled() && exportarMarkdown &&
                exportarMarkdown->isEnabled() && exportarXml && exportarXml->isEnabled() && abrirMonitorReproduccion &&
                tablaListaAnime && tablaListaAnime->property("themed").toBool() && filtroListaAnime && agregarAnime &&
                editarAnime && eliminarAnime && barraPaginaLista->layout()->contentsMargins() == QMargins(16, 8, 16, 8),
            "Reproducir la barra contextual de Taiga y construir las vistas de lista y tarjetas");
        bool contieneDeteccionPreparada = false;
        if (tablaHistorial)
        {
            for (int fila = 0; fila < tablaHistorial->rowCount(); ++fila)
            {
                const auto* elemento = tablaHistorial->item(fila, 0);
                if (elemento && elemento->text() == QStringLiteral("Frieren - S01E01"))
                {
                    contieneDeteccionPreparada = true;
                    break;
                }
            }
        }
        if (tablaHistorial && tablaHistorial->rowCount() > 0) tablaHistorial->setCurrentCell(0, 0);
        correcto &= Comprobar(accionEliminarHistorial && accionEliminarHistorial->isEnabled() &&
                                  accionDetallesHistorial && accionDetallesHistorial->isEnabled(),
                              "Activar detalles y eliminación individual al seleccionar una detección");
        if (accionVistaTarjetas) accionVistaTarjetas->trigger();
        correcto &= Comprobar(contenidoVistasLista && contenidoVistasLista->currentIndex() == 1 && paginaLista &&
                                  paginaLista->findChildren<QFrame*>(QStringLiteral("TarjetaAnimeLista")).size() == 5,
                              "Mostrar las tarjetas de anime con los datos de la lista personal");
        if (filtroListaAnime) filtroListaAnime->setText(QStringLiteral("Anime de prueba 0"));
        const auto tarjetasFiltradas =
            paginaLista ? paginaLista->findChildren<QFrame*>(QStringLiteral("TarjetaAnimeLista")) : QList<QFrame*>{};
        bool tituloTarjetaFiltrada = false;
        for (const QFrame* tarjeta : tarjetasFiltradas)
        {
            const auto* titulo = tarjeta->findChild<QLabel*>(QStringLiteral("TituloTarjetaAnimeLista"));
            tituloTarjetaFiltrada |= titulo && titulo->text() == QStringLiteral("Anime de prueba 0");
        }
        correcto &= Comprobar(tarjetasFiltradas.size() == 1 && tituloTarjetaFiltrada,
                              "Aplicar los filtros de la lista también a la vista de tarjetas");
        if (filtroListaAnime) filtroListaAnime->setText(QString{});
        if (filtroListaAnime) filtroListaAnime->setText(QStringLiteral("sin coincidencias"));
        correcto &= Comprobar(paginaLista &&
                                  paginaLista->findChildren<QFrame*>(QStringLiteral("TarjetaAnimeLista")).isEmpty() &&
                                  avisoTarjetasLista && !avisoTarjetasLista->isHidden(),
                              "Mostrar el estado vacío cuando ningún anime coincide con el filtro");
        if (filtroListaAnime) filtroListaAnime->setText(QString{});
        if (accionVistaLista) accionVistaLista->trigger();
        correcto &= Comprobar(contenidoVistasLista && contenidoVistasLista->currentIndex() == 0 && paginaLista &&
                                  paginaLista->findChildren<QFrame*>(QStringLiteral("TarjetaAnimeLista")).size() == 5,
                              "Volver a la vista de lista conservando las tarjetas preparadas");

        const auto contarFilasVisiblesHistorial = [&tablaHistorial]()
        {
            if (!tablaHistorial) return 0;
            int cantidadVisible = 0;
            for (int fila = 0; fila < tablaHistorial->rowCount(); ++fila)
                if (!tablaHistorial->isRowHidden(fila)) ++cantidadVisible;
            return cantidadVisible;
        };
        correcto &= Comprobar(filtroTextoHistorial && filtroPeriodoHistorial && etiquetaEstadoHistorial &&
                                  contarFilasVisiblesHistorial() == 3,
                              "Crear búsqueda y filtro temporal con todas las detecciones visibles");

        if (filtroTextoHistorial && etiquetaEstadoHistorial && tablaHistorial)
        {
            filtroTextoHistorial->setText(QStringLiteral("Frieren"));
            correcto &= Comprobar(contarFilasVisiblesHistorial() == 1 && !tablaHistorial->isRowHidden(0),
                                  "Buscar el historial por el nombre del contenido");
            filtroTextoHistorial->setText(QStringLiteral("MPC-HC"));
            correcto &= Comprobar(contarFilasVisiblesHistorial() == 1 && tablaHistorial->item(2, 1) &&
                                      tablaHistorial->item(2, 1)->text() == QStringLiteral("MPC-HC"),
                                  "Buscar el historial por la aplicación reproductora");
            filtroTextoHistorial->setText(fechaActual.toString(QStringLiteral("dd/MM/yyyy")));
            correcto &= Comprobar(contarFilasVisiblesHistorial() == 1 && !tablaHistorial->isRowHidden(0),
                                  "Buscar el historial por la fecha mostrada");
            filtroTextoHistorial->setText(QStringLiteral("sin coincidencias"));
            correcto &= Comprobar(contarFilasVisiblesHistorial() == 0 &&
                                      etiquetaEstadoHistorial->text() ==
                                          QStringLiteral("No hay detecciones que coincidan con los filtros.") &&
                                      accionEliminarHistorial && !accionEliminarHistorial->isEnabled() &&
                                      accionDetallesHistorial && !accionDetallesHistorial->isEnabled(),
                                  "Ocultar resultados inexistentes, mostrar el estado vacío y desactivar acciones");
            filtroTextoHistorial->clear();
        }
        if (filtroPeriodoHistorial)
        {
            filtroPeriodoHistorial->setCurrentIndex(filtroPeriodoHistorial->findData(1));
            correcto &= Comprobar(contarFilasVisiblesHistorial() == 1, "Filtrar únicamente las detecciones de hoy");
            filtroPeriodoHistorial->setCurrentIndex(filtroPeriodoHistorial->findData(7));
            correcto &=
                Comprobar(contarFilasVisiblesHistorial() == 2, "Incluir las detecciones de los últimos siete días");
            filtroPeriodoHistorial->setCurrentIndex(filtroPeriodoHistorial->findData(30));
            correcto &=
                Comprobar(contarFilasVisiblesHistorial() == 3, "Incluir las detecciones de los últimos treinta días");
            if (filtroTextoHistorial && etiquetaEstadoHistorial && tablaHistorial)
            {
                filtroTextoHistorial->setText(QStringLiteral("Spy x Family"));
                filtroPeriodoHistorial->setCurrentIndex(filtroPeriodoHistorial->findData(1));
                correcto &= Comprobar(contarFilasVisiblesHistorial() == 0,
                                      "Combinar búsqueda y período mediante una conjunción");
                filtroPeriodoHistorial->setCurrentIndex(filtroPeriodoHistorial->findData(7));
                correcto &=
                    Comprobar(contarFilasVisiblesHistorial() == 1 && !tablaHistorial->isRowHidden(1) &&
                                  etiquetaEstadoHistorial->text() == QStringLiteral("Mostrando 1 de 3 detecciones."),
                              "Actualizar el recuento al combinar búsqueda y período");
                filtroTextoHistorial->clear();
            }
            filtroPeriodoHistorial->setCurrentIndex(filtroPeriodoHistorial->findData(0));
        }

        if (tablaHistorial)
        {
            tablaHistorial->clearSelection();
            tablaHistorial->setCurrentCell(-1, -1);
        }
        correcto &=
            Comprobar(tablaHistorial && tablaHistorial->columnCount() == 3 && tablaHistorial->horizontalHeaderItem(0) &&
                          tablaHistorial->horizontalHeaderItem(0)->text() == QStringLiteral("Contenido") &&
                          tablaHistorial->rowCount() >= 1 && contieneDeteccionPreparada &&
                          tablaHistorial->contextMenuPolicy() == Qt::CustomContextMenu && botonExportarHistorial &&
                          botonExportarHistorial->menu() && !botonExportarHistorial->menu()->actions().isEmpty() &&
                          botonExportarHistorial->menu()->actions().front()->isEnabled() && botonMasHistorial &&
                          botonMasHistorial->menu() && botonMasHistorial->menu()->actions().size() == 3 &&
                          botonMasHistorial->menu()->actions().front()->isEnabled() && accionEliminarHistorial &&
                          !accionEliminarHistorial->isEnabled() && accionDetallesHistorial &&
                          !accionDetallesHistorial->isEnabled(),
                      "Mostrar exportación, limpieza y acciones contextuales sin selección en el historial");

        auto* torrents = BuscarItem(navegacion, QStringLiteral("NavegacionTorrents"));
        auto* perfil = BuscarItem(navegacion, QStringLiteral("NavegacionPerfil"));
        auto* paginaPerfil = ventana.findChild<QWidget*>(QStringLiteral("PaginaPerfil"));
        auto* botonPerfil = ventana.findChild<QPushButton*>(QStringLiteral("AbrirPerfil"));
        auto* accionPerfil = ventana.findChild<QAction*>(QStringLiteral("AccionPerfilMenu"));
        auto* actualizarPerfil = ventana.findChild<QPushButton*>(QStringLiteral("ActualizarPerfilAniList"));
        auto* abrirPerfil = ventana.findChild<QPushButton*>(QStringLiteral("AbrirPerfilAniList"));
        correcto &= Comprobar(torrents && !torrents->isDisabled() && perfil && perfil->isDisabled() && paginaPerfil &&
                                  botonPerfil && !botonPerfil->isEnabled() && accionPerfil &&
                                  !accionPerfil->isEnabled() && actualizarPerfil && !actualizarPerfil->isEnabled() &&
                                  abrirPerfil && !abrirPerfil->isEnabled(),
                              "Habilitar Torrents y reservar el acceso a Perfil hasta conectar AniList");

        auto* paginaTorrents = ventana.findChild<QWidget*>(QStringLiteral("PaginaTorrents"));
        auto* barraPaginaTorrents = ventana.findChild<QWidget*>(QStringLiteral("BarraPaginaTorrents"));
        auto* separadorPaginaTorrents =
            paginaTorrents ? paginaTorrents->findChild<QFrame*>(QStringLiteral("pageSeparator")) : nullptr;
        auto* busquedaTorrents = ventana.findChild<QLineEdit*>(QStringLiteral("BuscarTorrents"));
        auto* filtroTorrents = ventana.findChild<QComboBox*>(QStringLiteral("FiltroEstadoTorrents"));
        auto* ejecutarBusquedaTorrents = ventana.findChild<QPushButton*>(QStringLiteral("EjecutarBusquedaTorrents"));
        auto* agregarMagnetTorrents = ventana.findChild<QPushButton*>(QStringLiteral("AgregarMagnetTorrents"));
        auto* agregarArchivoTorrent = ventana.findChild<QPushButton*>(QStringLiteral("AbrirArchivoTorrent"));
        auto* tablaTorrents = ventana.findChild<QTableWidget*>(QStringLiteral("TablaTorrents"));
        auto* estadoVacioTorrents = ventana.findChild<QLabel*>(QStringLiteral("EstadoVacioTorrents"));
        auto* pestanasTorrents = ventana.findChild<QTabWidget*>(QStringLiteral("PestanasTorrents"));
        auto* panelDetallesTorrent = ventana.findChild<QWidget*>(QStringLiteral("PanelDetallesTorrent"));
        auto* tablaTransferenciasTorrents =
            ventana.findChild<QTableWidget*>(QStringLiteral("TablaTransferenciasTorrents"));
        auto* tablaColaTorrents = ventana.findChild<QTableWidget*>(QStringLiteral("TablaColaTorrents"));
        auto* tablaCompletadosTorrents = ventana.findChild<QTableWidget*>(QStringLiteral("TablaCompletadosTorrents"));
        auto* estadoTransferenciasTorrents =
            ventana.findChild<QWidget*>(QStringLiteral("EstadoTransferenciasTorrents"));
        auto* pausarTodoTorrents = ventana.findChild<QAction*>(QStringLiteral("PausarTodoTorrents"));
        correcto &= Comprobar(
            paginaTorrents && barraPaginaTorrents && separadorPaginaTorrents &&
                separadorPaginaTorrents->height() == 1 && busquedaTorrents && !busquedaTorrents->isEnabled() &&
                filtroTorrents && !filtroTorrents->isEnabled() && ejecutarBusquedaTorrents &&
                !ejecutarBusquedaTorrents->isEnabled() && agregarMagnetTorrents &&
                !agregarMagnetTorrents->isEnabled() && agregarArchivoTorrent && !agregarArchivoTorrent->isEnabled() &&
                tablaTorrents && !tablaTorrents->isEnabled() && tablaTorrents->rowCount() == 0 &&
                tablaTorrents->columnCount() == 5 && estadoVacioTorrents && pestanasTorrents &&
                pestanasTorrents->count() == 4 && pestanasTorrents->tabText(0) == QStringLiteral("Publicaciones") &&
                pestanasTorrents->tabText(1) == QStringLiteral("Transferencias") &&
                pestanasTorrents->tabText(2) == QStringLiteral("Cola") &&
                pestanasTorrents->tabText(3) == QStringLiteral("Completados") && panelDetallesTorrent &&
                tablaTransferenciasTorrents && tablaColaTorrents && tablaCompletadosTorrents &&
                estadoTransferenciasTorrents && pausarTodoTorrents && !pausarTodoTorrents->isEnabled(),
            "Crear las zonas de Torrents (búsqueda, detalles, transferencias, cola y completados) como placeholders "
            "sin backend");

        if (navegacion && paginas && torrents)
        {
            navegacion->setCurrentItem(torrents);
            correcto &= Comprobar(paginas->currentIndex() == 5, "Abrir Torrents desde la navegación principal");
            navegacion->setCurrentItem(BuscarItem(navegacion, QStringLiteral("NavegacionInicio")));
        }

        auto* avatarPerfil = ventana.findChild<QLabel*>(QStringLiteral("AvatarPerfilAniList"));
        correcto &= Comprobar(avatarPerfil && avatarPerfil->width() == 72 && avatarPerfil->height() == 72 &&
                                  avatarPerfil->text() == QStringLiteral("A") &&
                                  ventana.findChild<QLabel*>(QStringLiteral("UsuarioPerfilAniList")) &&
                                  ventana.findChild<QLabel*>(QStringLiteral("BiografiaPerfilAniList")) &&
                                  ventana.findChild<QLabel*>(QStringLiteral("AnimesPerfilAniList")) &&
                                  ventana.findChild<QLabel*>(QStringLiteral("EpisodiosPerfilAniList")) &&
                                  ventana.findChild<QLabel*>(QStringLiteral("TiempoPerfilAniList")) &&
                                  ventana.findChild<QLabel*>(QStringLiteral("EstadoPerfilAniList")),
                              "Identificar el nombre, biografía, estadísticas y estado del perfil AniList");

        if (navegacion && paginas)
        {
            correcto &= Comprobar(paginas->currentIndex() == 0, "Abrir Inicio por defecto");
            if (menuPrincipal && menuPrincipal->menu())
            {
                auto* accionHistorial = menuPrincipal->menu()->findChild<QAction*>(QStringLiteral("AccionHistorial"));
                if (accionHistorial) accionHistorial->trigger();
                correcto &= Comprobar(paginas->currentIndex() == 3, "Navegar a Historial desde el menú global");
                auto* accionViendo = menuPrincipal->menu()->findChild<QAction*>(QStringLiteral("AccionLista0"));
                if (accionViendo) accionViendo->trigger();
                auto* estadoMenu = ventana.findChild<QLabel*>(QStringLiteral("EstadoFiltroLista"));
                correcto &= Comprobar(paginas->currentIndex() == 2 && estadoMenu &&
                    estadoMenu->text().contains(QStringLiteral("Viendo")),
                    "Abrir la lista con el estado seleccionado desde el menú global");
            }
            navegacion->setCurrentItem(BuscarItem(navegacion, QStringLiteral("NavegacionBusqueda")));
            correcto &= Comprobar(paginas->currentIndex() == 1, "Navegar a Buscar");
            auto* paginaBusqueda = ventana.findChild<QWidget*>(QStringLiteral("PaginaBusqueda"));
            correcto &= Comprobar(paginaBusqueda &&
                                      paginaBusqueda->findChild<QWidget*>(QStringLiteral("BarraPaginaBusqueda")) &&
                                      paginaBusqueda->findChild<QFrame*>(QStringLiteral("pageSeparator")) &&
                                      paginaBusqueda->findChild<QWidget*>(QStringLiteral("ContenidoPaginaBusqueda")) &&
                                      paginaBusqueda->findChild<QToolBar*>(QStringLiteral("BarraAccionesBusqueda")) &&
                                      ventana.findChild<QTableWidget*>(QStringLiteral("ResultadosBusqueda")) &&
                                      ventana.findChild<QPushButton*>(QStringLiteral("AgregarResultadoBusqueda")) &&
                                      ventana.findChild<QLabel*>(QStringLiteral("EstadoBusqueda")) &&
                                      ventana.findChild<QToolButton*>(QStringLiteral("OrdenarBusqueda")) &&
                                      ventana.findChild<QToolButton*>(QStringLiteral("VistaBusqueda")) &&
                                      ventana.findChild<QToolButton*>(QStringLiteral("MasBusqueda")) &&
                                      ventana.findChild<QComboBox*>(QStringLiteral("FiltroAnioBusqueda")) &&
                                      ventana.findChild<QComboBox*>(QStringLiteral("FiltroTemporadaBusqueda")) &&
                                      ventana.findChild<QComboBox*>(QStringLiteral("FiltroTipoBusqueda")) &&
                                      ventana.findChild<QComboBox*>(QStringLiteral("FiltroEstadoBusqueda")) &&
                                      ventana.findChild<QComboBox*>(QStringLiteral("FiltroListaBusqueda")),
                                  "Reproducir la barra contextual y la vista de resultados de Taiga");

            const QStringList ids{
                QStringLiteral("NavegacionListaViendo"), QStringLiteral("NavegacionListaCompletado"),
                QStringLiteral("NavegacionListaEnEspera"), QStringLiteral("NavegacionListaAbandonado"),
                QStringLiteral("NavegacionListaPorVer")
            };
            const QStringList estados{
                QStringLiteral("Viendo"), QStringLiteral("Completado"), QStringLiteral("En espera"),
                QStringLiteral("Abandonado"), QStringLiteral("Por ver")
            };
            for (int i = 0; i < ids.size(); ++i)
            {
                navegacion->setCurrentItem(BuscarItem(navegacion, ids[i]));
                auto* etiqueta = ventana.findChild<QLabel*>(QStringLiteral("EstadoFiltroLista"));
                correcto &= Comprobar(paginas->currentIndex() == 2 && etiqueta &&
                    etiqueta->text().contains(estados[i]) && tablaListaAnime &&
                    tablaListaAnime->rowCount() == 1 && tablaListaAnime->item(0, 0) &&
                    tablaListaAnime->item(0, 0)->text() == titulosLista.at(i),
                    "Filtrar Lista de anime por sus cinco estados");
            }
            navegacion->setCurrentItem(BuscarItem(navegacion, QStringLiteral("NavegacionListaAnime")));
            correcto &= Comprobar(tablaListaAnime && tablaListaAnime->rowCount() == 5 &&
                tablaListaAnime->columnCount() == 5 &&
                ventana.findChild<QLabel*>(QStringLiteral("ResumenListaAnime")),
                "Mostrar todas las entradas locales con progreso, puntuación y estado");
            if (ordenarLista && ordenarLista->menu() && tablaListaAnime)
            {
                const auto accionesOrden = ordenarLista->menu()->actions();
                correcto &=
                    Comprobar(accionesOrden.size() == 5 && accionesOrden.at(0)->isEnabled() &&
                                  accionesOrden.at(1)->isEnabled() && accionesOrden.at(2)->isEnabled() &&
                                  !accionesOrden.at(3)->isEnabled() && accionesOrden.at(4)->isEnabled() &&
                                  accionesOrden.at(3)->toolTip() ==
                                      QStringLiteral("La lista local no contiene información de temporada."),
                              "Activar criterios de ordenación disponibles y explicar la temporada no soportada");

                tablaListaAnime->setCurrentCell(0, 0);
                const QString identificadorSeleccionado = tablaListaAnime->item(0, 0)->data(Qt::UserRole).toString();
                accionesOrden.at(0)->trigger();
                const auto* seleccionTrasOrdenar = tablaListaAnime->item(tablaListaAnime->currentRow(), 0);
                correcto &=
                    Comprobar(tablaListaAnime->item(0, 0)->text() == QStringLiteral("Anime de prueba 0") &&
                                  tablaListaAnime->item(4, 0)->text() == QStringLiteral("Anime de prueba 4") &&
                                  seleccionTrasOrdenar &&
                                  seleccionTrasOrdenar->data(Qt::UserRole).toString() == identificadorSeleccionado,
                              "Ordenar alfabéticamente y conservar la selección de la entrada");

                accionesOrden.at(2)->trigger();
                correcto &= Comprobar(tablaListaAnime->item(0, 0)->text() == QStringLiteral("Anime de prueba 4") &&
                                          tablaListaAnime->item(0, 2)->text() == QStringLiteral("8 / 10"),
                                      "Ordenar por puntuación descendente y dejar las entradas sin puntuar al final");

                accionesOrden.at(1)->trigger();
                correcto &= Comprobar(tablaListaAnime->item(0, 0)->text() == QStringLiteral("Anime de prueba 4") &&
                                          tablaListaAnime->item(4, 0)->text() == QStringLiteral("Anime de prueba 0"),
                                      "Ordenar por porcentaje de progreso descendente");
            }
            if (tablaListaAnime)
            {
                tablaListaAnime->clearSelection();
                tablaListaAnime->setCurrentCell(-1, -1);
            }
            correcto &= Comprobar(editarAnime && !editarAnime->isEnabled() && eliminarAnime &&
                                      !eliminarAnime->isEnabled() && agregarAnime && agregarAnime->isEnabled(),
                                  "Deshabilitar edición y eliminación cuando no hay una selección");
            if (filtroListaAnime && tablaListaAnime)
            {
                filtroListaAnime->setText(QStringLiteral("Anime de prueba 2"));
                correcto &= Comprobar(tablaListaAnime->rowCount() == 1 &&
                    tablaListaAnime->item(0, 0)->text() == QStringLiteral("Anime de prueba 2"),
                    "Filtrar localmente la lista personal por título");
                filtroListaAnime->clear();
                tablaListaAnime->setCurrentCell(0, 0);
                correcto &= Comprobar(editarAnime && editarAnime->isEnabled() &&
                    eliminarAnime && eliminarAnime->isEnabled(),
                    "Activar edición y eliminación al seleccionar un anime");
            }

            navegacion->setCurrentItem(BuscarItem(navegacion, QStringLiteral("NavegacionHistorial")));
            correcto &= Comprobar(paginas->currentIndex() == 3 && tablaHistorial &&
                tablaHistorial->rowCount() >= 1, "Navegar a Historial con las detecciones persistidas");
            navegacion->setCurrentItem(BuscarItem(navegacion, QStringLiteral("NavegacionBiblioteca")));
            correcto &= Comprobar(paginas->currentIndex() == 4, "Navegar a Biblioteca");

            busqueda->setText(QStringLiteral("Frieren"));
            navegacion->setCurrentItem(BuscarItem(navegacion, QStringLiteral("NavegacionBusqueda")));
            correcto &= Comprobar(
                paginas->currentIndex() == 1 && busqueda->text() == QStringLiteral("Frieren"),
                "Mantener la consulta global al abrir la página Buscar sin iniciar peticiones de red en las pruebas");
            auto* atras = ventana.findChild<QPushButton*>(QStringLiteral("NavegarAtras"));
            auto* adelante = ventana.findChild<QPushButton*>(QStringLiteral("NavegarAdelante"));
            correcto &= Comprobar(atras && atras->isEnabled(), "Habilitar navegación hacia atrás");
            if (atras) atras->click();
            correcto &= Comprobar(paginas->currentIndex() == 4, "Volver a la página anterior");
            correcto &= Comprobar(adelante && adelante->isEnabled(), "Habilitar navegación hacia adelante");
            if (adelante) adelante->click();
            correcto &= Comprobar(paginas->currentIndex() == 1, "Avanzar a la página siguiente");
            navegacion->setCurrentItem(BuscarItem(navegacion, QStringLiteral("NavegacionInicio")));
        }

        auto* vista = ventana.findChild<Aplicacion::VistaBiblioteca*>();
        correcto &= Comprobar(vista && vista->AgregarDirectorio(directorio), "Añadir una carpeta a la biblioteca");
        if (vista)
        {
            correcto &= Comprobar(EsperarIndexacion(*vista, 1), "Terminar la indexación de prueba");
            correcto &= Comprobar(resumen && resumen->text().contains(QStringLiteral("1 vídeo indexado")),
                "Reflejar el índice en el panel de Inicio");
            correcto &= Comprobar(vista->EliminarDirectorio(directorio) &&
                resumen->text() == QStringLiteral("Tu biblioteca está vacía.") && QFile::exists(archivo),
                "Quitar una carpeta de la biblioteca sin borrar archivos");
        }
        navegacion->setCurrentItem(BuscarItem(navegacion, QStringLiteral("NavegacionActividad")));
        ventana.close();
    }

    QString error;
    correcto &= Comprobar(configuracion.Obtener(QStringLiteral("Interfaz/VentanaPrincipal/Pagina")).toInt() == 7,
        "Guardar el último apartado al cerrar");
    correcto &= Comprobar(configuracion.Sincronizar(&error), "Sincronizar la página seleccionada");
    configuracion.Establecer(QStringLiteral("Biblioteca/Directorios"), QStringList{directorio});
    correcto &= Comprobar(configuracion.Sincronizar(&error), "Preparar biblioteca persistida");
    {
        Aplicacion::VentanaPrincipal ventana(configuracion);
        auto* paginas = ventana.findChild<QStackedWidget*>(QStringLiteral("PaginasPrincipales"));
        auto* vista = ventana.findChild<Aplicacion::VistaBiblioteca*>();
        auto* resumen = ventana.findChild<QLabel*>(QStringLiteral("ResumenBiblioteca"));
        correcto &= Comprobar(paginas && paginas->currentIndex() == 7, "Restaurar el monitor al reiniciar");
        correcto &= Comprobar(vista && EsperarIndexacion(*vista, 1) && resumen &&
            resumen->text().contains(QStringLiteral("1 vídeo indexado")), "Restaurar el resumen de la biblioteca");
        ventana.close();
    }
    configuracion.Eliminar(QStringLiteral("Biblioteca/Directorios"));
    correcto &= Comprobar(configuracion.Sincronizar(&error), "Limpiar biblioteca de pruebas");
    Base::Configuracion configuracionVinculada(
        temporal.filePath(QStringLiteral("configuracion-vinculada.ini")));
    Anime::ListaAnime listaVinculada(configuracionVinculada);
    Anime::EntradaListaAnime animeVinculado;
    animeVinculado.titulo = QStringLiteral("Anime sincronizado");
    animeVinculado.identificadorAniList = 7001;
    animeVinculado.identificadorEntradaAniList = 8001;
    animeVinculado.estado = Anime::EstadoListaAnime::Viendo;
    animeVinculado.episodiosVistos = 3;
    animeVinculado.episodiosTotales = 12;
    animeVinculado.puntuacion = 8;
    correcto &= Comprobar(listaVinculada.Agregar(animeVinculado),
        "Preparar una entrada vinculada a AniList para probar las restricciones sin sesión");
    const QString identificadorVinculado = listaVinculada.Entradas().front().identificador;
    {
        Aplicacion::VentanaPrincipal ventana(configuracionVinculada);
        auto* tabla = ventana.findChild<QTableWidget*>(QStringLiteral("TablaListaAnime"));
        auto* editar = ventana.findChild<QPushButton*>(QStringLiteral("EditarAnimeLista"));
        auto* eliminar = ventana.findChild<QPushButton*>(QStringLiteral("EliminarAnimeLista"));
        correcto &= Comprobar(tabla && tabla->rowCount() == 1 && editar && eliminar,
            "Mostrar la entrada AniList vinculada en la lista de Vesta");
        if (tabla && editar && eliminar)
        {
            tabla->setCurrentCell(0, 0);
            QTimer::singleShot(0, []()
            {
                if (auto* aviso = qobject_cast<QMessageBox*>(QApplication::activeModalWidget()))
                    aviso->accept();
            });
            editar->click();

            Anime::ListaAnime restauradaEdicion(configuracionVinculada);
            const auto trasEdicion = restauradaEdicion.Buscar(identificadorVinculado);
            correcto &= Comprobar(trasEdicion &&
                trasEdicion->episodiosVistos == 3 &&
                trasEdicion->puntuacion == 8,
                "No alterar localmente una entrada AniList al editar sin una sesión conectada");

            QTimer::singleShot(0, []()
            {
                if (auto* aviso = qobject_cast<QMessageBox*>(QApplication::activeModalWidget()))
                    aviso->accept();
            });
            eliminar->click();

            Anime::ListaAnime restauradaEliminacion(configuracionVinculada);
            correcto &= Comprobar(restauradaEliminacion.Buscar(identificadorVinculado).has_value(),
                "Conservar la entrada vinculada si AniList no está conectado al intentar eliminarla");
        }
        ventana.close();
    }

    Base::Configuracion configuracionBusqueda(temporal.filePath(QStringLiteral("configuracion-busqueda.ini")));
    {
        Aplicacion::VentanaPrincipal ventana(configuracionBusqueda);
        auto* navegacion = ventana.findChild<QTreeWidget*>(QStringLiteral("NavegacionPrincipal"));
        auto* tabla = ventana.findChild<QTableWidget*>(QStringLiteral("ResultadosBusqueda"));
        auto* agregar = ventana.findChild<QPushButton*>(QStringLiteral("AgregarResultadoBusqueda"));
        auto* filtroAnio = ventana.findChild<QComboBox*>(QStringLiteral("FiltroAnioBusqueda"));
        auto* filtroTemporada = ventana.findChild<QComboBox*>(QStringLiteral("FiltroTemporadaBusqueda"));
        auto* filtroTipo = ventana.findChild<QComboBox*>(QStringLiteral("FiltroTipoBusqueda"));
        auto* filtroEstado = ventana.findChild<QComboBox*>(QStringLiteral("FiltroEstadoBusqueda"));
        auto* filtroMiLista = ventana.findChild<QComboBox*>(QStringLiteral("FiltroListaBusqueda"));
        auto* vistasResultados = ventana.findChild<QStackedWidget*>(QStringLiteral("VistasResultadosBusqueda"));
        auto* vistaTarjetas = ventana.findChild<QWidget*>(QStringLiteral("VistaTarjetasBusqueda"));
        auto* estadoVacioTarjetas = ventana.findChild<QLabel*>(QStringLiteral("EstadoVacioTarjetasBusqueda"));
        auto* botonOrdenar = ventana.findChild<QToolButton*>(QStringLiteral("OrdenarBusqueda"));
        auto* botonVista = ventana.findChild<QToolButton*>(QStringLiteral("VistaBusqueda"));
        auto* botonMas = ventana.findChild<QToolButton*>(QStringLiteral("MasBusqueda"));
        auto* accionOrdenFecha = ventana.findChild<QAction*>(QStringLiteral("OrdenBusquedaFecha"));
        auto* accionOrdenTitulo = ventana.findChild<QAction*>(QStringLiteral("OrdenBusquedaTitulo"));
        auto* accionVistaTarjetas = ventana.findChild<QAction*>(QStringLiteral("VistaBusquedaTarjetas"));
        auto* accionVistaLista = ventana.findChild<QAction*>(QStringLiteral("VistaBusquedaLista"));
        auto* accionRestablecer = ventana.findChild<QAction*>(QStringLiteral("RestablecerFiltrosBusqueda"));
        auto* accionAdulto = ventana.findChild<QAction*>(QStringLiteral("OcultarContenidoAdultoBusqueda"));
        correcto &= Comprobar(
            tabla && agregar && filtroAnio && filtroTemporada && filtroTipo && filtroEstado && filtroMiLista &&
                !agregar->isEnabled() && !filtroAnio->isEnabled() && !filtroTemporada->isEnabled() &&
                !filtroTipo->isEnabled() && !filtroEstado->isEnabled() && !filtroMiLista->isEnabled() &&
                vistasResultados && vistasResultados->count() == 2 && vistaTarjetas && estadoVacioTarjetas &&
                botonOrdenar && botonOrdenar->menu() && botonVista && botonVista->menu() && botonMas &&
                botonMas->menu() && accionOrdenFecha && accionOrdenTitulo && accionOrdenTitulo->isChecked() &&
                accionVistaTarjetas && accionVistaLista && accionVistaLista->isChecked() && accionRestablecer &&
                accionRestablecer->isEnabled() && accionAdulto && !accionAdulto->isEnabled(),
            "Crear filtros, vistas y menús contextuales de búsqueda con acciones disponibles");
        if (navegacion && tabla && agregar && filtroAnio && filtroTemporada && filtroTipo && filtroEstado &&
            filtroMiLista)
        {
            navegacion->setCurrentItem(BuscarItem(navegacion, QStringLiteral("NavegacionBusqueda")));
            const auto insertarResultado = [tabla](const int fila,
                                                   const QString& nombre,
                                                   const int identificador,
                                                   const int episodios,
                                                   const int anio,
                                                   const QString& temporada,
                                                   const QString& formato,
                                                   const QString& estado)
            {
                tabla->insertRow(fila);
                auto* titulo = new QTableWidgetItem(nombre);
                titulo->setData(Qt::UserRole, identificador);
                titulo->setData(Qt::UserRole + 1, episodios);
                titulo->setData(Qt::UserRole + 2, anio);
                titulo->setData(Qt::UserRole + 3, temporada);
                titulo->setData(Qt::UserRole + 4, formato);
                titulo->setData(Qt::UserRole + 5, estado);
                tabla->setItem(fila, 0, titulo);
                for (int columna = 1; columna < tabla->columnCount(); ++columna)
                    tabla->setItem(fila, columna, new QTableWidgetItem(QStringLiteral("—")));
            };
            insertarResultado(0,
                              QStringLiteral("Anime de catálogo"),
                              99001,
                              24,
                              2023,
                              QStringLiteral("FALL"),
                              QStringLiteral("TV"),
                              QStringLiteral("FINISHED"));
            insertarResultado(1,
                              QStringLiteral("Anime no añadido 1"),
                              99002,
                              12,
                              2022,
                              QStringLiteral("WINTER"),
                              QStringLiteral("MOVIE"),
                              QStringLiteral("RELEASING"));
            insertarResultado(2,
                              QStringLiteral("Anime no añadido 2"),
                              99003,
                              13,
                              2023,
                              QStringLiteral("FALL"),
                              QStringLiteral("OVA"),
                              QStringLiteral("CANCELLED"));
            filtroAnio->setEnabled(true);
            filtroAnio->addItem(QStringLiteral("2023"), 2023);
            filtroAnio->addItem(QStringLiteral("2022"), 2022);
            filtroTemporada->setEnabled(true);
            filtroTemporada->addItem(QStringLiteral("Otoño"), QStringLiteral("FALL"));
            filtroTemporada->addItem(QStringLiteral("Invierno"), QStringLiteral("WINTER"));
            filtroTipo->setEnabled(true);
            filtroTipo->addItem(QStringLiteral("Película"), QStringLiteral("MOVIE"));
            filtroEstado->setEnabled(true);
            filtroEstado->addItem(QStringLiteral("En emisión"), QStringLiteral("RELEASING"));
            filtroMiLista->setEnabled(true);

            if (accionOrdenFecha) accionOrdenFecha->trigger();
            correcto &= Comprobar(tabla->item(0, 0)->text() == QStringLiteral("Anime de catálogo") &&
                                      tabla->item(1, 0)->text() == QStringLiteral("Anime no añadido 2") &&
                                      tabla->item(2, 0)->text() == QStringLiteral("Anime no añadido 1"),
                                  "Ordenar los resultados por fecha de inicio descendente");
            if (accionOrdenTitulo) accionOrdenTitulo->trigger();
            correcto &= Comprobar(tabla->item(0, 0)->text() == QStringLiteral("Anime de catálogo") &&
                                      tabla->item(1, 0)->text() == QStringLiteral("Anime no añadido 1"),
                                  "Restaurar el orden alfabético desde el menú contextual");

            if (accionVistaTarjetas) accionVistaTarjetas->trigger();
            auto tarjetasResultado = ventana.findChildren<QPushButton*>(QStringLiteral("TarjetaResultadoBusqueda"));
            correcto &= Comprobar(vistasResultados && vistasResultados->currentIndex() == 1 &&
                                      tarjetasResultado.size() == 3 && estadoVacioTarjetas->isHidden(),
                                  "Mostrar una tarjeta por cada resultado visible del catálogo");
            if (tarjetasResultado.size() > 1) tarjetasResultado.at(1)->click();
            correcto &= Comprobar(tabla->currentRow() == 1 && agregar->isEnabled(),
                                  "Sincronizar la selección de una tarjeta con la acción de añadir a la lista");
            if (accionVistaLista) accionVistaLista->trigger();
            correcto &= Comprobar(vistasResultados && vistasResultados->currentIndex() == 0,
                                  "Cambiar de tarjetas a tabla en la vista de búsqueda");

            filtroAnio->setCurrentIndex(filtroAnio->findData(2023));
            filtroTipo->setCurrentIndex(filtroTipo->findData(QStringLiteral("MOVIE")));
            if (accionRestablecer) accionRestablecer->trigger();
            correcto &= Comprobar(filtroAnio->currentIndex() == 0 && filtroTemporada->currentIndex() == 0 &&
                                      filtroTipo->currentIndex() == 0 && filtroEstado->currentIndex() == 0 &&
                                      filtroMiLista->currentIndex() == 0,
                                  "Restablecer todos los filtros desde el menú Más");

            tabla->setCurrentCell(0, 0);
            correcto &=
                Comprobar(agregar->isEnabled(), "Habilitar el alta local al seleccionar un resultado del catálogo");
            QTimer::singleShot(0,
                               []()
                               {
                                   if (auto* dialogo = qobject_cast<QDialog*>(QApplication::activeModalWidget()))
                                   {
                                       if (auto* botones = dialogo->findChild<QDialogButtonBox*>(
                                               QStringLiteral("BotonesEntradaListaAnime")))
                                       {
                                           if (auto* aceptar = botones->button(QDialogButtonBox::Ok)) aceptar->click();
                                       }
                                   }
                               });
            agregar->click();

            Anime::ListaAnime listaBusqueda(configuracionBusqueda);
            const auto& entradasBusqueda = listaBusqueda.Entradas();
            correcto &= Comprobar(entradasBusqueda.size() == 1 &&
                                      entradasBusqueda.front().titulo == QStringLiteral("Anime de catálogo") &&
                                      entradasBusqueda.front().episodiosTotales == 24 &&
                                      entradasBusqueda.front().identificadorAniList == 0 &&
                                      entradasBusqueda.front().identificadorEntradaAniList == 0,
                                  "Añadir desde el catálogo a la lista local sin enlazar una cuenta AniList");
            correcto &= Comprobar(!agregar->isEnabled() && agregar->text() == QStringLiteral("Ya está en tu lista"),
                                  "Impedir añadir de nuevo un anime que ya está en la lista");
            correcto &=
                Comprobar(filtroAnio->findData(2023) > 0 && filtroTemporada->findData(QStringLiteral("FALL")) > 0 &&
                              filtroTipo->findData(QStringLiteral("MOVIE")) > 0 &&
                              filtroEstado->findData(QStringLiteral("RELEASING")) > 0 &&
                              filtroMiLista->findData(1) > 0 && filtroMiLista->findData(2) > 0,
                          "Ofrecer filtros para los datos disponibles del catálogo y la pertenencia a la lista local");

            filtroAnio->setCurrentIndex(filtroAnio->findData(2023));
            correcto &= Comprobar(!tabla->isRowHidden(0) && tabla->isRowHidden(1) && !tabla->isRowHidden(2),
                                  "Filtrar resultados por año de estreno");

            filtroAnio->setCurrentIndex(0);
            filtroTemporada->setCurrentIndex(filtroTemporada->findData(QStringLiteral("WINTER")));
            correcto &= Comprobar(tabla->isRowHidden(0) && !tabla->isRowHidden(1) && tabla->isRowHidden(2),
                                  "Filtrar resultados por temporada");

            filtroTemporada->setCurrentIndex(0);
            filtroTipo->setCurrentIndex(filtroTipo->findData(QStringLiteral("MOVIE")));
            correcto &= Comprobar(tabla->isRowHidden(0) && !tabla->isRowHidden(1) && tabla->isRowHidden(2),
                                  "Filtrar resultados por formato");

            filtroTipo->setCurrentIndex(0);
            filtroEstado->setCurrentIndex(filtroEstado->findData(QStringLiteral("RELEASING")));
            correcto &= Comprobar(tabla->isRowHidden(0) && !tabla->isRowHidden(1) && tabla->isRowHidden(2),
                                  "Filtrar resultados por estado de emisión");

            filtroEstado->setCurrentIndex(0);
            tabla->setCurrentCell(0, 0);
            filtroMiLista->setCurrentIndex(filtroMiLista->findData(1));
            correcto &= Comprobar(!tabla->isRowHidden(0) && tabla->isRowHidden(1) && tabla->isRowHidden(2),
                                  "Mostrar únicamente resultados que ya pertenecen a la lista personal");

            filtroMiLista->setCurrentIndex(filtroMiLista->findData(2));
            correcto &= Comprobar(tabla->isRowHidden(0) && !tabla->isRowHidden(1) && !tabla->isRowHidden(2) &&
                                      tabla->currentRow() == -1 && !agregar->isEnabled(),
                                  "Ocultar resultados ya añadidos y limpiar la selección al ocultar su fila");

            filtroMiLista->setCurrentIndex(0);
            correcto &= Comprobar(!tabla->isRowHidden(0) && !tabla->isRowHidden(1) && !tabla->isRowHidden(2),
                                  "Restablecer el filtro de pertenencia a la lista");
        }
        ventana.close();
    }

    configuracion.Establecer(QStringLiteral("Interfaz/VentanaPrincipal/Pagina"), 99);
    correcto &= Comprobar(configuracion.Sincronizar(&error), "Preparar índice de navegación inválido");
    {
        Aplicacion::VentanaPrincipal ventana(configuracion);
        auto* paginas = ventana.findChild<QStackedWidget*>(QStringLiteral("PaginasPrincipales"));
        correcto &= Comprobar(paginas && paginas->currentIndex() == 0, "Recuperar Inicio ante una página inválida");
        ventana.close();
    }
    return correcto ? 0 : 1;
}
