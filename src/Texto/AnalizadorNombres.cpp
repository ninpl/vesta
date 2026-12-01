#include "AnalizadorNombres.h"

#include <QFileInfo>
#include <QRegularExpression>

namespace Texto
{
    namespace
    {
        QString ExtraerEtiqueta(QString& texto, const QRegularExpression& patron, const int grupo = 0)
        {
            const auto coincidencia = patron.match(texto);
            if (!coincidencia.hasMatch())
                return {};

            const QString valor = coincidencia.captured(grupo).trimmed();
            texto.remove(coincidencia.capturedStart(), coincidencia.capturedLength());
            return valor;
        }

        bool EsEtiquetaTecnica(const QString& etiqueta)
        {
            static const QRegularExpression patron(
                R"(^(?:\d{3,4}[pi]?|[0-9A-F]{8}|WEB[ ._-]*DL|WEB[ ._-]*RIP|BLU[ ._-]*RAY|BDRIP|BRRIP|HDTV|DVD(?:RIP)?|X26[45]|H26[45]|HEVC|AVC|AV1|VP9|XVID|DIVX|AAC|FLAC|OPUS|MP3|AC3|DTS)$)",
                QRegularExpression::CaseInsensitiveOption
            );

            return patron.match(etiqueta.trimmed()).hasMatch();
        }

        std::optional<int> ConvertirNumero(const QString& texto)
        {
            bool correcto = false;
            const int numero = texto.toInt(&correcto);
            if (!correcto || numero < 0)
                return std::nullopt;

            return numero;
        }

        void ExtraerTemporadaYEpisodio(QString& texto, ResultadoAnalisisNombre& resultado)
        {
            static const QRegularExpression patron(
                R"((?:^|[\s._-])S(\d{1,2})[\s._-]*E(\d{1,3})(?:\s*[-~]\s*E?(\d{1,3}))?(?=$|[\s._-]))",
                QRegularExpression::CaseInsensitiveOption
            );

            const auto coincidencia = patron.match(texto);
            if (!coincidencia.hasMatch())
                return;

            resultado.temporada = ConvertirNumero(coincidencia.captured(1));
            resultado.episodioInicial = ConvertirNumero(coincidencia.captured(2));
            resultado.episodioFinal = coincidencia.captured(3).isEmpty()
                ? resultado.episodioInicial
                : ConvertirNumero(coincidencia.captured(3));

            texto = texto.left(coincidencia.capturedStart()).trimmed();
        }

        void ExtraerTemporada(QString& texto, ResultadoAnalisisNombre& resultado)
        {
            if (resultado.temporada)
                return;

            static const QRegularExpression patron(
                R"((?:^|[\s._-])(?:Season|Temporada)\s*0*(\d{1,2})(?=$|[\s._-]))",
                QRegularExpression::CaseInsensitiveOption
            );

            const auto coincidencia = patron.match(texto);
            if (!coincidencia.hasMatch())
                return;

            resultado.temporada = ConvertirNumero(coincidencia.captured(1));
            texto.remove(coincidencia.capturedStart(), coincidencia.capturedLength());
        }

        void ExtraerEpisodio(QString& texto, ResultadoAnalisisNombre& resultado)
        {
            if (resultado.TieneEpisodio())
                return;

            static const QRegularExpression patronMarcador(
                R"((?:^|[\s._-])(?:Episode|Episodio|Ep\.?|E)\s*0*(\d{1,3})(?:\s*[-~]\s*0*(\d{1,3}))?(?=$|[\s._-]))",
                QRegularExpression::CaseInsensitiveOption
            );

            auto coincidencia = patronMarcador.match(texto);
            if (coincidencia.hasMatch())
            {
                resultado.episodioInicial = ConvertirNumero(coincidencia.captured(1));
                resultado.episodioFinal = coincidencia.captured(2).isEmpty()
                    ? resultado.episodioInicial
                    : ConvertirNumero(coincidencia.captured(2));
                texto = texto.left(coincidencia.capturedStart()).trimmed();
                return;
            }

            static const QRegularExpression patronNumerico(
                R"((?:\s+-\s+|\s+)(0*\d{1,3})(?:\s*[-~]\s*0*(\d{1,3}))?\s*$)"
            );

            coincidencia = patronNumerico.match(texto);
            if (!coincidencia.hasMatch())
                return;

            const auto inicio = ConvertirNumero(coincidencia.captured(1));
            const auto fin = coincidencia.captured(2).isEmpty()
                ? inicio
                : ConvertirNumero(coincidencia.captured(2));

            // Los años no se deben interpretar como números de episodio.
            if (inicio && *inicio >= 1900 && *inicio <= 2099)
                return;

            resultado.episodioInicial = inicio;
            resultado.episodioFinal = fin;
            texto = texto.left(coincidencia.capturedStart()).trimmed();
        }

        void LimpiarTitulo(QString& texto)
        {
            texto.remove(QRegularExpression(R"([\s._-]+$)"));
            texto.replace(u'_', u' ');
            texto.replace(QRegularExpression(R"([.]+)"), QStringLiteral(" "));
            texto.replace(QRegularExpression(R"(\s*-\s*)"), QStringLiteral(" - "));
            texto = texto.simplified();
        }
    }

    bool ResultadoAnalisisNombre::EsValido() const noexcept
    {
        return !titulo.isEmpty();
    }

    bool ResultadoAnalisisNombre::TieneEpisodio() const noexcept
    {
        return episodioInicial.has_value();
    }

    bool ResultadoAnalisisNombre::EsRangoEpisodios() const noexcept
    {
        return episodioInicial && episodioFinal && *episodioFinal > *episodioInicial;
    }

    ResultadoAnalisisNombre AnalizadorNombres::Analizar(const QString& nombreArchivo)
    {
        ResultadoAnalisisNombre resultado;
        const QFileInfo informacion(nombreArchivo);

        resultado.extension = informacion.suffix().toLower();

        QString texto = informacion.completeBaseName().trimmed();
        if (texto.isEmpty())
            return resultado;

        // El primer bloque entre corchetes suele identificar al grupo de publicación.
        static const QRegularExpression patronGrupo(R"(^\s*\[([^\]]{1,40})\]\s*)");
        const auto grupo = patronGrupo.match(texto);
        if (grupo.hasMatch() && !EsEtiquetaTecnica(grupo.captured(1)))
        {
            resultado.grupo = grupo.captured(1).trimmed();
            texto.remove(0, grupo.capturedLength());
        }

        static const QRegularExpression patronChecksum(
            R"(\[([0-9A-F]{8})\])",
            QRegularExpression::CaseInsensitiveOption
        );
        resultado.checksum = ExtraerEtiqueta(texto, patronChecksum, 1).toUpper();

        static const QRegularExpression patronResolucion(
            R"(\b(?:8K|4K|\d{3,4}[pi])\b)",
            QRegularExpression::CaseInsensitiveOption
        );
        resultado.resolucion = ExtraerEtiqueta(texto, patronResolucion).toLower();

        static const QRegularExpression patronFuente(
            R"(\b(WEB[ ._-]*DL|WEB[ ._-]*RIP|BLU[ ._-]*RAY|BDRIP|BRRIP|HDTV|DVD(?:RIP)?)\b)",
            QRegularExpression::CaseInsensitiveOption
        );
        resultado.fuente = ExtraerEtiqueta(texto, patronFuente).toUpper();
        resultado.fuente.replace(QRegularExpression(R"([\s._-])"), QStringLiteral(""));
        if (resultado.fuente == QStringLiteral("WEBDL")) resultado.fuente = QStringLiteral("WEB-DL");
        else if (resultado.fuente == QStringLiteral("WEBRIP")) resultado.fuente = QStringLiteral("WEBRip");
        else if (resultado.fuente == QStringLiteral("BLURAY")) resultado.fuente = QStringLiteral("BluRay");
        else if (resultado.fuente == QStringLiteral("DVDRIP")) resultado.fuente = QStringLiteral("DVDRip");

        static const QRegularExpression patronCodecVideo(
            R"(\b(X26[45]|H26[45]|HEVC|AVC|AV1|VP9|XVID|DIVX)\b)",
            QRegularExpression::CaseInsensitiveOption
        );
        resultado.codecVideo = ExtraerEtiqueta(texto, patronCodecVideo).toUpper();

        static const QRegularExpression patronCodecAudio(
            R"(\b(E-AC-3|EAC3|AC-3|AC3|AAC|FLAC|OPUS|MP3|DTS(?:-HD)?)\b)",
            QRegularExpression::CaseInsensitiveOption
        );
        resultado.codecAudio = ExtraerEtiqueta(texto, patronCodecAudio).toUpper();

        // El resto de los bloques suele contener subtítulos, profundidad de color y etiquetas de publicación.
        texto.remove(QRegularExpression(R"(\[[^\]]*\]|\([^)]*\)|\{[^}]*\})"));
        texto.remove(QRegularExpression(
            R"(\b(?:8|10)bit\b|\b(?:proper|repack|batch|uncensored|dual[ ._-]*audio|multi[ ._-]*subtitles?)\b)",
            QRegularExpression::CaseInsensitiveOption
        ));

        ExtraerTemporadaYEpisodio(texto, resultado);
        ExtraerTemporada(texto, resultado);
        ExtraerEpisodio(texto, resultado);
        LimpiarTitulo(texto);

        resultado.titulo = texto;
        return resultado;
    }
}
