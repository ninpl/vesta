#pragma once

#include <optional>

#include <QDate>
#include <QHash>
#include <QString>
#include <QVector>

namespace Anime
{
    enum class ServicioAnime : unsigned char
    {
        MyAnimeList,
        Kitsu,
        AniList
    };

    struct RedireccionAnime
    {
        qint64 id{};
        int episodioInicial{};
        int episodioFinal{};
    };

    struct ResultadoCargaRelaciones
    {
        bool correcto{};
        qsizetype reglasCargadas{};
        qsizetype reglasInvalidas{};
        QString version;
        QDate ultimaModificacion;
        QString error;
    };

    class RelacionesAnime final
    {
    public:
        /// <summary>
        /// Carga las relaciones incluidas como recurso de Vesta para el servicio indicado.
        /// </summary>
        [[nodiscard]] ResultadoCargaRelaciones CargarDesdeRecurso(ServicioAnime servicio);

        /// <summary>
        /// Analiza un conjunto de relaciones y sustituye los datos actuales si encuentra la sección de reglas.
        /// </summary>
        [[nodiscard]] ResultadoCargaRelaciones Cargar(const QString& contenido, ServicioAnime servicio);

        /// <summary>
        /// Busca la redirección de un episodio concreto.
        /// </summary>
        [[nodiscard]] std::optional<RedireccionAnime> Buscar(qint64 id, int episodio) const;

        /// <summary>
        /// Busca la redirección de un rango completo; ambos extremos deben llegar al mismo anime.
        /// </summary>
        [[nodiscard]] std::optional<RedireccionAnime> Buscar(
            qint64 id, int episodioInicial, int episodioFinal) const;

        [[nodiscard]] qsizetype CantidadReglas() const noexcept;
        [[nodiscard]] const QString& Version() const noexcept;
        [[nodiscard]] QDate UltimaModificacion() const noexcept;

    private:
        struct Regla
        {
            qint64 idDestino{};
            int episodioOrigenInicial{};
            int episodioOrigenFinal{};
            int episodioDestinoInicial{};
            int episodioDestinoFinal{};
        };

        [[nodiscard]] static std::optional<int> ObtenerColumna(ServicioAnime servicio) noexcept;
        [[nodiscard]] static std::optional<bool> ParsearRegla(
            const QString& linea,
            int columna,
            QHash<qint64, QVector<Regla>>& reglas,
            qsizetype& cantidadReglas);

        QHash<qint64, QVector<Regla>> reglas_;
        qsizetype cantidadReglas_{};
        QString version_;
        QDate ultimaModificacion_;
    };
}
