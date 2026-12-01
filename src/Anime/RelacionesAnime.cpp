#include "Anime/RelacionesAnime.h"

#include <limits>
#include <utility>

#include <QFile>
#include <QIODevice>
#include <QRegularExpression>
#include <QStringList>

namespace Anime
{
    namespace
    {
        std::optional<qint64> ConvertirId(const QString& texto)
        {
            bool correcto = false;
            const qint64 id = texto.toLongLong(&correcto);
            if (!correcto || id <= 0)
                return std::nullopt;

            return id;
        }

        std::optional<std::pair<int, int>> ConvertirRango(
            const QString& inicioTexto, const QString& finTexto)
        {
            bool inicioCorrecto = false;
            const int inicio = inicioTexto.toInt(&inicioCorrecto);
            if (!inicioCorrecto || inicio < 0)
                return std::nullopt;

            if (finTexto.isEmpty())
                return std::pair{inicio, inicio};

            if (finTexto == QStringLiteral("?"))
                return std::pair{inicio, std::numeric_limits<int>::max()};

            bool finCorrecto = false;
            const int fin = finTexto.toInt(&finCorrecto);
            if (!finCorrecto || fin < inicio)
                return std::nullopt;

            return std::pair{inicio, fin};
        }
    }

    std::optional<int> RelacionesAnime::ObtenerColumna(const ServicioAnime servicio) noexcept
    {
        switch (servicio)
        {
            case ServicioAnime::MyAnimeList: return 0;
            case ServicioAnime::Kitsu: return 1;
            case ServicioAnime::AniList: return 2;
            default: return std::nullopt;
        }
    }

    std::optional<bool> RelacionesAnime::ParsearRegla(
        const QString& linea,
        const int columna,
        QHash<qint64, QVector<Regla>>& reglas,
        qsizetype& cantidadReglas)
    {
        static const QRegularExpression patron(
            QStringLiteral(
                R"(^(?<src_ids>(?:\d+|[?~])(?:\|(?:\d+|[?~]))*):(?<src_start>\d+)(?:-(?<src_end>\d+|\?))? -> )"
                R"((?<dst_ids>(?:\d+|[?~])(?:\|(?:\d+|[?~]))*):(?<dst_start>\d+)(?:-(?<dst_end>\d+|\?))?(?<bang>!)?$)"
            )
        );

        const auto coincidencia = patron.match(linea);
        if (!coincidencia.hasMatch())
            return std::nullopt;

        const auto rangoOrigen = ConvertirRango(
            coincidencia.captured(QStringLiteral("src_start")),
            coincidencia.captured(QStringLiteral("src_end"))
        );
        const auto rangoDestino = ConvertirRango(
            coincidencia.captured(QStringLiteral("dst_start")),
            coincidencia.captured(QStringLiteral("dst_end"))
        );

        if (!rangoOrigen || !rangoDestino)
            return std::nullopt;

        const QStringList idsOrigen = coincidencia.captured(QStringLiteral("src_ids")).split(u'|');
        if (columna < 0 || columna >= idsOrigen.size())
            return false;

        const auto idOrigen = ConvertirId(idsOrigen.at(columna));
        if (!idOrigen)
            return false;

        qint64 idDestino = *idOrigen;
        const QStringList idsDestino = coincidencia.captured(QStringLiteral("dst_ids")).split(u'|');
        if (columna < idsDestino.size())
        {
            // Un destino desconocido o "~" conserva el ID de origen, como en el formato de referencia.
            const auto idDestinoDeclarado = ConvertirId(idsDestino.at(columna));
            if (idDestinoDeclarado)
                idDestino = *idDestinoDeclarado;
        }

        const Regla regla{
            idDestino,
            rangoOrigen->first,
            rangoOrigen->second,
            rangoDestino->first,
            rangoDestino->second
        };

        reglas[*idOrigen].push_back(regla);
        ++cantidadReglas;

        if (!coincidencia.captured(QStringLiteral("bang")).isEmpty())
        {
            reglas[idDestino].push_back({
                idDestino,
                rangoOrigen->first,
                rangoOrigen->second,
                rangoDestino->first,
                rangoDestino->second
            });
            ++cantidadReglas;
        }

        return true;
    }

    ResultadoCargaRelaciones RelacionesAnime::CargarDesdeRecurso(const ServicioAnime servicio)
    {
        QFile archivo(QStringLiteral(":/Datos/RelacionesAnime.txt"));
        if (!archivo.open(QIODevice::ReadOnly))
        {
            ResultadoCargaRelaciones resultado;
            resultado.error = archivo.errorString();
            return resultado;
        }

        return Cargar(QString::fromUtf8(archivo.readAll()), servicio);
    }

    ResultadoCargaRelaciones RelacionesAnime::Cargar(
        const QString& contenido, const ServicioAnime servicio)
    {
        ResultadoCargaRelaciones resultado;
        const auto columna = ObtenerColumna(servicio);
        if (!columna)
        {
            resultado.error = QStringLiteral("El servicio de anime no es compatible.");
            return resultado;
        }

        QHash<qint64, QVector<Regla>> nuevasReglas;
        QString nuevaVersion;
        QDate nuevaFecha;
        qsizetype cantidadReglas = 0;
        qsizetype reglasInvalidas = 0;
        bool dentroMeta = false;
        bool dentroReglas = false;
        bool encontroSeccionReglas = false;

        for (QString linea : contenido.split(u'\n'))
        {
            linea = linea.trimmed();
            if (linea.isEmpty() || linea.startsWith(u'#'))
                continue;

            if (linea.startsWith(QStringLiteral("::")))
            {
                dentroMeta = linea == QStringLiteral("::meta");
                dentroReglas = linea == QStringLiteral("::rules");
                encontroSeccionReglas = encontroSeccionReglas || dentroReglas;
                continue;
            }

            if (dentroMeta)
            {
                if (linea.startsWith(QStringLiteral("- version:")))
                    nuevaVersion = linea.mid(QStringLiteral("- version:").size()).trimmed();
                else if (linea.startsWith(QStringLiteral("- last_modified:")))
                {
                    nuevaFecha = QDate::fromString(
                        linea.mid(QStringLiteral("- last_modified:").size()).trimmed(),
                        Qt::ISODate
                    );
                }
                continue;
            }

            if (!dentroReglas || !linea.startsWith(u'-'))
                continue;

            linea = linea.mid(1).trimmed();
            const auto reglaValida = ParsearRegla(linea, *columna, nuevasReglas, cantidadReglas);
            if (!reglaValida)
                ++reglasInvalidas;
        }

        if (!encontroSeccionReglas)
        {
            resultado.error = QStringLiteral("El archivo no contiene la sección ::rules.");
            return resultado;
        }

        reglas_ = std::move(nuevasReglas);
        cantidadReglas_ = cantidadReglas;
        version_ = nuevaVersion;
        ultimaModificacion_ = nuevaFecha;

        resultado.correcto = true;
        resultado.reglasCargadas = cantidadReglas;
        resultado.reglasInvalidas = reglasInvalidas;
        resultado.version = version_;
        resultado.ultimaModificacion = ultimaModificacion_;
        return resultado;
    }

    std::optional<RedireccionAnime> RelacionesAnime::Buscar(
        const qint64 id, const int episodio) const
    {
        if (id <= 0 || episodio < 0)
            return std::nullopt;

        const auto iterador = reglas_.constFind(id);
        if (iterador == reglas_.cend())
            return std::nullopt;

        for (const Regla& regla : iterador.value())
        {
            if (episodio < regla.episodioOrigenInicial ||
                episodio > regla.episodioOrigenFinal)
                continue;

            const int desplazamiento = episodio - regla.episodioOrigenInicial;
            int episodioDestino = regla.episodioDestinoInicial;

            if (regla.episodioDestinoInicial != regla.episodioDestinoFinal)
            {
                if (desplazamiento > std::numeric_limits<int>::max() - episodioDestino)
                    continue;

                episodioDestino += desplazamiento;
            }

            if (episodioDestino > regla.episodioDestinoFinal)
                continue;

            return RedireccionAnime{regla.idDestino, episodioDestino, episodioDestino};
        }

        return std::nullopt;
    }

    std::optional<RedireccionAnime> RelacionesAnime::Buscar(
        const qint64 id, const int episodioInicial, const int episodioFinal) const
    {
        if (episodioInicial < 0 || episodioFinal < episodioInicial)
            return std::nullopt;

        const auto primero = Buscar(id, episodioInicial);
        if (!primero || episodioInicial == episodioFinal)
            return primero;

        const auto ultimo = Buscar(id, episodioFinal);
        if (!ultimo || primero->id != ultimo->id)
            return std::nullopt;

        return RedireccionAnime{
            primero->id,
            primero->episodioInicial,
            ultimo->episodioInicial
        };
    }

    qsizetype RelacionesAnime::CantidadReglas() const noexcept
    {
        return cantidadReglas_;
    }

    const QString& RelacionesAnime::Version() const noexcept
    {
        return version_;
    }

    QDate RelacionesAnime::UltimaModificacion() const noexcept
    {
        return ultimaModificacion_;
    }
}
