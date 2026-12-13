#include "VentanaPrincipal.h"
#include "DialogoConfiguracion.h"
#include "Localizacion.h"
#include "Tema.h"
#include "VistaBiblioteca.h"

#include <QAbstractItemView>
#include <QAction>
#include <QActionGroup>
#include <QBuffer>
#include <QCloseEvent>
#include <QComboBox>
#include <QDateTime>
#include <QDebug>
#include <QDesktopServices>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QImage>
#include <QImageReader>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPoint>
#include <QPushButton>
#include <QSaveFile>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QSize>
#include <QSpinBox>
#include <QSplitter>
#include <QStackedWidget>
#include <QStatusBar>
#include <QStyledItemDelegate>
#include <QTabWidget>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QToolBar>
#include <QToolButton>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QUrl>
#include <QVBoxLayout>
#include <QWidget>

#include <algorithm>
#include <utility>

#include "Anime/ExportadorListaAnime.h"
#include "Base/Configuracion.h"

namespace
{
    constexpr auto RolIdentificador = Qt::UserRole;
    constexpr auto RolPagina = Qt::UserRole + 1;
    constexpr auto RolEstado = Qt::UserRole + 2;
    constexpr auto RolSeparador = Qt::UserRole + 3;
    constexpr auto RolHijo = Qt::UserRole + 4;
    constexpr auto RolUltimoHijo = Qt::UserRole + 5;
    constexpr auto RolContador = Qt::UserRole + 6;

    QString T(const QString& texto)
    {
        return Aplicacion::Localizacion::Texto(texto);
    }

    class DelegadoNavegacion final : public QStyledItemDelegate
    {
    public:
        explicit DelegadoNavegacion(QObject* padre)
            : QStyledItemDelegate(padre)
        {
        }

        void paint(QPainter* pintor, const QStyleOptionViewItem& opcion, const QModelIndex& indice) const override
        {
            pintor->save();
            if (indice.data(RolSeparador).toBool())
            {
                const int y = opcion.rect.center().y();
                pintor->setPen(opcion.palette.color(QPalette::Mid));
                pintor->drawLine(opcion.rect.left() + 8, y, opcion.rect.right() - 8, y);
                pintor->restore();
                return;
            }

            QStyledItemDelegate::paint(pintor, opcion, indice);

            if (indice.data(RolHijo).toBool())
            {
                QRect rama = opcion.rect;
                rama.setLeft(8);
                rama.setWidth(16);
                const QPoint centro = rama.center();
                pintor->setPen(opcion.palette.color(QPalette::Mid));
                if (indice.data(RolUltimoHijo).toBool()) pintor->drawLine(QPoint(centro.x(), rama.top()), centro);
                else pintor->drawLine(centro.x(), rama.top(), centro.x(), rama.bottom());
                pintor->drawLine(centro.x(), centro.y(), rama.right(), centro.y());
            }

            const int contador = indice.data(RolContador).toInt();
            if (contador > 0)
            {
                const QString texto = QString::number(contador);
                const QFontMetrics metricas(opcion.font);
                const int ancho = metricas.horizontalAdvance(texto) + 10;
                const QRect insignia(
                    opcion.rect.right() - ancho - 8, opcion.rect.top() + 7, ancho, opcion.rect.height() - 14);
                pintor->setPen(Qt::NoPen);
                pintor->setBrush(opcion.palette.color(QPalette::Mid));
                pintor->drawRoundedRect(insignia, 8, 8);
                pintor->setPen(opcion.palette.color(QPalette::Text));
                pintor->drawText(insignia, Qt::AlignCenter, texto);
            }
            pintor->restore();
        }
    };

    constexpr int RolBusquedaAnio = Qt::UserRole + 2;
    constexpr int RolBusquedaTemporada = Qt::UserRole + 3;
    constexpr int RolBusquedaFormato = Qt::UserRole + 4;
    constexpr int RolBusquedaEstado = Qt::UserRole + 5;
    constexpr int RolBusquedaPuntuacion = Qt::UserRole + 6;

    constexpr auto ClavePagina = "Interfaz/VentanaPrincipal/Pagina";
    constexpr auto ClaveEstado = "Interfaz/VentanaPrincipal/EstadoLista";
    constexpr int Inicio = 0, Busqueda = 1, Lista = 2, Historial = 3, Biblioteca = 4;
    constexpr int Torrents = 5, Perfil = 6, Actividad = 7;

    QString NombreEstado(const int estado)
    {
        switch (estado)
        {
        case 0: return T(QStringLiteral("Viendo"));
        case 1: return T(QStringLiteral("Completado"));
        case 2: return T(QStringLiteral("En espera"));
        case 3: return T(QStringLiteral("Abandonado"));
        case 4: return T(QStringLiteral("Por ver"));
        default: return T(QStringLiteral("Todos los estados"));
        }
    }

    QString NombreFormatoAniList(const QString& formato)
    {
        if (formato == QStringLiteral("TV")) return T(QStringLiteral("Serie"));
        if (formato == QStringLiteral("TV_SHORT")) return T(QStringLiteral("Serie corta"));
        if (formato == QStringLiteral("MOVIE")) return T(QStringLiteral("Película"));
        if (formato == QStringLiteral("SPECIAL")) return T(QStringLiteral("Especial"));
        if (formato == QStringLiteral("OVA")) return QStringLiteral("OVA");
        if (formato == QStringLiteral("ONA")) return QStringLiteral("ONA");
        if (formato == QStringLiteral("MUSIC")) return T(QStringLiteral("Música"));
        return formato.isEmpty() ? QStringLiteral("—") : formato;
    }

    QString NombreTemporadaAniList(const QString& temporada, const int anio)
    {
        QString nombre;
        if (temporada == QStringLiteral("WINTER")) nombre = T(QStringLiteral("Invierno"));
        else if (temporada == QStringLiteral("SPRING")) nombre = T(QStringLiteral("Primavera"));
        else if (temporada == QStringLiteral("SUMMER")) nombre = T(QStringLiteral("Verano"));
        else if (temporada == QStringLiteral("FALL")) nombre = T(QStringLiteral("Otoño"));
        else nombre = temporada;

        if (anio > 0) return nombre.isEmpty() ? QString::number(anio) : QStringLiteral("%1 %2").arg(nombre).arg(anio);
        return nombre.isEmpty() ? QStringLiteral("—") : nombre;
    }

    QString NombreEstadoAniList(const QString& estado)
    {
        if (estado == QStringLiteral("FINISHED")) return T(QStringLiteral("Finalizado"));
        if (estado == QStringLiteral("RELEASING")) return T(QStringLiteral("En emisión"));
        if (estado == QStringLiteral("NOT_YET_RELEASED")) return T(QStringLiteral("Próximamente"));
        if (estado == QStringLiteral("CANCELLED")) return T(QStringLiteral("Cancelado"));
        if (estado == QStringLiteral("HIATUS")) return T(QStringLiteral("En pausa"));
        return estado.isEmpty() ? QStringLiteral("—") : estado;
    }

    bool YaEstaEnLista(const QVector<Anime::EntradaListaAnime>& entradas,
                       const int identificadorAniList,
                       const QString& titulo)
    {
        const QString claveTitulo = titulo.trimmed().normalized(QString::NormalizationForm_C).toCaseFolded();
        for (const Anime::EntradaListaAnime& entrada : entradas)
        {
            if (identificadorAniList > 0 && entrada.identificadorAniList == identificadorAniList) return true;
            if (entrada.titulo.trimmed().normalized(QString::NormalizationForm_C).toCaseFolded() == claveTitulo)
                return true;
        }
        return false;
    }

    QWidget* CrearEncabezado(const QString& titulo, const QString& descripcion, QWidget* padre)
    {
        auto* widget = new QWidget(padre);
        auto* layout = new QVBoxLayout(widget);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(5);
        auto* nombre = new QLabel(T(titulo), widget);
        nombre->setObjectName(QStringLiteral("TituloPagina"));
        auto* detalle = new QLabel(T(descripcion), widget);
        detalle->setObjectName(QStringLiteral("DescripcionPagina"));
        detalle->setWordWrap(true);
        layout->addWidget(nombre);
        layout->addWidget(detalle);
        return widget;
    }

    QGroupBox* CrearPanel(const QString& nombre, QWidget* padre)
    {
        return new QGroupBox(T(nombre), padre);
    }

    QTableWidget* CrearTabla(const QString& nombre, const QStringList& columnas, QWidget* padre)
    {
        auto* tabla = new QTableWidget(0, columnas.size(), padre);
        tabla->setObjectName(nombre);
        tabla->setProperty("themed", true);
        QStringList encabezados;
        encabezados.reserve(columnas.size());
        for (const QString& columna : columnas) encabezados.append(T(columna));
        tabla->setHorizontalHeaderLabels(encabezados);
        tabla->setEditTriggers(QAbstractItemView::NoEditTriggers);
        tabla->setSelectionBehavior(QAbstractItemView::SelectRows);
        tabla->setSelectionMode(QAbstractItemView::SingleSelection);
        tabla->setAlternatingRowColors(true);
        tabla->setShowGrid(false);
        tabla->verticalHeader()->hide();
        tabla->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        tabla->setMinimumHeight(260);
        return tabla;
    }

    QComboBox* CrearFiltro(const QString& nombre, const QString& texto, QWidget* padre)
    {
        auto* combo = new QComboBox(padre);
        combo->setObjectName(nombre);
        combo->setMinimumWidth(112);
        combo->addItem(T(texto));
        return combo;
    }

    bool EditarEntradaListaAnime(QWidget* padre, Anime::EntradaListaAnime& entrada, const bool nueva)
    {
        QDialog dialog(padre);
        dialog.setObjectName(QStringLiteral("DialogoEntradaListaAnime"));
        dialog.setWindowTitle(nueva ? T(QStringLiteral("Añadir anime")) : T(QStringLiteral("Editar anime")));
        dialog.setMinimumWidth(440);

        auto* disposicion = new QVBoxLayout(&dialog);
        auto* formulario = new QFormLayout;
        auto* titulo = new QLineEdit(entrada.titulo, &dialog);
        titulo->setObjectName(QStringLiteral("TituloAnimeLista"));
        titulo->setPlaceholderText(T(QStringLiteral("Título del anime")));

        auto* episodiosVistos = new QSpinBox(&dialog);
        episodiosVistos->setObjectName(QStringLiteral("EpisodiosVistosAnimeLista"));
        episodiosVistos->setRange(0, 100000);
        episodiosVistos->setValue(entrada.episodiosVistos);

        auto* episodiosTotales = new QSpinBox(&dialog);
        episodiosTotales->setObjectName(QStringLiteral("EpisodiosTotalesAnimeLista"));
        episodiosTotales->setRange(0, 100000);
        episodiosTotales->setSpecialValueText(T(QStringLiteral("Desconocido")));
        episodiosTotales->setValue(entrada.episodiosTotales);

        auto* estado = new QComboBox(&dialog);
        estado->setObjectName(QStringLiteral("EstadoAnimeLista"));
        estado->addItem(T(QStringLiteral("Viendo")), static_cast<int>(Anime::EstadoListaAnime::Viendo));
        estado->addItem(T(QStringLiteral("Completado")), static_cast<int>(Anime::EstadoListaAnime::Completado));
        estado->addItem(T(QStringLiteral("En espera")), static_cast<int>(Anime::EstadoListaAnime::EnEspera));
        estado->addItem(T(QStringLiteral("Abandonado")), static_cast<int>(Anime::EstadoListaAnime::Abandonado));
        estado->addItem(T(QStringLiteral("Por ver")), static_cast<int>(Anime::EstadoListaAnime::PorVer));
        const int indiceEstado = estado->findData(static_cast<int>(entrada.estado));
        estado->setCurrentIndex(indiceEstado >= 0 ? indiceEstado : 4);

        auto* puntuacion = new QComboBox(&dialog);
        puntuacion->setObjectName(QStringLiteral("PuntuacionAnimeLista"));
        puntuacion->addItem(T(QStringLiteral("Sin puntuación")), -1);
        for (int valor = 0; valor <= 10; ++valor)
            puntuacion->addItem(QString::number(valor), valor);
        const int indicePuntuacion = puntuacion->findData(entrada.puntuacion);
        puntuacion->setCurrentIndex(indicePuntuacion >= 0 ? indicePuntuacion : 0);

        formulario->addRow(T(QStringLiteral("Título:")), titulo);
        formulario->addRow(T(QStringLiteral("Episodios vistos:")), episodiosVistos);
        formulario->addRow(T(QStringLiteral("Total de episodios:")), episodiosTotales);
        formulario->addRow(T(QStringLiteral("Estado:")), estado);
        formulario->addRow(T(QStringLiteral("Puntuación:")), puntuacion);
        disposicion->addLayout(formulario);

        auto* botones = new QDialogButtonBox(
            QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog
        );
        botones->setObjectName(QStringLiteral("BotonesEntradaListaAnime"));
        disposicion->addWidget(botones);

        QObject::connect(botones, &QDialogButtonBox::accepted, &dialog, [&]()
        {
            if (titulo->text().trimmed().isEmpty())
            {
                QMessageBox::warning(
                    &dialog, T(QStringLiteral("Título no válido")), T(QStringLiteral("Escribe el título del anime.")));
                titulo->setFocus();
                return;
            }
            if (episodiosTotales->value() > 0 &&
                episodiosVistos->value() > episodiosTotales->value())
            {
                QMessageBox::warning(&dialog,
                                     T(QStringLiteral("Progreso no válido")),
                                     T(QStringLiteral("Los episodios vistos no pueden superar el total conocido.")));
                episodiosVistos->setFocus();
                return;
            }

            entrada.titulo = titulo->text().trimmed();
            entrada.episodiosVistos = episodiosVistos->value();
            entrada.episodiosTotales = episodiosTotales->value();
            entrada.estado = static_cast<Anime::EstadoListaAnime>(estado->currentData().toInt());
            entrada.puntuacion = puntuacion->currentData().toInt();
            dialog.accept();
        });
        QObject::connect(botones, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
        return dialog.exec() == QDialog::Accepted;
    }

    QToolButton* CrearBotonMenu(const QString& texto, const QString& nombre,
        const QStringList& opciones, QWidget* padre)
    {
        auto* boton = new QToolButton(padre);
        boton->setObjectName(nombre);
        boton->setText(T(texto));
        boton->setToolButtonStyle(Qt::ToolButtonTextOnly);
        boton->setPopupMode(QToolButton::InstantPopup);
        boton->setMinimumHeight(34);
        boton->setCursor(Qt::PointingHandCursor);
        auto* menu = new QMenu(boton);
        menu->setObjectName(nombre + QStringLiteral("Menu"));
        for (const QString& opcion : opciones)
        {
            auto* accion = menu->addAction(T(opcion));
            accion->setEnabled(false);
        }
        boton->setMenu(menu);
        return boton;
    }

    QFrame* CrearTarjeta(const QString& titulo, QLabel*& valor, const QString& detalle, QWidget* padre)
    {
        auto* tarjeta = new QFrame(padre);
        tarjeta->setObjectName(QStringLiteral("TarjetaIndicador"));
        auto* layout = new QVBoxLayout(tarjeta);
        layout->setContentsMargins(16, 13, 16, 13);
        auto* cabecera = new QLabel(T(titulo).toUpper(), tarjeta);
        cabecera->setObjectName(QStringLiteral("EtiquetaIndicador"));
        valor = new QLabel(QStringLiteral("0"), tarjeta);
        valor->setObjectName(QStringLiteral("ValorIndicador"));
        auto* pie = new QLabel(T(detalle), tarjeta);
        pie->setObjectName(QStringLiteral("DetalleIndicador"));
        layout->addWidget(cabecera);
        layout->addWidget(valor);
        layout->addWidget(pie);
        return tarjeta;
    }

    QPixmap CrearAvatarCircular(const QImage& imagen, const QSize& tamano)
    {
        const QPixmap ampliada =
            QPixmap::fromImage(imagen).scaled(tamano, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
        QPixmap resultado(tamano);
        resultado.fill(Qt::transparent);

        QPainter pintor(&resultado);
        pintor.setRenderHint(QPainter::Antialiasing);
        QPainterPath mascara;
        mascara.addEllipse(QRectF(0, 0, tamano.width(), tamano.height()));
        pintor.setClipPath(mascara);

        const int x = (ampliada.width() - tamano.width()) / 2;
        const int y = (ampliada.height() - tamano.height()) / 2;
        const QRect origen(x, y, tamano.width(), tamano.height());
        pintor.drawPixmap(QRect(QPoint(0, 0), tamano), ampliada, origen);
        return resultado;
    }

}

namespace Aplicacion
{
    VentanaPrincipal::VentanaPrincipal(Base::Configuracion& configuracion, QWidget* padre)
        : QMainWindow(padre), configuracion_(configuracion), clienteAniList_(configuracion), monitor_(), historial_(configuracion), listaAnime_(configuracion)
    {
        _redAvatarPerfil_ = new QNetworkAccessManager(this);
        setWindowTitle(QStringLiteral("Vesta"));
        setMinimumSize(1040, 660);
        resize(1360, 860);

        const QByteArray geometria = configuracion_.Obtener(
            QStringLiteral("Interfaz/VentanaPrincipal/Geometria")).toByteArray();
        if (!geometria.isEmpty() && !restoreGeometry(geometria))
            qWarning() << "No se pudo restaurar la geometría de la ventana principal.";

        menuBar()->hide();

        auto* barraHerramientas = new QToolBar(this);
        barraHerramientas->setObjectName(QStringLiteral("toolbar"));
        barraHerramientas->setMovable(false);
        barraHerramientas->setFloatable(false);
        barraHerramientas->setAllowedAreas(Qt::TopToolBarArea);
        barraHerramientas->setIconSize(QSize(24, 24));
        barraHerramientas->setToolButtonStyle(Qt::ToolButtonIconOnly);
        addToolBar(Qt::TopToolBarArea, barraHerramientas);

        auto* raiz = new QWidget(this);
        raiz->setObjectName(QStringLiteral("centralWidget"));
        auto* layoutRaiz = new QVBoxLayout(raiz);
        layoutRaiz->setContentsMargins(0, 0, 0, 0);
        layoutRaiz->setSpacing(0);

        auto* divisor = new QSplitter(Qt::Horizontal, raiz);
        divisor->setObjectName(QStringLiteral("splitter"));
        divisor->setHandleWidth(1);
        divisor->setChildrenCollapsible(false);

        navegacion_ = new QTreeWidget(divisor);
        navegacion_->setObjectName(QStringLiteral("NavegacionPrincipal"));
        navegacion_->setProperty("themed", true);
        navegacion_->setFixedWidth(200);
        navegacion_->setHeaderHidden(true);
        navegacion_->setIndentation(0);
        navegacion_->setRootIsDecorated(false);
        navegacion_->setFrameShape(QFrame::NoFrame);
        navegacion_->setUniformRowHeights(true);
        navegacion_->setExpandsOnDoubleClick(false);
        navegacion_->setIconSize(QSize(20, 20));
        navegacion_->setItemDelegate(new DelegadoNavegacion(navegacion_));

        const auto agregarSeparadorNavegacion = [this]()
        {
            auto* separador = new QTreeWidgetItem(navegacion_);
            separador->setDisabled(true);
            separador->setFlags(separador->flags() & ~Qt::ItemIsSelectable);
            separador->setSizeHint(0, QSize(0, 16));
            separador->setData(0, RolSeparador, true);
        };

        AgregarNavegacion(QStringLiteral("Inicio"), QStringLiteral("NavegacionInicio"), Inicio);
        AgregarNavegacion(QStringLiteral("Buscar"), QStringLiteral("NavegacionBusqueda"), Busqueda);
        agregarSeparadorNavegacion();
        AgregarNavegacion(QStringLiteral("Lista de anime"), QStringLiteral("NavegacionListaAnime"), Lista);
        auto* lista = navegacion_->topLevelItem(navegacion_->topLevelItemCount() - 1);
        lista->setExpanded(true);
        AgregarNavegacion(QStringLiteral("Viendo"), QStringLiteral("NavegacionListaViendo"), Lista, lista, 0);
        AgregarNavegacion(QStringLiteral("Completado"), QStringLiteral("NavegacionListaCompletado"), Lista, lista, 1);
        AgregarNavegacion(QStringLiteral("En espera"), QStringLiteral("NavegacionListaEnEspera"), Lista, lista, 2);
        AgregarNavegacion(QStringLiteral("Abandonado"), QStringLiteral("NavegacionListaAbandonado"), Lista, lista, 3);
        AgregarNavegacion(QStringLiteral("Por ver"), QStringLiteral("NavegacionListaPorVer"), Lista, lista, 4);
        AgregarNavegacion(QStringLiteral("Historial"), QStringLiteral("NavegacionHistorial"), Historial);
        agregarSeparadorNavegacion();
        AgregarNavegacion(QStringLiteral("Biblioteca"), QStringLiteral("NavegacionBiblioteca"), Biblioteca);
        AgregarNavegacion(QStringLiteral("Torrents"), QStringLiteral("NavegacionTorrents"), Torrents);
        AgregarNavegacion(QStringLiteral("Perfil"), QStringLiteral("NavegacionPerfil"), Perfil);
        agregarSeparadorNavegacion();
        AgregarNavegacion(QStringLiteral("Monitor multimedia"), QStringLiteral("NavegacionActividad"), Actividad);

        auto* zona = new QWidget(divisor);
        auto* layoutZona = new QVBoxLayout(zona);
        layoutZona->setContentsMargins(0, 0, 0, 0);
        layoutZona->setSpacing(0);

        auto* menuAplicacion = new QMenu(barraHerramientas);
        menuAplicacion->setObjectName(QStringLiteral("MenuAplicacion"));
        auto* menuArchivo = menuAplicacion->addMenu(T(QStringLiteral("Archivo")));
        menuArchivo->setObjectName(QStringLiteral("MenuArchivo"));
        auto* accionAgregarCarpeta = menuArchivo->addAction(T(QStringLiteral("Añadir carpeta...")));
        accionAgregarCarpeta->setObjectName(QStringLiteral("AccionAgregarCarpeta"));
        accionAgregarCarpeta->setIcon(Tema::Icono(QStringLiteral("create_new_folder")));
        auto* accionSalir = menuArchivo->addAction(T(QStringLiteral("Salir")));
        accionSalir->setObjectName(QStringLiteral("AccionSalir"));

        auto* menuNavegacion = menuAplicacion->addMenu(T(QStringLiteral("Navegación")));
        menuNavegacion->setObjectName(QStringLiteral("MenuNavegacion"));
        const auto agregarAccionNavegacion = [menuNavegacion](const QString& texto, const QString& nombre)
        {
            auto* accion = menuNavegacion->addAction(T(texto));
            accion->setObjectName(nombre);
            return accion;
        };
        auto* accionInicio = agregarAccionNavegacion(QStringLiteral("Inicio"), QStringLiteral("AccionInicio"));
        auto* accionBusqueda = agregarAccionNavegacion(QStringLiteral("Buscar anime"), QStringLiteral("AccionBuscar"));
        auto* menuLista = menuNavegacion->addMenu(T(QStringLiteral("Lista de anime")));
        menuLista->setObjectName(QStringLiteral("MenuListaAnime"));
        const QStringList nombresEstados{T(QStringLiteral("Viendo")),
                                         T(QStringLiteral("Completado")),
                                         T(QStringLiteral("En espera")),
                                         T(QStringLiteral("Abandonado")),
                                         T(QStringLiteral("Por ver"))};
        for (int indice = 0; indice < nombresEstados.size(); ++indice)
        {
            auto* accion = menuLista->addAction(nombresEstados.at(indice));
            accion->setObjectName(QStringLiteral("AccionLista%1").arg(indice));
            connect(accion, &QAction::triggered, this, [this, indice]() { CambiarPagina(Lista, indice); });
        }
        auto* accionHistorial = agregarAccionNavegacion(QStringLiteral("Historial"), QStringLiteral("AccionHistorial"));
        auto* accionBiblioteca =
            agregarAccionNavegacion(QStringLiteral("Biblioteca"), QStringLiteral("AccionBiblioteca"));
        auto* accionMonitor =
            agregarAccionNavegacion(QStringLiteral("Monitor multimedia"), QStringLiteral("AccionMonitor"));

        auto* menuHerramientas = menuAplicacion->addMenu(T(QStringLiteral("Herramientas")));
        menuHerramientas->setObjectName(QStringLiteral("MenuHerramientas"));
        accionSincronizarAniList_ = menuHerramientas->addAction(T(QStringLiteral("Sincronizar")));
        accionSincronizarAniList_->setObjectName(QStringLiteral("AccionSincronizarMenu"));
        accionSincronizarAniList_->setIcon(Tema::Icono(QStringLiteral("sync")));
        accionSincronizarAniList_->setEnabled(false);
        _accionPerfilMenu_ = menuHerramientas->addAction(T(QStringLiteral("Perfil")));
        _accionPerfilMenu_->setObjectName(QStringLiteral("AccionPerfilMenu"));
        _accionPerfilMenu_->setIcon(Tema::Icono(QStringLiteral("account_circle")));
        _accionPerfilMenu_->setEnabled(false);
        auto* accionConfiguracionMenu = menuHerramientas->addAction(T(QStringLiteral("Configuración...")));
        accionConfiguracionMenu->setObjectName(QStringLiteral("AccionConfiguracionMenu"));
        accionConfiguracionMenu->setIcon(Tema::Icono(QStringLiteral("settings")));

        auto* menuAyuda = menuAplicacion->addMenu(T(QStringLiteral("Ayuda")));
        menuAyuda->setObjectName(QStringLiteral("MenuAyuda"));
        auto* accionAcercaDe = menuAyuda->addAction(T(QStringLiteral("Acerca de Vesta")));
        accionAcercaDe->setObjectName(QStringLiteral("AccionAcercaDe"));

        auto* botonMenu = new QToolButton(barraHerramientas);
        botonMenu->setObjectName(QStringLiteral("MenuPrincipal"));
        botonMenu->setIcon(Tema::Icono(QStringLiteral("menu")));
        botonMenu->setToolTip(T(QStringLiteral("Menú de Vesta")));
        botonMenu->setFixedSize(32, 32);
        botonMenu->setPopupMode(QToolButton::InstantPopup);
        botonMenu->setMenu(menuAplicacion);
        barraHerramientas->addWidget(botonMenu);

        botonAtras_ = new QPushButton(barraHerramientas);
        botonAtras_->setObjectName(QStringLiteral("NavegarAtras"));
        botonAtras_->setIcon(Tema::Icono(QStringLiteral("arrow_back")));
        botonAtras_->setToolTip(T(QStringLiteral("Atrás")));
        botonAtras_->setFixedSize(32, 32);
        botonAtras_->setFlat(true);
        botonAdelante_ = new QPushButton(barraHerramientas);
        botonAdelante_->setObjectName(QStringLiteral("NavegarAdelante"));
        botonAdelante_->setIcon(Tema::Icono(QStringLiteral("arrow_forward")));
        botonAdelante_->setToolTip(T(QStringLiteral("Adelante")));
        botonAdelante_->setFixedSize(32, 32);
        botonAdelante_->setFlat(true);
        barraHerramientas->addWidget(botonAtras_);
        barraHerramientas->addWidget(botonAdelante_);

        busquedaGlobal_ = new QLineEdit(barraHerramientas);
        busquedaGlobal_->setObjectName(QStringLiteral("BusquedaGlobal"));
        busquedaGlobal_->setPlaceholderText(T(QStringLiteral("Buscar anime...")));
        busquedaGlobal_->setClearButtonEnabled(true);
        busquedaGlobal_->setMaximumWidth(460);
        barraHerramientas->addWidget(busquedaGlobal_);

        auto* expansor = new QWidget(barraHerramientas);
        expansor->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        barraHerramientas->addWidget(expansor);

        botonSincronizarAniList_ = new QPushButton(T(QStringLiteral("Sincronizar")), barraHerramientas);
        botonSincronizarAniList_->setObjectName(QStringLiteral("SincronizarCuenta"));
        botonSincronizarAniList_->setIcon(Tema::Icono(QStringLiteral("sync")));
        botonSincronizarAniList_->setEnabled(false);
        botonSincronizarAniList_->setToolTip(T(QStringLiteral("Conecta una cuenta de AniList para sincronizar.")));
        botonSincronizarAniList_->setFlat(true);
        barraHerramientas->addWidget(botonSincronizarAniList_);

        auto* ajustes = new QPushButton(barraHerramientas);
        ajustes->setObjectName(QStringLiteral("AbrirConfiguracion"));
        ajustes->setIcon(Tema::Icono(QStringLiteral("settings")));
        ajustes->setToolTip(T(QStringLiteral("Configuración")));
        ajustes->setAccessibleName(T(QStringLiteral("Configuración")));
        ajustes->setFixedSize(32, 32);
        ajustes->setFlat(true);
        barraHerramientas->addWidget(ajustes);

        _botonPerfil_ = new QPushButton(barraHerramientas);
        _botonPerfil_->setObjectName(QStringLiteral("AbrirPerfil"));
        _botonPerfil_->setIcon(Tema::Icono(QStringLiteral("account_circle")));
        _botonPerfil_->setToolTip(T(QStringLiteral("Perfil")));
        _botonPerfil_->setAccessibleName(T(QStringLiteral("Perfil")));
        _botonPerfil_->setFixedSize(32, 32);
        _botonPerfil_->setFlat(true);
        _botonPerfil_->setEnabled(false);
        barraHerramientas->addWidget(_botonPerfil_);

        paginas_ = new QStackedWidget(zona);
        paginas_->setObjectName(QStringLiteral("PaginasPrincipales"));
        paginas_->addWidget(CrearPaginaInicio());
        paginas_->addWidget(CrearPaginaBusqueda());
        paginas_->addWidget(CrearPaginaLista());
        paginas_->addWidget(CrearPaginaHistorial());
        paginas_->addWidget(CrearPaginaBiblioteca());
        paginas_->addWidget(CrearPaginaTorrents());
        paginas_->addWidget(CrearPaginaPerfil());
        paginas_->addWidget(CrearPaginaActividad());
        layoutZona->addWidget(paginas_, 1);

        auto* reproduccion = new QFrame(raiz);
        reproduccion->setObjectName(QStringLiteral("PanelReproduccionActual"));
        reproduccion->setProperty("themed", true);
        auto* layoutReproduccion = new QHBoxLayout(reproduccion);
        layoutReproduccion->setContentsMargins(20, 8, 20, 8);
        layoutReproduccion->setSpacing(12);
        auto* poster = new QLabel(QStringLiteral("▶"), reproduccion);
        poster->setObjectName(QStringLiteral("PosterReproduccionActual"));
        poster->setAlignment(Qt::AlignCenter);
        poster->setFixedSize(48, 62);
        auto* detallesReproduccion = new QVBoxLayout;
        detallesReproduccion->setContentsMargins(0, 0, 0, 0);
        detallesReproduccion->setSpacing(3);
        auto* rotulo = new QLabel(T(QStringLiteral("REPRODUCCIÓN ACTUAL")), reproduccion);
        rotulo->setObjectName(QStringLiteral("RotuloReproduccion"));
        etiquetaEstadoReproduccion_ = new QLabel(T(QStringLiteral("En espera")), reproduccion);
        etiquetaEstadoReproduccion_->setObjectName(QStringLiteral("EstadoReproduccionActual"));
        etiquetaContenidoReproduccion_ =
            new QLabel(T(QStringLiteral("No se ha detectado ningún contenido.")), reproduccion);
        etiquetaContenidoReproduccion_->setObjectName(QStringLiteral("ContenidoReproduccionActual"));
        detallesReproduccion->addWidget(rotulo);
        detallesReproduccion->addWidget(etiquetaContenidoReproduccion_);
        detallesReproduccion->addWidget(etiquetaEstadoReproduccion_);
        auto* abrirMonitorReproduccion = new QPushButton(T(QStringLiteral("Ver monitor")), reproduccion);
        abrirMonitorReproduccion->setObjectName(QStringLiteral("AbrirMonitorReproduccion"));
        layoutReproduccion->addWidget(poster);
        layoutReproduccion->addLayout(detallesReproduccion, 1);
        layoutReproduccion->addWidget(abrirMonitorReproduccion);
        connect(abrirMonitorReproduccion, &QPushButton::clicked, this,
            [this]() { CambiarPagina(Actividad); });

        divisor->addWidget(navegacion_);
        divisor->addWidget(zona);
        divisor->setStretchFactor(1, 1);
        divisor->setSizes({200, 1160});
        layoutRaiz->addWidget(divisor, 1);
        layoutRaiz->addWidget(reproduccion);
        setCentralWidget(raiz);

        statusBar()->setObjectName(QStringLiteral("statusbar"));
        statusBar()->setSizeGripEnabled(false);

        if (auto* boton = findChild<QToolButton*>(QStringLiteral("ExportarHistorial"));
            boton && boton->menu() && !boton->menu()->actions().isEmpty())
        {
            accionExportarHistorial_ = boton->menu()->actions().front();
            accionExportarHistorial_->setObjectName(QStringLiteral("AccionExportarHistorial"));
            accionExportarHistorial_->setEnabled(true);
        }
        if (auto* boton = findChild<QToolButton*>(QStringLiteral("MasHistorial"));
            boton && boton->menu() && boton->menu()->actions().size() >= 3)
        {
            accionLimpiarHistorial_ = boton->menu()->actions().at(0);
            accionLimpiarHistorial_->setObjectName(QStringLiteral("AccionLimpiarHistorial"));
            accionEliminarEntradaHistorial_ = boton->menu()->actions().at(1);
            accionEliminarEntradaHistorial_->setObjectName(QStringLiteral("AccionEliminarEntradaHistorial"));
            accionDetallesHistorial_ = boton->menu()->actions().at(2);
            accionDetallesHistorial_->setObjectName(QStringLiteral("AccionDetallesHistorial"));
        }

        connect(navegacion_, &QTreeWidget::currentItemChanged, this,
            [this](QTreeWidgetItem* actual, QTreeWidgetItem*)
            {
                if (sincronizandoNavegacion_ || !actual) return;
                const int pagina = actual->data(0, RolPagina).toInt();
                if (pagina >= 0)
                    CambiarPagina(pagina, actual->data(0, RolEstado).toInt());
            });
        connect(botonAtras_, &QPushButton::clicked, this, &VentanaPrincipal::IrAtras);
        connect(botonAdelante_, &QPushButton::clicked, this, &VentanaPrincipal::IrAdelante);
        connect(busquedaGlobal_, &QLineEdit::returnPressed, this, &VentanaPrincipal::BuscarAnimeAniList);
        connect(ajustes,
                &QPushButton::clicked,
                this,
                [this]()
                {
                    DialogoConfiguracion dialogo(configuracion_, this, [this]() { AplicarConfiguracionMonitor(); });
                    dialogo.exec();
                    ActualizarEstadoSincronizacion();
                });
        connect(botonSincronizarAniList_, &QPushButton::clicked,
            this, &VentanaPrincipal::SincronizarListaAniList);
        connect(accionSincronizarAniList_, &QAction::triggered,
            this, &VentanaPrincipal::SincronizarListaAniList);
        connect(&clienteAniList_, &Anime::ClienteAniList::ListaDescargada, this,
            [this](const bool correcta, const QVector<Anime::EntradaListaAnime>& entradas, const QString& error)
            {
                sincronizandoAniList_ = false;
                ActualizarEstadoSincronizacion();
                if (!correcta)
                {
                    statusBar()->showMessage(T(QStringLiteral("No se pudo sincronizar AniList.")));
                    QMessageBox::warning(this, T(QStringLiteral("Sincronizar AniList")), error);
                    return;
                }

                int agregadas = 0;
                int actualizadas = 0;
                int eliminadas = 0;
                QString errorImportacion;
                if (!listaAnime_.SincronizarAniList(
                    entradas, &agregadas, &actualizadas, &eliminadas, &errorImportacion))
                {
                    statusBar()->showMessage(T(QStringLiteral("La lista recibida no se pudo aplicar.")));
                    QMessageBox::warning(this, T(QStringLiteral("Sincronizar AniList")), errorImportacion);
                    return;
                }

                ActualizarTablaListaAnime();
                statusBar()->showMessage(
                    QStringLiteral("AniList sincronizado: %1 añadidos, %2 actualizados y %3 retirados. "
                        "Las entradas exclusivamente locales se han conservado.")
                        .arg(agregadas).arg(actualizadas).arg(eliminadas),
                    10000);
            });
        connect(&clienteAniList_, &Anime::ClienteAniList::EntradaGuardada,
            this, &VentanaPrincipal::CompletarGuardadoAniList);
        connect(&clienteAniList_, &Anime::ClienteAniList::EntradaEliminada,
            this, &VentanaPrincipal::CompletarEliminacionAniList);
        connect(&clienteAniList_,
                &Anime::ClienteAniList::BusquedaTerminada,
                this,
                &VentanaPrincipal::CompletarBusquedaAniList);
        connect(&clienteAniList_,
                &Anime::ClienteAniList::PerfilDescargado,
                this,
                &VentanaPrincipal::CompletarPerfilAniList);
        connect(accionInicio, &QAction::triggered, this, [this]() { CambiarPagina(Inicio); });
        connect(accionBusqueda, &QAction::triggered, this, [this]()
        {
            CambiarPagina(Busqueda);
            busquedaGlobal_->setFocus();
        });
        connect(accionHistorial, &QAction::triggered, this, [this]() { CambiarPagina(Historial); });
        connect(accionBiblioteca, &QAction::triggered, this, [this]() { CambiarPagina(Biblioteca); });
        connect(accionMonitor, &QAction::triggered, this, [this]() { CambiarPagina(Actividad); });
        connect(accionAgregarCarpeta,
                &QAction::triggered,
                this,
                [this]()
                {
                    const QString directorio =
                        QFileDialog::getExistingDirectory(this,
                                                          T(QStringLiteral("Añadir carpeta a la biblioteca")),
                                                          QString{},
                                                          QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);
                    if (directorio.isEmpty()) return;
                    QString error;
                    if (vistaBiblioteca_->AgregarDirectorio(directorio, &error))
                    {
                        CambiarPagina(Biblioteca);
                        statusBar()->showMessage(T(QStringLiteral("Carpeta añadida a la biblioteca.")));
                    }
                    else QMessageBox::warning(this, T(QStringLiteral("Biblioteca")), error);
                });
        connect(accionSalir, &QAction::triggered, this, &QWidget::close);
        connect(accionConfiguracionMenu,
                &QAction::triggered,
                this,
                [this]()
                {
                    DialogoConfiguracion dialogo(configuracion_, this, [this]() { AplicarConfiguracionMonitor(); });
                    dialogo.exec();
                    ActualizarEstadoSincronizacion();
                });
        connect(_accionPerfilMenu_, &QAction::triggered, this, [this]() { CambiarPagina(Perfil); });
        connect(_botonPerfil_, &QPushButton::clicked, this, [this]() { CambiarPagina(Perfil); });
        connect(accionAcercaDe,
                &QAction::triggered,
                this,
                [this]()
                {
                    QMessageBox::about(this,
                                       T(QStringLiteral("Acerca de Vesta")),
                                       QStringLiteral("<h2>Vesta 0.1.0</h2><p>Gestor multimedia para organizar tu "
                                                      "colección de anime.</p><p>Interfaz en desarrollo.</p>"));
                });
        if (accionExportarHistorial_)
            connect(accionExportarHistorial_, &QAction::triggered, this, &VentanaPrincipal::ExportarHistorial);
        if (accionLimpiarHistorial_)
            connect(accionLimpiarHistorial_, &QAction::triggered, this, &VentanaPrincipal::LimpiarHistorial);
        if (accionEliminarEntradaHistorial_)
            connect(accionEliminarEntradaHistorial_,
                    &QAction::triggered,
                    this,
                    &VentanaPrincipal::EliminarEntradaHistorial);
        if (accionDetallesHistorial_)
            connect(accionDetallesHistorial_, &QAction::triggered, this, &VentanaPrincipal::MostrarDetallesHistorial);
        auto* accionBuscarAtajo = new QAction(this);
        accionBuscarAtajo->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_F));
        addAction(accionBuscarAtajo);
        connect(accionBuscarAtajo, &QAction::triggered, this, [this]()
        {
            CambiarPagina(Busqueda);
            busquedaGlobal_->setFocus();
        });
        auto* accionAtrasAtajo = new QAction(this);
        accionAtrasAtajo->setShortcut(QKeySequence(Qt::ALT | Qt::Key_Left));
        addAction(accionAtrasAtajo);
        connect(accionAtrasAtajo, &QAction::triggered, this, &VentanaPrincipal::IrAtras);
        auto* accionAdelanteAtajo = new QAction(this);
        accionAdelanteAtajo->setShortcut(QKeySequence(Qt::ALT | Qt::Key_Right));
        addAction(accionAdelanteAtajo);
        connect(accionAdelanteAtajo, &QAction::triggered, this, &VentanaPrincipal::IrAdelante);

        const int paginaGuardada = configuracion_.Obtener(QString::fromLatin1(ClavePagina), Inicio).toInt();
        const int estadoGuardado = configuracion_.Obtener(QString::fromLatin1(ClaveEstado), -1).toInt();
        CambiarPagina(paginaGuardada, estadoGuardado, false);

        connect(vistaBiblioteca_, &VistaBiblioteca::DirectoriosActualizados, this,
            [this](const QStringList& directorios)
            {
                cantidadVideosBiblioteca_ = -1;
                ActualizarResumenBiblioteca(directorios);
            });
        connect(vistaBiblioteca_, &VistaBiblioteca::IndexacionTerminada, this,
            [this](const int cantidad)
            {
                cantidadVideosBiblioteca_ = cantidad;
                ActualizarResumenBiblioteca(vistaBiblioteca_->Directorios());
            });
        if (!vistaBiblioteca_->EstaIndexando())
            cantidadVideosBiblioteca_ = vistaBiblioteca_->CantidadArchivos();
        ActualizarResumenBiblioteca(vistaBiblioteca_->Directorios());

        connect(&monitor_, &Multimedia::MonitorMultimedia::InstanciaActualizada, this,
            &VentanaPrincipal::ActualizarInstancia);
        connect(&monitor_, &Multimedia::MonitorMultimedia::SinInstanciasDetectadas, this,
            &VentanaPrincipal::ActualizarSinInstancias);
        connect(&monitor_, &Multimedia::MonitorMultimedia::ErrorDeteccion, this,
            &VentanaPrincipal::ActualizarError);
        connect(&monitor_, &Multimedia::MonitorMultimedia::InstanciaActualizada, this,
            [this](const QString& aplicacion, const QString& contenido, const QString&)
            {
                const QString contenidoLimpio = contenido.trimmed();
                if (contenidoLimpio.isEmpty() ||
                    contenidoLimpio == QStringLiteral("Contenido no identificado"))
                    return;

                QString error;
                if (!historial_.Registrar(aplicacion, contenidoLimpio, QDateTime::currentDateTime(), &error))
                {
                    statusBar()->showMessage(T(QStringLiteral("No se pudo guardar la detección: %1")).arg(error));
                    return;
                }
                ActualizarTablaHistorial();
            });
        ActualizarTablaHistorial();
        ActualizarEstadoSincronizacion();
        AplicarConfiguracionMonitor();
    }

    QTreeWidgetItem* VentanaPrincipal::AgregarNavegacion(
        const QString& texto, const QString& identificador, const int pagina,
        QTreeWidgetItem* padre, const int estadoLista, const bool disponible)
    {
        auto* item = padre ? new QTreeWidgetItem(padre) : new QTreeWidgetItem(navegacion_);
        item->setText(0, T(texto));
        item->setData(0, RolIdentificador, identificador);
        item->setData(0, RolPagina, pagina);
        item->setData(0, RolEstado, estadoLista);
        item->setSizeHint(0, QSize(0, 32));
        if (padre)
        {
            item->setIcon(0, Tema::Icono(QStringLiteral("empty")));
            item->setData(0, RolHijo, true);
            item->setData(0, RolUltimoHijo, estadoLista == 4);
            item->setData(0, RolContador, 0);
        }
        else
        {
            QFont fuente = item->font(0);
            fuente.setPointSize(10);
            fuente.setWeight(QFont::DemiBold);
            item->setFont(0, fuente);

            QString nombreIcono;
            if (identificador == QStringLiteral("NavegacionInicio")) nombreIcono = QStringLiteral("home");
            else if (identificador == QStringLiteral("NavegacionBusqueda")) nombreIcono = QStringLiteral("search");
            else if (identificador == QStringLiteral("NavegacionListaAnime")) nombreIcono = QStringLiteral("list_alt");
            else if (identificador == QStringLiteral("NavegacionHistorial")) nombreIcono = QStringLiteral("history");
            else if (identificador == QStringLiteral("NavegacionBiblioteca")) nombreIcono = QStringLiteral("folder");
            else if (identificador == QStringLiteral("NavegacionTorrents")) nombreIcono = QStringLiteral("rss_feed");
            else if (identificador == QStringLiteral("NavegacionPerfil"))
                nombreIcono = QStringLiteral("account_circle");
            else if (identificador == QStringLiteral("NavegacionActividad")) nombreIcono = QStringLiteral("bar_chart");
            if (!nombreIcono.isEmpty()) item->setIcon(0, Tema::Icono(nombreIcono));
        }
        if (!disponible)
        {
            item->setDisabled(true);
            item->setToolTip(0, T(QStringLiteral("Este apartado aún no está disponible.")));
        }
        return item;
    }

    QTreeWidgetItem* VentanaPrincipal::BuscarNavegacion(const int pagina, const int estadoLista) const
    {
        const auto buscar = [pagina, estadoLista](auto&& self, QTreeWidgetItem* item) -> QTreeWidgetItem*
        {
            if (item->data(0, RolPagina).toInt() == pagina &&
                (pagina != Lista || item->data(0, RolEstado).toInt() == estadoLista))
                return item;
            for (int indice = 0; indice < item->childCount(); ++indice)
                if (auto* resultado = self(self, item->child(indice))) return resultado;
            return nullptr;
        };
        for (int indice = 0; indice < navegacion_->topLevelItemCount(); ++indice)
            if (auto* resultado = buscar(buscar, navegacion_->topLevelItem(indice))) return resultado;
        return nullptr;
    }

    QWidget* VentanaPrincipal::CrearPaginaInicio()
    {
        auto* pagina = new QWidget;
        pagina->setObjectName(QStringLiteral("PaginaInicio"));
        auto* exterior = new QVBoxLayout(pagina);
        exterior->setContentsMargins(0, 0, 0, 0);
        auto* scroll = new QScrollArea(pagina);
        scroll->setWidgetResizable(true);
        scroll->setFrameShape(QFrame::NoFrame);
        auto* contenido = new QWidget(scroll);
        auto* layout = new QVBoxLayout(contenido);
        layout->setContentsMargins(30, 25, 30, 28);
        layout->setSpacing(16);
        layout->addWidget(
            CrearEncabezado(T(QStringLiteral("Inicio")),
                            T(QStringLiteral("Tu espacio para organizar y seguir tu colección de anime.")),
                            contenido));

        auto* hero = new QFrame(contenido);
        hero->setObjectName(QStringLiteral("HeroInicio"));
        auto* layoutHero = new QVBoxLayout(hero);
        layoutHero->setContentsMargins(24, 22, 24, 22);
        auto* rotulo = new QLabel(T(QStringLiteral("TU CENTRO DE ANIME")), hero);
        rotulo->setObjectName(QStringLiteral("EtiquetaHero"));
        auto* titulo = new QLabel(T(QStringLiteral("Tu colección.\nTu progreso. Tu espacio.")), hero);
        titulo->setObjectName(QStringLiteral("TituloHero"));
        auto* descripcion = new QLabel(
            T(QStringLiteral("Vesta reúne tu biblioteca local y la actividad de reproducción en un solo lugar.")),
            hero);
        descripcion->setObjectName(QStringLiteral("TextoHero"));
        descripcion->setWordWrap(true);
        auto* acciones = new QHBoxLayout;
        auto* biblioteca = new QPushButton(T(QStringLiteral("Abrir biblioteca")), hero);
        biblioteca->setObjectName(QStringLiteral("AbrirBibliotecaHero"));
        auto* buscar = new QPushButton(T(QStringLiteral("Buscar anime")), hero);
        buscar->setObjectName(QStringLiteral("AbrirBusquedaHero"));

        acciones->addWidget(biblioteca);
        acciones->addWidget(buscar);
        acciones->addStretch();
        layoutHero->addWidget(rotulo);
        layoutHero->addWidget(titulo);
        layoutHero->addWidget(descripcion);
        layoutHero->addLayout(acciones);
        layout->addWidget(hero);

        auto* indicadores = new QHBoxLayout;
        indicadores->addWidget(CrearTarjeta(T(QStringLiteral("Vídeos detectados")),
                                            etiquetaVideosDashboard_,
                                            T(QStringLiteral("Archivos de tu biblioteca local")),
                                            contenido));
        indicadores->addWidget(CrearTarjeta(T(QStringLiteral("Carpetas")),
                                            etiquetaCarpetasDashboard_,
                                            T(QStringLiteral("Ubicaciones configuradas")),
                                            contenido));
        indicadores->addWidget(CrearTarjeta(T(QStringLiteral("Reproducción")),
                                            etiquetaActividadDashboard_,
                                            T(QStringLiteral("Monitor multimedia")),
                                            contenido));
        layout->addLayout(indicadores);

        auto* paneles = new QHBoxLayout;
        auto* panelActividad = CrearPanel(T(QStringLiteral("Reproducción actual")), contenido);
        auto* la = new QVBoxLayout(panelActividad);
        etiquetaResumenActividad_ =
            new QLabel(T(QStringLiteral("Todavía no se ha detectado ningún reproductor.")), panelActividad);
        etiquetaResumenActividad_->setObjectName(QStringLiteral("ResumenActividad"));
        etiquetaResumenActividad_->setWordWrap(true);
        etiquetaEstadoResumen_ =
            new QLabel(T(QStringLiteral("El monitor está buscando aplicaciones compatibles.")), panelActividad);
        etiquetaEstadoResumen_->setObjectName(QStringLiteral("EstadoResumenActividad"));
        etiquetaEstadoResumen_->setWordWrap(true);
        auto* abrirMonitor = new QPushButton(T(QStringLiteral("Ver monitor")), panelActividad);
        abrirMonitor->setObjectName(QStringLiteral("AbrirMonitorInicio"));
        la->addWidget(etiquetaResumenActividad_);
        la->addWidget(etiquetaEstadoResumen_);
        la->addStretch();
        la->addWidget(abrirMonitor, 0, Qt::AlignLeft);

        auto* panelBiblioteca = CrearPanel(T(QStringLiteral("Biblioteca local")), contenido);
        auto* lb = new QVBoxLayout(panelBiblioteca);
        etiquetaResumenBiblioteca_ = new QLabel(T(QStringLiteral("Tu biblioteca está vacía.")), panelBiblioteca);
        etiquetaResumenBiblioteca_->setObjectName(QStringLiteral("ResumenBiblioteca"));
        etiquetaResumenBiblioteca_->setWordWrap(true);
        auto* abrirBiblioteca = new QPushButton(T(QStringLiteral("Administrar carpetas")), panelBiblioteca);
        abrirBiblioteca->setObjectName(QStringLiteral("AbrirBiblioteca"));
        lb->addWidget(etiquetaResumenBiblioteca_);
        lb->addStretch();
        lb->addWidget(abrirBiblioteca, 0, Qt::AlignLeft);
        paneles->addWidget(panelActividad, 1);
        paneles->addWidget(panelBiblioteca, 1);
        layout->addLayout(paneles);
        layout->addStretch();
        scroll->setWidget(contenido);
        exterior->addWidget(scroll);
        connect(biblioteca, &QPushButton::clicked, this, [this]() { CambiarPagina(Biblioteca); });
        connect(abrirBiblioteca, &QPushButton::clicked, this, [this]() { CambiarPagina(Biblioteca); });
        connect(buscar, &QPushButton::clicked, this, [this]() { CambiarPagina(Busqueda); });
        connect(abrirMonitor, &QPushButton::clicked, this, [this]() { CambiarPagina(Actividad); });
        return pagina;
    }

    QWidget* VentanaPrincipal::CrearPaginaBusqueda()
    {
        auto* pagina = new QWidget;
        pagina->setObjectName(QStringLiteral("PaginaBusqueda"));

        auto* exterior = new QVBoxLayout(pagina);
        exterior->setContentsMargins(0, 0, 0, 0);
        exterior->setSpacing(0);

        auto* barraSuperior = new QWidget(pagina);
        barraSuperior->setObjectName(QStringLiteral("BarraPaginaBusqueda"));
        auto* disposicionBarra = new QHBoxLayout(barraSuperior);
        disposicionBarra->setContentsMargins(16, 8, 16, 8);
        disposicionBarra->setSpacing(4);

        _filtroAnioBusqueda_ =
            CrearFiltro(QStringLiteral("FiltroAnioBusqueda"), T(QStringLiteral("Año")), barraSuperior);
        _filtroAnioBusqueda_->setItemData(0, -1);
        _filtroTemporadaBusqueda_ =
            CrearFiltro(QStringLiteral("FiltroTemporadaBusqueda"), T(QStringLiteral("Temporada")), barraSuperior);
        _filtroTemporadaBusqueda_->setItemData(0, QString{});
        _filtroTipoBusqueda_ =
            CrearFiltro(QStringLiteral("FiltroTipoBusqueda"), T(QStringLiteral("Tipo")), barraSuperior);
        _filtroTipoBusqueda_->setItemData(0, QString{});
        _filtroEstadoBusqueda_ =
            CrearFiltro(QStringLiteral("FiltroEstadoBusqueda"), T(QStringLiteral("Estado")), barraSuperior);
        _filtroEstadoBusqueda_->setItemData(0, QString{});
        _filtroListaBusqueda_ =
            CrearFiltro(QStringLiteral("FiltroListaBusqueda"), T(QStringLiteral("Mi lista")), barraSuperior);
        _filtroListaBusqueda_->setItemData(0, 0);
        _filtroListaBusqueda_->addItem(T(QStringLiteral("En mi lista")), 1);
        _filtroListaBusqueda_->addItem(T(QStringLiteral("Fuera de mi lista")), 2);

        for (QComboBox* filtro : {_filtroAnioBusqueda_,
                                  _filtroTemporadaBusqueda_,
                                  _filtroTipoBusqueda_,
                                  _filtroEstadoBusqueda_,
                                  _filtroListaBusqueda_})
        {
            filtro->setEnabled(false);
            connect(filtro, &QComboBox::currentIndexChanged, this, [this](int) { AplicarFiltrosBusqueda(); });
            disposicionBarra->addWidget(filtro);
        }

        auto* barraAcciones = new QToolBar(barraSuperior);
        barraAcciones->setObjectName(QStringLiteral("BarraAccionesBusqueda"));
        barraAcciones->setIconSize(QSize(18, 18));
        barraAcciones->setMovable(false);
        barraAcciones->setFloatable(false);
        auto* botonOrdenar =
            CrearBotonMenu(QStringLiteral("Ordenar"), QStringLiteral("OrdenarBusqueda"), {}, barraSuperior);
        auto* menuOrdenar = botonOrdenar->menu();
        menuOrdenar->clear();
        _grupoOrdenBusqueda_ = new QActionGroup(this);
        _grupoOrdenBusqueda_->setExclusive(true);

        const auto agregarOrden =
            [this, menuOrdenar](const QString& texto, const QString& nombre, const int columna, const bool descendente)
        {
            auto* accion = menuOrdenar->addAction(T(texto));
            accion->setObjectName(nombre);
            accion->setCheckable(true);
            _grupoOrdenBusqueda_->addAction(accion);
            connect(accion,
                    &QAction::triggered,
                    this,
                    [this, columna, descendente]() { OrdenarResultadosBusqueda(columna, descendente); });
            return accion;
        };
        agregarOrden(QStringLiteral("Título"), QStringLiteral("OrdenBusquedaTitulo"), 0, false)->setChecked(true);
        agregarOrden(QStringLiteral("Episodios"), QStringLiteral("OrdenBusquedaEpisodios"), 3, true);
        agregarOrden(QStringLiteral("Puntuación"), QStringLiteral("OrdenBusquedaPuntuacion"), 4, true);
        agregarOrden(QStringLiteral("Fecha de inicio"), QStringLiteral("OrdenBusquedaFecha"), 2, true);
        barraAcciones->addWidget(botonOrdenar);

        auto* botonVista = CrearBotonMenu(QStringLiteral("Vista"), QStringLiteral("VistaBusqueda"), {}, barraSuperior);
        botonVista->menu()->clear();
        _grupoVistaBusqueda_ = new QActionGroup(this);
        _grupoVistaBusqueda_->setExclusive(true);
        const auto agregarVista = [this, botonVista](const QString& texto, const QString& nombre, const int indice)
        {
            auto* accion = botonVista->menu()->addAction(T(texto));
            accion->setObjectName(nombre);
            accion->setCheckable(true);
            _grupoVistaBusqueda_->addAction(accion);
            connect(accion, &QAction::triggered, this, [this, indice]() { CambiarVistaBusqueda(indice); });
            return accion;
        };
        agregarVista(QStringLiteral("Lista"), QStringLiteral("VistaBusquedaLista"), 0)->setChecked(true);
        agregarVista(QStringLiteral("Tarjetas"), QStringLiteral("VistaBusquedaTarjetas"), 1);
        barraAcciones->addWidget(botonVista);

        auto* botonMas = CrearBotonMenu(QStringLiteral("Más"), QStringLiteral("MasBusqueda"), {}, barraSuperior);
        botonMas->menu()->clear();
        auto* ocultarAdulto = botonMas->menu()->addAction(T(QStringLiteral("Ocultar contenido adulto")));
        ocultarAdulto->setObjectName(QStringLiteral("OcultarContenidoAdultoBusqueda"));
        ocultarAdulto->setCheckable(true);
        ocultarAdulto->setEnabled(false);
        ocultarAdulto->setToolTip(
            T(QStringLiteral("AniList no proporciona esta clasificación en los resultados que recibe Vesta.")));
        auto* restablecerFiltros = botonMas->menu()->addAction(T(QStringLiteral("Restablecer filtros")));
        restablecerFiltros->setObjectName(QStringLiteral("RestablecerFiltrosBusqueda"));
        connect(restablecerFiltros, &QAction::triggered, this, &VentanaPrincipal::RestablecerFiltrosBusqueda);
        barraAcciones->addWidget(botonMas);
        disposicionBarra->addStretch();
        disposicionBarra->addWidget(barraAcciones);
        exterior->addWidget(barraSuperior);

        auto* separador = new QFrame(pagina);
        separador->setObjectName(QStringLiteral("pageSeparator"));
        separador->setProperty("themed", true);
        separador->setFixedHeight(1);
        exterior->addWidget(separador);

        auto* contenido = new QWidget(pagina);
        contenido->setObjectName(QStringLiteral("ContenidoPaginaBusqueda"));
        auto* layout = new QVBoxLayout(contenido);
        layout->setContentsMargins(30, 25, 30, 28);
        layout->setSpacing(14);

        auto* accionesBusqueda = new QHBoxLayout;
        _etiquetaEstadoBusqueda = new QLabel(
            T(QStringLiteral("Escribe un título en la barra superior para iniciar una búsqueda.")), contenido);
        _etiquetaEstadoBusqueda->setObjectName(QStringLiteral("EstadoBusqueda"));
        accionesBusqueda->addWidget(_etiquetaEstadoBusqueda, 1);
        _botonAgregarResultadoBusqueda = new QPushButton(T(QStringLiteral("Añadir a mi lista")), contenido);
        _botonAgregarResultadoBusqueda->setObjectName(QStringLiteral("AgregarResultadoBusqueda"));
        _botonAgregarResultadoBusqueda->setEnabled(false);
        accionesBusqueda->addWidget(_botonAgregarResultadoBusqueda);
        layout->addLayout(accionesBusqueda);

        _tablaResultadosBusqueda = CrearTabla(QStringLiteral("ResultadosBusqueda"),
                                              {T(QStringLiteral("Título")),
                                               T(QStringLiteral("Tipo")),
                                               T(QStringLiteral("Temporada")),
                                               QStringLiteral("Episodios"),
                                               T(QStringLiteral("Puntuación")),
                                               T(QStringLiteral("Estado"))},
                                              contenido);
        _vistasResultadosBusqueda_ = new QStackedWidget(contenido);
        _vistasResultadosBusqueda_->setObjectName(QStringLiteral("VistasResultadosBusqueda"));
        _vistasResultadosBusqueda_->addWidget(_tablaResultadosBusqueda);

        auto* paginaTarjetas = new QWidget(_vistasResultadosBusqueda_);
        paginaTarjetas->setObjectName(QStringLiteral("VistaTarjetasBusqueda"));
        auto* disposicionPaginaTarjetas = new QVBoxLayout(paginaTarjetas);
        disposicionPaginaTarjetas->setContentsMargins(6, 6, 6, 6);

        auto* scrollTarjetas = new QScrollArea(paginaTarjetas);
        scrollTarjetas->setObjectName(QStringLiteral("ScrollTarjetasBusqueda"));
        scrollTarjetas->setWidgetResizable(true);
        scrollTarjetas->setFrameShape(QFrame::NoFrame);

        auto* contenidoTarjetas = new QWidget(scrollTarjetas);
        auto* disposicionContenidoTarjetas = new QVBoxLayout(contenidoTarjetas);
        disposicionContenidoTarjetas->setContentsMargins(8, 8, 8, 8);
        disposicionContenidoTarjetas->setSpacing(12);

        _estadoVacioTarjetasBusqueda_ =
            new QLabel(T(QStringLiteral("Los resultados en tarjetas aparecerán aquí.")), contenidoTarjetas);
        _estadoVacioTarjetasBusqueda_->setObjectName(QStringLiteral("EstadoVacioTarjetasBusqueda"));
        _estadoVacioTarjetasBusqueda_->setWordWrap(true);
        _estadoVacioTarjetasBusqueda_->setAlignment(Qt::AlignCenter);
        _estadoVacioTarjetasBusqueda_->setMinimumHeight(140);

        _contenedorTarjetasBusqueda_ = new QWidget(contenidoTarjetas);
        _contenedorTarjetasBusqueda_->setObjectName(QStringLiteral("ContenedorTarjetasBusqueda"));
        _disposicionTarjetasBusqueda_ = new QGridLayout(_contenedorTarjetasBusqueda_);
        _disposicionTarjetasBusqueda_->setObjectName(QStringLiteral("DistribucionTarjetasBusqueda"));
        _disposicionTarjetasBusqueda_->setContentsMargins(0, 0, 0, 0);
        _disposicionTarjetasBusqueda_->setHorizontalSpacing(12);
        _disposicionTarjetasBusqueda_->setVerticalSpacing(12);
        for (int columna = 0; columna < 3; ++columna) _disposicionTarjetasBusqueda_->setColumnStretch(columna, 1);

        disposicionContenidoTarjetas->addWidget(_estadoVacioTarjetasBusqueda_);
        disposicionContenidoTarjetas->addWidget(_contenedorTarjetasBusqueda_);
        disposicionContenidoTarjetas->addStretch();
        scrollTarjetas->setWidget(contenidoTarjetas);
        disposicionPaginaTarjetas->addWidget(scrollTarjetas, 1);
        _vistasResultadosBusqueda_->addWidget(paginaTarjetas);
        layout->addWidget(_vistasResultadosBusqueda_, 1);
        exterior->addWidget(contenido, 1);

        connect(
            _botonAgregarResultadoBusqueda, &QPushButton::clicked, this, &VentanaPrincipal::AgregarResultadoBusqueda);
        connect(_tablaResultadosBusqueda,
                &QTableWidget::currentCellChanged,
                this,
                [this]() { ActualizarAccionesBusqueda(); });
        connect(_tablaResultadosBusqueda,
                &QTableWidget::cellDoubleClicked,
                this,
                [this](int, int) { AgregarResultadoBusqueda(); });
        return pagina;
    }
    QWidget* VentanaPrincipal::CrearPaginaLista()
    {
        auto* pagina = new QWidget;
        pagina->setObjectName(QStringLiteral("PaginaListaAnime"));

        auto* exterior = new QVBoxLayout(pagina);
        exterior->setContentsMargins(0, 0, 0, 0);
        exterior->setSpacing(0);

        auto* barraSuperior = new QWidget(pagina);
        barraSuperior->setObjectName(QStringLiteral("BarraPaginaListaAnime"));
        auto* disposicionBarra = new QHBoxLayout(barraSuperior);
        disposicionBarra->setContentsMargins(16, 8, 16, 8);
        disposicionBarra->setSpacing(4);

        auto* ordenarLista = CrearBotonMenu(T(QStringLiteral("Ordenar")),
                                            QStringLiteral("OrdenarListaAnime"),
                                            {T(QStringLiteral("Título")),
                                             T(QStringLiteral("Progreso")),
                                             T(QStringLiteral("Puntuación")),
                                             T(QStringLiteral("Temporada")),
                                             T(QStringLiteral("Última actualización"))},
                                            barraSuperior);
        auto* grupoOrdenLista = new QActionGroup(ordenarLista);
        grupoOrdenLista->setExclusive(true);
        const auto accionesOrdenLista = ordenarLista->menu()->actions();
        const auto activarOrden =
            [this, grupoOrdenLista, &accionesOrdenLista](const qsizetype indice, const CriterioOrdenListaAnime criterio)
        {
            if (indice < 0 || indice >= accionesOrdenLista.size()) return;
            auto* accion = accionesOrdenLista.at(indice);
            accion->setEnabled(true);
            accion->setCheckable(true);
            accion->setChecked(indice == 0);
            grupoOrdenLista->addAction(accion);
            connect(accion,
                    &QAction::triggered,
                    this,
                    [this, criterio]()
                    {
                        criterioOrdenListaAnime_ = criterio;
                        ActualizarTablaListaAnime();
                    });
        };
        activarOrden(0, CriterioOrdenListaAnime::Titulo);
        activarOrden(1, CriterioOrdenListaAnime::Progreso);
        activarOrden(2, CriterioOrdenListaAnime::Puntuacion);
        activarOrden(4, CriterioOrdenListaAnime::UltimaActualizacion);
        if (accionesOrdenLista.size() > 3)
            accionesOrdenLista.at(3)->setToolTip(
                T(QStringLiteral("La lista local no contiene información de temporada.")));

        auto* vistaLista = CrearBotonMenu(T(QStringLiteral("Vista")),
                                          QStringLiteral("VistaListaAnime"),
                                          {T(QStringLiteral("Lista")), T(QStringLiteral("Tarjetas"))},
                                          barraSuperior);
        const auto accionesVistaLista = vistaLista->menu()->actions();
        auto* grupoVistaLista = new QActionGroup(vistaLista);
        grupoVistaLista->setExclusive(true);
        QAction* accionVistaLista{};
        QAction* accionVistaTarjetas{};
        if (accionesVistaLista.size() >= 2)
        {
            accionVistaLista = accionesVistaLista.at(0);
            accionVistaTarjetas = accionesVistaLista.at(1);
            accionVistaLista->setObjectName(QStringLiteral("AccionVistaListaAnimeLista"));
            accionVistaTarjetas->setObjectName(QStringLiteral("AccionVistaTarjetasAnimeLista"));
            accionVistaLista->setEnabled(true);
            accionVistaTarjetas->setEnabled(true);
            accionVistaLista->setCheckable(true);
            accionVistaTarjetas->setCheckable(true);
            accionVistaLista->setChecked(true);
            grupoVistaLista->addAction(accionVistaLista);
            grupoVistaLista->addAction(accionVistaTarjetas);
        }

        auto* masLista =
            CrearBotonMenu(T(QStringLiteral("Más")),
                           QStringLiteral("MasListaAnime"),
                           {T(QStringLiteral("Exportar como Markdown...")), T(QStringLiteral("Exportar como XML..."))},
                           barraSuperior);
        const auto accionesMasLista = masLista->menu()->actions();
        if (accionesMasLista.size() >= 2)
        {
            accionExportarListaMarkdown_ = accionesMasLista.at(0);
            accionExportarListaMarkdown_->setObjectName(QStringLiteral("ExportarListaMarkdown"));
            accionExportarListaXml_ = accionesMasLista.at(1);
            accionExportarListaXml_->setObjectName(QStringLiteral("ExportarListaXml"));
            connect(accionExportarListaMarkdown_, &QAction::triggered, this, [this]() { ExportarListaAnime(false); });
            connect(accionExportarListaXml_, &QAction::triggered, this, [this]() { ExportarListaAnime(true); });
        }

        auto* barraAcciones = new QToolBar(barraSuperior);
        barraAcciones->setObjectName(QStringLiteral("BarraAccionesListaAnime"));
        barraAcciones->setIconSize(QSize(18, 18));
        barraAcciones->setMovable(false);
        barraAcciones->setFloatable(false);
        barraAcciones->addWidget(ordenarLista);
        barraAcciones->addWidget(vistaLista);
        barraAcciones->addWidget(masLista);
        disposicionBarra->addStretch();
        disposicionBarra->addWidget(barraAcciones);
        exterior->addWidget(barraSuperior);

        auto* separador = new QFrame(pagina);
        separador->setObjectName(QStringLiteral("pageSeparator"));
        separador->setProperty("themed", true);
        separador->setFixedHeight(1);
        exterior->addWidget(separador);

        auto* contenido = new QWidget(pagina);
        contenido->setObjectName(QStringLiteral("ContenidoPaginaListaAnime"));
        auto* layout = new QVBoxLayout(contenido);
        layout->setContentsMargins(30, 25, 30, 28);
        layout->setSpacing(14);

        etiquetaEstadoLista_ = new QLabel(T(QStringLiteral("Filtro actual: Todos los estados")), contenido);
        etiquetaEstadoLista_->setObjectName(QStringLiteral("EstadoFiltroLista"));
        layout->addWidget(etiquetaEstadoLista_);

        auto* acciones = new QHBoxLayout;
        auto* agregar = new QPushButton(T(QStringLiteral("Añadir anime")), contenido);
        agregar->setObjectName(QStringLiteral("AgregarAnimeLista"));
        botonEditarListaAnime_ = new QPushButton(T(QStringLiteral("Editar")), contenido);
        botonEditarListaAnime_->setObjectName(QStringLiteral("EditarAnimeLista"));
        botonEliminarListaAnime_ = new QPushButton(T(QStringLiteral("Quitar")), contenido);
        botonEliminarListaAnime_->setObjectName(QStringLiteral("EliminarAnimeLista"));
        agregar->setCursor(Qt::PointingHandCursor);
        botonEditarListaAnime_->setCursor(Qt::PointingHandCursor);
        botonEliminarListaAnime_->setCursor(Qt::PointingHandCursor);
        botonEditarListaAnime_->setEnabled(false);
        botonEliminarListaAnime_->setEnabled(false);
        acciones->addStretch();
        acciones->addWidget(agregar);
        acciones->addWidget(botonEditarListaAnime_);
        acciones->addWidget(botonEliminarListaAnime_);
        layout->addLayout(acciones);

        filtroListaAnime_ = new QLineEdit(contenido);
        filtroListaAnime_->setObjectName(QStringLiteral("FiltroTextoListaAnime"));
        filtroListaAnime_->setPlaceholderText(T(QStringLiteral("Filtrar por título...")));
        filtroListaAnime_->setClearButtonEnabled(true);
        layout->addWidget(filtroListaAnime_);

        etiquetaResumenListaAnime_ = new QLabel(contenido);
        etiquetaResumenListaAnime_->setObjectName(QStringLiteral("ResumenListaAnime"));
        etiquetaResumenListaAnime_->setWordWrap(true);
        layout->addWidget(etiquetaResumenListaAnime_);

        auto* vistasLista = new QStackedWidget(contenido);
        vistasLista->setObjectName(QStringLiteral("ContenidoListaAnime"));
        auto* paginaTabla = new QWidget(vistasLista);
        auto* disposicionTabla = new QVBoxLayout(paginaTabla);
        disposicionTabla->setContentsMargins(0, 0, 0, 0);
        tablaListaAnime_ = CrearTabla(QStringLiteral("TablaListaAnime"),
                                      {T(QStringLiteral("Anime")),
                                       T(QStringLiteral("Progreso")),
                                       T(QStringLiteral("Puntuación")),
                                       T(QStringLiteral("Estado")),
                                       T(QStringLiteral("Última actualización"))},
                                      paginaTabla);
        disposicionTabla->addWidget(tablaListaAnime_);
        vistasLista->addWidget(paginaTabla);

        auto* paginaTarjetas = CrearPanel(T(QStringLiteral("Vista de tarjetas")), vistasLista);
        paginaTarjetas->setObjectName(QStringLiteral("VistaTarjetasListaAnime"));
        auto* disposicionTarjetas = new QVBoxLayout(paginaTarjetas);
        disposicionTarjetas->setContentsMargins(6, 6, 6, 6);

        auto* scrollTarjetas = new QScrollArea(paginaTarjetas);
        scrollTarjetas->setObjectName(QStringLiteral("ScrollTarjetasListaAnime"));
        scrollTarjetas->setWidgetResizable(true);
        scrollTarjetas->setFrameShape(QFrame::NoFrame);

        auto* contenidoTarjetas = new QWidget(scrollTarjetas);
        auto* disposicionContenidoTarjetas = new QVBoxLayout(contenidoTarjetas);
        disposicionContenidoTarjetas->setContentsMargins(8, 8, 8, 8);
        disposicionContenidoTarjetas->setSpacing(12);

        estadoVacioTarjetasListaAnime_ =
            new QLabel(T(QStringLiteral("No hay títulos que mostrar con el filtro actual.")), contenidoTarjetas);
        estadoVacioTarjetasListaAnime_->setObjectName(QStringLiteral("EstadoVacioTarjetasListaAnime"));
        estadoVacioTarjetasListaAnime_->setAlignment(Qt::AlignCenter);
        estadoVacioTarjetasListaAnime_->setWordWrap(true);
        estadoVacioTarjetasListaAnime_->setMinimumHeight(140);

        contenedorTarjetasListaAnime_ = new QWidget(contenidoTarjetas);
        contenedorTarjetasListaAnime_->setObjectName(QStringLiteral("ContenedorTarjetasListaAnime"));
        disposicionTarjetasListaAnime_ = new QGridLayout(contenedorTarjetasListaAnime_);
        disposicionTarjetasListaAnime_->setObjectName(QStringLiteral("DistribucionTarjetasListaAnime"));
        disposicionTarjetasListaAnime_->setContentsMargins(0, 0, 0, 0);
        disposicionTarjetasListaAnime_->setHorizontalSpacing(12);
        disposicionTarjetasListaAnime_->setVerticalSpacing(12);
        for (int columna = 0; columna < 3; ++columna)
            disposicionTarjetasListaAnime_->setColumnStretch(columna, 1);

        disposicionContenidoTarjetas->addWidget(estadoVacioTarjetasListaAnime_);
        disposicionContenidoTarjetas->addWidget(contenedorTarjetasListaAnime_);
        disposicionContenidoTarjetas->addStretch();
        scrollTarjetas->setWidget(contenidoTarjetas);
        disposicionTarjetas->addWidget(scrollTarjetas, 1);
        vistasLista->addWidget(paginaTarjetas);
        layout->addWidget(vistasLista, 1);

        if (accionVistaLista && accionVistaTarjetas)
        {
            connect(accionVistaLista, &QAction::triggered, this, [vistasLista]() { vistasLista->setCurrentIndex(0); });
            connect(
                accionVistaTarjetas, &QAction::triggered, this, [vistasLista]() { vistasLista->setCurrentIndex(1); });
        }

        connect(agregar, &QPushButton::clicked, this, &VentanaPrincipal::AgregarAnimeLista);
        connect(botonEditarListaAnime_, &QPushButton::clicked, this, &VentanaPrincipal::EditarAnimeLista);
        connect(botonEliminarListaAnime_, &QPushButton::clicked, this, &VentanaPrincipal::EliminarAnimeLista);
        connect(filtroListaAnime_, &QLineEdit::textChanged, this, &VentanaPrincipal::ActualizarTablaListaAnime);
        connect(
            tablaListaAnime_, &QTableWidget::currentCellChanged, this, [this]() { ActualizarAccionesListaAnime(); });
        connect(tablaListaAnime_, &QTableWidget::cellDoubleClicked, this, [this](int, int) { EditarAnimeLista(); });

        exterior->addWidget(contenido, 1);
        ActualizarTablaListaAnime();
        return pagina;
    }
    QWidget* VentanaPrincipal::CrearPaginaHistorial()
    {
        auto* pagina = new QWidget;
        pagina->setObjectName(QStringLiteral("PaginaHistorial"));
        auto* layout = new QVBoxLayout(pagina);
        layout->setContentsMargins(30, 25, 30, 28);
        layout->setSpacing(14);
        layout->addWidget(
            CrearEncabezado(T(QStringLiteral("Historial")),
                            QStringLiteral("Registro local de las notificaciones del monitor multimedia: reproductor, "
                                           "contenido o instancia detectada. "
                                           "Una detección no confirma que el vídeo haya terminado de reproducirse."),
                            pagina));
        auto* acciones = new QHBoxLayout;
        acciones->addWidget(CrearBotonMenu(QStringLiteral("Exportar"),
                                           QStringLiteral("ExportarHistorial"),
                                           {T(QStringLiteral("Exportar historial..."))},
                                           pagina));
        acciones->addWidget(CrearBotonMenu(T(QStringLiteral("Más")),
                                           QStringLiteral("MasHistorial"),
                                           {T(QStringLiteral("Limpiar historial...")),
                                            T(QStringLiteral("Quitar detección seleccionada...")),
                                            T(QStringLiteral("Ver detalles"))},
                                           pagina));
        acciones->addStretch();
        layout->addLayout(acciones);

        auto* filtros = new QHBoxLayout;
        _filtroTextoHistorial = new QLineEdit(pagina);
        _filtroTextoHistorial->setObjectName(QStringLiteral("FiltroTextoHistorial"));
        _filtroTextoHistorial->setPlaceholderText(T(QStringLiteral("Buscar por contenido, aplicación o fecha...")));
        _filtroTextoHistorial->setClearButtonEnabled(true);
        filtros->addWidget(_filtroTextoHistorial, 1);

        auto* etiquetaPeriodo = new QLabel(T(QStringLiteral("Fecha:")), pagina);
        _filtroPeriodoHistorial = new QComboBox(pagina);
        _filtroPeriodoHistorial->setObjectName(QStringLiteral("FiltroPeriodoHistorial"));
        _filtroPeriodoHistorial->addItem(T(QStringLiteral("Todas las fechas")), 0);
        _filtroPeriodoHistorial->addItem(T(QStringLiteral("Hoy")), 1);
        _filtroPeriodoHistorial->addItem(T(QStringLiteral("Últimos 7 días")), 7);
        _filtroPeriodoHistorial->addItem(T(QStringLiteral("Últimos 30 días")), 30);
        filtros->addWidget(etiquetaPeriodo);
        filtros->addWidget(_filtroPeriodoHistorial);
        layout->addLayout(filtros);

        connect(_filtroTextoHistorial, &QLineEdit::textChanged, this, &VentanaPrincipal::AplicarFiltrosHistorial);
        connect(_filtroPeriodoHistorial,
                &QComboBox::currentTextChanged,
                this,
                [this](const QString&) { AplicarFiltrosHistorial(); });

        etiquetaEstadoHistorial_ = new QLabel(pagina);
        etiquetaEstadoHistorial_->setObjectName(QStringLiteral("EstadoHistorial"));
        etiquetaEstadoHistorial_->setWordWrap(true);
        layout->addWidget(etiquetaEstadoHistorial_);
        tablaHistorial_ =
            CrearTabla(QStringLiteral("TablaHistorial"),
                       {T(QStringLiteral("Contenido")), QStringLiteral("Aplicación"), T(QStringLiteral("Detectado"))},
                       pagina);
        tablaHistorial_->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(
            tablaHistorial_, &QTableWidget::customContextMenuRequested, this, &VentanaPrincipal::MostrarMenuHistorial);
        connect(tablaHistorial_,
                &QTableWidget::cellDoubleClicked,
                this,
                [this](const int fila, int)
                {
                    if (tablaHistorial_) tablaHistorial_->setCurrentCell(fila, 0);
                    MostrarDetallesHistorial();
                });
        connect(tablaHistorial_, &QTableWidget::currentCellChanged, this, [this]() { ActualizarAccionesHistorial(); });
        layout->addWidget(tablaHistorial_, 1);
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
        auto* layout = new QVBoxLayout(pagina);
        layout->setContentsMargins(30, 25, 30, 28);
        layout->setSpacing(17);
        layout->addWidget(CrearEncabezado(
            T(QStringLiteral("Monitor multimedia")),
            T(QStringLiteral("Estado de los reproductores y navegadores compatibles detectados en el equipo.")),
            pagina));
        auto* panel = CrearPanel(T(QStringLiteral("Reproducción detectada")), pagina);
        auto* lp = new QVBoxLayout(panel);
        auto* formulario = new QFormLayout;
        formulario->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);
        etiquetaAplicacion_ = new QLabel(T(QStringLiteral("Buscando reproductores...")), panel);
        etiquetaAplicacion_->setObjectName(QStringLiteral("AplicacionMultimedia"));
        etiquetaContenido_ = new QLabel(T(QStringLiteral("Esperando el primer resultado.")), panel);
        etiquetaContenido_->setObjectName(QStringLiteral("ContenidoMultimedia"));
        etiquetaEstado_ = new QLabel(T(QStringLiteral("Iniciando monitor...")), panel);
        etiquetaEstado_->setObjectName(QStringLiteral("EstadoMultimedia"));
        etiquetaError_ = new QLabel(panel);
        etiquetaError_->setObjectName(QStringLiteral("ErrorMultimedia"));
        etiquetaAplicacion_->setTextInteractionFlags(Qt::TextSelectableByMouse);
        etiquetaContenido_->setTextInteractionFlags(Qt::TextSelectableByMouse);
        etiquetaContenido_->setWordWrap(true);
        etiquetaEstado_->setWordWrap(true);
        etiquetaError_->setTextInteractionFlags(Qt::TextSelectableByMouse);
        etiquetaError_->setWordWrap(true);
        etiquetaError_->setProperty("estado", QStringLiteral("error"));
        etiquetaError_->hide();
        formulario->addRow(T(QStringLiteral("Aplicación")), etiquetaAplicacion_);
        formulario->addRow(T(QStringLiteral("Contenido")), etiquetaContenido_);
        formulario->addRow(T(QStringLiteral("Estado")), etiquetaEstado_);
        lp->addLayout(formulario);
        lp->addWidget(etiquetaError_);
        layout->addWidget(panel);
        auto* nota = new QLabel(
            T(QStringLiteral("La supervisión se ejecuta en segundo plano mientras Vesta está abierta.")), pagina);
        nota->setWordWrap(true);
        layout->addWidget(nota);
        layout->addStretch();
        return pagina;
    }

    QWidget* VentanaPrincipal::CrearPaginaTorrents()
    {
        auto* pagina = new QWidget;
        pagina->setObjectName(QStringLiteral("PaginaTorrents"));

        auto* exterior = new QVBoxLayout(pagina);
        exterior->setContentsMargins(0, 0, 0, 0);
        exterior->setSpacing(0);

        // Barra contextual con la distribución de PageWidget de Taiga.
        auto* barraSuperior = new QWidget(pagina);
        barraSuperior->setObjectName(QStringLiteral("BarraPaginaTorrents"));
        auto* disposicionBarra = new QHBoxLayout(barraSuperior);
        disposicionBarra->setContentsMargins(16, 8, 16, 8);
        disposicionBarra->setSpacing(4);

        auto* busqueda = new QLineEdit(barraSuperior);
        busqueda->setObjectName(QStringLiteral("BuscarTorrents"));
        busqueda->setPlaceholderText(T(QStringLiteral("Buscar publicaciones...")));
        busqueda->setEnabled(false);

        auto* filtroEstado = new QComboBox(barraSuperior);
        filtroEstado->setObjectName(QStringLiteral("FiltroEstadoTorrents"));
        filtroEstado->addItems({T(QStringLiteral("Todos los estados")),
                                T(QStringLiteral("En cola")),
                                T(QStringLiteral("Descargando")),
                                T(QStringLiteral("En pausa")),
                                T(QStringLiteral("Completados")),
                                T(QStringLiteral("Con errores"))});
        filtroEstado->setEnabled(false);
        filtroEstado->setMinimumWidth(150);

        auto* ejecutarBusqueda = new QPushButton(T(QStringLiteral("Buscar")), barraSuperior);
        ejecutarBusqueda->setObjectName(QStringLiteral("EjecutarBusquedaTorrents"));
        ejecutarBusqueda->setEnabled(false);
        auto* agregarMagnet = new QPushButton(T(QStringLiteral("Añadir magnet")), barraSuperior);
        agregarMagnet->setObjectName(QStringLiteral("AgregarMagnetTorrents"));
        agregarMagnet->setEnabled(false);
        auto* agregarArchivo = new QPushButton(T(QStringLiteral("Abrir .torrent")), barraSuperior);
        agregarArchivo->setObjectName(QStringLiteral("AbrirArchivoTorrent"));
        agregarArchivo->setEnabled(false);

        disposicionBarra->addWidget(busqueda, 1);
        disposicionBarra->addWidget(filtroEstado);
        disposicionBarra->addWidget(ejecutarBusqueda);
        disposicionBarra->addWidget(agregarMagnet);
        disposicionBarra->addWidget(agregarArchivo);

        auto* barraAcciones = new QToolBar(barraSuperior);
        barraAcciones->setObjectName(QStringLiteral("BarraAccionesTorrents"));
        barraAcciones->setIconSize(QSize(18, 18));
        auto* pausarTodo = new QAction(T(QStringLiteral("Pausar todo")), barraAcciones);
        pausarTodo->setObjectName(QStringLiteral("PausarTodoTorrents"));
        pausarTodo->setEnabled(false);
        barraAcciones->addAction(pausarTodo);
        auto* reanudarTodo = new QAction(T(QStringLiteral("Reanudar todo")), barraAcciones);
        reanudarTodo->setObjectName(QStringLiteral("ReanudarTodoTorrents"));
        reanudarTodo->setEnabled(false);
        barraAcciones->addAction(reanudarTodo);
        auto* accionMas = new QAction(T(QStringLiteral("Más")), barraAcciones);
        accionMas->setObjectName(QStringLiteral("MasTorrents"));
        accionMas->setEnabled(false);
        barraAcciones->addAction(accionMas);
        if (auto* botonMas = qobject_cast<QToolButton*>(barraAcciones->widgetForAction(accionMas)))
        {
            auto* menuMas = new QMenu(botonMas);
            auto* limpiar = menuMas->addAction(T(QStringLiteral("Limpiar completados")));
            limpiar->setObjectName(QStringLiteral("LimpiarCompletadosTorrents"));
            limpiar->setEnabled(false);
            auto* carpeta = menuMas->addAction(T(QStringLiteral("Abrir carpeta de descargas")));
            carpeta->setObjectName(QStringLiteral("AbrirCarpetaDescargasTorrents"));
            carpeta->setEnabled(false);
            botonMas->setPopupMode(QToolButton::InstantPopup);
            botonMas->setMenu(menuMas);
        }
        disposicionBarra->addStretch();
        disposicionBarra->addWidget(barraAcciones);
        exterior->addWidget(barraSuperior);

        auto* separador = new QFrame(pagina);
        separador->setObjectName(QStringLiteral("pageSeparator"));
        separador->setProperty("themed", true);
        separador->setFixedHeight(1);
        exterior->addWidget(separador);

        auto* zona = new QWidget(pagina);
        auto* layout = new QVBoxLayout(zona);
        layout->setContentsMargins(30, 25, 30, 28);
        layout->setSpacing(14);
        layout->addWidget(CrearEncabezado(
            T(QStringLiteral("Torrents")),
            T(QStringLiteral("Busca publicaciones y administra las transferencias desde una única vista.")),
            zona));

        auto* estadoMotor = new QFrame(zona);
        estadoMotor->setObjectName(QStringLiteral("EstadoMotorTorrents"));
        estadoMotor->setProperty("themed", true);
        auto* disposicionEstado = new QHBoxLayout(estadoMotor);
        disposicionEstado->setContentsMargins(16, 12, 16, 12);
        disposicionEstado->setSpacing(14);
        auto* indicadorEstado = new QLabel(T(QStringLiteral("INTEGRACIÓN PENDIENTE")), estadoMotor);
        indicadorEstado->setObjectName(QStringLiteral("IndicadorEstadoMotorTorrents"));
        auto* textosEstado = new QVBoxLayout;
        textosEstado->setContentsMargins(0, 0, 0, 0);
        textosEstado->setSpacing(4);
        auto* tituloEstado = new QLabel(T(QStringLiteral("Cliente BitTorrent no integrado")), estadoMotor);
        tituloEstado->setObjectName(QStringLiteral("TituloEstadoMotorTorrents"));
        auto* descripcionEstado = new QLabel(
            T(QStringLiteral("La estructura de búsqueda, detalles y transferencias está preparada, pero todavía "
                             "no hay un motor conectado. No se realizan búsquedas ni descargas.")),
            estadoMotor);
        descripcionEstado->setObjectName(QStringLiteral("DescripcionEstadoMotorTorrents"));
        descripcionEstado->setWordWrap(true);
        textosEstado->addWidget(tituloEstado);
        textosEstado->addWidget(descripcionEstado);
        disposicionEstado->addWidget(indicadorEstado, 0, Qt::AlignVCenter);
        disposicionEstado->addLayout(textosEstado, 1);
        layout->addWidget(estadoMotor);

        auto* resumen = new QGridLayout;
        resumen->setSpacing(12);
        QLabel* valorEnCola{};
        QLabel* valorDescargando{};
        QLabel* valorCompletados{};
        QLabel* valorVelocidad{};
        const QString detalleResumen = QStringLiteral("Disponible al integrar el cliente.");
        resumen->addWidget(CrearTarjeta(QStringLiteral("En cola"), valorEnCola, detalleResumen, zona), 0, 0);
        resumen->addWidget(CrearTarjeta(QStringLiteral("Descargando"), valorDescargando, detalleResumen, zona), 0, 1);
        resumen->addWidget(CrearTarjeta(QStringLiteral("Completados"), valorCompletados, detalleResumen, zona), 0, 2);
        resumen->addWidget(CrearTarjeta(QStringLiteral("Velocidad total"), valorVelocidad, detalleResumen, zona), 0, 3);
        valorEnCola->setText(QStringLiteral("—"));
        valorDescargando->setText(QStringLiteral("—"));
        valorCompletados->setText(QStringLiteral("—"));
        valorVelocidad->setText(QStringLiteral("—"));
        layout->addLayout(resumen);

        auto* pestanas = new QTabWidget(zona);
        pestanas->setObjectName(QStringLiteral("PestanasTorrents"));
        auto* paginaPublicaciones = new QWidget(pestanas);
        auto* disposicionPublicaciones = new QVBoxLayout(paginaPublicaciones);
        disposicionPublicaciones->setContentsMargins(0, 8, 0, 0);

        auto* divisorResultados = new QSplitter(Qt::Horizontal, paginaPublicaciones);
        divisorResultados->setObjectName(QStringLiteral("DivisorResultadosTorrents"));
        divisorResultados->setChildrenCollapsible(false);
        auto* panelPublicaciones = CrearPanel(QStringLiteral("Publicaciones"), divisorResultados);
        panelPublicaciones->setObjectName(QStringLiteral("PanelPublicacionesTorrents"));
        auto* disposicionPanelPublicaciones = new QVBoxLayout(panelPublicaciones);
        auto* contenido = new QStackedWidget(panelPublicaciones);
        contenido->setObjectName(QStringLiteral("ContenidoTorrents"));
        contenido->setMinimumHeight(300);

        auto* vacio = new QWidget(contenido);
        auto* disposicionVacio = new QVBoxLayout(vacio);
        disposicionVacio->setContentsMargins(24, 20, 24, 20);
        auto* estadoVacio = new QLabel(
            T(QStringLiteral("Los resultados de búsqueda aparecerán aquí cuando se conecte un proveedor.")), vacio);
        estadoVacio->setObjectName(QStringLiteral("EstadoVacioTorrents"));
        estadoVacio->setAlignment(Qt::AlignCenter);
        estadoVacio->setWordWrap(true);
        disposicionVacio->addStretch();
        disposicionVacio->addWidget(estadoVacio);
        disposicionVacio->addStretch();
        contenido->addWidget(vacio);

        auto* tabla = CrearTabla(QStringLiteral("TablaTorrents"),
                                 {QStringLiteral("Publicación"),
                                  QStringLiteral("Anime"),
                                  QStringLiteral("Tamaño"),
                                  QStringLiteral("Estado"),
                                  QStringLiteral("Progreso")},
                                 contenido);
        tabla->setSelectionMode(QAbstractItemView::NoSelection);
        tabla->setFocusPolicy(Qt::NoFocus);
        tabla->setEnabled(false);
        contenido->addWidget(tabla);
        contenido->setCurrentWidget(vacio);
        disposicionPanelPublicaciones->addWidget(contenido, 1);
        divisorResultados->addWidget(panelPublicaciones);

        auto* panelDetalles = CrearPanel(QStringLiteral("Detalles de la publicación"), divisorResultados);
        panelDetalles->setObjectName(QStringLiteral("PanelDetallesTorrent"));
        auto* disposicionDetalles = new QVBoxLayout(panelDetalles);
        auto* formularioDetalles = new QFormLayout;
        formularioDetalles->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);
        const auto agregarDetalle =
            [panelDetalles, formularioDetalles](const QString& nombre, const QString& etiqueta, const QString& valor)
        {
            auto* campo = new QLabel(valor, panelDetalles);
            campo->setObjectName(nombre);
            campo->setTextInteractionFlags(Qt::TextSelectableByMouse);
            campo->setWordWrap(true);
            formularioDetalles->addRow(T(etiqueta), campo);
        };
        agregarDetalle(QStringLiteral("DetalleNombreTorrent"), QStringLiteral("Nombre:"), QStringLiteral("—"));
        agregarDetalle(QStringLiteral("DetalleGrupoTorrent"), QStringLiteral("Grupo:"), QStringLiteral("—"));
        agregarDetalle(QStringLiteral("DetalleTamanoTorrent"), QStringLiteral("Tamaño:"), QStringLiteral("—"));
        agregarDetalle(QStringLiteral("DetalleSemillasTorrent"), QStringLiteral("Semillas:"), QStringLiteral("—"));
        agregarDetalle(QStringLiteral("DetalleClientesTorrent"), QStringLiteral("Clientes:"), QStringLiteral("—"));
        agregarDetalle(QStringLiteral("DetalleHashTorrent"), QStringLiteral("Identificador:"), QStringLiteral("—"));
        agregarDetalle(
            QStringLiteral("DetalleRastreadoresTorrent"), QStringLiteral("Rastreadores:"), QStringLiteral("—"));
        disposicionDetalles->addLayout(formularioDetalles);
        auto* descripcionDetalle = new QLabel(
            T(QStringLiteral("Selecciona una publicación para consultar su descripción y los archivos incluidos.")),
            panelDetalles);
        descripcionDetalle->setObjectName(QStringLiteral("AvisoDetalleTorrent"));
        descripcionDetalle->setWordWrap(true);
        disposicionDetalles->addWidget(descripcionDetalle);
        auto* descargarSeleccionado = new QPushButton(T(QStringLiteral("Añadir a la cola")), panelDetalles);
        descargarSeleccionado->setObjectName(QStringLiteral("DescargarSeleccionTorrent"));
        descargarSeleccionado->setEnabled(false);
        disposicionDetalles->addStretch();
        disposicionDetalles->addWidget(descargarSeleccionado);
        divisorResultados->addWidget(panelDetalles);
        divisorResultados->setStretchFactor(0, 3);
        divisorResultados->setStretchFactor(1, 2);
        divisorResultados->setSizes({650, 390});
        disposicionPublicaciones->addWidget(divisorResultados, 1);
        pestanas->addTab(paginaPublicaciones, T(QStringLiteral("Publicaciones")));

        const auto crearPestanaTabla = [](const QString& titulo,
                                          const QString& nombrePanel,
                                          const QString& nombreEstado,
                                          const QString& textoVacio,
                                          const QString& nombreTabla,
                                          const QStringList& columnas)
        {
            auto* paginaTabla = new QWidget;
            auto* disposicionPagina = new QVBoxLayout(paginaTabla);
            disposicionPagina->setContentsMargins(0, 8, 0, 0);
            auto* panel = CrearPanel(titulo, paginaTabla);
            panel->setObjectName(nombrePanel);
            auto* disposicionPanel = new QVBoxLayout(panel);
            auto* estado = new QLabel(T(textoVacio), panel);
            estado->setObjectName(nombreEstado);
            estado->setWordWrap(true);
            auto* tablaPanel = CrearTabla(nombreTabla, columnas, panel);
            tablaPanel->setSelectionMode(QAbstractItemView::NoSelection);
            tablaPanel->setFocusPolicy(Qt::NoFocus);
            tablaPanel->setEnabled(false);
            disposicionPanel->addWidget(estado);
            disposicionPanel->addWidget(tablaPanel, 1);
            disposicionPagina->addWidget(panel, 1);
            return paginaTabla;
        };

        pestanas->addTab(crearPestanaTabla(QStringLiteral("Transferencias"),
                                           QStringLiteral("PanelTransferenciasTorrents"),
                                           QStringLiteral("EstadoVacioTransferenciasTorrents"),
                                           QStringLiteral("Las descargas activas y sus velocidades aparecerán aquí."),
                                           QStringLiteral("TablaTransferenciasTorrents"),
                                           {QStringLiteral("Publicación"),
                                            QStringLiteral("Estado"),
                                            QStringLiteral("Progreso"),
                                            QStringLiteral("Descarga"),
                                            QStringLiteral("Subida"),
                                            QStringLiteral("Tiempo restante")}),
                         T(QStringLiteral("Transferencias")));
        pestanas->addTab(crearPestanaTabla(QStringLiteral("Cola de descargas"),
                                           QStringLiteral("PanelColaTorrents"),
                                           QStringLiteral("EstadoVacioColaTorrents"),
                                           QStringLiteral("Las publicaciones pendientes de descarga aparecerán aquí."),
                                           QStringLiteral("TablaColaTorrents"),
                                           {QStringLiteral("Posición"),
                                            QStringLiteral("Publicación"),
                                            QStringLiteral("Prioridad"),
                                            QStringLiteral("Añadido"),
                                            QStringLiteral("Estado")}),
                         T(QStringLiteral("Cola")));
        pestanas->addTab(crearPestanaTabla(QStringLiteral("Descargas completadas"),
                                           QStringLiteral("PanelCompletadosTorrents"),
                                           QStringLiteral("EstadoVacioCompletadosTorrents"),
                                           QStringLiteral("Las descargas finalizadas y su ubicación aparecerán aquí."),
                                           QStringLiteral("TablaCompletadosTorrents"),
                                           {QStringLiteral("Publicación"),
                                            QStringLiteral("Tamaño"),
                                            QStringLiteral("Completado"),
                                            QStringLiteral("Ubicación"),
                                            QStringLiteral("Compartido")}),
                         T(QStringLiteral("Completados")));

        layout->addWidget(pestanas, 1);
        auto* estadoTransferencias = new QFrame(zona);
        estadoTransferencias->setObjectName(QStringLiteral("EstadoTransferenciasTorrents"));
        estadoTransferencias->setProperty("themed", true);
        auto* disposicionTransferencias = new QHBoxLayout(estadoTransferencias);
        disposicionTransferencias->setContentsMargins(12, 7, 12, 7);
        disposicionTransferencias->setSpacing(18);
        auto* estadoCliente = new QLabel(T(QStringLiteral("Cliente: no conectado")), estadoTransferencias);
        estadoCliente->setObjectName(QStringLiteral("EstadoClienteTorrents"));
        auto* velocidadDescarga = new QLabel(T(QStringLiteral("Descarga: —")), estadoTransferencias);
        velocidadDescarga->setObjectName(QStringLiteral("VelocidadDescargaTorrents"));
        auto* velocidadSubida = new QLabel(T(QStringLiteral("Subida: —")), estadoTransferencias);
        velocidadSubida->setObjectName(QStringLiteral("VelocidadSubidaTorrents"));
        auto* conexiones = new QLabel(T(QStringLiteral("Conexiones: —")), estadoTransferencias);
        conexiones->setObjectName(QStringLiteral("ConexionesTorrents"));
        disposicionTransferencias->addWidget(estadoCliente);
        disposicionTransferencias->addWidget(velocidadDescarga);
        disposicionTransferencias->addWidget(velocidadSubida);
        disposicionTransferencias->addWidget(conexiones);
        disposicionTransferencias->addStretch();
        layout->addWidget(estadoTransferencias);

        exterior->addWidget(zona, 1);
        return pagina;
    }
    QWidget* VentanaPrincipal::CrearPaginaPerfil()
    {
        auto* pagina = new QWidget;
        pagina->setObjectName(QStringLiteral("PaginaPerfil"));
        auto* layout = new QVBoxLayout(pagina);
        layout->setContentsMargins(30, 25, 30, 28);
        layout->setSpacing(16);
        layout->addWidget(CrearEncabezado(
            T(QStringLiteral("Perfil de AniList")),
            T(QStringLiteral("Consulta tu cuenta vinculada y las estadísticas de tu actividad de anime.")),
            pagina));

        auto* panel = CrearPanel(T(QStringLiteral("Cuenta vinculada")), pagina);
        auto* contenido = new QHBoxLayout(panel);
        contenido->setSpacing(16);

        _avatarPerfilAniList_ = new QLabel(QStringLiteral("A"), panel);
        _avatarPerfilAniList_->setObjectName(QStringLiteral("AvatarPerfilAniList"));
        _avatarPerfilAniList_->setAlignment(Qt::AlignCenter);
        _avatarPerfilAniList_->setFixedSize(72, 72);

        auto* datos = new QVBoxLayout;
        datos->setContentsMargins(0, 0, 0, 0);
        datos->setSpacing(5);
        _usuarioPerfilAniList_ = new QLabel(T(QStringLiteral("Sin cuenta conectada")), panel);
        _usuarioPerfilAniList_->setObjectName(QStringLiteral("UsuarioPerfilAniList"));
        _usuarioPerfilAniList_->setTextInteractionFlags(Qt::TextSelectableByMouse);
        _biografiaPerfilAniList_ = new QLabel(
            T(QStringLiteral("Conecta tu cuenta de AniList desde Configuración para consultar tu perfil.")), panel);
        _biografiaPerfilAniList_->setObjectName(QStringLiteral("BiografiaPerfilAniList"));
        _biografiaPerfilAniList_->setTextFormat(Qt::PlainText);
        _biografiaPerfilAniList_->setTextInteractionFlags(Qt::TextSelectableByMouse);
        _biografiaPerfilAniList_->setWordWrap(true);
        datos->addWidget(_usuarioPerfilAniList_);
        datos->addWidget(_biografiaPerfilAniList_);
        datos->addStretch();

        auto* acciones = new QVBoxLayout;
        _botonActualizarPerfilAniList_ = new QPushButton(T(QStringLiteral("Actualizar perfil")), panel);
        _botonActualizarPerfilAniList_->setObjectName(QStringLiteral("ActualizarPerfilAniList"));
        _botonActualizarPerfilAniList_->setEnabled(false);
        _botonAbrirPerfilAniList_ = new QPushButton(T(QStringLiteral("Abrir en AniList")), panel);
        _botonAbrirPerfilAniList_->setObjectName(QStringLiteral("AbrirPerfilAniList"));
        _botonAbrirPerfilAniList_->setEnabled(false);
        acciones->addWidget(_botonActualizarPerfilAniList_);
        acciones->addWidget(_botonAbrirPerfilAniList_);
        acciones->addStretch();

        contenido->addWidget(_avatarPerfilAniList_);
        contenido->addLayout(datos, 1);
        contenido->addLayout(acciones);
        layout->addWidget(panel);

        auto* estadisticas = new QGridLayout;
        estadisticas->setSpacing(12);
        estadisticas->addWidget(
            CrearTarjeta(
                QStringLiteral("Animes"), _animesPerfilAniList_, T(QStringLiteral("Títulos registrados")), pagina),
            0,
            0);
        _animesPerfilAniList_->setObjectName(QStringLiteral("AnimesPerfilAniList"));
        estadisticas->addWidget(
            CrearTarjeta(
                QStringLiteral("Episodios"), _episodiosPerfilAniList_, T(QStringLiteral("Episodios vistos")), pagina),
            0,
            1);
        _episodiosPerfilAniList_->setObjectName(QStringLiteral("EpisodiosPerfilAniList"));
        estadisticas->addWidget(CrearTarjeta(QStringLiteral("Tiempo"),
                                             _tiempoPerfilAniList_,
                                             T(QStringLiteral("Tiempo total de visionado")),
                                             pagina),
                                0,
                                2);
        _tiempoPerfilAniList_->setObjectName(QStringLiteral("TiempoPerfilAniList"));
        layout->addLayout(estadisticas);

        _estadoPerfilAniList_ =
            new QLabel(T(QStringLiteral("Conecta una cuenta de AniList para consultar sus estadísticas.")), pagina);
        _estadoPerfilAniList_->setObjectName(QStringLiteral("EstadoPerfilAniList"));
        _estadoPerfilAniList_->setWordWrap(true);
        layout->addWidget(_estadoPerfilAniList_);
        layout->addStretch();

        connect(
            _botonActualizarPerfilAniList_, &QPushButton::clicked, this, &VentanaPrincipal::ActualizarPerfilAniList);
        connect(_botonAbrirPerfilAniList_, &QPushButton::clicked, this, &VentanaPrincipal::AbrirPerfilAniList);
        return pagina;
    }

    void VentanaPrincipal::CambiarPagina(const int pagina, const int estadoLista, const bool registrar)
    {
        if (!paginas_ || pagina < 0 || pagina >= paginas_->count())
            return;
        const int estado = pagina == Lista && estadoLista >= 0 && estadoLista <= 4 ? estadoLista : -1;
        if (auto* item = BuscarNavegacion(pagina, estado))
        {
            sincronizandoNavegacion_ = true;
            navegacion_->setCurrentItem(item);
            sincronizandoNavegacion_ = false;
        }
        if (registrar && paginaActual_ != pagina)
        {
            while (historialPaginas_.size() > indiceHistorial_ + 1)
                historialPaginas_.removeLast();
            historialPaginas_.append(pagina);
            indiceHistorial_ = historialPaginas_.size() - 1;
        }
        else if (historialPaginas_.isEmpty())
        {
            historialPaginas_.append(pagina);
            indiceHistorial_ = 0;
        }
        paginaActual_ = pagina;
        estadoListaActual_ = estado;
        paginas_->setCurrentIndex(pagina);
        if (pagina == Lista)
        {
            etiquetaEstadoLista_->setText(T(QStringLiteral("Filtro actual: %1")).arg(NombreEstado(estado)));
            ActualizarTablaListaAnime();
        }
        else if (pagina == Perfil && clienteAniList_.EstaAutenticado() &&
                 (!_perfilCargadoAniList_ || _perfilAniList_.usuario != clienteAniList_.Usuario()))
            ActualizarPerfilAniList();
        configuracion_.Establecer(QString::fromLatin1(ClavePagina), paginaActual_);
        configuracion_.Establecer(QString::fromLatin1(ClaveEstado), estadoListaActual_);
        ActualizarHistorial();
    }

    void VentanaPrincipal::IrAtras()
    {
        if (indiceHistorial_ <= 0) return;
        --indiceHistorial_;
        CambiarPagina(historialPaginas_.at(indiceHistorial_), -1, false);
    }

    void VentanaPrincipal::IrAdelante()
    {
        if (indiceHistorial_ < 0 || indiceHistorial_ + 1 >= historialPaginas_.size()) return;
        ++indiceHistorial_;
        CambiarPagina(historialPaginas_.at(indiceHistorial_), -1, false);
    }

    void VentanaPrincipal::ActualizarHistorial()
    {
        botonAtras_->setEnabled(indiceHistorial_ > 0);
        botonAdelante_->setEnabled(indiceHistorial_ >= 0 && indiceHistorial_ + 1 < historialPaginas_.size());
    }

    void VentanaPrincipal::ActualizarTablaHistorial()
    {
        if (!tablaHistorial_ || !etiquetaEstadoHistorial_)
            return;

        const auto& entradas = historial_.Entradas();
        tablaHistorial_->setUpdatesEnabled(false);
        tablaHistorial_->setRowCount(static_cast<int>(entradas.size()));
        for (qsizetype indice = 0; indice < entradas.size(); ++indice)
        {
            const Multimedia::EntradaHistorialMultimedia& entrada = entradas.at(indice);
            tablaHistorial_->setItem(static_cast<int>(indice), 0, new QTableWidgetItem(entrada.contenido));
            tablaHistorial_->setItem(static_cast<int>(indice), 1, new QTableWidgetItem(entrada.aplicacion));
            auto* fecha = new QTableWidgetItem(entrada.fecha.toString(QStringLiteral("dd/MM/yyyy HH:mm:ss")));
            fecha->setTextAlignment(Qt::AlignCenter);
            fecha->setToolTip(entrada.fecha.toString(Qt::ISODateWithMs));
            tablaHistorial_->setItem(static_cast<int>(indice), 2, fecha);
        }
        tablaHistorial_->setUpdatesEnabled(true);

        const int cantidad = static_cast<int>(entradas.size());
        if (accionExportarHistorial_)
            accionExportarHistorial_->setEnabled(cantidad > 0);
        if (accionLimpiarHistorial_)
            accionLimpiarHistorial_->setEnabled(cantidad > 0);

        AplicarFiltrosHistorial();
    }

    /// <summary>
    /// Filtra las detecciones visibles por texto y fecha sin eliminar entradas del historial persistido.
    /// </summary>
    void VentanaPrincipal::AplicarFiltrosHistorial()
    {
        if (!tablaHistorial_ || !etiquetaEstadoHistorial_ || !_filtroTextoHistorial || !_filtroPeriodoHistorial) return;

        const auto& entradas = historial_.Entradas();
        const QString consulta = _filtroTextoHistorial->text().trimmed();
        const int periodo = _filtroPeriodoHistorial->currentData().toInt();
        const QDateTime ahora = QDateTime::currentDateTime();
        const QDateTime limite = periodo > 1 ? ahora.addDays(-periodo) : QDateTime{};
        int visibles = 0;

        for (qsizetype indice = 0; indice < entradas.size(); ++indice)
        {
            const Multimedia::EntradaHistorialMultimedia& entrada = entradas.at(indice);
            const QDateTime fecha = entrada.fecha.toLocalTime();
            const QString fechaTexto = fecha.toString(QStringLiteral("dd/MM/yyyy HH:mm:ss"));
            const bool coincideTexto = consulta.isEmpty() ||
                                       entrada.contenido.contains(consulta, Qt::CaseInsensitive) ||
                                       entrada.aplicacion.contains(consulta, Qt::CaseInsensitive) ||
                                       fechaTexto.contains(consulta, Qt::CaseInsensitive);
            bool coincideFecha = true;

            if (periodo == 1) coincideFecha = fecha.date() == ahora.date();
            else if (periodo > 1) coincideFecha = fecha >= limite && fecha <= ahora;

            const bool visible = coincideTexto && coincideFecha;
            tablaHistorial_->setRowHidden(static_cast<int>(indice), !visible);
            if (visible) ++visibles;
        }

        const int filaActual = tablaHistorial_->currentRow();
        if (filaActual >= 0 && tablaHistorial_->isRowHidden(filaActual)) tablaHistorial_->setCurrentCell(-1, -1);

        const int cantidad = static_cast<int>(entradas.size());
        const bool filtrosActivos = !consulta.isEmpty() || periodo != 0;
        if (cantidad == 0)
            etiquetaEstadoHistorial_->setText(T(QStringLiteral(
                "Todavía no hay detecciones guardadas. Se mostrarán cuando el monitor identifique un contenido.")));
        else if (filtrosActivos && visibles == 0)
            etiquetaEstadoHistorial_->setText(T(QStringLiteral("No hay detecciones que coincidan con los filtros.")));
        else if (filtrosActivos)
            etiquetaEstadoHistorial_->setText(
                T(QStringLiteral("Mostrando %1 de %2 detecciones.")).arg(visibles).arg(cantidad));
        else
            etiquetaEstadoHistorial_->setText(
                T(QStringLiteral("%1 detecciones guardadas localmente. El historial conserva los cambios notificados "
                                 "por el monitor."))
                    .arg(cantidad));

        ActualizarAccionesHistorial();
    }

    void VentanaPrincipal::ActualizarAccionesHistorial()
    {
        const int fila = tablaHistorial_ ? tablaHistorial_->currentRow() : -1;
        const bool seleccionValida = fila >= 0 && fila < historial_.Entradas().size();
        if (accionEliminarEntradaHistorial_) accionEliminarEntradaHistorial_->setEnabled(seleccionValida);
        if (accionDetallesHistorial_) accionDetallesHistorial_->setEnabled(seleccionValida);
    }

    void VentanaPrincipal::SincronizarListaAniList()
    {
        if (sincronizandoAniList_)
            return;
        if (!clienteAniList_.EstaAutenticado())
        {
            statusBar()->showMessage(T(QStringLiteral("Conecta una cuenta de AniList desde Configuración.")));
            ActualizarEstadoSincronizacion();
            return;
        }

        sincronizandoAniList_ = true;
        ActualizarEstadoSincronizacion();
        statusBar()->showMessage(T(QStringLiteral("Descargando tu lista de AniList...")));
        clienteAniList_.DescargarLista();
    }

    void VentanaPrincipal::ActualizarEstadoSincronizacion()
    {
        const bool conectada = clienteAniList_.EstaAutenticado();
        const QString usuario = clienteAniList_.Usuario();
        const bool disponible = conectada && !sincronizandoAniList_;
        const bool cambioCuenta = _perfilCargadoAniList_ && _perfilAniList_.usuario != usuario;
        if (!conectada || cambioCuenta)
        {
            _perfilAniList_ = {};
            _perfilCargadoAniList_ = false;
            RestablecerAvatarPerfil(conectada ? usuario : QString{});
            if (_usuarioPerfilAniList_) _usuarioPerfilAniList_->setText(T(QStringLiteral("Sin cuenta conectada")));
            if (_biografiaPerfilAniList_)
                _biografiaPerfilAniList_->setText(
                    T(QStringLiteral("Conecta tu cuenta de AniList desde Configuración para consultar tu perfil.")));
            if (_animesPerfilAniList_) _animesPerfilAniList_->setText(QStringLiteral("—"));
            if (_episodiosPerfilAniList_) _episodiosPerfilAniList_->setText(QStringLiteral("—"));
            if (_tiempoPerfilAniList_) _tiempoPerfilAniList_->setText(QStringLiteral("—"));
            if (_botonAbrirPerfilAniList_) _botonAbrirPerfilAniList_->setEnabled(false);
        }

        if (auto* itemPerfil = BuscarNavegacion(Perfil))
        {
            itemPerfil->setDisabled(!conectada);
            itemPerfil->setToolTip(0,
                                   conectada ? T(QStringLiteral("Consultar el perfil de AniList."))
                                             : T(QStringLiteral("Conecta una cuenta de AniList desde Configuración.")));
        }
        if (_accionPerfilMenu_) _accionPerfilMenu_->setEnabled(conectada);
        if (_botonPerfil_)
        {
            _botonPerfil_->setEnabled(conectada);
            _botonPerfil_->setText(conectada && !usuario.isEmpty() ? usuario.left(1).toUpper() : QStringLiteral("V"));
            _botonPerfil_->setToolTip(conectada
                                          ? T(QStringLiteral("Perfil de %1")).arg(usuario)
                                          : T(QStringLiteral("Conecta una cuenta de AniList para abrir el perfil.")));
        }
        if (_botonActualizarPerfilAniList_)
            _botonActualizarPerfilAniList_->setEnabled(conectada && !_descargandoPerfilAniList_);
        if (!conectada && paginaActual_ == Perfil) CambiarPagina(Inicio);

        if (botonSincronizarAniList_)
        {
            botonSincronizarAniList_->setEnabled(disponible);
            botonSincronizarAniList_->setText(sincronizandoAniList_ ? T(QStringLiteral("Sincronizando..."))
                                                                    : T(QStringLiteral("Sincronizar")));
            botonSincronizarAniList_->setToolTip(
                conectada ? T(QStringLiteral("Importar y actualizar tu lista desde AniList."))
                          : T(QStringLiteral("Conecta una cuenta de AniList desde Configuración.")));
        }
        if (accionSincronizarAniList_)
        {
            accionSincronizarAniList_->setEnabled(disponible);
            accionSincronizarAniList_->setText(sincronizandoAniList_ ? T(QStringLiteral("Sincronizando..."))
                                                                     : T(QStringLiteral("Sincronizar")));
        }
        ActualizarAccionesListaAnime();
        ActualizarAccionesBusqueda();
        if (conectada && paginaActual_ == Perfil && !_descargandoPerfilAniList_ &&
            (!_perfilCargadoAniList_ || _perfilAniList_.usuario != usuario))
            ActualizarPerfilAniList();
    }

    void VentanaPrincipal::ActualizarPerfilAniList()
    {
        if (_descargandoPerfilAniList_) return;
        if (!clienteAniList_.EstaAutenticado())
        {
            ActualizarEstadoSincronizacion();
            if (_estadoPerfilAniList_)
                _estadoPerfilAniList_->setText(T(QStringLiteral("Conecta una cuenta de AniList desde Configuración.")));
            return;
        }

        _descargandoPerfilAniList_ = true;
        if (_botonActualizarPerfilAniList_) _botonActualizarPerfilAniList_->setEnabled(false);
        if (_estadoPerfilAniList_)
            _estadoPerfilAniList_->setText(T(QStringLiteral("Consultando tu perfil de AniList...")));
        clienteAniList_.DescargarPerfil();
    }

    void VentanaPrincipal::RestablecerAvatarPerfil(const QString& usuario)
    {
        if (_solicitudAvatarPerfil_)
        {
            QNetworkReply* anterior = _solicitudAvatarPerfil_;
            _solicitudAvatarPerfil_ = nullptr;
            anterior->abort();
        }

        if (_avatarPerfilAniList_)
        {
            _avatarPerfilAniList_->setPixmap(QPixmap{});
            _avatarPerfilAniList_->setText(usuario.isEmpty() ? QStringLiteral("A") : usuario.left(1).toUpper());
            _avatarPerfilAniList_->setToolTip({});
        }
    }

    void VentanaPrincipal::DescargarAvatarPerfil(const QString& url, const QString& usuario)
    {
        RestablecerAvatarPerfil(usuario);
        const QUrl direccion(url);
        if (!_redAvatarPerfil_ || !_avatarPerfilAniList_ || !Anime::ClienteAniList::UrlAvatarSegura(direccion)) return;

        constexpr qint64 MaximoBytesAvatar = 2 * 1024 * 1024;
        QNetworkRequest peticion(direccion);
        peticion.setTransferTimeout(10000);
        peticion.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);

        QNetworkReply* respuesta = _redAvatarPerfil_->get(peticion);
        respuesta->setReadBufferSize(MaximoBytesAvatar + 1);
        _solicitudAvatarPerfil_ = respuesta;

        connect(respuesta,
                &QNetworkReply::metaDataChanged,
                this,
                [respuesta]()
                {
                    const qint64 longitud = respuesta->header(QNetworkRequest::ContentLengthHeader).toLongLong();
                    if (longitud > MaximoBytesAvatar) respuesta->abort();
                });
        connect(respuesta,
                &QIODevice::readyRead,
                this,
                [respuesta]()
                {
                    if (respuesta->bytesAvailable() > MaximoBytesAvatar) respuesta->abort();
                });
        connect(respuesta,
                &QNetworkReply::finished,
                this,
                [this, respuesta, usuario]()
                {
                    if (_solicitudAvatarPerfil_ != respuesta)
                    {
                        respuesta->deleteLater();
                        return;
                    }
                    _solicitudAvatarPerfil_ = nullptr;

                    const bool descargaValida = respuesta->error() == QNetworkReply::NoError &&
                                                Anime::ClienteAniList::UrlAvatarSegura(respuesta->url());
                    const QByteArray contenido = descargaValida ? respuesta->readAll() : QByteArray{};
                    respuesta->deleteLater();
                    if (!descargaValida || contenido.isEmpty() || contenido.size() > 2 * 1024 * 1024) return;

                    QBuffer buffer;
                    buffer.setData(contenido);
                    if (!buffer.open(QIODevice::ReadOnly)) return;

                    QImageReader lector(&buffer);
                    lector.setAutoTransform(true);
                    const QByteArray formato = lector.format().toLower();
                    const bool formatoAdmitido =
                        formato == QByteArrayLiteral("png") || formato == QByteArrayLiteral("jpg") ||
                        formato == QByteArrayLiteral("jpeg") || formato == QByteArrayLiteral("webp");
                    const QSize dimensiones = lector.size();
                    const qint64 pixeles = static_cast<qint64>(dimensiones.width()) * dimensiones.height();
                    if (!formatoAdmitido || !dimensiones.isValid() || dimensiones.width() > 2048 ||
                        dimensiones.height() > 2048 || pixeles > 4 * 1024 * 1024)
                        return;

                    const QImage imagen = lector.read();
                    if (imagen.isNull() || !_avatarPerfilAniList_ || !_perfilCargadoAniList_ ||
                        _perfilAniList_.usuario != usuario)
                        return;

                    const qreal escala = _avatarPerfilAniList_->devicePixelRatioF();
                    const QSize tamano(static_cast<int>(_avatarPerfilAniList_->width() * escala),
                                       static_cast<int>(_avatarPerfilAniList_->height() * escala));
                    QPixmap avatar = CrearAvatarCircular(imagen, tamano);
                    avatar.setDevicePixelRatio(escala);
                    _avatarPerfilAniList_->setText({});
                    _avatarPerfilAniList_->setPixmap(avatar);
                    _avatarPerfilAniList_->setToolTip(usuario);
                });
    }

    void VentanaPrincipal::CompletarPerfilAniList(const bool correcta,
                                                  const Anime::PerfilAniList& perfil,
                                                  const QString& error)
    {
        _descargandoPerfilAniList_ = false;
        if (!clienteAniList_.EstaAutenticado())
        {
            ActualizarEstadoSincronizacion();
            return;
        }

        if (!correcta)
        {
            if (_estadoPerfilAniList_)
                _estadoPerfilAniList_->setText(T(QStringLiteral("No se pudo actualizar el perfil: %1")).arg(error));
            if (_botonActualizarPerfilAniList_) _botonActualizarPerfilAniList_->setEnabled(true);
            statusBar()->showMessage(T(QStringLiteral("No se pudo actualizar el perfil de AniList.")), 5000);
            return;
        }
        if (perfil.usuario != clienteAniList_.Usuario())
        {
            if (_estadoPerfilAniList_)
                _estadoPerfilAniList_->setText(
                    T(QStringLiteral("La respuesta recibida no pertenece a la cuenta conectada.")));
            if (_botonActualizarPerfilAniList_) _botonActualizarPerfilAniList_->setEnabled(true);
            return;
        }

        _perfilAniList_ = perfil;
        _perfilCargadoAniList_ = true;
        DescargarAvatarPerfil(perfil.avatar, perfil.usuario);
        if (_usuarioPerfilAniList_) _usuarioPerfilAniList_->setText(perfil.usuario);
        if (_biografiaPerfilAniList_)
            _biografiaPerfilAniList_->setText(perfil.biografia.isEmpty()
                                                  ? T(QStringLiteral("Este usuario no ha añadido una biografía."))
                                                  : perfil.biografia);
        if (_animesPerfilAniList_) _animesPerfilAniList_->setText(QLocale().toString(perfil.animesRegistrados));
        if (_episodiosPerfilAniList_) _episodiosPerfilAniList_->setText(QLocale().toString(perfil.episodiosVistos));
        if (_tiempoPerfilAniList_)
            _tiempoPerfilAniList_->setText(
                T(QStringLiteral("%1 h %2 min")).arg(perfil.minutosVistos / 60).arg(perfil.minutosVistos % 60));
        if (_estadoPerfilAniList_)
            _estadoPerfilAniList_->setText(T(QStringLiteral("Perfil actualizado desde AniList.")));
        if (_botonActualizarPerfilAniList_) _botonActualizarPerfilAniList_->setEnabled(true);
        if (_botonAbrirPerfilAniList_)
        {
            const QUrl url(perfil.url);
            _botonAbrirPerfilAniList_->setEnabled(url.isValid() && url.scheme() == QStringLiteral("https") &&
                                                  url.host() == QStringLiteral("anilist.co"));
        }
        if (_botonPerfil_) _botonPerfil_->setText(perfil.usuario.left(1).toUpper());
        statusBar()->showMessage(T(QStringLiteral("Perfil de AniList actualizado.")), 5000);
    }

    void VentanaPrincipal::AbrirPerfilAniList()
    {
        if (!_perfilCargadoAniList_) return;
        const QUrl url(_perfilAniList_.url);
        if (!url.isValid() || url.scheme() != QStringLiteral("https") || url.host() != QStringLiteral("anilist.co"))
        {
            statusBar()->showMessage(T(QStringLiteral("AniList no devolvió una dirección de perfil válida.")), 5000);
            return;
        }
        QDesktopServices::openUrl(url);
    }

    void VentanaPrincipal::CompletarGuardadoAniList(
        const QString& identificadorLocal, const bool correcta,
        const int identificadorEntradaAniList, const QString& error)
    {
        const OperacionListaAniList operacion = _operacionListaAniList;
        if ((operacion != OperacionListaAniList::Guardar && operacion != OperacionListaAniList::Alta) ||
            _entradaPendienteAniList.identificador != identificadorLocal)
            return;

        Anime::EntradaListaAnime entrada = _entradaPendienteAniList;
        _entradaPendienteAniList = {};
        _operacionListaAniList = OperacionListaAniList::Ninguna;
        sincronizandoAniList_ = false;
        ActualizarEstadoSincronizacion();

        if (!correcta)
        {
            statusBar()->showMessage(operacion == OperacionListaAniList::Alta
                                         ? T(QStringLiteral("No se pudo añadir el anime a AniList."))
                                         : T(QStringLiteral("No se pudieron guardar los cambios en AniList.")));
            QMessageBox::warning(this, QStringLiteral("AniList"), error);
            return;
        }

        entrada.identificadorEntradaAniList = identificadorEntradaAniList;
        QString errorLocal;
        const bool guardada = operacion == OperacionListaAniList::Alta
                                  ? listaAnime_.Agregar(std::move(entrada), &errorLocal)
                                  : listaAnime_.Actualizar(std::move(entrada), &errorLocal);
        if (!guardada)
        {
            QMessageBox::warning(
                this,
                QStringLiteral("AniList"),
                T(QStringLiteral("AniList guardó la entrada, pero Vesta no pudo actualizar la lista local: %1"))
                    .arg(errorLocal));
            return;
        }

        ActualizarTablaListaAnime();
        ActualizarAccionesBusqueda();
        statusBar()->showMessage(operacion == OperacionListaAniList::Alta
                                     ? T(QStringLiteral("Anime añadido a Vesta y AniList."))
                                     : T(QStringLiteral("Cambios guardados en Vesta y AniList.")),
                                 5000);
    }

    void VentanaPrincipal::CompletarEliminacionAniList(
        const QString& identificadorLocal, const bool correcta, const QString& error)
    {
        if (_operacionListaAniList != OperacionListaAniList::Eliminar ||
            _entradaPendienteAniList.identificador != identificadorLocal)
            return;

        _entradaPendienteAniList = {};
        _operacionListaAniList = OperacionListaAniList::Ninguna;
        sincronizandoAniList_ = false;
        ActualizarEstadoSincronizacion();

        if (!correcta)
        {
            statusBar()->showMessage(T(QStringLiteral("No se pudo eliminar la entrada de AniList.")));
            QMessageBox::warning(this, QStringLiteral("AniList"), error);
            return;
        }

        QString errorLocal;
        if (!listaAnime_.Eliminar(identificadorLocal, &errorLocal))
        {
            QMessageBox::warning(
                this,
                QStringLiteral("AniList"),
                T(QStringLiteral("AniList eliminó la entrada, pero Vesta no pudo retirarla de la lista local: %1"))
                    .arg(errorLocal));
            return;
        }

        ActualizarTablaListaAnime();
        statusBar()->showMessage(T(QStringLiteral("Anime eliminado de Vesta y AniList.")), 5000);
    }

    void VentanaPrincipal::BuscarAnimeAniList()
    {
        if (!busquedaGlobal_ || _buscandoAniList) return;

        const QString consulta = busquedaGlobal_->text().trimmed();
        CambiarPagina(Busqueda);
        _consultaBusqueda_ = consulta;
        _buscandoAniList = true;
        busquedaGlobal_->setEnabled(false);
        if (_tablaResultadosBusqueda)
        {
            _tablaResultadosBusqueda->setUpdatesEnabled(false);
            _tablaResultadosBusqueda->setRowCount(0);
            _tablaResultadosBusqueda->setUpdatesEnabled(true);
        }
        ActualizarFiltrosBusqueda({});
        AplicarFiltrosBusqueda();
        if (_etiquetaEstadoBusqueda)
            _etiquetaEstadoBusqueda->setText(T(QStringLiteral("Buscando en el catálogo de AniList...")));
        ActualizarAccionesBusqueda();
        clienteAniList_.BuscarAnime(consulta);
    }

    void VentanaPrincipal::CompletarBusquedaAniList(const bool correcta,
                                                    const QString& consulta,
                                                    const QVector<Anime::ResultadoBusquedaAniList>& resultados,
                                                    const QString& error)
    {
        _buscandoAniList = false;
        if (busquedaGlobal_) busquedaGlobal_->setEnabled(true);

        if (!_tablaResultadosBusqueda || !_etiquetaEstadoBusqueda) return;

        _tablaResultadosBusqueda->setUpdatesEnabled(false);
        _tablaResultadosBusqueda->setRowCount(0);
        if (!correcta)
        {
            _etiquetaEstadoBusqueda->setText(error);
            _tablaResultadosBusqueda->setUpdatesEnabled(true);
            ActualizarFiltrosBusqueda({});
            ActualizarTarjetasBusqueda();
            ActualizarAccionesBusqueda();
            return;
        }

        for (const Anime::ResultadoBusquedaAniList& resultado : resultados)
        {
            const int fila = _tablaResultadosBusqueda->rowCount();
            _tablaResultadosBusqueda->insertRow(fila);

            auto* titulo = new QTableWidgetItem(resultado.titulo);
            titulo->setData(Qt::UserRole, resultado.identificador);
            titulo->setData(Qt::UserRole + 1, resultado.episodios);
            titulo->setData(RolBusquedaAnio, resultado.anio);
            titulo->setData(RolBusquedaTemporada, resultado.temporada);
            titulo->setData(RolBusquedaFormato, resultado.formato);
            titulo->setData(RolBusquedaEstado, resultado.estado);
            titulo->setData(RolBusquedaPuntuacion, resultado.puntuacionMedia);
            _tablaResultadosBusqueda->setItem(fila, 0, titulo);

            auto* formato = new QTableWidgetItem(NombreFormatoAniList(resultado.formato));
            formato->setTextAlignment(Qt::AlignCenter);
            _tablaResultadosBusqueda->setItem(fila, 1, formato);

            auto* temporada = new QTableWidgetItem(NombreTemporadaAniList(resultado.temporada, resultado.anio));
            temporada->setTextAlignment(Qt::AlignCenter);
            _tablaResultadosBusqueda->setItem(fila, 2, temporada);

            auto* episodios = new QTableWidgetItem(resultado.episodios > 0 ? QString::number(resultado.episodios)
                                                                           : QStringLiteral("—"));
            episodios->setTextAlignment(Qt::AlignCenter);
            _tablaResultadosBusqueda->setItem(fila, 3, episodios);

            auto* puntuacion = new QTableWidgetItem(resultado.puntuacionMedia >= 0
                                                        ? QStringLiteral("%1/100").arg(resultado.puntuacionMedia)
                                                        : QStringLiteral("—"));
            puntuacion->setTextAlignment(Qt::AlignCenter);
            _tablaResultadosBusqueda->setItem(fila, 4, puntuacion);

            auto* estado = new QTableWidgetItem(NombreEstadoAniList(resultado.estado));
            estado->setTextAlignment(Qt::AlignCenter);
            _tablaResultadosBusqueda->setItem(fila, 5, estado);
        }
        _tablaResultadosBusqueda->setUpdatesEnabled(true);

        _consultaBusqueda_ = consulta;
        ActualizarFiltrosBusqueda(resultados);
        OrdenarResultadosBusqueda(_columnaOrdenBusqueda_, _ordenDescendenteBusqueda_);
    }

    void VentanaPrincipal::AgregarResultadoBusqueda()
    {
        if (!_tablaResultadosBusqueda || _buscandoAniList || sincronizandoAniList_ ||
            _tablaResultadosBusqueda->currentRow() < 0 ||
            _tablaResultadosBusqueda->isRowHidden(_tablaResultadosBusqueda->currentRow()))
            return;

        const QTableWidgetItem* titulo = _tablaResultadosBusqueda->item(_tablaResultadosBusqueda->currentRow(), 0);
        if (!titulo) return;

        bool identificadorValido = false;
        const int identificadorAniList = titulo->data(Qt::UserRole).toInt(&identificadorValido);
        if (!identificadorValido || identificadorAniList <= 0) return;

        Anime::EntradaListaAnime entrada;
        entrada.titulo = titulo->text();
        entrada.episodiosTotales = titulo->data(Qt::UserRole + 1).toInt();
        if (YaEstaEnLista(listaAnime_.Entradas(), identificadorAniList, entrada.titulo))
        {
            ActualizarAccionesBusqueda();
            statusBar()->showMessage(T(QStringLiteral("Ese anime ya está en tu lista.")), 4000);
            return;
        }

        if (!EditarEntradaListaAnime(this, entrada, true)) return;

        if (YaEstaEnLista(listaAnime_.Entradas(), identificadorAniList, entrada.titulo))
        {
            QMessageBox::information(
                this, T(QStringLiteral("Añadir anime")), T(QStringLiteral("Ese anime ya forma parte de tu lista.")));
            ActualizarAccionesBusqueda();
            return;
        }

        if (clienteAniList_.EstaAutenticado())
        {
            entrada.identificador = QStringLiteral("catalogo-%1").arg(identificadorAniList);
            entrada.identificadorAniList = identificadorAniList;
            _entradaPendienteAniList = entrada;
            _operacionListaAniList = OperacionListaAniList::Alta;
            sincronizandoAniList_ = true;
            ActualizarEstadoSincronizacion();
            statusBar()->showMessage(T(QStringLiteral("Añadiendo anime a AniList...")));
            clienteAniList_.GuardarEntrada(_entradaPendienteAniList);
            return;
        }

        QString error;
        if (!listaAnime_.Agregar(std::move(entrada), &error))
        {
            QMessageBox::warning(this, T(QStringLiteral("Añadir anime")), error);
            return;
        }

        ActualizarTablaListaAnime();
        ActualizarAccionesBusqueda();
        statusBar()->showMessage(T(QStringLiteral("Anime añadido a tu lista local.")), 4000);
    }

    void VentanaPrincipal::ActualizarFiltrosBusqueda(const QVector<Anime::ResultadoBusquedaAniList>& resultados)
    {
        if (!_filtroAnioBusqueda_ || !_filtroTemporadaBusqueda_ || !_filtroTipoBusqueda_ || !_filtroEstadoBusqueda_ ||
            !_filtroListaBusqueda_)
            return;

        const QSignalBlocker bloqueoAnio(_filtroAnioBusqueda_);
        const QSignalBlocker bloqueoTemporada(_filtroTemporadaBusqueda_);
        const QSignalBlocker bloqueoTipo(_filtroTipoBusqueda_);
        const QSignalBlocker bloqueoEstado(_filtroEstadoBusqueda_);
        const QSignalBlocker bloqueoLista(_filtroListaBusqueda_);

        _filtroAnioBusqueda_->clear();
        _filtroAnioBusqueda_->addItem(T(QStringLiteral("Año")), -1);
        _filtroTemporadaBusqueda_->clear();
        _filtroTemporadaBusqueda_->addItem(T(QStringLiteral("Temporada")), QString{});
        _filtroTipoBusqueda_->clear();
        _filtroTipoBusqueda_->addItem(T(QStringLiteral("Tipo")), QString{});
        _filtroEstadoBusqueda_->clear();
        _filtroEstadoBusqueda_->addItem(T(QStringLiteral("Estado")), QString{});
        _filtroListaBusqueda_->clear();
        _filtroListaBusqueda_->addItem(T(QStringLiteral("Mi lista")), 0);
        _filtroListaBusqueda_->addItem(T(QStringLiteral("En mi lista")), 1);
        _filtroListaBusqueda_->addItem(T(QStringLiteral("Fuera de mi lista")), 2);

        QVector<int> anios;
        QStringList temporadas;
        QStringList formatos;
        QStringList estados;
        for (const Anime::ResultadoBusquedaAniList& resultado : resultados)
        {
            if (resultado.anio > 0 && !anios.contains(resultado.anio)) anios.append(resultado.anio);
            if (!resultado.temporada.isEmpty() && !temporadas.contains(resultado.temporada))
                temporadas.append(resultado.temporada);
            if (!resultado.formato.isEmpty() && !formatos.contains(resultado.formato))
                formatos.append(resultado.formato);
            if (!resultado.estado.isEmpty() && !estados.contains(resultado.estado)) estados.append(resultado.estado);
        }

        std::sort(
            anios.begin(), anios.end(), [](const int izquierda, const int derecha) { return izquierda > derecha; });
        for (const int anio : anios) _filtroAnioBusqueda_->addItem(QString::number(anio), anio);

        const QStringList ordenTemporadas{
            QStringLiteral("WINTER"), QStringLiteral("SPRING"), QStringLiteral("SUMMER"), QStringLiteral("FALL")};
        for (const QString& temporada : ordenTemporadas)
        {
            if (temporadas.contains(temporada))
                _filtroTemporadaBusqueda_->addItem(NombreTemporadaAniList(temporada, 0), temporada);
        }

        const QStringList ordenFormatos{QStringLiteral("TV"),
                                        QStringLiteral("TV_SHORT"),
                                        QStringLiteral("MOVIE"),
                                        QStringLiteral("SPECIAL"),
                                        QStringLiteral("OVA"),
                                        QStringLiteral("ONA"),
                                        QStringLiteral("MUSIC")};
        for (const QString& formato : ordenFormatos)
        {
            if (formatos.contains(formato)) _filtroTipoBusqueda_->addItem(NombreFormatoAniList(formato), formato);
        }

        const QStringList ordenEstados{QStringLiteral("RELEASING"),
                                       QStringLiteral("FINISHED"),
                                       QStringLiteral("NOT_YET_RELEASED"),
                                       QStringLiteral("HIATUS"),
                                       QStringLiteral("CANCELLED")};
        for (const QString& estado : ordenEstados)
        {
            if (estados.contains(estado)) _filtroEstadoBusqueda_->addItem(NombreEstadoAniList(estado), estado);
        }

        const bool disponibles = !resultados.isEmpty();
        _filtroAnioBusqueda_->setEnabled(disponibles);
        _filtroTemporadaBusqueda_->setEnabled(disponibles);
        _filtroTipoBusqueda_->setEnabled(disponibles);
        _filtroEstadoBusqueda_->setEnabled(disponibles);
        _filtroListaBusqueda_->setEnabled(disponibles);
    }

    void VentanaPrincipal::AplicarFiltrosBusqueda()
    {
        if (!_tablaResultadosBusqueda) return;

        const int anio = _filtroAnioBusqueda_ ? _filtroAnioBusqueda_->currentData().toInt() : -1;
        const QString temporada =
            _filtroTemporadaBusqueda_ ? _filtroTemporadaBusqueda_->currentData().toString() : QString{};
        const QString formato = _filtroTipoBusqueda_ ? _filtroTipoBusqueda_->currentData().toString() : QString{};
        const QString estado = _filtroEstadoBusqueda_ ? _filtroEstadoBusqueda_->currentData().toString() : QString{};
        const int filtroLista = _filtroListaBusqueda_ ? _filtroListaBusqueda_->currentData().toInt() : 0;

        int cantidadVisible = 0;
        for (int fila = 0; fila < _tablaResultadosBusqueda->rowCount(); ++fila)
        {
            const QTableWidgetItem* titulo = _tablaResultadosBusqueda->item(fila, 0);
            bool coincide = titulo != nullptr;
            if (coincide && anio > 0) coincide = titulo->data(RolBusquedaAnio).toInt() == anio;
            if (coincide && !temporada.isEmpty()) coincide = titulo->data(RolBusquedaTemporada).toString() == temporada;
            if (coincide && !formato.isEmpty()) coincide = titulo->data(RolBusquedaFormato).toString() == formato;
            if (coincide && !estado.isEmpty()) coincide = titulo->data(RolBusquedaEstado).toString() == estado;
            if (coincide && filtroLista != 0)
            {
                const bool enLista =
                    YaEstaEnLista(listaAnime_.Entradas(), titulo->data(Qt::UserRole).toInt(), titulo->text());
                coincide = filtroLista == 1 ? enLista : !enLista;
            }

            _tablaResultadosBusqueda->setRowHidden(fila, !coincide);
            if (coincide) ++cantidadVisible;
        }

        const int filaActual = _tablaResultadosBusqueda->currentRow();
        if (filaActual >= 0 && _tablaResultadosBusqueda->isRowHidden(filaActual))
        {
            _tablaResultadosBusqueda->clearSelection();
            _tablaResultadosBusqueda->setCurrentCell(-1, -1);
        }

        if (_etiquetaEstadoBusqueda && !_consultaBusqueda_.isEmpty())
        {
            const int cantidadTotal = _tablaResultadosBusqueda->rowCount();
            if (cantidadTotal == 0)
                _etiquetaEstadoBusqueda->setText(
                    T(QStringLiteral("No se encontraron animes para «%1».")).arg(_consultaBusqueda_));
            else if (cantidadVisible == cantidadTotal)
                _etiquetaEstadoBusqueda->setText(
                    T(QStringLiteral("%1 resultados para «%2».")).arg(cantidadTotal).arg(_consultaBusqueda_));
            else
                _etiquetaEstadoBusqueda->setText(T(QStringLiteral("%1 de %2 resultados para «%3»."))
                                                     .arg(cantidadVisible)
                                                     .arg(cantidadTotal)
                                                     .arg(_consultaBusqueda_));
        }
        ActualizarTarjetasBusqueda();
        ActualizarAccionesBusqueda();
    }

    void VentanaPrincipal::ActualizarAccionesBusqueda()
    {
        if (!_botonAgregarResultadoBusqueda) return;

        const int fila = _tablaResultadosBusqueda ? _tablaResultadosBusqueda->currentRow() : -1;
        const QTableWidgetItem* titulo = fila >= 0 && !_tablaResultadosBusqueda->isRowHidden(fila)
                                             ? _tablaResultadosBusqueda->item(fila, 0)
                                             : nullptr;
        bool idValido = false;
        const int identificadorAniList = titulo ? titulo->data(Qt::UserRole).toInt(&idValido) : 0;
        const bool duplicado =
            titulo && idValido && YaEstaEnLista(listaAnime_.Entradas(), identificadorAniList, titulo->text());
        const bool disponible =
            titulo && idValido && identificadorAniList > 0 && !_buscandoAniList && !sincronizandoAniList_ && !duplicado;
        _botonAgregarResultadoBusqueda->setEnabled(disponible);
        _botonAgregarResultadoBusqueda->setText(duplicado ? T(QStringLiteral("Ya está en tu lista"))
                                                          : T(QStringLiteral("Añadir a mi lista")));

        if (_contenedorTarjetasBusqueda_)
        {
            const auto tarjetas =
                _contenedorTarjetasBusqueda_->findChildren<QPushButton*>(QStringLiteral("TarjetaResultadoBusqueda"));
            for (QPushButton* tarjeta : tarjetas)
                tarjeta->setChecked(tarjeta->property("filaResultado").toInt() == fila);
        }
    }

    void VentanaPrincipal::ActualizarTarjetasBusqueda()
    {
        if (!_tablaResultadosBusqueda || !_disposicionTarjetasBusqueda_ || !_contenedorTarjetasBusqueda_ ||
            !_estadoVacioTarjetasBusqueda_)
            return;

        while (QLayoutItem* elemento = _disposicionTarjetasBusqueda_->takeAt(0))
        {
            if (QWidget* widget = elemento->widget()) delete widget;
            delete elemento;
        }

        int cantidadVisible = 0;
        for (int fila = 0; fila < _tablaResultadosBusqueda->rowCount(); ++fila)
        {
            if (_tablaResultadosBusqueda->isRowHidden(fila)) continue;
            const auto* titulo = _tablaResultadosBusqueda->item(fila, 0);
            if (!titulo) continue;

            const QString tipo = _tablaResultadosBusqueda->item(fila, 1)
                                     ? _tablaResultadosBusqueda->item(fila, 1)->text()
                                     : QStringLiteral("—");
            const QString temporada = _tablaResultadosBusqueda->item(fila, 2)
                                          ? _tablaResultadosBusqueda->item(fila, 2)->text()
                                          : QStringLiteral("—");
            const QString episodios = _tablaResultadosBusqueda->item(fila, 3)
                                          ? _tablaResultadosBusqueda->item(fila, 3)->text()
                                          : QStringLiteral("—");
            const QString puntuacion = _tablaResultadosBusqueda->item(fila, 4)
                                           ? _tablaResultadosBusqueda->item(fila, 4)->text()
                                           : QStringLiteral("—");
            const QString estado = _tablaResultadosBusqueda->item(fila, 5)
                                       ? _tablaResultadosBusqueda->item(fila, 5)->text()
                                       : QStringLiteral("—");

            auto* tarjeta = new QPushButton(_contenedorTarjetasBusqueda_);
            tarjeta->setObjectName(QStringLiteral("TarjetaResultadoBusqueda"));
            tarjeta->setCheckable(true);
            tarjeta->setProperty("filaResultado", fila);
            tarjeta->setMinimumHeight(142);
            tarjeta->setToolTip(QStringLiteral("%1\n%2 · %3\n%4 episodios · %5\n%6")
                                    .arg(titulo->text(), tipo, temporada, episodios, puntuacion, estado));
            tarjeta->setAccessibleName(titulo->text());
            tarjeta->setAccessibleDescription(
                QStringLiteral("%1, %2, %3 episodios, %4, %5").arg(tipo, temporada, episodios, puntuacion, estado));

            auto* disposicionTarjeta = new QVBoxLayout(tarjeta);
            disposicionTarjeta->setContentsMargins(14, 12, 14, 12);
            disposicionTarjeta->setSpacing(6);

            auto* tituloTarjeta = new QLabel(titulo->text(), tarjeta);
            tituloTarjeta->setObjectName(QStringLiteral("TituloTarjetaResultadoBusqueda"));
            tituloTarjeta->setWordWrap(true);
            auto* datosTarjeta = new QLabel(QStringLiteral("%1 · %2").arg(tipo, temporada), tarjeta);
            datosTarjeta->setObjectName(QStringLiteral("DatosTarjetaResultadoBusqueda"));
            datosTarjeta->setWordWrap(true);
            auto* resumenTarjeta =
                new QLabel(T(QStringLiteral("Episodios: %1 · Puntuación: %2")).arg(episodios, puntuacion), tarjeta);
            resumenTarjeta->setObjectName(QStringLiteral("DatosTarjetaResultadoBusqueda"));
            resumenTarjeta->setWordWrap(true);
            auto* estadoTarjeta = new QLabel(estado, tarjeta);
            estadoTarjeta->setObjectName(QStringLiteral("EstadoTarjetaResultadoBusqueda"));
            estadoTarjeta->setWordWrap(true);

            disposicionTarjeta->addWidget(tituloTarjeta);
            disposicionTarjeta->addWidget(datosTarjeta);
            disposicionTarjeta->addWidget(resumenTarjeta);
            disposicionTarjeta->addWidget(estadoTarjeta);
            disposicionTarjeta->addStretch();

            const int indice = cantidadVisible++;
            _disposicionTarjetasBusqueda_->addWidget(tarjeta, indice / 3, indice % 3);
            connect(tarjeta,
                    &QPushButton::clicked,
                    this,
                    [this, fila]()
                    {
                        if (_tablaResultadosBusqueda && fila < _tablaResultadosBusqueda->rowCount())
                            _tablaResultadosBusqueda->setCurrentCell(fila, 0);
                        ActualizarAccionesBusqueda();
                    });
        }

        _contenedorTarjetasBusqueda_->setVisible(cantidadVisible > 0);
        _estadoVacioTarjetasBusqueda_->setVisible(cantidadVisible == 0);
        if (cantidadVisible == 0)
        {
            _estadoVacioTarjetasBusqueda_->setText(
                _tablaResultadosBusqueda->rowCount() == 0
                    ? T(QStringLiteral("Los resultados en tarjetas aparecerán aquí."))
                    : T(QStringLiteral("No hay resultados que coincidan con los filtros actuales.")));
        }
    }

    void VentanaPrincipal::OrdenarResultadosBusqueda(const int columna, const bool descendente)
    {
        if (!_tablaResultadosBusqueda) return;

        struct FilaOrdenada
        {
            QVector<QTableWidgetItem*> celdas;
            bool oculta{};
            QString titulo;
            QString tipo;
            QString estado;
            int fecha{};
            int episodios{};
            int puntuacion{-1};
        };

        const int filaSeleccionada = _tablaResultadosBusqueda->currentRow();
        const int idSeleccionado = filaSeleccionada >= 0 && _tablaResultadosBusqueda->item(filaSeleccionada, 0)
                                       ? _tablaResultadosBusqueda->item(filaSeleccionada, 0)->data(Qt::UserRole).toInt()
                                       : 0;
        QVector<FilaOrdenada> filas;
        filas.reserve(_tablaResultadosBusqueda->rowCount());

        for (int fila = 0; fila < _tablaResultadosBusqueda->rowCount(); ++fila)
        {
            FilaOrdenada entrada;
            entrada.oculta = _tablaResultadosBusqueda->isRowHidden(fila);
            auto* elementoTitulo = _tablaResultadosBusqueda->item(fila, 0);
            if (elementoTitulo)
            {
                entrada.titulo = elementoTitulo->text().toCaseFolded();
                entrada.tipo = elementoTitulo->data(RolBusquedaFormato).toString();
                entrada.estado = elementoTitulo->data(RolBusquedaEstado).toString();
                const QString temporada = elementoTitulo->data(RolBusquedaTemporada).toString();
                int ordenTemporada = 0;
                if (temporada == QStringLiteral("WINTER")) ordenTemporada = 1;
                else if (temporada == QStringLiteral("SPRING")) ordenTemporada = 2;
                else if (temporada == QStringLiteral("SUMMER")) ordenTemporada = 3;
                else if (temporada == QStringLiteral("FALL")) ordenTemporada = 4;
                entrada.fecha = elementoTitulo->data(RolBusquedaAnio).toInt() * 10 + ordenTemporada;
                entrada.episodios = elementoTitulo->data(Qt::UserRole + 1).toInt();
                entrada.puntuacion = elementoTitulo->data(RolBusquedaPuntuacion).toInt();
            }
            entrada.celdas.reserve(_tablaResultadosBusqueda->columnCount());
            for (int columnaActual = 0; columnaActual < _tablaResultadosBusqueda->columnCount(); ++columnaActual)
                entrada.celdas.append(_tablaResultadosBusqueda->takeItem(fila, columnaActual));
            filas.append(std::move(entrada));
        }

        const auto comparar = [columna](const FilaOrdenada& izquierda, const FilaOrdenada& derecha)
        {
            switch (columna)
            {
            case 1: return QString::compare(izquierda.tipo, derecha.tipo, Qt::CaseInsensitive);
            case 2: return izquierda.fecha < derecha.fecha ? -1 : izquierda.fecha > derecha.fecha ? 1 : 0;
            case 3:
                return izquierda.episodios < derecha.episodios ? -1 : izquierda.episodios > derecha.episodios ? 1 : 0;
            case 4:
                return izquierda.puntuacion < derecha.puntuacion   ? -1
                       : izquierda.puntuacion > derecha.puntuacion ? 1
                                                                   : 0;
            case 5: return QString::compare(izquierda.estado, derecha.estado, Qt::CaseInsensitive);
            default: return QString::compare(izquierda.titulo, derecha.titulo, Qt::CaseInsensitive);
            }
        };

        std::stable_sort(filas.begin(),
                         filas.end(),
                         [&](const FilaOrdenada& izquierda, const FilaOrdenada& derecha)
                         {
                             const int resultado = comparar(izquierda, derecha);
                             return descendente ? resultado > 0 : resultado < 0;
                         });

        _tablaResultadosBusqueda->setUpdatesEnabled(false);
        _tablaResultadosBusqueda->setRowCount(0);
        for (int indice = 0; indice < filas.size(); ++indice)
        {
            _tablaResultadosBusqueda->insertRow(indice);
            for (int columnaActual = 0; columnaActual < filas.at(indice).celdas.size(); ++columnaActual)
                _tablaResultadosBusqueda->setItem(indice, columnaActual, filas.at(indice).celdas.at(columnaActual));
            _tablaResultadosBusqueda->setRowHidden(indice, filas.at(indice).oculta);
        }
        _tablaResultadosBusqueda->setUpdatesEnabled(true);

        _columnaOrdenBusqueda_ = columna;
        _ordenDescendenteBusqueda_ = descendente;
        if (idSeleccionado > 0)
        {
            for (int fila = 0; fila < _tablaResultadosBusqueda->rowCount(); ++fila)
            {
                const auto* titulo = _tablaResultadosBusqueda->item(fila, 0);
                if (titulo && titulo->data(Qt::UserRole).toInt() == idSeleccionado)
                {
                    if (!_tablaResultadosBusqueda->isRowHidden(fila)) _tablaResultadosBusqueda->setCurrentCell(fila, 0);
                    break;
                }
            }
        }

        AplicarFiltrosBusqueda();
        if (_grupoOrdenBusqueda_)
        {
            for (QAction* accion : _grupoOrdenBusqueda_->actions())
            {
                const int accionColumna = accion->objectName() == QStringLiteral("OrdenBusquedaTitulo")       ? 0
                                          : accion->objectName() == QStringLiteral("OrdenBusquedaEpisodios")  ? 3
                                          : accion->objectName() == QStringLiteral("OrdenBusquedaPuntuacion") ? 4
                                                                                                              : 2;
                accion->setChecked(accionColumna == columna);
            }
        }
    }

    void VentanaPrincipal::CambiarVistaBusqueda(const int vista)
    {
        if (!_vistasResultadosBusqueda_) return;
        _vistasResultadosBusqueda_->setCurrentIndex(vista == 1 ? 1 : 0);
        ActualizarAccionesBusqueda();
    }

    void VentanaPrincipal::RestablecerFiltrosBusqueda()
    {
        for (QComboBox* filtro : {_filtroAnioBusqueda_,
                                  _filtroTemporadaBusqueda_,
                                  _filtroTipoBusqueda_,
                                  _filtroEstadoBusqueda_,
                                  _filtroListaBusqueda_})
        {
            if (filtro) filtro->setCurrentIndex(0);
        }
        OrdenarResultadosBusqueda(0, false);
    }

    void VentanaPrincipal::AgregarAnimeLista()
    {
        Anime::EntradaListaAnime entrada;
        if (estadoListaActual_ >= 0 && estadoListaActual_ <= 4)
            entrada.estado = static_cast<Anime::EstadoListaAnime>(estadoListaActual_);

        if (!EditarEntradaListaAnime(this, entrada, true))
            return;

        QString error;
        if (!listaAnime_.Agregar(std::move(entrada), &error))
        {
            QMessageBox::warning(this, T(QStringLiteral("Añadir anime")), error);
            return;
        }

        ActualizarTablaListaAnime();
        if (tablaListaAnime_ && tablaListaAnime_->rowCount() > 0)
            tablaListaAnime_->setCurrentCell(0, 0);
        statusBar()->showMessage(T(QStringLiteral("Anime añadido a tu lista personal.")), 4000);
    }

    void VentanaPrincipal::EditarAnimeLista()
    {
        if (!tablaListaAnime_ || tablaListaAnime_->currentRow() < 0 || sincronizandoAniList_)
            return;

        const auto* elemento = tablaListaAnime_->item(tablaListaAnime_->currentRow(), 0);
        if (!elemento)
            return;

        auto entrada = listaAnime_.Buscar(elemento->data(Qt::UserRole).toString());
        if (!entrada)
            return;

        const bool vinculadaAniList = entrada->identificadorAniList > 0 &&
            entrada->identificadorEntradaAniList > 0;
        if (vinculadaAniList && !clienteAniList_.EstaAutenticado())
        {
            QMessageBox::information(
                this,
                QStringLiteral("AniList"),
                T(QStringLiteral("Vuelve a conectar tu cuenta de AniList para editar esta entrada sincronizada.")));
            return;
        }

        if (!EditarEntradaListaAnime(this, *entrada, false))
            return;

        if (vinculadaAniList)
        {
            _entradaPendienteAniList = *entrada;
            _operacionListaAniList = OperacionListaAniList::Guardar;
            sincronizandoAniList_ = true;
            ActualizarEstadoSincronizacion();
            statusBar()->showMessage(T(QStringLiteral("Guardando los cambios en AniList...")));
            clienteAniList_.GuardarEntrada(_entradaPendienteAniList);
            return;
        }

        QString error;
        if (!listaAnime_.Actualizar(std::move(*entrada), &error))
        {
            QMessageBox::warning(this, T(QStringLiteral("Editar anime")), error);
            return;
        }

        ActualizarTablaListaAnime();
        statusBar()->showMessage(T(QStringLiteral("Cambios guardados en tu lista personal.")), 4000);
    }

    void VentanaPrincipal::EliminarAnimeLista()
    {
        if (!tablaListaAnime_ || tablaListaAnime_->currentRow() < 0 || sincronizandoAniList_)
            return;

        const auto* elemento = tablaListaAnime_->item(tablaListaAnime_->currentRow(), 0);
        if (!elemento)
            return;

        const QString identificador = elemento->data(Qt::UserRole).toString();
        const auto entrada = listaAnime_.Buscar(identificador);
        if (!entrada)
            return;

        const QString titulo = entrada->titulo;
        const bool vinculadaAniList = entrada->identificadorAniList > 0 &&
            entrada->identificadorEntradaAniList > 0;
        if (vinculadaAniList && !clienteAniList_.EstaAutenticado())
        {
            QMessageBox::information(
                this,
                QStringLiteral("AniList"),
                T(QStringLiteral("Vuelve a conectar tu cuenta de AniList para eliminar esta entrada sincronizada.")));
            return;
        }

        const auto respuesta =
            QMessageBox::question(this,
                                  T(QStringLiteral("Quitar anime")),
                                  T(QStringLiteral("¿Quieres quitar «%1» de tu lista personal?")).arg(titulo),
                                  QMessageBox::Yes | QMessageBox::No,
                                  QMessageBox::No);
        if (respuesta != QMessageBox::Yes)
            return;

        if (vinculadaAniList)
        {
            _entradaPendienteAniList = *entrada;
            _operacionListaAniList = OperacionListaAniList::Eliminar;
            sincronizandoAniList_ = true;
            ActualizarEstadoSincronizacion();
            statusBar()->showMessage(T(QStringLiteral("Eliminando la entrada de AniList...")));
            clienteAniList_.EliminarEntrada(_entradaPendienteAniList);
            return;
        }

        QString error;
        if (!listaAnime_.Eliminar(identificador, &error))
        {
            QMessageBox::warning(this, T(QStringLiteral("Quitar anime")), error);
            return;
        }

        ActualizarTablaListaAnime();
        statusBar()->showMessage(T(QStringLiteral("Anime eliminado de tu lista personal.")), 4000);
    }

    void VentanaPrincipal::ActualizarTablaListaAnime()
    {
        if (!tablaListaAnime_ || !etiquetaResumenListaAnime_)
            return;

        QString seleccion;
        if (const int fila = tablaListaAnime_->currentRow(); fila >= 0)
        {
            if (const auto* elemento = tablaListaAnime_->item(fila, 0))
                seleccion = elemento->data(Qt::UserRole).toString();
        }

        const QString filtro = filtroListaAnime_ ? filtroListaAnime_->text().trimmed() : QString{};
        const int cantidadTotal = static_cast<int>(listaAnime_.Entradas().size());
        QVector<const Anime::EntradaListaAnime*> entradasVisibles;
        entradasVisibles.reserve(listaAnime_.Entradas().size());
        for (const Anime::EntradaListaAnime& entrada : listaAnime_.Entradas())
        {
            if (estadoListaActual_ >= 0 &&
                static_cast<int>(entrada.estado) != estadoListaActual_)
                continue;
            if (!filtro.isEmpty() && !entrada.titulo.contains(filtro, Qt::CaseInsensitive))
                continue;
            entradasVisibles.append(&entrada);
        }

        const auto compararProgreso =
            [](const Anime::EntradaListaAnime& izquierda, const Anime::EntradaListaAnime& derecha)
        {
            const bool izquierdaConocida = izquierda.episodiosTotales > 0;
            const bool derechaConocida = derecha.episodiosTotales > 0;
            if (izquierdaConocida != derechaConocida) return izquierdaConocida;
            if (izquierdaConocida)
            {
                const qint64 progresoIzquierda =
                    static_cast<qint64>(izquierda.episodiosVistos) * derecha.episodiosTotales;
                const qint64 progresoDerecha =
                    static_cast<qint64>(derecha.episodiosVistos) * izquierda.episodiosTotales;
                if (progresoIzquierda != progresoDerecha) return progresoIzquierda > progresoDerecha;
            }
            return izquierda.episodiosVistos > derecha.episodiosVistos;
        };

        switch (criterioOrdenListaAnime_)
        {
        case CriterioOrdenListaAnime::Titulo:
            std::stable_sort(entradasVisibles.begin(),
                             entradasVisibles.end(),
                             [](const Anime::EntradaListaAnime* izquierda, const Anime::EntradaListaAnime* derecha)
                             { return QString::localeAwareCompare(izquierda->titulo, derecha->titulo) < 0; });
            break;
        case CriterioOrdenListaAnime::Progreso:
            std::stable_sort(
                entradasVisibles.begin(),
                entradasVisibles.end(),
                [&compararProgreso](const Anime::EntradaListaAnime* izquierda, const Anime::EntradaListaAnime* derecha)
                { return compararProgreso(*izquierda, *derecha); });
            break;
        case CriterioOrdenListaAnime::Puntuacion:
            std::stable_sort(entradasVisibles.begin(),
                             entradasVisibles.end(),
                             [](const Anime::EntradaListaAnime* izquierda, const Anime::EntradaListaAnime* derecha)
                             {
                                 const bool izquierdaSinPuntuacion = izquierda->puntuacion < 0;
                                 const bool derechaSinPuntuacion = derecha->puntuacion < 0;
                                 if (izquierdaSinPuntuacion != derechaSinPuntuacion) return !izquierdaSinPuntuacion;
                                 return izquierda->puntuacion > derecha->puntuacion;
                             });
            break;
        case CriterioOrdenListaAnime::UltimaActualizacion:
            std::stable_sort(entradasVisibles.begin(),
                             entradasVisibles.end(),
                             [](const Anime::EntradaListaAnime* izquierda, const Anime::EntradaListaAnime* derecha)
                             { return izquierda->ultimaActualizacion > derecha->ultimaActualizacion; });
            break;
        case CriterioOrdenListaAnime::Original: break;
        }

        int cantidadVisible = 0;
        tablaListaAnime_->setUpdatesEnabled(false);
        tablaListaAnime_->setRowCount(0);

        for (const Anime::EntradaListaAnime* referencia : entradasVisibles)
        {
            const Anime::EntradaListaAnime& entrada = *referencia;
            const int fila = tablaListaAnime_->rowCount();
            tablaListaAnime_->insertRow(fila);

            auto* titulo = new QTableWidgetItem(entrada.titulo);
            titulo->setData(Qt::UserRole, entrada.identificador);
            tablaListaAnime_->setItem(fila, 0, titulo);

            const QString progreso = entrada.episodiosTotales > 0
                ? QStringLiteral("%1 / %2").arg(entrada.episodiosVistos).arg(entrada.episodiosTotales)
                : QStringLiteral("%1 / ?").arg(entrada.episodiosVistos);
            auto* episodios = new QTableWidgetItem(progreso);
            episodios->setTextAlignment(Qt::AlignCenter);
            tablaListaAnime_->setItem(fila, 1, episodios);

            auto* puntuacion = new QTableWidgetItem(entrada.puntuacion < 0
                ? QStringLiteral("—") : QStringLiteral("%1 / 10").arg(entrada.puntuacion));
            puntuacion->setTextAlignment(Qt::AlignCenter);
            tablaListaAnime_->setItem(fila, 2, puntuacion);

            auto* estado = new QTableWidgetItem(NombreEstado(static_cast<int>(entrada.estado)));
            estado->setTextAlignment(Qt::AlignCenter);
            tablaListaAnime_->setItem(fila, 3, estado);

            auto* actualizacion = new QTableWidgetItem(
                entrada.ultimaActualizacion.toLocalTime().toString(QStringLiteral("dd/MM/yyyy HH:mm"))
            );
            actualizacion->setToolTip(entrada.ultimaActualizacion.toString(Qt::ISODateWithMs));
            actualizacion->setTextAlignment(Qt::AlignCenter);
            tablaListaAnime_->setItem(fila, 4, actualizacion);
            ++cantidadVisible;
        }

        tablaListaAnime_->setUpdatesEnabled(true);

        if (disposicionTarjetasListaAnime_ && contenedorTarjetasListaAnime_ && estadoVacioTarjetasListaAnime_)
        {
            while (QLayoutItem* elemento = disposicionTarjetasListaAnime_->takeAt(0))
            {
                if (QWidget* widget = elemento->widget()) delete widget;
                delete elemento;
            }

            const bool sinResultados = entradasVisibles.isEmpty();
            estadoVacioTarjetasListaAnime_->setVisible(sinResultados);
            contenedorTarjetasListaAnime_->setVisible(!sinResultados);

            for (qsizetype indice = 0; indice < entradasVisibles.size(); ++indice)
            {
                const Anime::EntradaListaAnime& entrada = *entradasVisibles.at(indice);
                auto* tarjeta = new QFrame(contenedorTarjetasListaAnime_);
                tarjeta->setObjectName(QStringLiteral("TarjetaAnimeLista"));
                tarjeta->setProperty("themed", true);
                tarjeta->setMinimumHeight(132);

                auto* disposicionTarjeta = new QVBoxLayout(tarjeta);
                disposicionTarjeta->setContentsMargins(14, 12, 14, 12);
                disposicionTarjeta->setSpacing(6);

                auto* tituloTarjeta = new QLabel(entrada.titulo, tarjeta);
                tituloTarjeta->setObjectName(QStringLiteral("TituloTarjetaAnimeLista"));
                tituloTarjeta->setWordWrap(true);

                auto* estadoTarjeta = new QLabel(NombreEstado(static_cast<int>(entrada.estado)), tarjeta);
                estadoTarjeta->setObjectName(QStringLiteral("EstadoTarjetaAnimeLista"));

                const QString episodiosTotales =
                    entrada.episodiosTotales > 0 ? QString::number(entrada.episodiosTotales) : QStringLiteral("?");
                auto* progresoTarjeta = new QLabel(
                    T(QStringLiteral("%1 / %2 episodios")).arg(entrada.episodiosVistos).arg(episodiosTotales), tarjeta);
                progresoTarjeta->setObjectName(QStringLiteral("DetalleTarjetaAnimeLista"));

                const QString puntuacion = entrada.puntuacion >= 0
                    ? QStringLiteral("%1 / 10").arg(entrada.puntuacion)
                    : T(QStringLiteral("Sin puntuar"));
                auto* puntuacionTarjeta =
                    new QLabel(T(QStringLiteral("Puntuación: %1")).arg(puntuacion), tarjeta);
                puntuacionTarjeta->setObjectName(QStringLiteral("DetalleTarjetaAnimeLista"));

                const QString fechaActualizacion = entrada.ultimaActualizacion.isValid()
                    ? entrada.ultimaActualizacion.toLocalTime().toString(QStringLiteral("dd/MM/yyyy"))
                    : QStringLiteral("—");
                auto* actualizacionTarjeta =
                    new QLabel(T(QStringLiteral("Actualizado: %1")).arg(fechaActualizacion), tarjeta);
                actualizacionTarjeta->setObjectName(QStringLiteral("DetalleTarjetaAnimeLista"));

                disposicionTarjeta->addWidget(tituloTarjeta);
                disposicionTarjeta->addWidget(estadoTarjeta);
                disposicionTarjeta->addWidget(progresoTarjeta);
                disposicionTarjeta->addWidget(puntuacionTarjeta);
                disposicionTarjeta->addWidget(actualizacionTarjeta);
                disposicionTarjeta->addStretch();

                const int fila = static_cast<int>(indice / 3);
                const int columna = static_cast<int>(indice % 3);
                disposicionTarjetasListaAnime_->addWidget(tarjeta, fila, columna);
            }
        }

        if (!seleccion.isEmpty())
        {
            for (int fila = 0; fila < tablaListaAnime_->rowCount(); ++fila)
            {
                const auto* elemento = tablaListaAnime_->item(fila, 0);
                if (elemento && elemento->data(Qt::UserRole).toString() == seleccion)
                {
                    tablaListaAnime_->setCurrentCell(fila, 0);
                    break;
                }
            }
        }

        if (cantidadVisible == 0)
        {
            etiquetaResumenListaAnime_->setText(
                cantidadTotal == 0
                    ? T(QStringLiteral(
                          "Tu lista personal está vacía. Añade un anime para comenzar a registrar tu progreso."))
                    : T(QStringLiteral("No hay títulos que coincidan con el estado y el filtro seleccionados.")));
        }
        else
        {
            etiquetaResumenListaAnime_->setText(T(QStringLiteral("Mostrando %1 de %2 títulos de tu lista personal."))
                                                    .arg(cantidadVisible)
                                                    .arg(cantidadTotal));
        }

        ActualizarContadoresNavegacion();
        ActualizarAccionesListaAnime();
        AplicarFiltrosBusqueda();
    }

    void VentanaPrincipal::ActualizarContadoresNavegacion()
    {
        if (!navegacion_) return;

        int cantidades[5]{};
        for (const Anime::EntradaListaAnime& entrada : listaAnime_.Entradas())
        {
            const int estado = static_cast<int>(entrada.estado);
            if (estado >= 0 && estado < 5) ++cantidades[estado];
        }

        for (int indice = 0; indice < navegacion_->topLevelItemCount(); ++indice)
        {
            auto* grupo = navegacion_->topLevelItem(indice);
            if (grupo->data(0, RolIdentificador).toString() != QStringLiteral("NavegacionListaAnime")) continue;

            for (int hijo = 0; hijo < grupo->childCount(); ++hijo)
            {
                auto* item = grupo->child(hijo);
                const int estado = item->data(0, RolEstado).toInt();
                if (estado >= 0 && estado < 5) item->setData(0, RolContador, cantidades[estado]);
            }
            break;
        }

        navegacion_->viewport()->update();
    }

    void VentanaPrincipal::ActualizarAccionesListaAnime()
    {
        const bool haySeleccion = tablaListaAnime_ && tablaListaAnime_->currentRow() >= 0 &&
            !sincronizandoAniList_;
        if (botonEditarListaAnime_)
            botonEditarListaAnime_->setEnabled(haySeleccion);
        if (botonEliminarListaAnime_)
            botonEliminarListaAnime_->setEnabled(haySeleccion);
        const bool hayEntradas = !listaAnime_.Entradas().isEmpty();
        if (accionExportarListaMarkdown_) accionExportarListaMarkdown_->setEnabled(hayEntradas);
        if (accionExportarListaXml_) accionExportarListaXml_->setEnabled(hayEntradas);
    }

    void VentanaPrincipal::ExportarListaAnime(const bool xml)
    {
        const auto& entradas = listaAnime_.Entradas();
        if (entradas.isEmpty()) return;

        const QString extension = xml ? QStringLiteral(".xml") : QStringLiteral(".md");
        const QString nombre = xml ? QStringLiteral("lista-anime.xml") : QStringLiteral("lista-anime.md");
        const QString tipo =
            xml ? T(QStringLiteral("Archivos XML (*.xml)")) : T(QStringLiteral("Archivos Markdown (*.md)"));
        QString archivo =
            QFileDialog::getSaveFileName(this, T(QStringLiteral("Exportar lista personal")), nombre, tipo);
        if (archivo.isEmpty()) return;
        if (!archivo.endsWith(extension, Qt::CaseInsensitive)) archivo += extension;

        QByteArray contenido;
        if (xml)
        {
            contenido = Anime::ExportadorListaAnime::Xml(entradas);
        }
        else
        {
            Anime::EtiquetasExportacionListaAnime etiquetas;
            etiquetas.tituloDocumento = T(QStringLiteral("Mi lista de anime"));
            etiquetas.columnas = {T(QStringLiteral("Título")),
                                  T(QStringLiteral("Estado")),
                                  T(QStringLiteral("Episodios")),
                                  T(QStringLiteral("Puntuación")),
                                  T(QStringLiteral("Última actualización"))};
            etiquetas.estados = {T(QStringLiteral("Viendo")),
                                 T(QStringLiteral("Completado")),
                                 T(QStringLiteral("En espera")),
                                 T(QStringLiteral("Abandonado")),
                                 T(QStringLiteral("Por ver"))};
            etiquetas.sinDato = QStringLiteral("—");
            contenido = Anime::ExportadorListaAnime::Markdown(entradas, etiquetas);
        }

        QSaveFile salida(archivo);
        if (!salida.open(QIODevice::WriteOnly))
        {
            QMessageBox::warning(this,
                                 T(QStringLiteral("Exportar lista personal")),
                                 T(QStringLiteral("No se pudo exportar la lista: %1")).arg(salida.errorString()));
            return;
        }
        if (salida.write(contenido) != static_cast<qint64>(contenido.size()))
        {
            const QString error = salida.errorString();
            salida.cancelWriting();
            QMessageBox::warning(this,
                                 T(QStringLiteral("Exportar lista personal")),
                                 T(QStringLiteral("No se pudo exportar la lista: %1")).arg(error));
            return;
        }
        if (!salida.commit())
        {
            QMessageBox::warning(this, T(QStringLiteral("Exportar lista personal")),
                                 T(QStringLiteral("No se pudo exportar la lista: %1")).arg(salida.errorString()));
            return;
        }

        statusBar()->showMessage(T(QStringLiteral("Lista personal exportada correctamente.")), 5000);
    }

    void VentanaPrincipal::MostrarMenuHistorial(const QPoint& posicion)
    {
        if (!tablaHistorial_) return;
        const QTableWidgetItem* elemento = tablaHistorial_->itemAt(posicion);
        if (!elemento) return;
        tablaHistorial_->setCurrentCell(elemento->row(), 0);

        QMenu menu(this);
        QAction* detalles = menu.addAction(T(QStringLiteral("Ver detalles")));
        QAction* eliminar = menu.addAction(T(QStringLiteral("Quitar del historial...")));
        QAction* elegida = menu.exec(tablaHistorial_->viewport()->mapToGlobal(posicion));
        if (elegida == detalles) MostrarDetallesHistorial();
        else if (elegida == eliminar) EliminarEntradaHistorial();
    }

    void VentanaPrincipal::MostrarDetallesHistorial()
    {
        if (!tablaHistorial_) return;
        const int fila = tablaHistorial_->currentRow();
        if (fila < 0 || fila >= historial_.Entradas().size()) return;

        const Multimedia::EntradaHistorialMultimedia& entrada = historial_.Entradas().at(fila);
        QDialog dialogo(this);
        dialogo.setObjectName(QStringLiteral("DialogoDetallesHistorial"));
        dialogo.setWindowTitle(T(QStringLiteral("Detalles de detección")));
        dialogo.setMinimumWidth(440);

        auto* disposicion = new QVBoxLayout(&dialogo);
        auto* formulario = new QFormLayout;
        auto* contenido = new QLineEdit(entrada.contenido, &dialogo);
        contenido->setObjectName(QStringLiteral("DetalleContenidoHistorial"));
        contenido->setReadOnly(true);
        auto* aplicacion = new QLineEdit(entrada.aplicacion, &dialogo);
        aplicacion->setObjectName(QStringLiteral("DetalleAplicacionHistorial"));
        aplicacion->setReadOnly(true);
        auto* fecha = new QLineEdit(entrada.fecha.toString(Qt::ISODateWithMs), &dialogo);
        fecha->setObjectName(QStringLiteral("DetalleFechaHistorial"));
        fecha->setReadOnly(true);

        formulario->addRow(T(QStringLiteral("Contenido:")), contenido);
        formulario->addRow(T(QStringLiteral("Aplicación:")), aplicacion);
        formulario->addRow(T(QStringLiteral("Fecha de detección:")), fecha);
        disposicion->addLayout(formulario);

        auto* botones = new QDialogButtonBox(QDialogButtonBox::Close, &dialogo);
        disposicion->addWidget(botones);
        connect(botones, &QDialogButtonBox::rejected, &dialogo, &QDialog::reject);
        dialogo.exec();
    }

    void VentanaPrincipal::EliminarEntradaHistorial()
    {
        if (!tablaHistorial_) return;
        const int fila = tablaHistorial_->currentRow();
        if (fila < 0 || fila >= historial_.Entradas().size()) return;

        const Multimedia::EntradaHistorialMultimedia entrada = historial_.Entradas().at(fila);
        const auto respuesta =
            QMessageBox::question(this,
                                  T(QStringLiteral("Quitar detección")),
                                  T(QStringLiteral("¿Quieres quitar «%1» del historial?")).arg(entrada.contenido),
                                  QMessageBox::Yes | QMessageBox::No,
                                  QMessageBox::No);
        if (respuesta != QMessageBox::Yes) return;

        QString error;
        if (!historial_.Eliminar(fila, &error))
        {
            QMessageBox::warning(this, T(QStringLiteral("Quitar detección")), error);
            return;
        }

        ActualizarTablaHistorial();
        statusBar()->showMessage(T(QStringLiteral("Detección eliminada del historial.")), 4000);
    }

    void VentanaPrincipal::ExportarHistorial()
    {
        if (historial_.Entradas().isEmpty())
            return;

        QString archivo = QFileDialog::getSaveFileName(this,
                                                       T(QStringLiteral("Exportar historial multimedia")),
                                                       QStringLiteral("historial-multimedia.csv"),
                                                       T(QStringLiteral("Archivos CSV (*.csv)")));
        if (archivo.isEmpty())
            return;
        if (!archivo.endsWith(QStringLiteral(".csv"), Qt::CaseInsensitive))
            archivo += QStringLiteral(".csv");

        QString error;
        if (!historial_.ExportarCsv(archivo, &error))
        {
            QMessageBox::warning(this, T(QStringLiteral("Exportar historial")), error);
            return;
        }
        statusBar()->showMessage(T(QStringLiteral("Historial exportado correctamente.")), 5000);
    }

    void VentanaPrincipal::LimpiarHistorial()
    {
        if (historial_.Entradas().isEmpty())
            return;

        const auto respuesta = QMessageBox::question(
            this,
            T(QStringLiteral("Limpiar historial")),
            T(QStringLiteral("¿Quieres eliminar todas las detecciones guardadas? Esta acción no se puede deshacer.")),
            QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No);
        if (respuesta != QMessageBox::Yes)
            return;

        QString error;
        if (!historial_.Limpiar(&error))
        {
            QMessageBox::warning(this, T(QStringLiteral("Limpiar historial")), error);
            return;
        }
        ActualizarTablaHistorial();
        statusBar()->showMessage(T(QStringLiteral("Historial multimedia eliminado.")), 5000);
    }

    void VentanaPrincipal::ActualizarResumenBiblioteca(const QStringList& directorios)
    {
        QString resumen;
        if (directorios.isEmpty()) resumen = T(QStringLiteral("Tu biblioteca está vacía."));
        else if (directorios.size() == 1) resumen = T(QStringLiteral("1 carpeta configurada en tu biblioteca."));
        else resumen = T(QStringLiteral("%1 carpetas configuradas en tu biblioteca.")).arg(directorios.size());
        if (cantidadVideosBiblioteca_ >= 0 && !directorios.isEmpty())
        {
            resumen.chop(1);
            resumen += cantidadVideosBiblioteca_ == 1
                           ? T(QStringLiteral(" · 1 vídeo indexado."))
                           : T(QStringLiteral(" · %1 vídeos indexados.")).arg(cantidadVideosBiblioteca_);
        }
        etiquetaResumenBiblioteca_->setText(resumen);
        etiquetaCarpetasDashboard_->setText(QString::number(directorios.size()));
        etiquetaVideosDashboard_->setText(cantidadVideosBiblioteca_ < 0
            ? QStringLiteral("…") : QString::number(cantidadVideosBiblioteca_));
    }

    void VentanaPrincipal::ActualizarInstancia(const QString& aplicacion,
        const QString& contenido, const QString& errorContenido)
    {
        etiquetaAplicacion_->setText(aplicacion);
        etiquetaContenido_->setText(contenido);
        etiquetaEstado_->setText(errorContenido.isEmpty()
                                     ? T(QStringLiteral("Reproducción detectada"))
                                     : T(QStringLiteral("Contenido identificado con advertencias")));
        etiquetaError_->setText(errorContenido);
        etiquetaError_->setVisible(!errorContenido.isEmpty());
        etiquetaResumenActividad_->setText(T(QStringLiteral("%1 · %2")).arg(aplicacion, contenido));
        etiquetaEstadoResumen_->setText(
            errorContenido.isEmpty() ? T(QStringLiteral("Reproducción detectada"))
                                     : T(QStringLiteral("Se han encontrado advertencias al analizar el contenido.")));
        etiquetaActividadDashboard_->setText(T(QStringLiteral("En reproducción")));
        etiquetaEstadoReproduccion_->setText(T(QStringLiteral("Detectado")));
        etiquetaContenidoReproduccion_->setText(T(QStringLiteral("%1 · %2")).arg(aplicacion, contenido));
        statusBar()->showMessage(T(QStringLiteral("Reproductor detectado: %1")).arg(aplicacion));
    }

    void VentanaPrincipal::AplicarConfiguracionMonitor()
    {
        const bool activada = configuracion_.Obtener(QStringLiteral("Multimedia/DeteccionActivada"), true).toBool();
        if (!activada)
        {
            monitor_.Detener();
            ActualizarDeteccionDesactivada();
            return;
        }

        const int intervaloSegundos = std::clamp(
            configuracion_.Obtener(QStringLiteral("Multimedia/IntervaloConsultaSegundos"), 2).toInt(), 1, 60);
        const int intervaloMs = intervaloSegundos * 1000;
        const QStringList perfilesDesactivados =
            configuracion_.Obtener(QStringLiteral("Multimedia/PerfilesDesactivados")).toStringList();
        const bool cambiaronPerfiles = perfilesDesactivados != monitor_.PerfilesDesactivados();
        if (monitor_.EstaActivo() && monitor_.IntervaloMs() == intervaloMs && !cambiaronPerfiles) return;

        if (monitor_.EstaActivo()) monitor_.Detener();
        monitor_.EstablecerPerfilesDesactivados(perfilesDesactivados);

        QString error;
        if (!monitor_.Iniciar(intervaloMs, &error))
        {
            ActualizarError(error);
            return;
        }

        ActualizarSinInstancias();
        statusBar()->showMessage(T(QStringLiteral("Buscando reproductores multimedia...")));
    }

    void VentanaPrincipal::ActualizarDeteccionDesactivada()
    {
        etiquetaAplicacion_->setText(T(QStringLiteral("Detección desactivada")));
        etiquetaContenido_->setText(T(QStringLiteral("Activa la detección en Configuración para buscar contenido.")));
        etiquetaEstado_->setText(T(QStringLiteral("Monitor detenido")));
        etiquetaError_->clear();
        etiquetaError_->hide();
        etiquetaResumenActividad_->setText(T(QStringLiteral("Detección desactivada")));
        etiquetaEstadoResumen_->setText(T(QStringLiteral("Monitor detenido")));
        etiquetaActividadDashboard_->setText(T(QStringLiteral("Desactivada")));
        etiquetaEstadoReproduccion_->setText(T(QStringLiteral("Desactivada")));
        etiquetaContenidoReproduccion_->setText(T(QStringLiteral("Detección desactivada")));
        statusBar()->showMessage(T(QStringLiteral("Detección desactivada")));
    }

    void VentanaPrincipal::ActualizarSinInstancias()
    {
        etiquetaAplicacion_->setText(T(QStringLiteral("Ningún reproductor detectado")));
        etiquetaContenido_->setText(T(QStringLiteral("Sin contenido multimedia")));
        etiquetaEstado_->setText(T(QStringLiteral("Esperando actividad")));
        etiquetaError_->clear();
        etiquetaError_->hide();
        etiquetaResumenActividad_->setText(T(QStringLiteral("No hay ningún reproductor activo.")));
        etiquetaEstadoResumen_->setText(T(QStringLiteral("Vesta sigue buscando aplicaciones compatibles.")));
        etiquetaActividadDashboard_->setText(T(QStringLiteral("En espera")));
        etiquetaEstadoReproduccion_->setText(T(QStringLiteral("En espera")));
        etiquetaContenidoReproduccion_->setText(T(QStringLiteral("No se ha detectado ningún contenido.")));
        statusBar()->showMessage(T(QStringLiteral("No se detectan reproductores multimedia.")));
    }

    void VentanaPrincipal::ActualizarError(const QString& error)
    {
        qWarning().noquote() << error;
        etiquetaEstado_->setText(T(QStringLiteral("Error durante la detección")));
        etiquetaError_->setText(error);
        etiquetaError_->show();
        etiquetaResumenActividad_->setText(T(QStringLiteral("No se ha podido consultar la actividad multimedia.")));
        etiquetaEstadoResumen_->setText(
            T(QStringLiteral("Revisa el estado del monitor para obtener más información.")));
        etiquetaActividadDashboard_->setText(T(QStringLiteral("Revisar monitor")));
        etiquetaEstadoReproduccion_->setText(T(QStringLiteral("Error del monitor")));
        etiquetaContenidoReproduccion_->setText(error);
        statusBar()->showMessage(T(QStringLiteral("Error en el monitor multimedia.")));
    }

    void VentanaPrincipal::closeEvent(QCloseEvent* evento)
    {
        monitor_.Detener();
        configuracion_.Establecer(QStringLiteral("Interfaz/VentanaPrincipal/Geometria"), saveGeometry());
        configuracion_.Establecer(QString::fromLatin1(ClavePagina), paginaActual_);
        configuracion_.Establecer(QString::fromLatin1(ClaveEstado), estadoListaActual_);
        QString error;
        if (!configuracion_.Sincronizar(&error))
            qWarning().noquote() << error;
        QMainWindow::closeEvent(evento);
    }
}
