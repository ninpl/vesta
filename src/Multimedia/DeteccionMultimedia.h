#pragma once

#include <QByteArray>
#include <QRegularExpression>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QVector>
#include <QtGlobal>

#include "Texto/AnalizadorNombres.h"

namespace Multimedia
{
    enum class TipoAplicacionMultimedia : unsigned char
    {
        Reproductor,
        Navegador
    };

    struct PerfilMultimedia
    {
        QString nombre;
        TipoAplicacionMultimedia tipo{TipoAplicacionMultimedia::Reproductor};
        QStringList clasesVentana;
        QStringList ejecutables;
        QRegularExpression formatoTitulo;
    };

    struct InstanciaMultimedia
    {
        QString nombre;
        TipoAplicacionMultimedia tipo{TipoAplicacionMultimedia::Reproductor};
        quint32 idProceso{};
        quintptr identificadorVentana{};
        QString ejecutable;
        QString rutaEjecutable;
        QString claseVentana;
        QString tituloVentana;
        QString tituloMultimedia;
    };

    struct ResultadoCargaCatalogo
    {
        bool correcto{};
        qsizetype perfilesCargados{};
        QString error;
    };

    struct ResultadoDeteccionMultimedia
    {
        bool soportado{};
        bool correcto{};
        qsizetype ventanasExaminadas{};
        QVector<InstanciaMultimedia> instancias;
        QString error;
    };

    struct ResultadoSeleccionInstanciaMultimedia
    {
        bool correcto{};
        bool seleccionada{};
        bool conservada{};
        InstanciaMultimedia instancia;
        QString error;
    };


    struct PestanaNavegador
    {
        QString titulo;
        bool seleccionada{};
    };

    struct ResultadoConsultaNavegador
    {
        bool soportado{};
        bool correcto{};
        qsizetype elementosInspeccionados{};
        bool exploracionLimitada{};
        QString tituloVentana;
        QString direccion;
        QVector<PestanaNavegador> pestanas;
        QString error;
    };


    enum class TipoContenidoNavegador : unsigned char
    {
        Desconocido,
        PaginaWeb,
        VideoEnLinea,
        ArchivoMultimedia
    };

    struct ResultadoAnalisisNavegador
    {
        bool correcto{};
        TipoContenidoNavegador tipo{TipoContenidoNavegador::Desconocido};
        QString direccion;
        QString dominio;
        QString tituloContenido;
        Texto::ResultadoAnalisisNombre nombre;
        QString error;
    };

    struct ResultadoArchivosAbiertos
    {
        bool soportado{};
        bool correcto{};
        qsizetype manejadoresInspeccionados{};
        QStringList rutas;
        QString error;
    };

    enum class TipoArchivoMultimedia : unsigned char
    {
        Video,
        Audio,
        Subtitulo,
        Auxiliar
    };

    struct ArchivoAbiertoAnalizado
    {
        QString ruta;
        TipoArchivoMultimedia tipo{TipoArchivoMultimedia::Auxiliar};
        Texto::ResultadoAnalisisNombre nombre;
        bool seleccionado{};
    };

    struct ResultadoAnalisisArchivosAbiertos
    {
        bool correcto{};
        qsizetype archivosAnalizados{};
        QVector<ArchivoAbiertoAnalizado> archivos;
        QString error;
    };

    enum class OrigenContenidoMultimedia : unsigned char
    {
        Ninguno,
        TituloVentana,
        ArchivoLocal,
        Navegador
    };

    struct ResultadoAnalisisInstanciaMultimedia
    {
        bool correcto{};
        OrigenContenidoMultimedia origen{OrigenContenidoMultimedia::Ninguno};
        TipoArchivoMultimedia tipoArchivo{TipoArchivoMultimedia::Auxiliar};
        TipoContenidoNavegador tipoNavegador{TipoContenidoNavegador::Desconocido};
        QString ruta;
        QString direccion;
        QString dominio;
        QString tituloContenido;
        Texto::ResultadoAnalisisNombre nombre;
        QString error;
    };

    class DeteccionMultimedia final
    {
    public:
        /// <summary>
        /// Carga el catálogo de reproductores y navegadores integrado en Vesta.
        /// </summary>
        [[nodiscard]] ResultadoCargaCatalogo CargarDesdeRecurso();

        /// <summary>
        /// Valida y carga un catálogo JSON sin sustituir el catálogo actual si hay errores.
        /// </summary>
        [[nodiscard]] ResultadoCargaCatalogo Cargar(const QByteArray& contenido);

        /// <summary>
        /// Enumera las ventanas visibles y localiza las aplicaciones del catálogo.
        /// </summary>
        [[nodiscard]] ResultadoDeteccionMultimedia Detectar() const;

        /// <summary>
        /// Conserva la instancia anterior si sigue detectada; en caso contrario elige la primera.
        /// </summary>
        [[nodiscard]] static ResultadoSeleccionInstanciaMultimedia SeleccionarInstancia(
            const ResultadoDeteccionMultimedia& deteccion,
            quintptr identificadorVentanaAnterior = 0,
            quint32 idProcesoAnterior = 0);

        /// <summary>
        /// Comprueba la pareja de ejecutable y clase de ventana de un perfil.
        /// </summary>
        [[nodiscard]] static bool Coincide(
            const PerfilMultimedia& perfil,
            const QString& ejecutable,
            const QString& claseVentana);

        /// <summary>
        /// Extrae el contenido reproducido aplicando el patrón del título del perfil.
        /// </summary>
        [[nodiscard]] static QString ExtraerTituloMultimedia(
            const PerfilMultimedia& perfil, const QString& tituloVentana);


        /// <summary>
        /// Recupera la dirección actual y las pestañas accesibles de una ventana de navegador.
        /// </summary>
        [[nodiscard]] ResultadoConsultaNavegador ConsultarInformacionNavegador(
            const InstanciaMultimedia& instancia) const;


        /// <summary>
        /// Clasifica la página activa y analiza su título para reconocer contenido multimedia.
        /// </summary>
        [[nodiscard]] static ResultadoAnalisisNavegador AnalizarContenidoNavegador(
            const InstanciaMultimedia& instancia,
            const ResultadoConsultaNavegador& consulta);

        /// <summary>
        /// Reúne y analiza el contenido accesible de una instancia detectada.
        /// </summary>
        [[nodiscard]] ResultadoAnalisisInstanciaMultimedia AnalizarInstancia(
            const InstanciaMultimedia& instancia) const;

        /// <summary>
        /// Resuelve los datos ya consultados sin acceder al sistema operativo.
        /// </summary>
        [[nodiscard]] static ResultadoAnalisisInstanciaMultimedia AnalizarResultadosInstancia(
            const InstanciaMultimedia& instancia,
            const ResultadoArchivosAbiertos& archivos,
            const ResultadoConsultaNavegador& consulta);

        /// <summary>
        /// Recupera las rutas de archivos de disco abiertos por el proceso indicado.
        /// </summary>
        [[nodiscard]] ResultadoArchivosAbiertos EnumerarArchivosAbiertos(quint32 idProceso) const;

        /// <summary>
        /// Clasifica los archivos abiertos y selecciona los medios reconocibles para analizar.
        /// </summary>
        [[nodiscard]] static ResultadoAnalisisArchivosAbiertos AnalizarArchivosAbiertos(
            const ResultadoArchivosAbiertos& archivos);

        [[nodiscard]] const QVector<PerfilMultimedia>& Perfiles() const noexcept;

        /// <summary>
        /// Establece los perfiles que deben excluirse de la enumeración de ventanas.
        /// Los nombres se comparan sin distinguir mayúsculas y minúsculas.
        /// </summary>
        void EstablecerPerfilesDesactivados(const QStringList& nombres);

        /// <summary>
        /// Indica si el perfil indicado está excluido de la detección.
        /// </summary>
        [[nodiscard]] bool EstaPerfilDesactivado(const QString& nombre) const;

    private:
        QVector<PerfilMultimedia> perfiles_;
        QSet<QString> _perfilesDesactivados;
    };

    enum class CambioSeguimientoMultimedia : unsigned char
    {
        Ninguno,
        Iniciado,
        Sustituido,
        Finalizado
    };

    struct ResultadoSeguimientoMultimedia
    {
        bool correcto{};
        bool tieneInstancia{};
        CambioSeguimientoMultimedia cambio{CambioSeguimientoMultimedia::Ninguno};
        QString error;
    };

    class SeguimientoMultimedia final
    {
    public:
        /// <summary>
        /// Actualiza la instancia seguida y conserva el estado si falla la detección.
        /// </summary>
        [[nodiscard]] ResultadoSeguimientoMultimedia Actualizar(
            const ResultadoDeteccionMultimedia& deteccion);

        /// <summary>
        /// Olvida la instancia seguida y reinicia el estado.
        /// </summary>
        void Reiniciar();

        /// <summary>
        /// Devuelve la última instancia seleccionada, o nullptr si no hay ninguna.
        /// </summary>
        [[nodiscard]] const InstanciaMultimedia* InstanciaActual() const noexcept;

    private:
        InstanciaMultimedia instancia_;
        bool tieneInstancia_{};
    };

}
