#include <cstdio>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QPushButton>
#include <QSpinBox>
#include <QStackedWidget>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include "Aplicacion/DialogoConfiguracion.h"
#include "Aplicacion/Localizacion.h"
#include "Aplicacion/Tema.h"
#include "Base/Configuracion.h"

namespace
{
    bool Comprobar(const bool condicion, const char* nombre)
    {
        std::fprintf(condicion ? stdout : stderr, "[%s] %s\n", condicion ? "OK" : "ERROR", nombre);
        return condicion;
    }
}

int main(int argc, char* argv[])
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication aplicacion(argc, argv);
    (void)Aplicacion::Localizacion::Aplicar(QStringLiteral("es"));
    QTemporaryDir temporal;
    if (!temporal.isValid())
        return 1;
    Base::Configuracion configuracion(temporal.filePath(QStringLiteral("configuracion.ini")));
    configuracion.Establecer(QStringLiteral("Multimedia/PerfilesDesactivados"),
                             QStringList{QStringLiteral("Microsoft Edge")});
    QString errorInicial;
    if (!configuracion.Sincronizar(&errorInicial))
        return 1;
    int aplicacionesMonitor = 0;
    Aplicacion::DialogoConfiguracion dialogo(
        configuracion, nullptr, [&aplicacionesMonitor]() { ++aplicacionesMonitor; });
    auto* categorias = dialogo.findChild<QTreeWidget*>(QStringLiteral("CategoriasConfiguracion"));
    auto* paginas = dialogo.findChild<QStackedWidget*>(QStringLiteral("PaginasConfiguracion"));
    auto* opciones = dialogo.findChild<QTableWidget*>(QStringLiteral("OpcionesAvanzadas"));
    bool correcto = true;
    correcto &= Comprobar(categorias && paginas, "Crear navegación y páginas de configuración");
    correcto &= Comprobar(paginas && paginas->count() == 13,
                          "Crear las trece páginas de configuración, incluidos los marcadores pendientes");
    correcto &= Comprobar(dialogo.findChild<QComboBox*>(QStringLiteral("ServicioPredeterminado")) &&
                              dialogo.findChild<QLineEdit*>(QStringLiteral("UsuarioAniList")) &&
                              dialogo.findChild<QLineEdit*>(QStringLiteral("IdentificadorAplicacionAniList")) &&
                              dialogo.findChild<QLabel*>(QStringLiteral("EstadoCuentaAniList")) &&
                              dialogo.findChild<QComboBox*>(QStringLiteral("EsquemaColor")) &&
                              dialogo.findChild<QComboBox*>(QStringLiteral("IdiomaInterfaz")) &&
                              dialogo.findChild<QCheckBox*>(QStringLiteral("OcultarContenidoAdulto")) &&
                              dialogo.findChild<QListWidget*>(QStringLiteral("DirectoriosConfiguracion")) &&
                              dialogo.findChild<QCheckBox*>(QStringLiteral("DeteccionActivada")) &&
                              dialogo.findChild<QSpinBox*>(QStringLiteral("RetrasoActualizacion")) &&
                              dialogo.findChild<QListWidget*>(QStringLiteral("ListaReproductoresConfiguracion")) &&
                              dialogo.findChild<QCheckBox*>(QStringLiteral("DeteccionStreaming")) &&
                              dialogo.findChild<QCheckBox*>(QStringLiteral("CompartirActividad")) && opciones &&
                              dialogo.findChild<QLineEdit*>(QStringLiteral("RutaCache")) &&
                              dialogo.findChild<QSpinBox*>(QStringLiteral("LimiteCache")),
                          "Crear formularios de cuentas, aplicación, biblioteca, detección, compartir y caché");
    auto* autorizar = dialogo.findChild<QPushButton*>(QStringLiteral("AutorizarCuenta"));
    auto* identificador = dialogo.findChild<QLineEdit*>(QStringLiteral("IdentificadorAplicacionAniList"));
    auto* desconectar = dialogo.findChild<QPushButton*>(QStringLiteral("DesconectarCuentaAniList"));
    auto* deteccion = dialogo.findChild<QCheckBox*>(QStringLiteral("DeteccionActivada"));
    auto* intervaloDeteccion = dialogo.findChild<QSpinBox*>(QStringLiteral("IntervaloDeteccion"));
    auto* listaReproductores = dialogo.findChild<QListWidget*>(QStringLiteral("ListaReproductoresConfiguracion"));
    auto* limpiar = dialogo.findChild<QPushButton*>(QStringLiteral("LimpiarCache"));
    auto* esquema = dialogo.findChild<QComboBox*>(QStringLiteral("EsquemaColor"));
    auto* idioma = dialogo.findChild<QComboBox*>(QStringLiteral("IdiomaInterfaz"));
    correcto &= Comprobar(autorizar && !autorizar->isEnabled() && desconectar && !desconectar->isEnabled() &&
                              identificador && deteccion && deteccion->isEnabled() && deteccion->isChecked() &&
                              intervaloDeteccion && intervaloDeteccion->isEnabled() &&
                              intervaloDeteccion->value() == 2 && listaReproductores &&
                              listaReproductores->isEnabled() && listaReproductores->count() == 35 &&
                              limpiar && !limpiar->isEnabled(),
                          "Habilitar detección y configurar los 35 reproductores del catálogo");
    QListWidgetItem* reproductorVlc = nullptr;
    if (listaReproductores)
    {
        for (int indice = 0; indice < listaReproductores->count(); ++indice)
            if (listaReproductores->item(indice)->text() == QStringLiteral("VLC media player"))
                reproductorVlc = listaReproductores->item(indice);
    }
    correcto &= Comprobar(reproductorVlc && reproductorVlc->checkState() == Qt::Checked,
                          "Activar todos los reproductores por defecto");
    if (reproductorVlc)
        reproductorVlc->setCheckState(Qt::Unchecked);

    if (deteccion && intervaloDeteccion)
    {
        deteccion->setChecked(false);
        correcto &=
            Comprobar(!intervaloDeteccion->isEnabled(), "Deshabilitar el intervalo cuando se desactiva la detección");
        deteccion->setChecked(true);
        correcto &= Comprobar(intervaloDeteccion->isEnabled(), "Habilitar el intervalo cuando se activa la detección");
        intervaloDeteccion->setValue(5);
    }
    if (identificador && autorizar)
    {
        identificador->setText(QStringLiteral("no-es-un-id"));
        correcto &= Comprobar(!autorizar->isEnabled(), "Rechazar IDs de aplicación no numéricos");
        identificador->setText(QStringLiteral("98765"));
        correcto &= Comprobar(autorizar->isEnabled(), "Habilitar la autorización con un ID válido");
        if (esquema) esquema->setCurrentIndex(esquema->findData(QStringLiteral("oscuro")));
        if (idioma) idioma->setCurrentIndex(idioma->findData(QStringLiteral("en")));
        if (auto* botones = dialogo.findChild<QDialogButtonBox*>(QStringLiteral("BotonesConfiguracion")))
            botones->button(QDialogButtonBox::Apply)->click();
        correcto &= Comprobar(
            configuracion.Obtener(QStringLiteral("Cuentas/AniList/IdentificadorAplicacion")).toString() ==
                QStringLiteral("98765"),
            "Persistir el ID de aplicación de AniList");
        const QStringList perfilesDesactivados =
            configuracion.Obtener(QStringLiteral("Multimedia/PerfilesDesactivados")).toStringList();
        correcto &= Comprobar(
            perfilesDesactivados.contains(QStringLiteral("VLC media player")) &&
                perfilesDesactivados.contains(QStringLiteral("Microsoft Edge")) &&
                perfilesDesactivados.size() == 2,
            "Persistir el reproductor desactivado sin borrar exclusiones de navegadores");
        correcto &= Comprobar(
            configuracion.Obtener(QStringLiteral("Multimedia/DeteccionActivada"), false).toBool() &&
                configuracion.Obtener(QStringLiteral("Multimedia/IntervaloConsultaSegundos"), 0).toInt() == 5 &&
                aplicacionesMonitor == 1,
            "Persistir y aplicar el intervalo del monitor desde el botón Aplicar");
        correcto &= Comprobar(
            configuracion.Obtener(QStringLiteral("Aplicacion/EsquemaColor")).toString() == QStringLiteral("oscuro") &&
                configuracion.Obtener(QStringLiteral("Aplicacion/Idioma")).toString() == QStringLiteral("en"),
            "Persistir las preferencias de tema e idioma");
        correcto &= Comprobar(Aplicacion::Tema::Nombre() == QStringLiteral("Vesta") &&
                                  Aplicacion::Tema::Esquema() == QStringLiteral("oscuro") &&
                                  qApp->styleSheet().contains(QStringLiteral("rgba(28, 28, 28, 255)")),
                              "Aplicar el tema oscuro Vesta con la paleta de Taiga");
        Aplicacion::Tema::Aplicar(QStringLiteral("claro"));
        correcto &= Comprobar(qApp->styleSheet().contains(QStringLiteral("rgba(255, 255, 255, 255)")) &&
                                  qApp->styleSheet().contains(QStringLiteral("rgba(0, 0, 0, 41)")),
                              "Aplicar la paleta clara exacta de Taiga");
        Aplicacion::Tema::Aplicar(QStringLiteral("oscuro"));
        correcto &= Comprobar(Aplicacion::Localizacion::Idioma() == QStringLiteral("en") &&
                                  Aplicacion::Localizacion::Texto(QStringLiteral("Inicio")) == QStringLiteral("Home") &&
                                  Aplicacion::Localizacion::Texto(QStringLiteral("Claro")) == QStringLiteral("Light") &&
                                  Aplicacion::Localizacion::Texto(QStringLiteral("Sincronización")) ==
                                      QStringLiteral("Synchronization"),
                              "Instalar el idioma inglés y resolver textos traducidos");
        correcto &= Comprobar(
            Aplicacion::Localizacion::Texto(QStringLiteral("Cuentas")) == QStringLiteral("Accounts") &&
                Aplicacion::Localizacion::Texto(QStringLiteral("Tema base:")) == QStringLiteral("Base theme:") &&
                Aplicacion::Localizacion::Texto(QStringLiteral("Claro")) == QStringLiteral("Light") &&
                Aplicacion::Localizacion::Texto(QStringLiteral("Configuración")) == QStringLiteral("Settings") &&
                Aplicacion::Localizacion::Texto(QStringLiteral("Dirección:")) == QStringLiteral("Address:") &&
                Aplicacion::Localizacion::Texto(QStringLiteral("Tema claro, oscuro o el que utilice Windows.")) ==
                    QStringLiteral("Light, dark, or Windows color scheme.") &&
                Aplicacion::Localizacion::Texto(QStringLiteral("Sincronizando...")) == QStringLiteral("Syncing...") &&
                Aplicacion::Localizacion::Texto(QStringLiteral("%1 · %2")) == QStringLiteral("%1 · %2"),
            "Traducir categorías y controles de apariencia");
        correcto &= Comprobar(
            Aplicacion::Localizacion::Texto(QStringLiteral(
                "Registro local de las notificaciones del monitor multimedia: reproductor, contenido o instancia "
                "detectada. Una detección no confirma que el vídeo haya terminado de reproducirse.")) ==
                    QStringLiteral("Local record of media monitor notifications: detected player, content, or "
                                   "instance. A detection does not confirm that the video has finished playing.") &&
                Aplicacion::Localizacion::Texto(QStringLiteral("Exportar")) == QStringLiteral("Export") &&
                Aplicacion::Localizacion::Texto(QStringLiteral("Aplicación")) == QStringLiteral("Application") &&
                Aplicacion::Localizacion::Texto(QStringLiteral("Episodios")) == QStringLiteral("Episodes") &&
                Aplicacion::Localizacion::Texto(QStringLiteral("Animes")) == QStringLiteral("Anime entries") &&
                Aplicacion::Localizacion::Texto(QStringLiteral("Tiempo")) == QStringLiteral("Watch time") &&
                Aplicacion::Localizacion::Texto(QStringLiteral("Espacio reservado para la gestión de descargas.")) ==
                    QStringLiteral("Reserved for download management.") &&
                Aplicacion::Localizacion::Texto(QStringLiteral("Descargas")) == QStringLiteral("Downloads") &&
                Aplicacion::Localizacion::Texto(QStringLiteral("Filtros")) == QStringLiteral("Filters") &&
                Aplicacion::Localizacion::Texto(QStringLiteral("Torrents")) == QStringLiteral("Torrents") &&
                Aplicacion::Localizacion::Texto(QStringLiteral("En mi lista")) == QStringLiteral("In my list") &&
                Aplicacion::Localizacion::Texto(QStringLiteral("Fuera de mi lista")) ==
                    QStringLiteral("Not in my list") &&
                Aplicacion::Localizacion::Texto(QStringLiteral("%1 de %2 resultados para «%3».")) ==
                    QStringLiteral("%1 of %2 results for “%3”.") &&
                Aplicacion::Localizacion::Texto(
                    QStringLiteral("La lista local no contiene información de temporada.")) ==
                    QStringLiteral("Season information is not available in the local list.") &&
                Aplicacion::Localizacion::Texto(QStringLiteral("Exportar lista personal")) ==
                    QStringLiteral("Export personal list") &&
                Aplicacion::Localizacion::Texto(QStringLiteral("Archivos Markdown (*.md)")) ==
                    QStringLiteral("Markdown files (*.md)") &&
                Aplicacion::Localizacion::Texto(QStringLiteral("Archivos XML (*.xml)")) ==
                    QStringLiteral("XML files (*.xml)") &&
                Aplicacion::Localizacion::Texto(QStringLiteral("No se pudo exportar la lista: %1")) ==
                    QStringLiteral("Could not export the list: %1") &&
                Aplicacion::Localizacion::Texto(QStringLiteral("Lista personal exportada correctamente.")) ==
                    QStringLiteral("Personal list exported successfully.") &&
                Aplicacion::Localizacion::Texto(QStringLiteral("Mi lista de anime")) ==
                    QStringLiteral("My anime list") &&
                Aplicacion::Localizacion::Texto(QStringLiteral("Cola y estado de las descargas.")) ==
                    QStringLiteral("Download queue and status.") &&
                Aplicacion::Localizacion::Texto(QStringLiteral("Reglas para localizar contenido compartido.")) ==
                    QStringLiteral("Rules for locating shared content."),
            "Traducir los textos visibles de historial, perfil y Torrents");
        correcto &=
            Comprobar(Aplicacion::Localizacion::Texto(QStringLiteral("Detección desactivada")) ==
                              QStringLiteral("Media detection disabled") &&
                          Aplicacion::Localizacion::Texto(
                              QStringLiteral("Activa la detección en Configuración para buscar contenido.")) ==
                              QStringLiteral("Enable detection in Settings to look for media content.") &&
                          Aplicacion::Localizacion::Texto(QStringLiteral("Monitor detenido")) ==
                              QStringLiteral("Monitor stopped") &&
                          Aplicacion::Localizacion::Texto(QStringLiteral("Desactivada")) == QStringLiteral("Disabled"),
                      "Traducir los estados de activación del monitor multimedia");
        correcto &= Comprobar(Aplicacion::Localizacion::Aplicar(QStringLiteral("es")) &&
                                  Aplicacion::Localizacion::Texto(QStringLiteral("Inicio")) == QStringLiteral("Inicio"),
                              "Restaurar el idioma español");
        if (deteccion && intervaloDeteccion)
        {
            deteccion->setChecked(false);
            if (auto* botones = dialogo.findChild<QDialogButtonBox*>(QStringLiteral("BotonesConfiguracion")))
                botones->button(QDialogButtonBox::Apply)->click();
            correcto &= Comprobar(
                !configuracion.Obtener(QStringLiteral("Multimedia/DeteccionActivada"), true).toBool() &&
                    configuracion.Obtener(QStringLiteral("Multimedia/IntervaloConsultaSegundos"), 0).toInt() == 5 &&
                    aplicacionesMonitor == 2,
                "Persistir la desactivación del monitor y notificar el segundo cambio aplicado");
            correcto &= Comprobar(Aplicacion::Localizacion::Aplicar(QStringLiteral("es")),
                                  "Restaurar el idioma español tras aplicar la desactivación del monitor");
        }
    }
    {
        Aplicacion::DialogoConfiguracion restaurado(configuracion);
        const auto* deteccionRestaurada = restaurado.findChild<QCheckBox*>(QStringLiteral("DeteccionActivada"));
        const auto* intervaloRestaurado = restaurado.findChild<QSpinBox*>(QStringLiteral("IntervaloDeteccion"));
        const auto* listaRestaurada =
            restaurado.findChild<QListWidget*>(QStringLiteral("ListaReproductoresConfiguracion"));
        const auto elementosVlc = listaRestaurada
            ? listaRestaurada->findItems(QStringLiteral("VLC media player"), Qt::MatchExactly)
            : QList<QListWidgetItem*>{};
        correcto &= Comprobar(deteccionRestaurada && !deteccionRestaurada->isChecked() && intervaloRestaurado &&
                                  !intervaloRestaurado->isEnabled() && intervaloRestaurado->value() == 5,
                              "Recuperar la detección desactivada y el intervalo guardado al reabrir configuración");
        correcto &= Comprobar(listaRestaurada && listaRestaurada->isEnabled() && !elementosVlc.isEmpty() &&
                                  elementosVlc.front()->checkState() == Qt::Unchecked,
                              "Restaurar el estado individual de cada reproductor al reabrir configuración");
    }
    correcto &= Comprobar(esquema && esquema->isEnabled() && idioma && idioma->isEnabled(),
                          "Habilitar la selección de tema e idioma de la interfaz");
    correcto &= Comprobar(opciones && opciones->verticalHeader()->isHidden(),
        "Ocultar los encabezados verticales de la tabla de opciones avanzadas");
    auto* ordenLista = dialogo.findChild<QComboBox*>(QStringLiteral("OrdenListaAnime"));
    auto* vistaLista = dialogo.findChild<QComboBox*>(QStringLiteral("VistaListaAnime"));
    auto* mostrarPortadas = dialogo.findChild<QCheckBox*>(QStringLiteral("MostrarPortadasListaAnime"));
    auto* mostrarProgreso = dialogo.findChild<QCheckBox*>(QStringLiteral("MostrarProgresoListaAnime"));
    correcto &=
        Comprobar(ordenLista && !ordenLista->isEnabled() && vistaLista && !vistaLista->isEnabled() && mostrarPortadas &&
                      !mostrarPortadas->isEnabled() && mostrarProgreso && !mostrarProgreso->isEnabled(),
                  "Crear los controles pendientes de presentación de la lista de anime");

    auto* estadoTorrents = dialogo.findChild<QLabel*>(QStringLiteral("EstadoPendienteTorrentsConfiguracion"));
    auto* clienteTorrents = dialogo.findChild<QComboBox*>(QStringLiteral("ClienteBitTorrent"));
    auto* directorioDescargas = dialogo.findChild<QLineEdit*>(QStringLiteral("DirectorioDescargasTorrents"));
    auto* seleccionarCliente = dialogo.findChild<QPushButton*>(QStringLiteral("SeleccionarClienteBitTorrent"));
    correcto &=
        Comprobar(estadoTorrents && clienteTorrents && !clienteTorrents->isEnabled() && directorioDescargas &&
                      !directorioDescargas->isEnabled() && seleccionarCliente && !seleccionarCliente->isEnabled(),
                  "Crear el panel de cliente BitTorrent como placeholder");

    auto* descargasSimultaneas = dialogo.findChild<QSpinBox*>(QStringLiteral("LimiteDescargasSimultaneas"));
    auto* velocidadDescarga = dialogo.findChild<QSpinBox*>(QStringLiteral("LimiteVelocidadDescargaTorrents"));
    auto* velocidadSubida = dialogo.findChild<QSpinBox*>(QStringLiteral("LimiteVelocidadSubidaTorrents"));
    correcto &= Comprobar(descargasSimultaneas && !descargasSimultaneas->isEnabled() && velocidadDescarga &&
                              !velocidadDescarga->isEnabled() && velocidadSubida && !velocidadSubida->isEnabled(),
                          "Crear los límites de transferencia como placeholders");

    auto* incluirTorrents = dialogo.findChild<QLineEdit*>(QStringLiteral("IncluirTorrents"));
    auto* excluirTorrents = dialogo.findChild<QLineEdit*>(QStringLiteral("ExcluirTorrents"));
    auto* semillasTorrents = dialogo.findChild<QSpinBox*>(QStringLiteral("SemillasMinimasTorrents"));
    auto* gruposVerificados = dialogo.findChild<QCheckBox*>(QStringLiteral("PreferirGruposVerificadosTorrents"));
    correcto &= Comprobar(incluirTorrents && !incluirTorrents->isEnabled() && excluirTorrents &&
                              !excluirTorrents->isEnabled() && semillasTorrents && !semillasTorrents->isEnabled() &&
                              gruposVerificados && !gruposVerificados->isEnabled(),
                          "Crear los filtros de búsqueda como placeholders");
    if (categorias)
    {
        const auto buscar = [](QTreeWidget* arbol, const QString& nombre)
        {
            const auto recorrer = [&nombre](auto&& self, QTreeWidgetItem* item) -> QTreeWidgetItem*
            {
                if (item->text(0) == nombre) return item;
                for (int i = 0; i < item->childCount(); ++i)
                    if (auto* resultado = self(self, item->child(i))) return resultado;
                return nullptr;
            };
            for (int i = 0; i < arbol->topLevelItemCount(); ++i)
                if (auto* resultado = recorrer(recorrer, arbol->topLevelItem(i))) return resultado;
            return static_cast<QTreeWidgetItem*>(nullptr);
        };
        correcto &= Comprobar(
            buscar(categorias, QStringLiteral("Cuentas")) &&
            buscar(categorias, QStringLiteral("Aplicación")) &&
            buscar(categorias, QStringLiteral("Biblioteca")) &&
            buscar(categorias, QStringLiteral("Reconocimiento")) &&
            buscar(categorias, QStringLiteral("Reproductores")) &&
            buscar(categorias, QStringLiteral("Streaming")) &&
            buscar(categorias, QStringLiteral("Compartir")) &&
            buscar(categorias, QStringLiteral("Avanzado")) &&
            buscar(categorias, QStringLiteral("Caché")),
            "Reproducir la jerarquía de configuración de Taiga");
        const auto* listaAnime = buscar(categorias, QStringLiteral("Lista de anime"));
        const auto* torrents = buscar(categorias, QStringLiteral("Torrents"));
        const auto* descargas = buscar(categorias, QStringLiteral("Descargas"));
        const auto* filtros = buscar(categorias, QStringLiteral("Filtros"));
        correcto &= Comprobar(listaAnime && !listaAnime->isDisabled() &&
                                  torrents && !torrents->isDisabled() &&
                                  descargas && !descargas->isDisabled() &&
                                  filtros && !filtros->isDisabled(),
                              "Permitir navegar por los apartados con paneles pendientes");
        if (auto* streaming = buscar(categorias, QStringLiteral("Streaming")))
        {
            categorias->setCurrentItem(streaming);
            correcto &= Comprobar(paginas && paginas->currentIndex() == 6,
                "Cambiar la página al seleccionar una subcategoría");
        }
        if (descargas)
        {
            categorias->setCurrentItem(const_cast<QTreeWidgetItem*>(descargas));
            correcto &= Comprobar(paginas && paginas->currentIndex() == 9,
                "Abrir el panel de descargas desde la jerarquía de Torrents");
        }
    }
    return correcto ? 0 : 1;
}
