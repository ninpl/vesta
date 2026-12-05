#include "VentanaPrincipal.h"
#include "DialogoConfiguracion.h"
#include "Localizacion.h"
#include "VistaBiblioteca.h"

#include <QAbstractItemView>
#include <QAction>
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
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QSize>
#include <QSpinBox>
#include <QStackedWidget>
#include <QStatusBar>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QToolButton>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QUrl>
#include <QVBoxLayout>
#include <QWidget>

#include <utility>

#include "Base/Configuracion.h"

namespace
{
    QString T(const QString& texto)
    {
        return Aplicacion::Localizacion::Texto(texto);
    }

    constexpr auto ClavePagina = "Interfaz/VentanaPrincipal/Pagina";
    constexpr auto ClaveEstado = "Interfaz/VentanaPrincipal/EstadoLista";
    constexpr auto RolIdentificador = Qt::UserRole;
    constexpr auto RolPagina = Qt::UserRole + 1;
    constexpr auto RolEstado = Qt::UserRole + 2;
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

    QFrame* CrearTarjetaMarcador(const QString& titulo, const QString& detalle, QWidget* padre)
    {
        auto* tarjeta = new QFrame(padre);
        tarjeta->setObjectName(QStringLiteral("TarjetaMarcador"));
        auto* layout = new QVBoxLayout(tarjeta);
        layout->setContentsMargins(17, 15, 17, 15);
        auto* nombre = new QLabel(T(titulo), tarjeta);
        nombre->setObjectName(QStringLiteral("TituloTarjetaMarcador"));
        auto* texto = new QLabel(T(detalle), tarjeta);
        texto->setObjectName(QStringLiteral("TextoTarjetaMarcador"));
        texto->setWordWrap(true);
        auto* estado = new QLabel(T(QStringLiteral("EN PREPARACIÓN")), tarjeta);
        estado->setObjectName(QStringLiteral("EstadoTarjetaMarcador"));
        layout->addWidget(nombre);
        layout->addWidget(texto);
        layout->addStretch();
        layout->addWidget(estado, 0, Qt::AlignLeft);
        return tarjeta;
    }
}

namespace Aplicacion
{
    VentanaPrincipal::VentanaPrincipal(Base::Configuracion& configuracion, QWidget* padre)
        : QMainWindow(padre), configuracion_(configuracion), clienteAniList_(configuracion), monitor_(), historial_(configuracion), listaAnime_(configuracion)
    {
        setWindowTitle(QStringLiteral("Vesta"));
        setMinimumSize(1040, 660);
        resize(1360, 860);

        const QByteArray geometria = configuracion_.Obtener(
            QStringLiteral("Interfaz/VentanaPrincipal/Geometria")).toByteArray();
        if (!geometria.isEmpty() && !restoreGeometry(geometria))
            qWarning() << "No se pudo restaurar la geometría de la ventana principal.";

        auto* raiz = new QWidget(this);
        raiz->setObjectName(QStringLiteral("ContenedorPrincipal"));
        auto* layoutRaiz = new QHBoxLayout(raiz);
        layoutRaiz->setContentsMargins(0, 0, 0, 0);
        layoutRaiz->setSpacing(0);

        auto* lateral = new QFrame(raiz);
        lateral->setObjectName(QStringLiteral("BarraNavegacion"));
        lateral->setFixedWidth(238);
        auto* layoutLateral = new QVBoxLayout(lateral);
        layoutLateral->setContentsMargins(17, 22, 17, 16);
        layoutLateral->setSpacing(7);

        auto* marca = new QFrame(lateral);
        auto* layoutMarca = new QHBoxLayout(marca);
        layoutMarca->setContentsMargins(2, 0, 0, 0);
        auto* icono = new QLabel(QStringLiteral("V"), marca);
        icono->setObjectName(QStringLiteral("IconoMarca"));
        icono->setAlignment(Qt::AlignCenter);
        icono->setFixedSize(38, 38);
        auto* nombre = new QLabel(QStringLiteral("Vesta"), marca);
        nombre->setObjectName(QStringLiteral("MarcaVesta"));
        auto* subtitulo = new QLabel(T(QStringLiteral("ANIME TRACKER")), marca);
        subtitulo->setObjectName(QStringLiteral("SubtituloMarca"));
        auto* textosMarca = new QVBoxLayout;
        textosMarca->setContentsMargins(0, 0, 0, 0);
        textosMarca->setSpacing(0);
        textosMarca->addWidget(nombre);
        textosMarca->addWidget(subtitulo);
        layoutMarca->addWidget(icono);
        layoutMarca->addLayout(textosMarca, 1);
        layoutLateral->addWidget(marca);
        layoutLateral->addSpacing(20);

        auto* general = new QLabel(QStringLiteral("GENERAL"), lateral);
        general->setObjectName(QStringLiteral("EtiquetaGrupoNavegacion"));
        layoutLateral->addWidget(general);

        navegacion_ = new QTreeWidget(lateral);
        navegacion_->setObjectName(QStringLiteral("NavegacionPrincipal"));
        navegacion_->setHeaderHidden(true);
        navegacion_->setIndentation(18);
        navegacion_->setRootIsDecorated(false);
        navegacion_->setFrameShape(QFrame::NoFrame);
        navegacion_->setUniformRowHeights(true);
        navegacion_->setExpandsOnDoubleClick(false);

        AgregarNavegacion(T(QStringLiteral("⌂   Inicio")), QStringLiteral("NavegacionInicio"), Inicio);
        AgregarNavegacion(T(QStringLiteral("⌕   Buscar")), QStringLiteral("NavegacionBusqueda"), Busqueda);
        AgregarNavegacion(T(QStringLiteral("▤   Lista de anime")), QStringLiteral("NavegacionListaAnime"), Lista);
        auto* lista = navegacion_->topLevelItem(navegacion_->topLevelItemCount() - 1);
        lista->setExpanded(true);
        AgregarNavegacion(T(QStringLiteral("Viendo")), QStringLiteral("NavegacionListaViendo"), Lista, lista, 0);
        AgregarNavegacion(
            T(QStringLiteral("Completado")), QStringLiteral("NavegacionListaCompletado"), Lista, lista, 1);
        AgregarNavegacion(T(QStringLiteral("En espera")), QStringLiteral("NavegacionListaEnEspera"), Lista, lista, 2);
        AgregarNavegacion(
            T(QStringLiteral("Abandonado")), QStringLiteral("NavegacionListaAbandonado"), Lista, lista, 3);
        AgregarNavegacion(T(QStringLiteral("Por ver")), QStringLiteral("NavegacionListaPorVer"), Lista, lista, 4);
        AgregarNavegacion(T(QStringLiteral("◷   Historial")), QStringLiteral("NavegacionHistorial"), Historial);
        AgregarNavegacion(T(QStringLiteral("▣   Biblioteca")), QStringLiteral("NavegacionBiblioteca"), Biblioteca);
        AgregarNavegacion(
            T(QStringLiteral("⇩   Torrents")), QStringLiteral("NavegacionTorrents"), Torrents, nullptr, -1, false);
        AgregarNavegacion(T(QStringLiteral("◉   Perfil")), QStringLiteral("NavegacionPerfil"), Perfil);

        auto* separador = new QTreeWidgetItem(navegacion_);
        separador->setText(0, T(QStringLiteral("SISTEMA")));
        separador->setDisabled(true);
        separador->setFlags(separador->flags() & ~Qt::ItemIsSelectable);
        separador->setSizeHint(0, QSize(0, 30));
        AgregarNavegacion(
            T(QStringLiteral("◎   Monitor multimedia")), QStringLiteral("NavegacionActividad"), Actividad);
        layoutLateral->addWidget(navegacion_, 1);

        auto* cuenta = new QFrame(lateral);
        cuenta->setObjectName(QStringLiteral("TarjetaPerfilLateral"));
        auto* layoutCuenta = new QHBoxLayout(cuenta);
        layoutCuenta->setContentsMargins(10, 9, 10, 9);
        auto* avatar = new QLabel(QStringLiteral("V"), cuenta);
        avatar->setObjectName(QStringLiteral("AvatarLateral"));
        avatar->setAlignment(Qt::AlignCenter);
        avatar->setFixedSize(34, 34);
        auto* datosCuenta = new QVBoxLayout;
        datosCuenta->setContentsMargins(0, 0, 0, 0);
        auto* nombreCuenta = new QLabel(T(QStringLiteral("Biblioteca local")), cuenta);
        nombreCuenta->setObjectName(QStringLiteral("NombrePerfilLateral"));
        auto* detalleCuenta = new QLabel(T(QStringLiteral("Cuenta local")), cuenta);
        detalleCuenta->setObjectName(QStringLiteral("DetallePerfilLateral"));
        datosCuenta->addWidget(nombreCuenta);
        datosCuenta->addWidget(detalleCuenta);
        layoutCuenta->addWidget(avatar);
        layoutCuenta->addLayout(datosCuenta, 1);
        layoutLateral->addWidget(cuenta);
        auto* version = new QLabel(QStringLiteral("Vesta 0.1.0"), lateral);
        version->setObjectName(QStringLiteral("VersionAplicacion"));
        layoutLateral->addWidget(version);

        auto* zona = new QWidget(raiz);
        auto* layoutZona = new QVBoxLayout(zona);
        layoutZona->setContentsMargins(0, 0, 0, 0);
        layoutZona->setSpacing(0);

        auto* superior = new QFrame(zona);
        superior->setObjectName(QStringLiteral("BarraSuperior"));
        auto* layoutSuperior = new QHBoxLayout(superior);
        layoutSuperior->setContentsMargins(22, 13, 24, 13);
        layoutSuperior->setSpacing(8);
        auto* menuAplicacion = new QMenu(superior);
        menuAplicacion->setObjectName(QStringLiteral("MenuAplicacion"));
        auto* menuArchivo = menuAplicacion->addMenu(T(QStringLiteral("Archivo")));
        menuArchivo->setObjectName(QStringLiteral("MenuArchivo"));
        auto* accionAgregarCarpeta = menuArchivo->addAction(T(QStringLiteral("Añadir carpeta...")));
        accionAgregarCarpeta->setObjectName(QStringLiteral("AccionAgregarCarpeta"));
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
        auto* accionInicio = agregarAccionNavegacion(T(QStringLiteral("Inicio")), QStringLiteral("AccionInicio"));
        auto* accionBusqueda =
            agregarAccionNavegacion(T(QStringLiteral("Buscar anime")), QStringLiteral("AccionBuscar"));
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
        auto* accionHistorial =
            agregarAccionNavegacion(T(QStringLiteral("Historial")), QStringLiteral("AccionHistorial"));
        auto* accionBiblioteca =
            agregarAccionNavegacion(T(QStringLiteral("Biblioteca")), QStringLiteral("AccionBiblioteca"));
        auto* accionMonitor =
            agregarAccionNavegacion(T(QStringLiteral("Monitor multimedia")), QStringLiteral("AccionMonitor"));

        auto* menuHerramientas = menuAplicacion->addMenu(T(QStringLiteral("Herramientas")));
        menuHerramientas->setObjectName(QStringLiteral("MenuHerramientas"));
        accionSincronizarAniList_ = menuHerramientas->addAction(T(QStringLiteral("Sincronizar")));
        accionSincronizarAniList_->setObjectName(QStringLiteral("AccionSincronizarMenu"));
        accionSincronizarAniList_->setEnabled(false);
        _accionPerfilMenu_ = menuHerramientas->addAction(T(QStringLiteral("Perfil")));
        _accionPerfilMenu_->setObjectName(QStringLiteral("AccionPerfilMenu"));
        _accionPerfilMenu_->setEnabled(false);
        auto* accionConfiguracionMenu = menuHerramientas->addAction(T(QStringLiteral("Configuración...")));
        accionConfiguracionMenu->setObjectName(QStringLiteral("AccionConfiguracionMenu"));

        auto* menuAyuda = menuAplicacion->addMenu(T(QStringLiteral("Ayuda")));
        menuAyuda->setObjectName(QStringLiteral("MenuAyuda"));
        auto* accionAcercaDe = menuAyuda->addAction(T(QStringLiteral("Acerca de Vesta")));
        accionAcercaDe->setObjectName(QStringLiteral("AccionAcercaDe"));

        auto* botonMenu = new QToolButton(superior);
        botonMenu->setObjectName(QStringLiteral("MenuPrincipal"));
        botonMenu->setText(QStringLiteral("☰"));
        botonMenu->setToolTip(T(QStringLiteral("Menú de Vesta")));
        botonMenu->setFixedSize(38, 34);
        botonMenu->setPopupMode(QToolButton::InstantPopup);
        botonMenu->setMenu(menuAplicacion);
        layoutSuperior->addWidget(botonMenu);
        botonAtras_ = new QPushButton(QStringLiteral("‹"), superior);
        botonAtras_->setObjectName(QStringLiteral("NavegarAtras"));
        botonAtras_->setToolTip(T(QStringLiteral("Atrás")));
        botonAtras_->setFixedSize(34, 34);
        botonAdelante_ = new QPushButton(QStringLiteral("›"), superior);
        botonAdelante_->setObjectName(QStringLiteral("NavegarAdelante"));
        botonAdelante_->setToolTip(T(QStringLiteral("Adelante")));
        botonAdelante_->setFixedSize(34, 34);
        layoutSuperior->addWidget(botonAtras_);
        layoutSuperior->addWidget(botonAdelante_);
        busquedaGlobal_ = new QLineEdit(superior);
        busquedaGlobal_->setObjectName(QStringLiteral("BusquedaGlobal"));
        busquedaGlobal_->setPlaceholderText(T(QStringLiteral("Buscar anime...")));
        busquedaGlobal_->setClearButtonEnabled(true);
        busquedaGlobal_->setMaximumWidth(460);
        layoutSuperior->addSpacing(8);
        layoutSuperior->addWidget(busquedaGlobal_, 1);
        layoutSuperior->addStretch();

        botonSincronizarAniList_ = new QPushButton(T(QStringLiteral("Sincronizar")), superior);
        botonSincronizarAniList_->setObjectName(QStringLiteral("SincronizarCuenta"));
        botonSincronizarAniList_->setEnabled(false);
        botonSincronizarAniList_->setToolTip(T(QStringLiteral("Conecta una cuenta de AniList para sincronizar.")));
        auto* ajustes = new QPushButton(QStringLiteral("⚙"), superior);
        ajustes->setObjectName(QStringLiteral("AbrirConfiguracion"));
        ajustes->setToolTip(QStringLiteral("Configuración"));
        ajustes->setFixedSize(36, 36);
        _botonPerfil_ = new QPushButton(QStringLiteral("V"), superior);
        _botonPerfil_->setObjectName(QStringLiteral("AbrirPerfil"));
        _botonPerfil_->setToolTip(T(QStringLiteral("Perfil")));
        _botonPerfil_->setFixedSize(36, 36);
        _botonPerfil_->setEnabled(false);
        layoutSuperior->addWidget(botonSincronizarAniList_);
        layoutSuperior->addWidget(ajustes);
        layoutSuperior->addWidget(_botonPerfil_);

        paginas_ = new QStackedWidget(zona);
        paginas_->setObjectName(QStringLiteral("PaginasPrincipales"));
        paginas_->addWidget(CrearPaginaInicio());
        paginas_->addWidget(CrearPaginaBusqueda());
        paginas_->addWidget(CrearPaginaLista());
        paginas_->addWidget(CrearPaginaHistorial());
        paginas_->addWidget(CrearPaginaBiblioteca());
        paginas_->addWidget(
            CrearPaginaMarcador(QStringLiteral("PaginaTorrents"),
                                T(QStringLiteral("Torrents")),
                                T(QStringLiteral("Espacio reservado para la gestión de descargas.")),
                                {QStringLiteral("Descargas|Cola y estado de las descargas."),
                                 QStringLiteral("Filtros|Reglas para localizar contenido compartido.")}));
        paginas_->addWidget(CrearPaginaPerfil());
        paginas_->addWidget(CrearPaginaActividad());

        auto* reproduccion = new QFrame(zona);
        reproduccion->setObjectName(QStringLiteral("PanelReproduccionActual"));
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

        layoutZona->addWidget(superior);
        layoutZona->addWidget(paginas_, 1);
        layoutZona->addWidget(reproduccion);
        layoutRaiz->addWidget(lateral);
        layoutRaiz->addWidget(zona, 1);
        setCentralWidget(raiz);



        if (auto* boton = findChild<QToolButton*>(QStringLiteral("ExportarHistorial"));
            boton && boton->menu() && !boton->menu()->actions().isEmpty())
        {
            accionExportarHistorial_ = boton->menu()->actions().front();
            accionExportarHistorial_->setObjectName(QStringLiteral("AccionExportarHistorial"));
            accionExportarHistorial_->setEnabled(true);
        }
        if (auto* boton = findChild<QToolButton*>(QStringLiteral("MasHistorial"));
            boton && boton->menu() && !boton->menu()->actions().isEmpty())
        {
            accionLimpiarHistorial_ = boton->menu()->actions().front();
            accionLimpiarHistorial_->setObjectName(QStringLiteral("AccionLimpiarHistorial"));
            accionLimpiarHistorial_->setEnabled(true);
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
        connect(ajustes, &QPushButton::clicked, this, [this]()
        {
            DialogoConfiguracion dialogo(configuracion_, this);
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
        connect(accionConfiguracionMenu, &QAction::triggered, this, [this]()
        {
            DialogoConfiguracion dialogo(configuracion_, this);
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
        QString error;
        if (monitor_.Iniciar(2000, &error))
            statusBar()->showMessage(T(QStringLiteral("Buscando reproductores multimedia...")));
        else
            ActualizarError(error);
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
        item->setSizeHint(0, QSize(0, padre ? 29 : 34));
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
        auto* layout = new QVBoxLayout(pagina);
        layout->setContentsMargins(30, 25, 30, 28);
        layout->setSpacing(14);
        layout->addWidget(
            CrearEncabezado(T(QStringLiteral("Buscar anime")),
                            T(QStringLiteral("Encuentra series y películas por título, temporada, tipo y estado.")),
                            pagina));
        auto* filtros = new QHBoxLayout;
        filtros->addWidget(CrearFiltro(QStringLiteral("FiltroAnioBusqueda"), T(QStringLiteral("Año")), pagina));
        filtros->addWidget(
            CrearFiltro(QStringLiteral("FiltroTemporadaBusqueda"), T(QStringLiteral("Temporada")), pagina));
        filtros->addWidget(CrearFiltro(QStringLiteral("FiltroTipoBusqueda"), T(QStringLiteral("Tipo")), pagina));
        filtros->addWidget(CrearFiltro(QStringLiteral("FiltroEstadoBusqueda"), T(QStringLiteral("Estado")), pagina));
        filtros->addWidget(CrearFiltro(QStringLiteral("FiltroListaBusqueda"), T(QStringLiteral("Mi lista")), pagina));
        filtros->addStretch();
        filtros->addWidget(CrearBotonMenu(T(QStringLiteral("Ordenar")),
                                          QStringLiteral("OrdenarBusqueda"),
                                          {T(QStringLiteral("Título")),
                                           T(QStringLiteral("Popularidad")),
                                           T(QStringLiteral("Puntuación")),
                                           T(QStringLiteral("Fecha de inicio"))},
                                          pagina));
        filtros->addWidget(CrearBotonMenu(T(QStringLiteral("Vista")),
                                          QStringLiteral("VistaBusqueda"),
                                          {T(QStringLiteral("Lista")), T(QStringLiteral("Tarjetas"))},
                                          pagina));
        filtros->addWidget(
            CrearBotonMenu(T(QStringLiteral("Más")),
                           QStringLiteral("MasBusqueda"),
                           {T(QStringLiteral("Ocultar contenido adulto")), T(QStringLiteral("Restablecer filtros"))},
                           pagina));
        layout->addLayout(filtros);
        auto* accionesBusqueda = new QHBoxLayout;
        _etiquetaEstadoBusqueda =
            new QLabel(T(QStringLiteral("Escribe un título en la barra superior para iniciar una búsqueda.")), pagina);
        _etiquetaEstadoBusqueda->setObjectName(QStringLiteral("EstadoBusqueda"));
        accionesBusqueda->addWidget(_etiquetaEstadoBusqueda, 1);
        _botonAgregarResultadoBusqueda = new QPushButton(T(QStringLiteral("Añadir a mi lista")), pagina);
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
                                              pagina);
        layout->addWidget(_tablaResultadosBusqueda, 1);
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
        auto* layout = new QVBoxLayout(pagina);
        layout->setContentsMargins(30, 25, 30, 28);
        layout->setSpacing(14);
        layout->addWidget(CrearEncabezado(
            T(QStringLiteral("Lista de anime")),
            T(QStringLiteral("Gestiona tu colección personal y lleva el seguimiento local de cada título.")),
            pagina));

        etiquetaEstadoLista_ = new QLabel(T(QStringLiteral("Filtro actual: Todos los estados")), pagina);
        etiquetaEstadoLista_->setObjectName(QStringLiteral("EstadoFiltroLista"));
        layout->addWidget(etiquetaEstadoLista_);

        auto* acciones = new QHBoxLayout;
        acciones->addWidget(CrearBotonMenu(T(QStringLiteral("Ordenar")),
                                           QStringLiteral("OrdenarListaAnime"),
                                           {T(QStringLiteral("Título")),
                                            T(QStringLiteral("Progreso")),
                                            T(QStringLiteral("Puntuación")),
                                            T(QStringLiteral("Temporada")),
                                            T(QStringLiteral("Última actualización"))},
                                           pagina));
        acciones->addWidget(CrearBotonMenu(T(QStringLiteral("Vista")),
                                           QStringLiteral("VistaListaAnime"),
                                           {T(QStringLiteral("Lista")), T(QStringLiteral("Tarjetas"))},
                                           pagina));
        acciones->addWidget(
            CrearBotonMenu(T(QStringLiteral("Más")),
                           QStringLiteral("MasListaAnime"),
                           {T(QStringLiteral("Exportar como Markdown...")), T(QStringLiteral("Exportar como XML..."))},
                           pagina));

        auto* agregar = new QPushButton(T(QStringLiteral("Añadir anime")), pagina);
        agregar->setObjectName(QStringLiteral("AgregarAnimeLista"));
        botonEditarListaAnime_ = new QPushButton(T(QStringLiteral("Editar")), pagina);
        botonEditarListaAnime_->setObjectName(QStringLiteral("EditarAnimeLista"));
        botonEliminarListaAnime_ = new QPushButton(T(QStringLiteral("Quitar")), pagina);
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

        filtroListaAnime_ = new QLineEdit(pagina);
        filtroListaAnime_->setObjectName(QStringLiteral("FiltroTextoListaAnime"));
        filtroListaAnime_->setPlaceholderText(T(QStringLiteral("Filtrar por título...")));
        filtroListaAnime_->setClearButtonEnabled(true);
        layout->addWidget(filtroListaAnime_);

        etiquetaResumenListaAnime_ = new QLabel(pagina);
        etiquetaResumenListaAnime_->setObjectName(QStringLiteral("ResumenListaAnime"));
        etiquetaResumenListaAnime_->setWordWrap(true);
        layout->addWidget(etiquetaResumenListaAnime_);

        tablaListaAnime_ = CrearTabla(QStringLiteral("TablaListaAnime"),
                                      {T(QStringLiteral("Anime")),
                                       T(QStringLiteral("Progreso")),
                                       T(QStringLiteral("Puntuación")),
                                       T(QStringLiteral("Estado")),
                                       T(QStringLiteral("Última actualización"))},
                                      pagina);
        layout->addWidget(tablaListaAnime_, 1);

        connect(agregar, &QPushButton::clicked, this, &VentanaPrincipal::AgregarAnimeLista);
        connect(botonEditarListaAnime_, &QPushButton::clicked, this, &VentanaPrincipal::EditarAnimeLista);
        connect(botonEliminarListaAnime_, &QPushButton::clicked, this, &VentanaPrincipal::EliminarAnimeLista);
        connect(filtroListaAnime_, &QLineEdit::textChanged, this, &VentanaPrincipal::ActualizarTablaListaAnime);
        connect(tablaListaAnime_, &QTableWidget::currentCellChanged, this,
            [this]() { ActualizarAccionesListaAnime(); });
        connect(tablaListaAnime_, &QTableWidget::cellDoubleClicked, this,
            [this](int, int) { EditarAnimeLista(); });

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
        acciones->addWidget(CrearBotonMenu(
            T(QStringLiteral("Más")),
            QStringLiteral("MasHistorial"),
            {T(QStringLiteral("Limpiar historial...")), T(QStringLiteral("Limpiar cola de sincronización..."))},
            pagina));
        acciones->addStretch();
        layout->addLayout(acciones);
        etiquetaEstadoHistorial_ = new QLabel(pagina);
        etiquetaEstadoHistorial_->setObjectName(QStringLiteral("EstadoHistorial"));
        etiquetaEstadoHistorial_->setWordWrap(true);
        layout->addWidget(etiquetaEstadoHistorial_);
        tablaHistorial_ =
            CrearTabla(QStringLiteral("TablaHistorial"),
                       {T(QStringLiteral("Contenido")), QStringLiteral("Aplicación"), T(QStringLiteral("Detectado"))},
                       pagina);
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

    QWidget* VentanaPrincipal::CrearPaginaMarcador(const QString& nombre, const QString& titulo,
        const QString& descripcion, const QStringList& tarjetas)
    {
        auto* pagina = new QWidget;
        pagina->setObjectName(nombre);
        auto* layout = new QVBoxLayout(pagina);
        layout->setContentsMargins(30, 25, 30, 28);
        layout->setSpacing(16);
        layout->addWidget(CrearEncabezado(titulo, descripcion, pagina));
        auto* aviso = CrearPanel(T(QStringLiteral("ESPACIO EN PREPARACIÓN")), pagina);
        auto* la = new QVBoxLayout(aviso);
        auto* texto = new QLabel(
            T(QStringLiteral("La navegación está preparada. Aquí se añadirán las herramientas de esta sección.")),
            aviso);
        texto->setWordWrap(true);
        la->addWidget(texto);
        layout->addWidget(aviso);
        auto* cuadrícula = new QGridLayout;
        for (int i = 0; i < tarjetas.size(); ++i)
        {
            const QStringList partes = tarjetas[i].split(QChar(u'|'));
            cuadrícula->addWidget(CrearTarjetaMarcador(partes.value(0), partes.value(1), pagina), i / 2, i % 2);
        }
        layout->addLayout(cuadrícula);
        layout->addStretch();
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
        etiquetaEstadoHistorial_->setText(
            cantidad == 0
                ? T(QStringLiteral(
                      "Todavía no hay detecciones guardadas. Se mostrarán cuando el monitor identifique un contenido."))
                : T(QStringLiteral("%1 detecciones guardadas localmente. El historial conserva los cambios notificados "
                                   "por el monitor."))
                      .arg(cantidad));
        if (accionExportarHistorial_)
            accionExportarHistorial_->setEnabled(cantidad > 0);
        if (accionLimpiarHistorial_)
            accionLimpiarHistorial_->setEnabled(cantidad > 0);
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
            if (_avatarPerfilAniList_) _avatarPerfilAniList_->setText(QStringLiteral("A"));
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
            botonSincronizarAniList_->setText(sincronizandoAniList_ ? QStringLiteral("Sincronizando...")
                                                                    : T(QStringLiteral("Sincronizar")));
            botonSincronizarAniList_->setToolTip(
                conectada ? T(QStringLiteral("Importar y actualizar tu lista desde AniList."))
                          : T(QStringLiteral("Conecta una cuenta de AniList desde Configuración.")));
        }
        if (accionSincronizarAniList_)
        {
            accionSincronizarAniList_->setEnabled(disponible);
            accionSincronizarAniList_->setText(sincronizandoAniList_ ? QStringLiteral("Sincronizando...")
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
        if (_avatarPerfilAniList_)
        {
            _avatarPerfilAniList_->setText(perfil.usuario.left(1).toUpper());
            _avatarPerfilAniList_->setToolTip(perfil.avatar);
        }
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
        _buscandoAniList = true;
        busquedaGlobal_->setEnabled(false);
        if (_tablaResultadosBusqueda)
        {
            _tablaResultadosBusqueda->setUpdatesEnabled(false);
            _tablaResultadosBusqueda->setRowCount(0);
            _tablaResultadosBusqueda->setUpdatesEnabled(true);
        }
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

        _etiquetaEstadoBusqueda->setText(
            resultados.isEmpty() ? T(QStringLiteral("No se encontraron animes para «%1».")).arg(consulta)
                                 : T(QStringLiteral("%1 resultados para «%2».")).arg(resultados.size()).arg(consulta));
        ActualizarAccionesBusqueda();
    }

    void VentanaPrincipal::AgregarResultadoBusqueda()
    {
        if (!_tablaResultadosBusqueda || _buscandoAniList || sincronizandoAniList_ ||
            _tablaResultadosBusqueda->currentRow() < 0)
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

    void VentanaPrincipal::ActualizarAccionesBusqueda()
    {
        if (!_botonAgregarResultadoBusqueda) return;

        const int fila = _tablaResultadosBusqueda ? _tablaResultadosBusqueda->currentRow() : -1;
        const QTableWidgetItem* titulo = fila >= 0 ? _tablaResultadosBusqueda->item(fila, 0) : nullptr;
        bool idValido = false;
        const int identificadorAniList = titulo ? titulo->data(Qt::UserRole).toInt(&idValido) : 0;
        const bool duplicado =
            titulo && idValido && YaEstaEnLista(listaAnime_.Entradas(), identificadorAniList, titulo->text());
        const bool disponible =
            titulo && idValido && identificadorAniList > 0 && !_buscandoAniList && !sincronizandoAniList_ && !duplicado;
        _botonAgregarResultadoBusqueda->setEnabled(disponible);
        _botonAgregarResultadoBusqueda->setText(duplicado ? T(QStringLiteral("Ya está en tu lista"))
                                                          : T(QStringLiteral("Añadir a mi lista")));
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
        int cantidadVisible = 0;
        tablaListaAnime_->setUpdatesEnabled(false);
        tablaListaAnime_->setRowCount(0);

        for (const Anime::EntradaListaAnime& entrada : listaAnime_.Entradas())
        {
            if (estadoListaActual_ >= 0 &&
                static_cast<int>(entrada.estado) != estadoListaActual_)
                continue;
            if (!filtro.isEmpty() && !entrada.titulo.contains(filtro, Qt::CaseInsensitive))
                continue;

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

        ActualizarAccionesListaAnime();
        ActualizarAccionesBusqueda();
    }

    void VentanaPrincipal::ActualizarAccionesListaAnime()
    {
        const bool haySeleccion = tablaListaAnime_ && tablaListaAnime_->currentRow() >= 0 &&
            !sincronizandoAniList_;
        if (botonEditarListaAnime_)
            botonEditarListaAnime_->setEnabled(haySeleccion);
        if (botonEliminarListaAnime_)
            botonEliminarListaAnime_->setEnabled(haySeleccion);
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
        etiquetaResumenActividad_->setText(QStringLiteral("%1 · %2").arg(aplicacion, contenido));
        etiquetaEstadoResumen_->setText(
            errorContenido.isEmpty() ? T(QStringLiteral("Reproducción detectada"))
                                     : T(QStringLiteral("Se han encontrado advertencias al analizar el contenido.")));
        etiquetaActividadDashboard_->setText(T(QStringLiteral("En reproducción")));
        etiquetaEstadoReproduccion_->setText(T(QStringLiteral("Detectado")));
        etiquetaContenidoReproduccion_->setText(QStringLiteral("%1 · %2").arg(aplicacion, contenido));
        statusBar()->showMessage(T(QStringLiteral("Reproductor detectado: %1")).arg(aplicacion));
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
