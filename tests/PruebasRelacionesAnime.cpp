#include <cstdio>

#include <QDate>
#include <QString>

#include "Anime/RelacionesAnime.h"

namespace
{
    bool Comprobar(const bool condicion, const char* nombre)
    {
        std::fprintf(condicion ? stdout : stderr, "[%s] %s\n", condicion ? "OK" : "ERROR", nombre);
        return condicion;
    }
}

int main()
{
    using Anime::RelacionesAnime;
    using Anime::ServicioAnime;

    bool correcto = true;

    RelacionesAnime mal;
    const auto cargaMal = mal.CargarDesdeRecurso(ServicioAnime::MyAnimeList);
    correcto &= Comprobar(cargaMal.correcto, "Recurso de relaciones cargado");
    correcto &= Comprobar(cargaMal.version == QStringLiteral("1.3.0"), "Version del conjunto de datos");
    correcto &= Comprobar(cargaMal.ultimaModificacion == QDate(2026, 10, 19), "Fecha del conjunto de datos");
    correcto &= Comprobar(mal.CantidadReglas() > 100, "Reglas reales indexadas");

    const auto primerEpisodio = mal.Buscar(41380, 13);
    correcto &= Comprobar(primerEpisodio && primerEpisodio->id == 44881 &&
        primerEpisodio->episodioInicial == 1, "Redireccion desde el primer episodio del rango");

    const auto ultimoEpisodio = mal.Buscar(41380, 24);
    correcto &= Comprobar(ultimoEpisodio && ultimoEpisodio->id == 44881 &&
        ultimoEpisodio->episodioInicial == 12, "Redireccion desde el ultimo episodio del rango");

    const auto rangoCompleto = mal.Buscar(41380, 13, 24);
    correcto &= Comprobar(rangoCompleto && rangoCompleto->id == 44881 &&
        rangoCompleto->episodioInicial == 1 && rangoCompleto->episodioFinal == 12,
        "Redireccion de un rango completo");

    const auto reglaPropia = mal.Buscar(44881, 13);
    correcto &= Comprobar(reglaPropia && reglaPropia->id == 44881 &&
        reglaPropia->episodioInicial == 1, "Regla de redireccion propia con sufijo");

    const QString datosPrueba = QStringLiteral(
        "::meta\n"
        "- version: 9.8.7\n"
        "- last_modified: 2026-11-30\n"
        "::rules\n"
        "- 10001|10002|10003:14-26 -> 20001|20002|20003:1-13!\n"
        "- ?|30002|30003:1 -> ?|40002|40003:1\n"
        "- 10004|10005|10006:10-? -> 20004|20005|20006:1-?\n"
        "- esto no es una regla\n"
    );

    RelacionesAnime relacionesMal;
    const auto cargaPrueba = relacionesMal.Cargar(datosPrueba, ServicioAnime::MyAnimeList);
    correcto &= Comprobar(cargaPrueba.correcto && cargaPrueba.version == QStringLiteral("9.8.7"),
        "Carga de texto independiente");
    correcto &= Comprobar(cargaPrueba.reglasInvalidas == 1, "Regla mal formada contabilizada");

    const auto inicio = relacionesMal.Buscar(10001, 14);
    correcto &= Comprobar(inicio && inicio->id == 20001 && inicio->episodioInicial == 1,
        "Equivalencia MyAnimeList");
    const auto final = relacionesMal.Buscar(10001, 26);
    correcto &= Comprobar(final && final->id == 20001 && final->episodioInicial == 13,
        "Desplazamiento dentro del rango");
    correcto &= Comprobar(!relacionesMal.Buscar(10001, 27), "Episodio fuera del rango");
    correcto &= Comprobar(!relacionesMal.Buscar(10001, 14, 27), "Rango que excede la regla");

    const auto rangoAbierto = relacionesMal.Buscar(10004, 10000);
    correcto &= Comprobar(rangoAbierto && rangoAbierto->id == 20004 &&
        rangoAbierto->episodioInicial == 9991, "Rango abierto");

    const auto cantidadAnterior = relacionesMal.CantidadReglas();
    const auto cargaFallida = relacionesMal.Cargar(QStringLiteral("sin seccion de reglas"),
        ServicioAnime::MyAnimeList);
    correcto &= Comprobar(!cargaFallida.correcto &&
        relacionesMal.CantidadReglas() == cantidadAnterior,
        "Carga fallida conserva los datos anteriores");

    RelacionesAnime kitsu;
    const auto cargaKitsu = kitsu.Cargar(datosPrueba, ServicioAnime::Kitsu);
    const auto equivalenciaKitsu = kitsu.Buscar(10002, 14);
    correcto &= Comprobar(cargaKitsu.correcto && equivalenciaKitsu &&
        equivalenciaKitsu->id == 20002 && equivalenciaKitsu->episodioInicial == 1,
        "Columna Kitsu");

    const auto idDesconocido = kitsu.Buscar(30002, 1);
    correcto &= Comprobar(idDesconocido && idDesconocido->id == 30002,
        "Destino desconocido conserva el ID de origen");

    RelacionesAnime anilist;
    const auto cargaAnilist = anilist.Cargar(datosPrueba, ServicioAnime::AniList);
    const auto equivalenciaAnilist = anilist.Buscar(10003, 14);
    correcto &= Comprobar(cargaAnilist.correcto && equivalenciaAnilist &&
        equivalenciaAnilist->id == 20003 && equivalenciaAnilist->episodioInicial == 1,
        "Columna AniList");

    correcto &= Comprobar(!mal.Buscar(0, 13) && !mal.Buscar(41380, -1),
        "Identificador y episodio invalidos");

    return correcto ? 0 : 1;
}
