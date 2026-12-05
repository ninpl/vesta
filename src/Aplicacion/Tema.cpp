/*
 * Adaptación del sistema de colores de Taiga.
 * Copyright (C) 2010-2026, Eren Okka.
 *
 * Las paletas claro/oscuro y la sustitución de marcadores @name se adaptan desde
 * Taiga a las clases, preferencias y recursos de Vesta.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 *
 * Referencia: https://github.com/erengy/taiga/tree/6d94369f6d70ffffaabd3a9a1b862db3a44bd1cf
 */

#include "Tema.h"
#include "IconoSvg.h"

#include <QApplication>
#include <QDebug>
#include <QFile>
#include <QHash>
#include <QRegularExpression>
#include <QStyleHints>

namespace
{
    QString esquemaActual = QStringLiteral("sistema");
    bool conectadoEsquema = false;

    struct ColoresTema
    {
        QColor fondo;
        QColor borde;
        QColor separador;
        QColor elementoAlterno;
        QColor elementoHover;
        QColor elementoSeleccionado;
        QColor elementoSeleccionadoInactivo;
        QColor lineaCuadricula;
        QColor textoSecundario;
        QColor progreso;
        QColor correcto;
        QColor advertencia;
    };

    QColor Negro(const float opacidad)
    {
        return QColor::fromRgbF(0.0, 0.0, 0.0, opacidad);
    }

    QColor Blanco(const float opacidad)
    {
        return QColor::fromRgbF(1.0, 1.0, 1.0, opacidad);
    }

    ColoresTema ObtenerColores(const bool oscuro)
    {
        if (oscuro)
        {
            return {.fondo = QColor(0x1c, 0x1c, 0x1c),
                    .borde = Blanco(0.16f),
                    .separador = Negro(0.30f),
                    .elementoAlterno = Blanco(0.03f),
                    .elementoHover = Blanco(0.05f),
                    .elementoSeleccionado = Blanco(0.20f),
                    .elementoSeleccionadoInactivo = Blanco(0.10f),
                    .lineaCuadricula = QColor(255, 255, 255, 8),
                    .textoSecundario = QColor(0xaa, 0xaa, 0xaa),
                    .progreso = QColor(12, 164, 12, 128),
                    .correcto = QColor(0x66, 0xbb, 0x6a),
                    .advertencia = QColor(0xff, 0xa7, 0x26)};
        }

        return {.fondo = QColor(0xff, 0xff, 0xff),
                .borde = Negro(0.16f),
                .separador = Blanco(0.30f),
                .elementoAlterno = Negro(0.04f),
                .elementoHover = Negro(0.04f),
                .elementoSeleccionado = Negro(0.08f),
                .elementoSeleccionadoInactivo = Negro(0.06f),
                .lineaCuadricula = QColor(0, 0, 0, 8),
                .textoSecundario = QColor(0x66, 0x66, 0x66),
                .progreso = QColor(12, 164, 12),
                .correcto = QColor(0x43, 0xa0, 0x47),
                .advertencia = QColor(0xfb, 0x8c, 0x00)};
    }

    QString ColorCss(const QColor& color)
    {
        return QStringLiteral("rgba(%1, %2, %3, %4)")
            .arg(color.red())
            .arg(color.green())
            .arg(color.blue())
            .arg(color.alpha());
    }

    QString SustituirColores(QString hoja, const ColoresTema& colores)
    {
        const QHash<QString, QColor> valores{
            {QStringLiteral("background"), colores.fondo},
            {QStringLiteral("border"), colores.borde},
            {QStringLiteral("splitter"), colores.separador},
            {QStringLiteral("itemAlternate"), colores.elementoAlterno},
            {QStringLiteral("itemHover"), colores.elementoHover},
            {QStringLiteral("itemSelected"), colores.elementoSeleccionado},
            {QStringLiteral("itemSelectedInactive"), colores.elementoSeleccionadoInactivo},
            {QStringLiteral("gridLine"), colores.lineaCuadricula},
            {QStringLiteral("secondaryText"), colores.textoSecundario},
            {QStringLiteral("progress"), colores.progreso},
            {QStringLiteral("success"), colores.correcto},
            {QStringLiteral("warning"), colores.advertencia}};

        static const QRegularExpression marcador(QStringLiteral("@(\\w+)"));
        QString resultado;
        qsizetype ultimaPosicion = 0;
        auto coincidencias = marcador.globalMatch(hoja);
        while (coincidencias.hasNext())
        {
            const auto coincidencia = coincidencias.next();
            resultado += hoja.sliced(ultimaPosicion, coincidencia.capturedStart() - ultimaPosicion);
            const auto color = valores.constFind(coincidencia.captured(1));
            if (color != valores.cend()) resultado += ColorCss(*color);
            else
            {
                qWarning().noquote() << "Color no definido en el tema:" << coincidencia.captured(0);
                resultado += coincidencia.captured(0);
            }
            ultimaPosicion = coincidencia.capturedEnd();
        }
        resultado += hoja.sliced(ultimaPosicion);
        return resultado;
    }

    QString LeerEstilo(const QString& ruta)
    {
        QFile archivo(ruta);
        if (!archivo.open(QIODevice::ReadOnly | QIODevice::Text))
        {
            qWarning().noquote() << "No se pudo leer la hoja de estilos:" << ruta;
            return {};
        }
        return QString::fromUtf8(archivo.readAll());
    }
} // namespace

namespace Aplicacion
{
    void Tema::Aplicar(const QString& esquema)
    {
        auto* aplicacion = qobject_cast<QApplication*>(QApplication::instance());
        if (!aplicacion) return;

        esquemaActual = esquema == QStringLiteral("claro") || esquema == QStringLiteral("oscuro")
                            ? esquema
                            : QStringLiteral("sistema");

        if (esquemaActual == QStringLiteral("oscuro")) aplicacion->styleHints()->setColorScheme(Qt::ColorScheme::Dark);
        else if (esquemaActual == QStringLiteral("claro"))
            aplicacion->styleHints()->setColorScheme(Qt::ColorScheme::Light);
        else aplicacion->styleHints()->setColorScheme(Qt::ColorScheme::Unknown);

        if (!conectadoEsquema)
        {
            QObject::connect(aplicacion->styleHints(),
                             &QStyleHints::colorSchemeChanged,
                             aplicacion,
                             []() { Tema::AplicarEstilos(); });
            conectadoEsquema = true;
        }

        AplicarEstilos();
    }

    QString Tema::Nombre()
    {
        return QStringLiteral("Vesta");
    }

    QString Tema::Esquema()
    {
        return esquemaActual;
    }

    QColor Tema::ColorError()
    {
        return QColor(0xe5, 0x39, 0x35);
    }

    QIcon Tema::Icono(const QString& nombre)
    {
        return QIcon(new IconoSvg(nombre));
    }

    void Tema::AplicarEstilos()
    {
        auto* aplicacion = qobject_cast<QApplication*>(QApplication::instance());
        if (!aplicacion)
            return;

        const bool oscuro = esquemaActual == QStringLiteral("oscuro") ||
            (esquemaActual == QStringLiteral("sistema") &&
             aplicacion->styleHints()->colorScheme() == Qt::ColorScheme::Dark);
        const ColoresTema colores = ObtenerColores(oscuro);
        const QString principal = SustituirColores(LeerEstilo(QStringLiteral(":/Estilos/main.qss")), colores);
        const QString dinamico = SustituirColores(LeerEstilo(QStringLiteral(":/Estilos/theme.qss")), colores);
        aplicacion->setStyleSheet(principal + dinamico);
    }
} // namespace Aplicacion
