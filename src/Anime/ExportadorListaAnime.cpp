#include "Anime/ExportadorListaAnime.h"

#include <QXmlStreamWriter>

namespace
{
    QString EscaparCeldaMarkdown(const QString& valor)
    {
        QString resultado;
        resultado.reserve(valor.size() + 8);

        for (const QChar caracter : valor)
        {
            if (caracter == QLatin1Char('\n') || caracter == QLatin1Char('\r'))
            {
                if (!resultado.isEmpty() && !resultado.endsWith(QLatin1Char(' '))) resultado.append(QLatin1Char(' '));
                continue;
            }

            const bool especial =
                caracter == QLatin1Char('\\') || caracter == QLatin1Char('|') || caracter == QLatin1Char('*') ||
                caracter == QLatin1Char('_') || caracter == QLatin1Char('[') || caracter == QLatin1Char(']') ||
                caracter == QLatin1Char('<') || caracter == QLatin1Char('>') || caracter.unicode() == 0x60;
            if (especial) resultado.append(QLatin1Char('\\'));
            resultado.append(caracter);
        }

        return resultado;
    }

    QString EstadoMarkdown(const Anime::EstadoListaAnime estado)
    {
        switch (estado)
        {
        case Anime::EstadoListaAnime::Viendo: return QStringLiteral("Viendo");
        case Anime::EstadoListaAnime::Completado: return QStringLiteral("Completado");
        case Anime::EstadoListaAnime::EnEspera: return QStringLiteral("En espera");
        case Anime::EstadoListaAnime::Abandonado: return QStringLiteral("Abandonado");
        case Anime::EstadoListaAnime::PorVer: return QStringLiteral("Por ver");
        }
        return QStringLiteral("Desconocido");
    }

    QString EstadoXml(const Anime::EstadoListaAnime estado)
    {
        switch (estado)
        {
        case Anime::EstadoListaAnime::Viendo: return QStringLiteral("watching");
        case Anime::EstadoListaAnime::Completado: return QStringLiteral("completed");
        case Anime::EstadoListaAnime::EnEspera: return QStringLiteral("on-hold");
        case Anime::EstadoListaAnime::Abandonado: return QStringLiteral("dropped");
        case Anime::EstadoListaAnime::PorVer: return QStringLiteral("plan-to-watch");
        }
        return QStringLiteral("unknown");
    }
} // namespace

namespace Anime
{
    QByteArray ExportadorListaAnime::Markdown(const QVector<EntradaListaAnime>& entradas,
                                              const EtiquetasExportacionListaAnime& etiquetas)
    {
        const QString sinDato = etiquetas.sinDato.isEmpty() ? QStringLiteral("—") : etiquetas.sinDato;
        const QString tituloDocumento =
            etiquetas.tituloDocumento.isEmpty() ? QStringLiteral("Lista de anime") : etiquetas.tituloDocumento;
        const QStringList columnas = {etiquetas.columnas.value(0, QStringLiteral("Título")),
                                      etiquetas.columnas.value(1, QStringLiteral("Estado")),
                                      etiquetas.columnas.value(2, QStringLiteral("Episodios")),
                                      etiquetas.columnas.value(3, QStringLiteral("Puntuación")),
                                      etiquetas.columnas.value(4, QStringLiteral("Última actualización"))};

        QString contenido = QStringLiteral("# %1\n\n").arg(EscaparCeldaMarkdown(tituloDocumento));
        contenido += QStringLiteral("| %1 | %2 | %3 | %4 | %5 |\n")
                         .arg(EscaparCeldaMarkdown(columnas.at(0)),
                              EscaparCeldaMarkdown(columnas.at(1)),
                              EscaparCeldaMarkdown(columnas.at(2)),
                              EscaparCeldaMarkdown(columnas.at(3)),
                              EscaparCeldaMarkdown(columnas.at(4)));
        contenido += QStringLiteral("| --- | --- | ---: | ---: | --- |\n");

        for (const EntradaListaAnime& entrada : entradas)
        {
            const int indiceEstado = static_cast<int>(entrada.estado);
            const QString estado = etiquetas.estados.value(indiceEstado, EstadoMarkdown(entrada.estado));
            const QString episodios =
                entrada.episodiosTotales > 0
                    ? QStringLiteral("%1 / %2").arg(entrada.episodiosVistos).arg(entrada.episodiosTotales)
                    : QStringLiteral("%1 / ?").arg(entrada.episodiosVistos);
            const QString puntuacion =
                entrada.puntuacion >= 0 ? QStringLiteral("%1/10").arg(entrada.puntuacion) : sinDato;
            const QString actualizacion = entrada.ultimaActualizacion.isValid()
                                              ? entrada.ultimaActualizacion.toString(Qt::ISODateWithMs)
                                              : sinDato;

            contenido += QStringLiteral("| %1 | %2 | %3 | %4 | %5 |\n")
                             .arg(EscaparCeldaMarkdown(entrada.titulo),
                                  EscaparCeldaMarkdown(estado),
                                  EscaparCeldaMarkdown(episodios),
                                  EscaparCeldaMarkdown(puntuacion),
                                  EscaparCeldaMarkdown(actualizacion));
        }

        return contenido.toUtf8();
    }

    QByteArray ExportadorListaAnime::Xml(const QVector<EntradaListaAnime>& entradas)
    {
        QByteArray contenido;
        QXmlStreamWriter escritor(&contenido);
        escritor.setAutoFormatting(true);
        escritor.writeStartDocument();
        escritor.writeStartElement(QStringLiteral("anime-list"));
        escritor.writeAttribute(QStringLiteral("version"), QStringLiteral("1"));

        for (const EntradaListaAnime& entrada : entradas)
        {
            escritor.writeStartElement(QStringLiteral("anime"));
            escritor.writeAttribute(QStringLiteral("id"), entrada.identificador);
            escritor.writeAttribute(QStringLiteral("anilist-id"), QString::number(entrada.identificadorAniList));
            escritor.writeAttribute(QStringLiteral("anilist-entry-id"),
                                    QString::number(entrada.identificadorEntradaAniList));
            escritor.writeTextElement(QStringLiteral("title"), entrada.titulo);
            escritor.writeTextElement(QStringLiteral("status"), EstadoXml(entrada.estado));

            escritor.writeStartElement(QStringLiteral("episodes"));
            escritor.writeAttribute(QStringLiteral("watched"), QString::number(entrada.episodiosVistos));
            escritor.writeAttribute(QStringLiteral("total"), QString::number(entrada.episodiosTotales));
            escritor.writeEndElement();

            escritor.writeTextElement(QStringLiteral("score"), QString::number(entrada.puntuacion));
            escritor.writeTextElement(QStringLiteral("updated-at"),
                                      entrada.ultimaActualizacion.toString(Qt::ISODateWithMs));
            escritor.writeEndElement();
        }

        escritor.writeEndElement();
        escritor.writeEndDocument();
        return contenido;
    }
} // namespace Anime
