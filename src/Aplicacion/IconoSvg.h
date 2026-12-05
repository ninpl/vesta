#pragma once

#include <QColor>
#include <QIconEngine>
#include <QPixmap>
#include <QString>

namespace Aplicacion
{
    class IconoSvg final : public QIconEngine
    {
    public:
        explicit IconoSvg(QString nombre);

        [[nodiscard]] QString key() const override;
        [[nodiscard]] QIconEngine* clone() const override;
        [[nodiscard]] QPixmap pixmap(const QSize& tamano, QIcon::Mode modo, QIcon::State estado) override;
        [[nodiscard]] QPixmap
        scaledPixmap(const QSize& tamano, QIcon::Mode modo, QIcon::State estado, qreal escala) override;
        void paint(QPainter* pintor, const QRect& rectangulo, QIcon::Mode modo, QIcon::State estado) override;

    private:
        QString nombre_;
        QPixmap pixmap_;
        QColor color_;
        QSize tamano_;
        QIcon::Mode modo_{QIcon::Normal};
        QIcon::State estado_{QIcon::Off};
        qreal escala_{};
    };
} // namespace Aplicacion
