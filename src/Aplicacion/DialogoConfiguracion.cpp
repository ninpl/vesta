#include "DialogoConfiguracion.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFrame>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QStackedWidget>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QVBoxLayout>

namespace
{
    constexpr auto RolPagina = Qt::UserRole + 1;

    QGroupBox* CrearGrupo(const QString& titulo, const QString& descripcion, QWidget* padre)
    {
        auto* grupo = new QGroupBox(titulo, padre);
        auto* disposicion = new QVBoxLayout(grupo);
        auto* texto = new QLabel(descripcion, grupo);
        texto->setWordWrap(true);
        disposicion->addWidget(texto);
        return grupo;
    }
}

namespace Aplicacion
{
    DialogoConfiguracion::DialogoConfiguracion(QWidget* padre)
        : QDialog(padre)
    {
        setObjectName(QStringLiteral("DialogoConfiguracion"));
        setWindowTitle(QStringLiteral("Configuración de Vesta"));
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
        estado_ = new QLabel(
            QStringLiteral("Los apartados pendientes se habilitarán al conectar sus módulos."),
            this
        );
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
        paginas_->addWidget(CrearPagina(
            QStringLiteral("Cuentas"),
            QStringLiteral("Conecta Vesta con los servicios donde gestionas tu lista de anime."),
            {
                QStringLiteral("AniList|Cuenta y sincronización de listas de AniList."),
                QStringLiteral("Kitsu|Cuenta y sincronización de listas de Kitsu."),
                QStringLiteral("MyAnimeList|Cuenta y sincronización de listas de MyAnimeList.")
            }
        ));

        // Aplicación
        AgregarCategoria(nullptr, QStringLiteral("Aplicación"), paginas_->count());
        paginas_->addWidget(CrearPagina(
            QStringLiteral("Aplicación"),
            QStringLiteral("Preferencias generales de Vesta, idioma, apariencia y comportamiento de la ventana."),
            {
                QStringLiteral("Apariencia|Tema claro, oscuro o el que utilice Windows."),
                QStringLiteral("Idioma|Idioma de la interfaz y presentación de títulos."),
                QStringLiteral("Comportamiento|Inicio, cierre y presencia en el área de notificación.")
            }
        ));

        auto* listaAnime = AgregarCategoria(nullptr, QStringLiteral("Lista de anime"), -1, false);
        listaAnime->setToolTip(0, QStringLiteral("La lista personal se habilitará junto con la integración de cuentas."));

        // Biblioteca
        AgregarCategoria(nullptr, QStringLiteral("Biblioteca"), paginas_->count());
        paginas_->addWidget(CrearPagina(
            QStringLiteral("Biblioteca"),
            QStringLiteral("Ubicaciones y criterios utilizados para localizar el contenido multimedia."),
            {
                QStringLiteral("Carpetas|Las carpetas se administran directamente desde la sección Biblioteca."),
                QStringLiteral("Indexación|Formatos compatibles, exploración de subcarpetas y actualización del índice."),
                QStringLiteral("Organización|Preferencias para ordenar y presentar los archivos detectados.")
            }
        ));

        // Reconocimiento
        auto* reconocimiento = AgregarCategoria(nullptr, QStringLiteral("Reconocimiento"), paginas_->count());
        paginas_->addWidget(CrearPagina(
            QStringLiteral("Reconocimiento"),
            QStringLiteral("Controla cómo Vesta detecta la reproducción e identifica el contenido que estás viendo."),
            {
                QStringLiteral("Detección|Activación del monitor multimedia y frecuencia de consulta."),
                QStringLiteral("Actualización|Momento en el que se revisa el progreso de reproducción."),
                QStringLiteral("Criterios|Preferencias para limitar la identificación al contenido de tu biblioteca.")
            }
        ));
        reconocimiento->setExpanded(true);

        AgregarCategoria(reconocimiento, QStringLiteral("Reproductores"), paginas_->count());
        paginas_->addWidget(CrearPagina(
            QStringLiteral("Reproductores multimedia"),
            QStringLiteral("Aplicaciones que Vesta puede supervisar para detectar contenido en reproducción."),
            {
                QStringLiteral("Aplicaciones detectadas|Catálogo de reproductores compatibles y sus reglas de identificación."),
                QStringLiteral("Preferencias|Prioridad y comportamiento de cada reproductor.")
            }
        ));

        AgregarCategoria(reconocimiento, QStringLiteral("Streaming"), paginas_->count());
        paginas_->addWidget(CrearPagina(
            QStringLiteral("Streaming"),
            QStringLiteral("Opciones de reconocimiento para contenido reproducido en navegadores y plataformas web."),
            {
                QStringLiteral("Navegadores|Detección de pestañas y direcciones de contenido."),
                QStringLiteral("Servicios|Reglas específicas de los servicios de streaming compatibles.")
            }
        ));

        // Compartir
        AgregarCategoria(nullptr, QStringLiteral("Compartir"), paginas_->count());
        paginas_->addWidget(CrearPagina(
            QStringLiteral("Compartir"),
            QStringLiteral("Configura cómo se presenta y comparte tu actividad multimedia."),
            {
                QStringLiteral("Actividad|Preferencias de publicación de la reproducción actual."),
                QStringLiteral("Integraciones|Servicios externos y presencia enriquecida.")
            }
        ));

        // Torrents: Taiga mantiene este apartado como espacio sin implementar.
        auto* torrents = AgregarCategoria(nullptr, QStringLiteral("Torrents"), -1, false);
        AgregarCategoria(torrents, QStringLiteral("Descargas"), -1, false);
        AgregarCategoria(torrents, QStringLiteral("Filtros"), -1, false);

        // Avanzado y caché
        auto* avanzado = AgregarCategoria(nullptr, QStringLiteral("Avanzado"), paginas_->count());
        paginas_->addWidget(CrearPagina(
            QStringLiteral("Avanzado"),
            QStringLiteral("Opciones técnicas de diagnóstico, red y comportamiento interno."),
            {
                QStringLiteral("Diagnóstico|Registro, información técnica y opciones de depuración."),
                QStringLiteral("Red|Configuración de conexión y proxy."),
                QStringLiteral("Supervisión|Intervalos y límites de las consultas en segundo plano.")
            }
        ));
        avanzado->setExpanded(true);

        AgregarCategoria(avanzado, QStringLiteral("Caché"), paginas_->count());
        paginas_->addWidget(CrearPagina(
            QStringLiteral("Caché"),
            QStringLiteral("Datos temporales utilizados para acelerar consultas y análisis."),
            {
                QStringLiteral("Almacenamiento|Ubicación y tamaño de los datos temporales."),
                QStringLiteral("Mantenimiento|Consulta y limpieza de la caché.")
            }
        ));

        connect(categorias_, &QTreeWidget::currentItemChanged, this,
            [this](QTreeWidgetItem* actual, QTreeWidgetItem*)
            {
                CambiarCategoria(actual);
            });
        connect(botones, &QDialogButtonBox::accepted, this, &QDialog::accept);
        connect(botones, &QDialogButtonBox::rejected, this, &QDialog::reject);
        connect(botones->button(QDialogButtonBox::Apply), &QPushButton::clicked, this, [this]()
        {
            estado_->setText(QStringLiteral("La persistencia de estas opciones se conectará a sus módulos."));
        });

        categorias_->expandAll();
        categorias_->setCurrentItem(cuentas);
        CambiarCategoria(cuentas);

        setStyleSheet(QStringLiteral(R"(
            QDialog { background: #f3f5f9; color: #273246; font-family: "Segoe UI"; }
            QTreeWidget {
                background: #ffffff; border: 1px solid #e4e9f1; border-radius: 9px;
                padding: 7px; outline: 0;
            }
            QTreeWidget::item { height: 31px; padding-left: 5px; }
            QTreeWidget::item:selected { background: #e9edfc; color: #4459ae; border-radius: 5px; }
            QLabel#TituloConfiguracion { color: #202b3d; font-size: 23px; font-weight: 700; }
            QLabel#DescripcionConfiguracion, QLabel#EstadoConfiguracion { color: #778398; }
            QGroupBox {
                background: #ffffff; border: 1px solid #e4e9f1; border-radius: 10px;
                margin-top: 12px; padding: 13px; font-weight: 600; color: #354158;
            }
            QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 5px; }
            QGroupBox QLabel { color: #7a879b; font-weight: normal; }
            QPushButton {
                background: #e9edfc; color: #4a5fb5; border: 0; border-radius: 6px;
                padding: 7px 12px; font-weight: 600;
            }
        )"));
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

        auto* introduccion = new QLabel(descripcion, pagina);
        introduccion->setObjectName(QStringLiteral("IntroduccionConfiguracion"));
        introduccion->setWordWrap(true);
        disposicionPagina->addWidget(introduccion);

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
        elemento->setText(0, texto);
        elemento->setData(0, RolPagina, pagina);
        elemento->setSizeHint(0, QSize(0, 30));
        if (!disponible)
        {
            elemento->setDisabled(true);
            elemento->setToolTip(0, QStringLiteral("Este apartado aún no está disponible."));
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
        tituloPagina_->setText(pagina->property("titulo").toString());
        descripcionPagina_->setText(
            pagina->findChild<QLabel*>(QStringLiteral("IntroduccionConfiguracion"))->text()
        );
    }
}
