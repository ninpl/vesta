#pragma once

#include <QByteArray>
#include <QStringList>
#include <QVector>

#include "Anime/ListaAnime.h"

namespace Anime
{
    struct EtiquetasExportacionListaAnime final
    {
        QString tituloDocumento;
        QStringList columnas;
        QStringList estados;
        QString sinDato;
    };

    class ExportadorListaAnime final
    {
    public:
        [[nodiscard]] static QByteArray Markdown(const QVector<EntradaListaAnime>& entradas,
                                                 const EtiquetasExportacionListaAnime& etiquetas);
        [[nodiscard]] static QByteArray Xml(const QVector<EntradaListaAnime>& entradas);
    };
} // namespace Anime
