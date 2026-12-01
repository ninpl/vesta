#pragma once

#include <optional>

#include <QString>

namespace Texto
{
    struct ResultadoAnalisisNombre
    {
        QString grupo;
        QString titulo;
        QString extension;
        QString resolucion;
        QString fuente;
        QString codecVideo;
        QString codecAudio;
        QString checksum;
        std::optional<int> temporada;
        std::optional<int> episodioInicial;
        std::optional<int> episodioFinal;

        [[nodiscard]] bool EsValido() const noexcept;
        [[nodiscard]] bool TieneEpisodio() const noexcept;
        [[nodiscard]] bool EsRangoEpisodios() const noexcept;
    };

    class AnalizadorNombres final
    {
    public:
        /// <summary>
        /// Analiza el nombre de un archivo multimedia y extrae sus elementos reconocibles.
        /// </summary>
        [[nodiscard]] static ResultadoAnalisisNombre Analizar(const QString& nombreArchivo);
    };
}
