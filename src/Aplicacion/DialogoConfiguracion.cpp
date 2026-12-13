#include "DialogoConfiguracion.h"

#include <QAbstractItemView>
#include <QCheckBox>
#include <QComboBox>
#include <QDesktopServices>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QFrame>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMessageBox>
#include <QObject>
#include <QPushButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QStackedWidget>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QUrl>
#include <QVBoxLayout>

#include "Base/Configuracion.h"
#include "Localizacion.h"
#include "Multimedia/DeteccionMultimedia.h"
#include "Tema.h"

namespace
{
    QString T(const QString& texto)
    {
        return Aplicacion::Localizacion::Texto(texto);
    }

    constexpr auto RolPagina = Qt::UserRole + 1;

    QGroupBox* CrearGrupo(const QString& titulo, const QString& descripcion, QWidget* padre)
    {
        auto* grupo = new QGroupBox(T(titulo), padre);
        auto* disposicion = new QVBoxLayout(grupo);
        auto* texto = new QLabel(T(descripcion), grupo);
        texto->setWordWrap(true);
        disposicion->addWidget(texto);
        return grupo;
    }

    QCheckBox* CrearOpcion(const QString& texto,const QString& nombre,QWidget* padre)
    {
        auto* opcion = new QCheckBox(T(texto), padre);
        opcion->setObjectName(nombre);
        opcion->setEnabled(false);
        return opcion;
    }

    QWidget* CrearControlesPagina(const QString& titulo,QWidget* padre)
    {
        auto* contenedor=new QWidget(padre);
        auto* disposicion=new QVBoxLayout(contenedor);
        disposicion->setContentsMargins(0,0,0,0);
        disposicion->setSpacing(12);

        if(titulo==QStringLiteral("Cuentas"))
        {
            auto* grupo = new QGroupBox(T(QStringLiteral("Sincronización")), contenedor);
            auto* formulario=new QFormLayout(grupo);
            auto* servicio=new QComboBox(grupo);
            servicio->setObjectName(QStringLiteral("ServicioPredeterminado"));
            servicio->addItems({QStringLiteral("AniList"),QStringLiteral("Kitsu"),QStringLiteral("MyAnimeList")});
            servicio->setEnabled(false);
            formulario->addRow(T(QStringLiteral("Servicio principal:")), servicio);
            formulario->addRow(CrearOpcion(QStringLiteral("Activar sincronización automática"),
                                           QStringLiteral("SincronizacionAutomatica"),
                                           grupo));
            disposicion->addWidget(grupo);

            auto* cuentas = new QGroupBox(T(QStringLiteral("Cuentas vinculadas")), contenedor);
            auto* layoutCuentas=new QFormLayout(cuentas);
            auto* identificador = new QLineEdit(cuentas);
            identificador->setObjectName(QStringLiteral("IdentificadorAplicacionAniList"));
            identificador->setPlaceholderText(T(QStringLiteral("ID numérico de AniList Developers")));
            identificador->setMaxLength(20);
            layoutCuentas->addRow(T(QStringLiteral("ID de aplicación:")), identificador);

            auto* aniList = new QLineEdit(cuentas);
            aniList->setObjectName(QStringLiteral("UsuarioAniList"));
            aniList->setPlaceholderText(T(QStringLiteral("Sin conectar")));
            aniList->setReadOnly(true);
            layoutCuentas->addRow(T(QStringLiteral("AniList:")), aniList);

            auto* botonesCuenta = new QWidget(cuentas);
            auto* disposicionBotones = new QHBoxLayout(botonesCuenta);
            disposicionBotones->setContentsMargins(0,0,0,0);
            auto* autorizar = new QPushButton(T(QStringLiteral("Autorizar cuenta")), botonesCuenta);
            autorizar->setObjectName(QStringLiteral("AutorizarCuenta"));
            autorizar->setEnabled(false);
            auto* desconectar = new QPushButton(T(QStringLiteral("Desconectar")), botonesCuenta);
            desconectar->setObjectName(QStringLiteral("DesconectarCuentaAniList"));
            desconectar->setEnabled(false);
            disposicionBotones->addWidget(autorizar);
            disposicionBotones->addWidget(desconectar);
            disposicionBotones->addStretch();
            layoutCuentas->addRow(QString{},botonesCuenta);

            auto* estadoCuenta = new QLabel(T(QStringLiteral("AniList no está conectado.")), cuentas);
            estadoCuenta->setObjectName(QStringLiteral("EstadoCuentaAniList"));
            estadoCuenta->setWordWrap(true);
            layoutCuentas->addRow(QString{},estadoCuenta);
            const QString textoAyudaAniList =
                T(QStringLiteral("Registra Vesta en AniList Developers con la URI de redirección "
                                 "https://anilist.co/api/v2/oauth/pin."));
            auto* ayudaAniList = new QLabel(textoAyudaAniList, cuentas);
            ayudaAniList->setWordWrap(true);
            layoutCuentas->addRow(QString{},ayudaAniList);

            auto* kitsu = new QLineEdit(cuentas);
            kitsu->setObjectName(QStringLiteral("UsuarioKitsu"));
            kitsu->setPlaceholderText(T(QStringLiteral("Nombre de usuario")));
            kitsu->setEnabled(false);
            layoutCuentas->addRow(T(QStringLiteral("Kitsu:")),kitsu);
            auto* myAnimeList = new QLineEdit(cuentas);
            myAnimeList->setObjectName(QStringLiteral("UsuarioMyAnimeList"));
            myAnimeList->setPlaceholderText(T(QStringLiteral("Nombre de usuario")));
            myAnimeList->setEnabled(false);
            layoutCuentas->addRow(T(QStringLiteral("MyAnimeList:")),myAnimeList);
            disposicion->addWidget(cuentas);
        }
        else if(titulo==QStringLiteral("Aplicación"))
        {
            auto* interfaz = new QGroupBox(T(QStringLiteral("Interfaz")), contenedor);
            auto* formulario=new QFormLayout(interfaz);
            auto* temaBase = new QLabel(Aplicacion::Tema::Nombre(), interfaz);
            temaBase->setObjectName(QStringLiteral("TemaBaseVesta"));
            formulario->addRow(T(QStringLiteral("Tema base:")), temaBase);
            auto* esquema=new QComboBox(interfaz);
            esquema->setObjectName(QStringLiteral("EsquemaColor"));
            esquema->addItem(Aplicacion::Localizacion::Texto("Sistema"), QStringLiteral("sistema"));
            esquema->addItem(Aplicacion::Localizacion::Texto("Claro"), QStringLiteral("claro"));
            esquema->addItem(Aplicacion::Localizacion::Texto("Oscuro"), QStringLiteral("oscuro"));
            auto* idiomaInterfaz = new QComboBox(interfaz);
            idiomaInterfaz->setObjectName(QStringLiteral("IdiomaInterfaz"));
            idiomaInterfaz->addItem(Aplicacion::Localizacion::Texto("Sistema"), QStringLiteral("sistema"));
            idiomaInterfaz->addItem(Aplicacion::Localizacion::Texto("Español"), QStringLiteral("es"));
            idiomaInterfaz->addItem(Aplicacion::Localizacion::Texto("Inglés"), QStringLiteral("en"));
            auto* idioma=new QComboBox(interfaz);
            idioma->setObjectName(QStringLiteral("IdiomaTitulos"));
            idioma->addItems({T(QStringLiteral("Romaji")), T(QStringLiteral("Inglés")), T(QStringLiteral("Nativo"))});
            idioma->setEnabled(false);
            formulario->addRow(Aplicacion::Localizacion::Texto("Esquema de color:"), esquema);
            formulario->addRow(Aplicacion::Localizacion::Texto("Idioma de la interfaz:"), idiomaInterfaz);
            formulario->addRow(T(QStringLiteral("Idioma de los títulos:")), idioma);
            formulario->addRow(CrearOpcion(QStringLiteral("Ocultar contenido para adultos en las búsquedas"),
                                           QStringLiteral("OcultarContenidoAdulto"),
                                           interfaz));
            disposicion->addWidget(interfaz);
            auto* comportamiento = new QGroupBox(T(QStringLiteral("Comportamiento")), contenedor);
            auto* layoutComportamiento=new QVBoxLayout(comportamiento);
            layoutComportamiento->addWidget(
                CrearOpcion(QStringLiteral("Mantener Vesta en el área de notificación al cerrar la ventana"),
                            QStringLiteral("CerrarEnBandeja"),
                            comportamiento));
            layoutComportamiento->addWidget(
                CrearOpcion(QStringLiteral("Iniciar Vesta minimizada en el área de notificación"),
                            QStringLiteral("IniciarEnBandeja"),
                            comportamiento));
            disposicion->addWidget(comportamiento);
        }
        else if(titulo==QStringLiteral("Biblioteca"))
        {
            auto* grupo = new QGroupBox(T(QStringLiteral("Carpetas de anime")), contenedor);
            auto* layoutGrupo=new QVBoxLayout(grupo);
            auto* carpetas=new QListWidget(grupo);
            carpetas->setObjectName(QStringLiteral("DirectoriosConfiguracion"));
            carpetas->setAlternatingRowColors(true);
            carpetas->setMinimumHeight(110);
            carpetas->setEnabled(false);
            auto* ayuda =
                new QLabel(T(QStringLiteral(
                               "Las ubicaciones se administran desde la sección Biblioteca de la ventana principal.")),
                           grupo);
            ayuda->setWordWrap(true);
            auto* botones=new QHBoxLayout;
            auto* agregar = new QPushButton(T(QStringLiteral("Añadir carpeta...")), grupo);
            agregar->setObjectName(QStringLiteral("AgregarDirectorioConfiguracion"));
            auto* quitar = new QPushButton(T(QStringLiteral("Quitar")), grupo);
            quitar->setObjectName(QStringLiteral("QuitarDirectorioConfiguracion"));
            agregar->setEnabled(false);
            quitar->setEnabled(false);
            botones->addWidget(agregar);
            botones->addWidget(quitar);
            botones->addStretch();
            layoutGrupo->addWidget(carpetas);
            layoutGrupo->addWidget(ayuda);
            layoutGrupo->addLayout(botones);
            disposicion->addWidget(grupo);
        }
        else if(titulo==QStringLiteral("Reconocimiento"))
        {
            auto* grupo = new QGroupBox(T(QStringLiteral("Detección multimedia")), contenedor);
            auto* formulario=new QFormLayout(grupo);
            auto* deteccion = CrearOpcion(
                QStringLiteral("Activar detección de reproductores"), QStringLiteral("DeteccionActivada"), grupo);
            deteccion->setEnabled(true);
            deteccion->setChecked(true);
            formulario->addRow(deteccion);
            auto* intervalo=new QSpinBox(grupo);
            intervalo->setObjectName(QStringLiteral("IntervaloDeteccion"));
            intervalo->setRange(1,60);
            intervalo->setValue(2);
            intervalo->setSuffix(QStringLiteral(" s"));
            intervalo->setEnabled(true);
            QObject::connect(deteccion,
                             &QCheckBox::toggled,
                             intervalo,
                             [intervalo](const bool activada) { intervalo->setEnabled(activada); });
            formulario->addRow(T(QStringLiteral("Intervalo de consulta:")), intervalo);
            auto* demora=new QSpinBox(grupo);
            demora->setObjectName(QStringLiteral("RetrasoActualizacion"));
            demora->setRange(0,300);
            demora->setValue(30);
            demora->setSuffix(QStringLiteral(" s"));
            demora->setEnabled(false);
            formulario->addRow(T(QStringLiteral("Demora antes de actualizar:")), demora);
            disposicion->addWidget(grupo);
            auto* validacion = new QGroupBox(T(QStringLiteral("Validación")), contenedor);
            auto* layoutValidacion=new QVBoxLayout(validacion);
            layoutValidacion->addWidget(
                CrearOpcion(QStringLiteral("Pausar el retraso cuando el reproductor no esté enfocado"),
                            QStringLiteral("PausarSinFoco"),
                            validacion));
            layoutValidacion->addWidget(
                CrearOpcion(QStringLiteral("Ignorar archivos fuera de las carpetas de biblioteca"),
                            QStringLiteral("SoloArchivosBiblioteca"),
                            validacion));
            disposicion->addWidget(validacion);
        }
        else if(titulo==QStringLiteral("Reproductores multimedia"))
        {
            auto* grupo = new QGroupBox(T(QStringLiteral("Reproductores detectables")), contenedor);
            auto* layoutGrupo=new QVBoxLayout(grupo);
            auto* lista=new QListWidget(grupo);
            lista->setObjectName(QStringLiteral("ListaReproductoresConfiguracion"));
            lista->setSelectionMode(QAbstractItemView::NoSelection);
            lista->setAlternatingRowColors(true);
            lista->setMinimumHeight(190);

            Multimedia::DeteccionMultimedia detector;
            const auto carga = detector.CargarDesdeRecurso();
            if (carga.correcto)
            {
                for (const Multimedia::PerfilMultimedia& perfil : detector.Perfiles())
                {
                    if (perfil.tipo != Multimedia::TipoAplicacionMultimedia::Reproductor)
                        continue;

                    auto* elemento = new QListWidgetItem(perfil.nombre, lista);
                    elemento->setFlags(elemento->flags() | Qt::ItemIsUserCheckable);
                    elemento->setCheckState(Qt::Checked);
                }
            }
            lista->setEnabled(carga.correcto && lista->count() > 0);

            auto* estado = new QLabel(
                carga.correcto
                    ? T(QStringLiteral("Desmarca los reproductores que Vesta no debe detectar."))
                    : T(QStringLiteral("No se pudo cargar el catálogo de reproductores: %1")).arg(carga.error),
                grupo);
            estado->setObjectName(QStringLiteral("EstadoCatalogoReproductores"));
            estado->setWordWrap(true);
            layoutGrupo->addWidget(lista);
            layoutGrupo->addWidget(estado);
            disposicion->addWidget(grupo);
        }
        else if(titulo==QStringLiteral("Streaming"))
        {
            auto* grupo = new QGroupBox(T(QStringLiteral("Navegadores web")), contenedor);
            auto* layoutGrupo=new QVBoxLayout(grupo);
            layoutGrupo->addWidget(CrearOpcion(QStringLiteral("Detectar contenido multimedia en navegadores"),
                                               QStringLiteral("DeteccionStreaming"),
                                               grupo));
            auto* navegadores=new QListWidget(grupo);
            navegadores->setObjectName(QStringLiteral("NavegadoresStreaming"));
            navegadores->setMinimumHeight(130);
            navegadores->setEnabled(false);
            layoutGrupo->addWidget(navegadores);
            disposicion->addWidget(grupo);
        }
        else if(titulo==QStringLiteral("Compartir"))
        {
            auto* grupo = new QGroupBox(T(QStringLiteral("Compartir actividad")), contenedor);
            auto* formulario=new QFormLayout(grupo);
            formulario->addRow(
                CrearOpcion(QStringLiteral("Activar el uso compartido"), QStringLiteral("CompartirActividad"), grupo));
            formulario->addRow(
                CrearOpcion(QStringLiteral("Mostrar actividad en Discord"), QStringLiteral("CompartirDiscord"), grupo));
            formulario->addRow(CrearOpcion(
                QStringLiteral("Enviar actividad a una dirección web"), QStringLiteral("CompartirHttp"), grupo));
            auto* url=new QLineEdit(grupo);
            url->setObjectName(QStringLiteral("UrlCompartir"));
            url->setPlaceholderText(QStringLiteral("https://"));
            url->setEnabled(false);
            formulario->addRow(T(QStringLiteral("Dirección:")), url);
            disposicion->addWidget(grupo);
        }
        else if (titulo == QStringLiteral("Lista de anime"))
        {
            auto* presentacion = new QGroupBox(T(QStringLiteral("Presentación de la lista")), contenedor);
            auto* formularioPresentacion = new QFormLayout(presentacion);
            auto* orden = new QComboBox(presentacion);
            orden->setObjectName(QStringLiteral("OrdenListaAnime"));
            orden->addItems({T(QStringLiteral("Título")),
                             T(QStringLiteral("Actualización reciente")),
                             T(QStringLiteral("Puntuación"))});
            orden->setEnabled(false);
            formularioPresentacion->addRow(T(QStringLiteral("Orden predeterminado:")), orden);

            auto* vista = new QComboBox(presentacion);
            vista->setObjectName(QStringLiteral("VistaListaAnime"));
            vista->addItems({T(QStringLiteral("Lista")), T(QStringLiteral("Tarjetas"))});
            vista->setEnabled(false);
            formularioPresentacion->addRow(T(QStringLiteral("Modo de visualización:")), vista);
            formularioPresentacion->addRow(CrearOpcion(QStringLiteral("Mostrar portadas en la lista"),
                                                       QStringLiteral("MostrarPortadasListaAnime"),
                                                       presentacion));
            formularioPresentacion->addRow(CrearOpcion(QStringLiteral("Mostrar puntuación y progreso"),
                                                       QStringLiteral("MostrarProgresoListaAnime"),
                                                       presentacion));
            disposicion->addWidget(presentacion);

            auto* seguimiento = new QGroupBox(T(QStringLiteral("Seguimiento del progreso")), contenedor);
            auto* disposicionSeguimiento = new QVBoxLayout(seguimiento);
            disposicionSeguimiento->addWidget(
                CrearOpcion(QStringLiteral("Actualizar el progreso al detectar un episodio"),
                            QStringLiteral("ActualizarProgresoListaAnime"),
                            seguimiento));
            disposicionSeguimiento->addWidget(CrearOpcion(QStringLiteral("Confirmar los cambios antes de sincronizar"),
                                                          QStringLiteral("ConfirmarCambiosListaAnime"),
                                                          seguimiento));
            disposicionSeguimiento->addWidget(CrearOpcion(QStringLiteral("Avisar cuando se detecte un episodio nuevo"),
                                                          QStringLiteral("NotificarEpisodioListaAnime"),
                                                          seguimiento));
            disposicion->addWidget(seguimiento);

            auto* estado = new QLabel(
                T(QStringLiteral(
                    "Estas preferencias están pendientes. La lista local y su progreso sí están disponibles.")),
                contenedor);
            estado->setObjectName(QStringLiteral("EstadoPendienteListaAnime"));
            estado->setWordWrap(true);
            disposicion->addWidget(estado);
        }
        else if (titulo == QStringLiteral("Torrents"))
        {
            auto* estado = new QLabel(
                T(QStringLiteral(
                    "El motor BitTorrent todavía no está integrado. Los valores de esta página son orientativos.")),
                contenedor);
            estado->setObjectName(QStringLiteral("EstadoPendienteTorrentsConfiguracion"));
            estado->setWordWrap(true);
            disposicion->addWidget(estado);

            auto* motor = new QGroupBox(T(QStringLiteral("Motor de descargas")), contenedor);
            auto* formularioMotor = new QFormLayout(motor);
            auto* cliente = new QComboBox(motor);
            cliente->setObjectName(QStringLiteral("ClienteBitTorrent"));
            cliente->addItem(T(QStringLiteral("Sin cliente conectado")));
            cliente->setEnabled(false);
            formularioMotor->addRow(T(QStringLiteral("Cliente:")), cliente);

            auto* directorio = new QLineEdit(motor);
            directorio->setObjectName(QStringLiteral("DirectorioDescargasTorrents"));
            directorio->setPlaceholderText(T(QStringLiteral("Selecciona una carpeta de descargas")));
            directorio->setEnabled(false);
            formularioMotor->addRow(T(QStringLiteral("Carpeta de descargas:")), directorio);

            auto* seleccionar = new QPushButton(T(QStringLiteral("Seleccionar cliente...")), motor);
            seleccionar->setObjectName(QStringLiteral("SeleccionarClienteBitTorrent"));
            seleccionar->setEnabled(false);
            formularioMotor->addRow(QString{}, seleccionar);
            formularioMotor->addRow(CrearOpcion(QStringLiteral("Iniciar las descargas al añadir una publicación"),
                                                QStringLiteral("IniciarDescargasTorrents"),
                                                motor));
            disposicion->addWidget(motor);

            auto* servicio = new QGroupBox(T(QStringLiteral("Estado del servicio")), contenedor);
            auto* disposicionServicio = new QVBoxLayout(servicio);
            auto* detalle = new QLabel(T(QStringLiteral("La conexión, el estado del cliente y las carpetas "
                                                        "supervisadas aparecerán aquí cuando exista una integración.")),
                                       servicio);
            detalle->setObjectName(QStringLiteral("DetalleServicioTorrentsConfiguracion"));
            detalle->setWordWrap(true);
            disposicionServicio->addWidget(detalle);
            disposicion->addWidget(servicio);
        }
        else if (titulo == QStringLiteral("Torrents / Descargas"))
        {
            auto* transferencias = new QGroupBox(T(QStringLiteral("Límites de transferencia")), contenedor);
            auto* formulario = new QFormLayout(transferencias);
            auto* simultaneas = new QSpinBox(transferencias);
            simultaneas->setObjectName(QStringLiteral("LimiteDescargasSimultaneas"));
            simultaneas->setRange(1, 32);
            simultaneas->setValue(3);
            simultaneas->setEnabled(false);
            formulario->addRow(T(QStringLiteral("Descargas simultáneas:")), simultaneas);

            auto* velocidadDescarga = new QSpinBox(transferencias);
            velocidadDescarga->setObjectName(QStringLiteral("LimiteVelocidadDescargaTorrents"));
            velocidadDescarga->setRange(0, 100000);
            velocidadDescarga->setSuffix(QStringLiteral(" KiB/s"));
            velocidadDescarga->setSpecialValueText(T(QStringLiteral("Sin límite")));
            velocidadDescarga->setEnabled(false);
            formulario->addRow(T(QStringLiteral("Velocidad de descarga:")), velocidadDescarga);

            auto* velocidadSubida = new QSpinBox(transferencias);
            velocidadSubida->setObjectName(QStringLiteral("LimiteVelocidadSubidaTorrents"));
            velocidadSubida->setRange(0, 100000);
            velocidadSubida->setSuffix(QStringLiteral(" KiB/s"));
            velocidadSubida->setSpecialValueText(T(QStringLiteral("Sin límite")));
            velocidadSubida->setEnabled(false);
            formulario->addRow(T(QStringLiteral("Velocidad de subida:")), velocidadSubida);
            disposicion->addWidget(transferencias);

            auto* comportamiento = new QGroupBox(T(QStringLiteral("Al completar una descarga")), contenedor);
            auto* disposicionComportamiento = new QVBoxLayout(comportamiento);
            disposicionComportamiento->addWidget(CrearOpcion(QStringLiteral("Abrir la carpeta al finalizar"),
                                                             QStringLiteral("AbrirCarpetaDescargaCompleta"),
                                                             comportamiento));
            disposicionComportamiento->addWidget(
                CrearOpcion(QStringLiteral("Eliminar archivos temporales al completar"),
                            QStringLiteral("EliminarTemporalesDescargaCompleta"),
                            comportamiento));
            disposicion->addWidget(comportamiento);
        }
        else if (titulo == QStringLiteral("Torrents / Filtros"))
        {
            auto* reglas = new QGroupBox(T(QStringLiteral("Reglas de búsqueda")), contenedor);
            auto* formulario = new QFormLayout(reglas);
            auto* incluir = new QLineEdit(reglas);
            incluir->setObjectName(QStringLiteral("IncluirTorrents"));
            incluir->setPlaceholderText(T(QStringLiteral("Palabras o grupos que quieres incluir")));
            incluir->setEnabled(false);
            formulario->addRow(T(QStringLiteral("Incluir:")), incluir);

            auto* excluir = new QLineEdit(reglas);
            excluir->setObjectName(QStringLiteral("ExcluirTorrents"));
            excluir->setPlaceholderText(T(QStringLiteral("Palabras o grupos que quieres excluir")));
            excluir->setEnabled(false);
            formulario->addRow(T(QStringLiteral("Excluir:")), excluir);

            auto* semillas = new QSpinBox(reglas);
            semillas->setObjectName(QStringLiteral("SemillasMinimasTorrents"));
            semillas->setRange(0, 100000);
            semillas->setValue(0);
            semillas->setEnabled(false);
            formulario->addRow(T(QStringLiteral("Semillas mínimas:")), semillas);
            disposicion->addWidget(reglas);

            auto* calidad = new QGroupBox(T(QStringLiteral("Calidad y duplicados")), contenedor);
            auto* disposicionCalidad = new QVBoxLayout(calidad);
            disposicionCalidad->addWidget(CrearOpcion(QStringLiteral("Preferir publicaciones de grupos verificados"),
                                                      QStringLiteral("PreferirGruposVerificadosTorrents"),
                                                      calidad));
            disposicionCalidad->addWidget(CrearOpcion(QStringLiteral("Excluir publicaciones duplicadas"),
                                                      QStringLiteral("ExcluirDuplicadosTorrents"),
                                                      calidad));
            disposicionCalidad->addWidget(CrearOpcion(QStringLiteral("Priorizar resoluciones de alta definición"),
                                                      QStringLiteral("PriorizarAltaDefinicionTorrents"),
                                                      calidad));
            disposicion->addWidget(calidad);

            auto* estado = new QLabel(
                T(QStringLiteral("Los filtros no se aplicarán hasta que Vesta incorpore un proveedor de búsqueda.")),
                contenedor);
            estado->setObjectName(QStringLiteral("EstadoPendienteFiltrosTorrents"));
            estado->setWordWrap(true);
            disposicion->addWidget(estado);
        }
        else if(titulo==QStringLiteral("Avanzado"))
        {
            auto* grupo = new QGroupBox(T(QStringLiteral("Opciones avanzadas")), contenedor);
            auto* layoutGrupo=new QVBoxLayout(grupo);
            auto* tabla=new QTableWidget(3,2,grupo);
            tabla->setObjectName(QStringLiteral("OpcionesAvanzadas"));
            tabla->setHorizontalHeaderLabels({T(QStringLiteral("Ajuste")), T(QStringLiteral("Valor"))});
            tabla->verticalHeader()->hide();
            tabla->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
            tabla->setEditTriggers(QAbstractItemView::NoEditTriggers);
            tabla->setSelectionMode(QAbstractItemView::NoSelection);
            const QStringList nombres{
                T(QStringLiteral("Registro")), T(QStringLiteral("Conexión")), T(QStringLiteral("Diagnóstico"))};
            for(int indice=0;indice<nombres.size();++indice)
            {
                tabla->setItem(indice,0,new QTableWidgetItem(nombres.at(indice)));
                tabla->setItem(indice, 1, new QTableWidgetItem(T(QStringLiteral("Por configurar"))));
            }
            layoutGrupo->addWidget(tabla);
            disposicion->addWidget(grupo);
        }
        else if(titulo==QStringLiteral("Caché"))
        {
            auto* grupo = new QGroupBox(T(QStringLiteral("Almacenamiento temporal")), contenedor);
            auto* formulario=new QFormLayout(grupo);
            auto* ruta=new QLineEdit(grupo);
            ruta->setObjectName(QStringLiteral("RutaCache"));
            ruta->setPlaceholderText(T(QStringLiteral("Ubicación predeterminada de Vesta")));
            ruta->setEnabled(false);
            formulario->addRow(T(QStringLiteral("Ubicación:")), ruta);
            auto* limite=new QSpinBox(grupo);
            limite->setObjectName(QStringLiteral("LimiteCache"));
            limite->setRange(64,4096);
            limite->setValue(512);
            limite->setSuffix(QStringLiteral(" MB"));
            limite->setEnabled(false);
            formulario->addRow(T(QStringLiteral("Límite:")), limite);
            auto* limpiar = new QPushButton(T(QStringLiteral("Limpiar caché")), grupo);
            limpiar->setObjectName(QStringLiteral("LimpiarCache"));
            limpiar->setEnabled(false);
            formulario->addRow(QString{},limpiar);
            disposicion->addWidget(grupo);
        }
        disposicion->addStretch();
        return contenedor;
    }
}

namespace Aplicacion
{
    DialogoConfiguracion::DialogoConfiguracion(Base::Configuracion& configuracion,
                                               QWidget* padre,
                                               std::function<void()> aplicarConfiguracionMonitor)
        : QDialog(padre)
        , configuracion_(configuracion)
        , clienteAniList_(configuracion)
        , _aplicarConfiguracionMonitor(aplicarConfiguracionMonitor)
    {
        setObjectName(QStringLiteral("DialogoConfiguracion"));
        setWindowTitle(T(QStringLiteral("Configuración de Vesta")));
        setMinimumSize(820, 570);
        resize(900, 620);

        auto* disposicionPrincipal = new QVBoxLayout(this);
        disposicionPrincipal->setContentsMargins(18, 18, 18, 14);
        disposicionPrincipal->setSpacing(14);

        auto* contenido = new QHBoxLayout;
        contenido->setSpacing(18);

        categorias_ = new QTreeWidget(this);
        categorias_->setObjectName(QStringLiteral("CategoriasConfiguracion"));
        categorias_->setHeaderHidden(true);
        categorias_->setIndentation(18);
        categorias_->setFixedWidth(215);
        categorias_->setRootIsDecorated(false);
        categorias_->setUniformRowHeights(true);

        auto* zonaPaginas = new QWidget(this);
        auto* disposicionPaginas = new QVBoxLayout(zonaPaginas);
        disposicionPaginas->setContentsMargins(0, 0, 0, 0);
        disposicionPaginas->setSpacing(10);

        tituloPagina_ = new QLabel(zonaPaginas);
        tituloPagina_->setObjectName(QStringLiteral("TituloConfiguracion"));
        descripcionPagina_ = new QLabel(zonaPaginas);
        descripcionPagina_->setObjectName(QStringLiteral("DescripcionConfiguracion"));

        paginas_ = new QStackedWidget(zonaPaginas);
        paginas_->setObjectName(QStringLiteral("PaginasConfiguracion"));
        auto* desplazamiento = new QScrollArea(zonaPaginas);
        desplazamiento->setObjectName(QStringLiteral("DesplazamientoConfiguracion"));
        desplazamiento->setWidgetResizable(true);
        desplazamiento->setFrameShape(QFrame::NoFrame);
        desplazamiento->setWidget(paginas_);

        disposicionPaginas->addWidget(tituloPagina_);
        disposicionPaginas->addWidget(descripcionPagina_);
        disposicionPaginas->addWidget(desplazamiento, 1);
        contenido->addWidget(categorias_);
        contenido->addWidget(zonaPaginas, 1);
        disposicionPrincipal->addLayout(contenido, 1);

        auto* pie = new QHBoxLayout;
        estado_ =
            new QLabel(T(QStringLiteral("Los apartados pendientes se habilitarán al conectar sus módulos.")), this);
        estado_->setObjectName(QStringLiteral("EstadoConfiguracion"));
        estado_->setWordWrap(true);

        auto* botones = new QDialogButtonBox(
            QDialogButtonBox::Ok | QDialogButtonBox::Cancel | QDialogButtonBox::Apply,
            this
        );
        botones->setObjectName(QStringLiteral("BotonesConfiguracion"));
        pie->addWidget(estado_, 1);
        pie->addWidget(botones);
        disposicionPrincipal->addLayout(pie);

        // Cuentas
        auto* cuentas = AgregarCategoria(nullptr, QStringLiteral("Cuentas"), paginas_->count());
        paginas_->addWidget(
            CrearPagina(QStringLiteral("Cuentas"),
                        T(QStringLiteral("Conecta Vesta con los servicios donde gestionas tu lista de anime.")),
                        {QStringLiteral("AniList|Cuenta y sincronización de listas de AniList."),
                         QStringLiteral("Kitsu|Cuenta y sincronización de listas de Kitsu."),
                         QStringLiteral("MyAnimeList|Cuenta y sincronización de listas de MyAnimeList.")}));

        // Aplicación
        AgregarCategoria(nullptr, QStringLiteral("Aplicación"), paginas_->count());
        paginas_->addWidget(CrearPagina(
            QStringLiteral("Aplicación"),
            T(QStringLiteral("Preferencias generales de Vesta, idioma, apariencia y comportamiento de la ventana.")),
            {QStringLiteral("Apariencia|Tema claro, oscuro o el que utilice Windows."),
             QStringLiteral("Idioma|Idioma de la interfaz y presentación de títulos."),
             QStringLiteral("Comportamiento|Inicio, cierre y presencia en el área de notificación.")}));

        // Preferencias de presentación y seguimiento de la lista personal.
        AgregarCategoria(nullptr, QStringLiteral("Lista de anime"), paginas_->count());
        paginas_->addWidget(
            CrearPagina(QStringLiteral("Lista de anime"),
                        T(QStringLiteral("Preferencias de presentación y seguimiento de la lista personal.")),
                        {}));

        // Biblioteca
        AgregarCategoria(nullptr, QStringLiteral("Biblioteca"), paginas_->count());
        paginas_->addWidget(CrearPagina(
            QStringLiteral("Biblioteca"),
            T(QStringLiteral("Ubicaciones y criterios utilizados para localizar el contenido multimedia.")),
            {QStringLiteral("Carpetas|Las carpetas se administran directamente desde la sección Biblioteca."),
             QStringLiteral("Indexación|Formatos compatibles, exploración de subcarpetas y actualización del índice."),
             QStringLiteral("Organización|Preferencias para ordenar y presentar los archivos detectados.")}));

        // Reconocimiento
        auto* reconocimiento = AgregarCategoria(nullptr, QStringLiteral("Reconocimiento"), paginas_->count());
        paginas_->addWidget(CrearPagina(
            QStringLiteral("Reconocimiento"),
            T(QStringLiteral(
                "Controla cómo Vesta detecta la reproducción e identifica el contenido que estás viendo.")),
            {QStringLiteral("Detección|Activación del monitor multimedia y frecuencia de consulta."),
             QStringLiteral("Actualización|Momento en el que se revisa el progreso de reproducción."),
             QStringLiteral("Criterios|Preferencias para limitar la identificación al contenido de tu biblioteca.")}));
        reconocimiento->setExpanded(true);

        AgregarCategoria(reconocimiento, QStringLiteral("Reproductores"), paginas_->count());
        paginas_->addWidget(CrearPagina(
            QStringLiteral("Reproductores multimedia"),
            T(QStringLiteral("Aplicaciones que Vesta puede supervisar para detectar contenido en reproducción.")),
            {QStringLiteral(
                 "Aplicaciones detectadas|Catálogo de reproductores compatibles y sus reglas de identificación."),
             QStringLiteral("Preferencias|Prioridad y comportamiento de cada reproductor.")}));

        AgregarCategoria(reconocimiento, QStringLiteral("Streaming"), paginas_->count());
        paginas_->addWidget(
            CrearPagina(QStringLiteral("Streaming"),
                        T(QStringLiteral(
                            "Opciones de reconocimiento para contenido reproducido en navegadores y plataformas web.")),
                        {QStringLiteral("Navegadores|Detección de pestañas y direcciones de contenido."),
                         QStringLiteral("Servicios|Reglas específicas de los servicios de streaming compatibles.")}));

        // Compartir
        AgregarCategoria(nullptr, QStringLiteral("Compartir"), paginas_->count());
        paginas_->addWidget(
            CrearPagina(QStringLiteral("Compartir"),
                        T(QStringLiteral("Configura cómo se presenta y comparte tu actividad multimedia.")),
                        {QStringLiteral("Actividad|Preferencias de publicación de la reproducción actual."),
                         QStringLiteral("Integraciones|Servicios externos y presencia enriquecida.")}));

        // Torrents conserva su jerarquía aunque todavía no exista un motor de descargas.
        auto* torrents = AgregarCategoria(nullptr, QStringLiteral("Torrents"), paginas_->count());
        paginas_->addWidget(
            CrearPagina(QStringLiteral("Torrents"),
                        T(QStringLiteral("Configuración prevista para el cliente y los proveedores de torrents.")),
                        {}));

        AgregarCategoria(torrents, QStringLiteral("Descargas"), paginas_->count());
        paginas_->addWidget(CrearPagina(QStringLiteral("Torrents / Descargas"),
                                        T(QStringLiteral("Límites, ubicación y comportamiento de las transferencias.")),
                                        {}));

        AgregarCategoria(torrents, QStringLiteral("Filtros"), paginas_->count());
        paginas_->addWidget(
            CrearPagina(QStringLiteral("Torrents / Filtros"),
                        T(QStringLiteral("Reglas para localizar publicaciones y priorizar sus características.")),
                        {}));

        // Avanzado y caché
        auto* avanzado = AgregarCategoria(nullptr, QStringLiteral("Avanzado"), paginas_->count());
        paginas_->addWidget(
            CrearPagina(QStringLiteral("Avanzado"),
                        T(QStringLiteral("Opciones técnicas de diagnóstico, red y comportamiento interno.")),
                        {QStringLiteral("Diagnóstico|Registro, información técnica y opciones de depuración."),
                         QStringLiteral("Red|Configuración de conexión y proxy."),
                         QStringLiteral("Supervisión|Intervalos y límites de las consultas en segundo plano.")}));
        avanzado->setExpanded(true);

        AgregarCategoria(avanzado, QStringLiteral("Caché"), paginas_->count());
        paginas_->addWidget(
            CrearPagina(QStringLiteral("Caché"),
                        T(QStringLiteral("Datos temporales utilizados para acelerar consultas y análisis.")),
                        {QStringLiteral("Almacenamiento|Ubicación y tamaño de los datos temporales."),
                         QStringLiteral("Mantenimiento|Consulta y limpieza de la caché.")}));

        identificadorAniList_ = findChild<QLineEdit*>(QStringLiteral("IdentificadorAplicacionAniList"));
        usuarioAniList_ = findChild<QLineEdit*>(QStringLiteral("UsuarioAniList"));
        botonAutorizarAniList_ = findChild<QPushButton*>(QStringLiteral("AutorizarCuenta"));
        botonDesconectarAniList_ = findChild<QPushButton*>(QStringLiteral("DesconectarCuentaAniList"));
        estadoAniList_ = findChild<QLabel*>(QStringLiteral("EstadoCuentaAniList"));
        esquemaColor_ = findChild<QComboBox*>(QStringLiteral("EsquemaColor"));
        idiomaInterfaz_ = findChild<QComboBox*>(QStringLiteral("IdiomaInterfaz"));
        _deteccionActivada = findChild<QCheckBox*>(QStringLiteral("DeteccionActivada"));
        _intervaloDeteccion = findChild<QSpinBox*>(QStringLiteral("IntervaloDeteccion"));
        _listaReproductores = findChild<QListWidget*>(QStringLiteral("ListaReproductoresConfiguracion"));

        if (_listaReproductores)
        {
            const QStringList perfilesDesactivados =
                configuracion_.Obtener(QStringLiteral("Multimedia/PerfilesDesactivados")).toStringList();
            for (int indice = 0; indice < _listaReproductores->count(); ++indice)
            {
                auto* elemento = _listaReproductores->item(indice);
                elemento->setCheckState(
                    perfilesDesactivados.contains(elemento->text(), Qt::CaseInsensitive)
                        ? Qt::Unchecked
                        : Qt::Checked);
            }
        }

        if (_deteccionActivada)
            _deteccionActivada->setChecked(
                configuracion_.Obtener(QStringLiteral("Multimedia/DeteccionActivada"), true).toBool());
        if (_intervaloDeteccion)
            _intervaloDeteccion->setValue(
                configuracion_.Obtener(QStringLiteral("Multimedia/IntervaloConsultaSegundos"), 2).toInt());

        if (esquemaColor_)
            esquemaColor_->setCurrentIndex(esquemaColor_->findData(
                configuracion_.Obtener(QStringLiteral("Aplicacion/EsquemaColor"), QStringLiteral("sistema"))
                    .toString()));
        if (idiomaInterfaz_)
            idiomaInterfaz_->setCurrentIndex(idiomaInterfaz_->findData(
                configuracion_.Obtener(QStringLiteral("Aplicacion/Idioma"), QStringLiteral("sistema")).toString()));

        if (identificadorAniList_)
            identificadorAniList_->setText(clienteAniList_.IdentificadorAplicacion());

        connect(identificadorAniList_, &QLineEdit::textChanged, this,
            [this]() { ActualizarEstadoAniList(); });
        connect(botonAutorizarAniList_, &QPushButton::clicked,
            this, &DialogoConfiguracion::AutorizarAniList);
        connect(botonDesconectarAniList_, &QPushButton::clicked,
            this, &DialogoConfiguracion::DesconectarAniList);
        connect(&clienteAniList_, &Anime::ClienteAniList::CuentaCambiada,
            this, [this]() { ActualizarEstadoAniList(); });
        connect(&clienteAniList_, &Anime::ClienteAniList::AutorizacionTerminada,
            this, [this](const bool correcta, const QString& error)
            {
                autorizandoAniList_ = false;
                ActualizarEstadoAniList();
                if (correcta)
                {
                    if (estado_) estado_->setText(T(QStringLiteral("Cuenta AniList conectada.")));
                }
                else
                {
                    if (estado_) estado_->setText(T(QStringLiteral("No se pudo conectar con AniList.")));
                    QMessageBox::warning(this, QStringLiteral("AniList"), error);
                }
            });
        ActualizarEstadoAniList();

        connect(categorias_, &QTreeWidget::currentItemChanged, this,
            [this](QTreeWidgetItem* actual, QTreeWidgetItem*)
            {
                CambiarCategoria(actual);
            });
        connect(botones, &QDialogButtonBox::accepted, this, [this]()
        {
            if (GuardarConfiguracion())
                accept();
        });
        connect(botones, &QDialogButtonBox::rejected, this, &QDialog::reject);
        connect(botones->button(QDialogButtonBox::Apply), &QPushButton::clicked,
            this, [this]() { (void)GuardarConfiguracion(); });

        categorias_->expandAll();
        categorias_->setCurrentItem(cuentas);
        CambiarCategoria(cuentas);


    }

    QWidget* DialogoConfiguracion::CrearPagina(
        const QString& titulo,
        const QString& descripcion,
        const QStringList& secciones)
    {
        auto* pagina = new QWidget;
        auto* disposicionPagina = new QVBoxLayout(pagina);
        disposicionPagina->setContentsMargins(4, 4, 4, 12);
        disposicionPagina->setSpacing(12);

        auto* introduccion = new QLabel(T(descripcion), pagina);
        introduccion->setObjectName(QStringLiteral("IntroduccionConfiguracion"));
        introduccion->setWordWrap(true);
        disposicionPagina->addWidget(introduccion);

        disposicionPagina->addWidget(CrearControlesPagina(titulo, pagina));
        for (const QString& seccion : secciones)
        {
            const QStringList partes = seccion.split(QChar(u'|'));
            disposicionPagina->addWidget(CrearGrupo(partes.value(0), partes.value(1), pagina));
        }
        disposicionPagina->addStretch();
        pagina->setProperty("titulo", titulo);
        return pagina;
    }

    QTreeWidgetItem* DialogoConfiguracion::AgregarCategoria(
        QTreeWidgetItem* padre,
        const QString& texto,
        const int pagina,
        const bool disponible)
    {
        auto* elemento = padre ? new QTreeWidgetItem(padre) : new QTreeWidgetItem(categorias_);
        elemento->setText(0, T(texto));
        elemento->setData(0, RolPagina, pagina);
        elemento->setSizeHint(0, QSize(0, 30));
        if (!disponible)
        {
            elemento->setDisabled(true);
            elemento->setToolTip(0, T(QStringLiteral("Este apartado aún no está disponible.")));
        }
        return elemento;
    }

    void DialogoConfiguracion::CambiarCategoria(QTreeWidgetItem* elemento)
    {
        if (!elemento)
            return;

        const int indice = elemento->data(0, RolPagina).toInt();
        if (indice < 0 || indice >= paginas_->count())
            return;

        QWidget* pagina = paginas_->widget(indice);
        paginas_->setCurrentIndex(indice);
        tituloPagina_->setText(T(pagina->property("titulo").toString()));
        const auto* introduccion = pagina->findChild<QLabel*>(QStringLiteral("IntroduccionConfiguracion"));
        descripcionPagina_->setText(introduccion ? introduccion->text() : QString{});
    }
}

namespace Aplicacion
{
    bool DialogoConfiguracion::GuardarConfiguracion()
    {
        QString error;
        if (identificadorAniList_ &&
            !clienteAniList_.EstablecerIdentificadorAplicacion(identificadorAniList_->text(), &error))
        {
            QMessageBox::warning(this, QStringLiteral("AniList"), error);
            return false;
        }

        const QString esquema = esquemaColor_ ? esquemaColor_->currentData().toString() : QStringLiteral("sistema");
        const QString idioma = idiomaInterfaz_ ? idiomaInterfaz_->currentData().toString() : QStringLiteral("sistema");
        const QString idiomaAnterior = Localizacion::Idioma();
        configuracion_.Establecer(QStringLiteral("Aplicacion/EsquemaColor"), esquema);
        configuracion_.Establecer(QStringLiteral("Aplicacion/Idioma"), idioma);
        configuracion_.Establecer(QStringLiteral("Multimedia/DeteccionActivada"),
                                  _deteccionActivada ? _deteccionActivada->isChecked() : true);
        configuracion_.Establecer(QStringLiteral("Multimedia/IntervaloConsultaSegundos"),
                                  _intervaloDeteccion ? _intervaloDeteccion->value() : 2);
        if (_listaReproductores && _listaReproductores->isEnabled())
        {
            QStringList perfilesDesactivados =
                configuracion_.Obtener(QStringLiteral("Multimedia/PerfilesDesactivados")).toStringList();
            for (int indice = 0; indice < _listaReproductores->count(); ++indice)
            {
                const auto* elemento = _listaReproductores->item(indice);
                for (int existente = perfilesDesactivados.size() - 1; existente >= 0; --existente)
                {
                    if (QString::compare(perfilesDesactivados.at(existente), elemento->text(),
                                         Qt::CaseInsensitive) == 0)
                        perfilesDesactivados.removeAt(existente);
                }
                if (elemento->checkState() == Qt::Unchecked)
                    perfilesDesactivados.push_back(elemento->text());
            }
            configuracion_.Establecer(QStringLiteral("Multimedia/PerfilesDesactivados"), perfilesDesactivados);
        }
        if (!configuracion_.Sincronizar(&error))
        {
            QMessageBox::warning(this,
                                 QStringLiteral("Vesta"),
                                 Aplicacion::Localizacion::Texto("No se pudo guardar la configuración: %1").arg(error));
            return false;
        }

        Tema::Aplicar(esquema);
        const bool idiomaAplicado = Localizacion::Aplicar(idioma);
        if (_aplicarConfiguracionMonitor) _aplicarConfiguracionMonitor();
        if (!idiomaAplicado)
        {
            if (estado_) estado_->setText(T(QStringLiteral("No se pudo cargar el idioma seleccionado.")));
            return false;
        }

        ActualizarEstadoAniList();
        if (estado_)
        {
            estado_->setText(
                idiomaAnterior != Localizacion::Idioma()
                    ? Aplicacion::Localizacion::Texto("Idioma guardado. Reinicia Vesta para aplicar todos los textos.")
                    : Aplicacion::Localizacion::Texto("Configuración guardada."));
        }
        return true;
    }

    void DialogoConfiguracion::AutorizarAniList()
    {
        if (!GuardarConfiguracion())
            return;

        const QUrl url = Anime::ClienteAniList::UrlAutorizacion(
            clienteAniList_.IdentificadorAplicacion());
        if (!url.isValid() || url.isEmpty())
        {
            QMessageBox::warning(this,
                                 QStringLiteral("AniList"),
                                 T(QStringLiteral("Introduce el ID de aplicación registrado en AniList Developers.")));
            return;
        }

        if (!QDesktopServices::openUrl(url))
        {
            QMessageBox::warning(this,
                                 QStringLiteral("AniList"),
                                 T(QStringLiteral("No se pudo abrir la página de autorización en el navegador.")));
            return;
        }

        bool aceptado = false;
        const QString token = QInputDialog::getText(
            this,
            T(QStringLiteral("Autorizar AniList")),
            T(QStringLiteral("Pega el token de acceso o la URL completa de la página de autorización:")),
            QLineEdit::Password,
            QString{},
            &aceptado);
        if (!aceptado || token.trimmed().isEmpty())
            return;

        autorizandoAniList_ = true;
        ActualizarEstadoAniList();
        if (estado_) estado_->setText(T(QStringLiteral("Validando la cuenta de AniList...")));
        clienteAniList_.Autorizar(token);
    }

    void DialogoConfiguracion::DesconectarAniList()
    {
        if (!clienteAniList_.EstaAutenticado())
            return;

        if (QMessageBox::question(this,
                                  T(QStringLiteral("Desconectar AniList")),
                                  T(QStringLiteral("¿Quieres eliminar la sesión guardada de AniList?"))) !=
            QMessageBox::Yes)
            return;

        QString error;
        if (!clienteAniList_.Desconectar(&error))
        {
            QMessageBox::warning(this, QStringLiteral("AniList"), error);
            return;
        }

        ActualizarEstadoAniList();
        if (estado_) estado_->setText(T(QStringLiteral("Cuenta AniList desconectada.")));
    }

    void DialogoConfiguracion::ActualizarEstadoAniList()
    {
        if (!identificadorAniList_)
            return;

        bool idValido = false;
        const qulonglong numero = identificadorAniList_->text().trimmed().toULongLong(&idValido);
        idValido = idValido && numero > 0;

        const bool autenticado = clienteAniList_.EstaAutenticado();
        if (usuarioAniList_)
            usuarioAniList_->setText(clienteAniList_.Usuario());
        if (botonAutorizarAniList_)
        {
            botonAutorizarAniList_->setEnabled(idValido && !autorizandoAniList_);
            botonAutorizarAniList_->setText(autenticado ? T(QStringLiteral("Volver a autorizar"))
                                                        : T(QStringLiteral("Autorizar cuenta")));
        }
        if (botonDesconectarAniList_)
            botonDesconectarAniList_->setEnabled(autenticado && !autorizandoAniList_);

        if (estadoAniList_)
        {
            if (autorizandoAniList_) estadoAniList_->setText(T(QStringLiteral("Validando la cuenta...")));
            else if (autenticado)
                estadoAniList_->setText(T(QStringLiteral("Conectado como %1.")).arg(clienteAniList_.Usuario()));
            else if (!idValido)
                estadoAniList_->setText(T(QStringLiteral("Introduce el ID de aplicación registrado en AniList.")));
            else estadoAniList_->setText(T(QStringLiteral("AniList no está conectado.")));
        }
    }
}
