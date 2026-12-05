#include "IconoSvg.h"

#include <QApplication>
#include <QFile>
#include <QPainter>
#include <QPalette>
#include <QSvgRenderer>

#include <utility>

namespace Aplicacion
{
    namespace
    {
        QColor ObtenerColor(const QIcon::Mode modo)
        {
            const QPalette paleta = QApplication::palette();
            switch (modo)
            {
            case QIcon::Disabled:
                return paleta.color(QPalette::Disabled, QPalette::Text);
            case QIcon::Active:
            case QIcon::Selected:
                return paleta.color(QPalette::Active, QPalette::Text);
            default:
                return paleta.color(QPalette::Normal, QPalette::Text);
            }
        }
    }

    IconoSvg::IconoSvg(QString nombre)
        : nombre_(std::move(nombre))
    {
    }

    QString IconoSvg::key() const
    {
        return QStringLiteral("IconoSvg");
    }

    QIconEngine* IconoSvg::clone() const
    {
        return new IconoSvg(nombre_);
    }

    QPixmap IconoSvg::pixmap(const QSize& tamano, const QIcon::Mode modo, const QIcon::State estado)
    {
        return scaledPixmap(tamano, modo, estado, 1.0);
    }

    QPixmap IconoSvg::scaledPixmap(
        const QSize& tamano, const QIcon::Mode modo, const QIcon::State estado, const qreal escala)
    {
        const QColor color = ObtenerColor(modo);
        if (!pixmap_.isNull() && tamano_ == tamano && modo_ == modo && estado_ == estado &&
            color_ == color && qFuzzyCompare(escala_, escala))
            return pixmap_;

        QFile archivo(QStringLiteral(":/icons/%1.svg").arg(nombre_));
        if (!archivo.open(QIODevice::ReadOnly))
            return {};

        QSvgRenderer svg(archivo.readAll());
        if (!svg.isValid())
            return {};

        pixmap_ = QPixmap(QSize(qRound(tamano.width() * escala), qRound(tamano.height() * escala)));
        pixmap_.fill(Qt::transparent);
        pixmap_.setDevicePixelRatio(escala);

        QPainter renderizador(&pixmap_);
        svg.render(&renderizador, QRectF(QPointF(0, 0), QSizeF(tamano)));
        renderizador.setCompositionMode(QPainter::CompositionMode_SourceIn);
        renderizador.fillRect(QRect(QPoint(0, 0), tamano), color);

        color_ = color;
        tamano_ = tamano;
        modo_ = modo;
        estado_ = estado;
        escala_ = escala;
        return pixmap_;
    }

    void IconoSvg::paint(
        QPainter* pintor, const QRect& rectangulo, const QIcon::Mode modo, const QIcon::State estado)
    {
        const qreal escala = pintor->device()->devicePixelRatioF();
        pintor->drawPixmap(rectangulo, scaledPixmap(rectangulo.size(), modo, estado, escala));
    }
}
