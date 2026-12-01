#include <cstdio>

#include <QString>

#include "Texto/AnalizadorNombres.h"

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
    using Texto::AnalizadorNombres;

    bool correcto = true;

    const auto normal = AnalizadorNombres::Analizar(
        QStringLiteral("[SubsPlease] Frieren - 28 (1080p) [A1B2C3D4].mkv")
    );

    correcto &= Comprobar(normal.EsValido(), "Nombre de archivo reconocido");
    correcto &= Comprobar(normal.grupo == QStringLiteral("SubsPlease"), "Grupo de publicacion");
    correcto &= Comprobar(normal.titulo == QStringLiteral("Frieren"), "Titulo separado del episodio");
    correcto &= Comprobar(normal.TieneEpisodio() && normal.episodioInicial == 28 &&
        normal.episodioFinal == 28, "Episodio numerico");
    correcto &= Comprobar(normal.resolucion == QStringLiteral("1080p"), "Resolucion extraida");
    correcto &= Comprobar(normal.checksum == QStringLiteral("A1B2C3D4"), "Checksum extraido");
    correcto &= Comprobar(normal.extension == QStringLiteral("mkv"), "Extension normalizada");

    const auto temporada = AnalizadorNombres::Analizar(
        QStringLiteral("[Erai-raws] Sousou no Frieren S02E03 [WEB-DL][HEVC][AAC].mkv")
    );

    correcto &= Comprobar(temporada.titulo == QStringLiteral("Sousou no Frieren"),
        "Titulo con temporada y episodio");
    correcto &= Comprobar(temporada.temporada == 2 && temporada.episodioInicial == 3,
        "Temporada y episodio SxxExx");
    correcto &= Comprobar(temporada.fuente == QStringLiteral("WEB-DL"), "Fuente WEB-DL");
    correcto &= Comprobar(temporada.codecVideo == QStringLiteral("HEVC"), "Codec de video");
    correcto &= Comprobar(temporada.codecAudio == QStringLiteral("AAC"), "Codec de audio");

    const auto rango = AnalizadorNombres::Analizar(
        QStringLiteral("[Group] Boku no Hero Academia - 01-02 [720p].mkv")
    );

    correcto &= Comprobar(rango.EsRangoEpisodios() && rango.episodioInicial == 1 &&
        rango.episodioFinal == 2, "Rango de episodios");

    const auto marcador = AnalizadorNombres::Analizar(QStringLiteral("Show Episode 12.mkv"));
    correcto &= Comprobar(marcador.titulo == QStringLiteral("Show") &&
        marcador.episodioInicial == 12, "Marcador Episode");

    const auto temporadaTexto = AnalizadorNombres::Analizar(
        QStringLiteral("My Anime Season 2 - 03.mkv")
    );
    correcto &= Comprobar(temporadaTexto.temporada == 2 &&
        temporadaTexto.episodioInicial == 3 &&
        temporadaTexto.titulo == QStringLiteral("My Anime"), "Temporada escrita");

    const auto tituloConNumeros = AnalizadorNombres::Analizar(
        QStringLiteral("86 - Eighty Six - 11.mkv")
    );
    correcto &= Comprobar(tituloConNumeros.titulo == QStringLiteral("86 - Eighty Six") &&
        tituloConNumeros.episodioInicial == 11, "Titulo que contiene numeros");

    const auto anio = AnalizadorNombres::Analizar(QStringLiteral("Series 2024 [1080p].mkv"));
    correcto &= Comprobar(anio.titulo == QStringLiteral("Series 2024") &&
        !anio.TieneEpisodio(), "El año no se confunde con un episodio");

    const auto ruta = AnalizadorNombres::Analizar(
        QStringLiteral("C:/Anime/Temporada 1/Show - 05.mkv")
    );
    correcto &= Comprobar(ruta.titulo == QStringLiteral("Show") &&
        ruta.episodioInicial == 5, "Ruta completa de archivo");

    correcto &= Comprobar(
        !AnalizadorNombres::Analizar(QString()).EsValido(),
        "Entrada vacia"
    );

    return correcto ? 0 : 1;
}
