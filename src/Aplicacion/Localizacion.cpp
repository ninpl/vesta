#include "Localizacion.h"

#include <QByteArray>
#include <QCoreApplication>
#include <QDebug>
#include <QLocale>
#include <QTranslator>

namespace
{
    QTranslator traductor;
    QString idiomaActual = QStringLiteral("es");
    bool traductorInstalado = false;
} // namespace

namespace Aplicacion
{
    bool Localizacion::Aplicar(const QString& idioma)
    {
        auto* aplicacion = QCoreApplication::instance();
        if (!aplicacion) return false;

        const QString idiomaResuelto = Resolver(idioma);
        if (idiomaActual == idiomaResuelto && (idiomaResuelto != QStringLiteral("en") || traductorInstalado))
            return true;

        if (traductorInstalado)
        {
            aplicacion->removeTranslator(&traductor);
            traductorInstalado = false;
        }
        if (idiomaResuelto == QStringLiteral("en"))
        {
            if (!traductor.load(QStringLiteral(":/i18n/vesta_en.qm")))
            {
                qWarning() << "No se pudo cargar la traducción inglesa de Vesta.";
                idiomaActual = QStringLiteral("es");
                return false;
            }
            traductorInstalado = aplicacion->installTranslator(&traductor);
            if (!traductorInstalado)
            {
                qWarning() << "No se pudo instalar la traducción inglesa de Vesta.";
                idiomaActual = QStringLiteral("es");
                return false;
            }
        }

        idiomaActual = idiomaResuelto;
        return true;
    }

    QString Localizacion::Idioma()
    {
        return idiomaActual;
    }

    QString Localizacion::Resolver(const QString& idioma)
    {
        if (idioma == QStringLiteral("es") || idioma == QStringLiteral("en")) return idioma;
        return QLocale::system().name().startsWith(QStringLiteral("es"), Qt::CaseInsensitive) ? QStringLiteral("es")
                                                                                              : QStringLiteral("en");
    }

    QString Localizacion::Texto(const char* texto)
    {
        return QCoreApplication::translate("Vesta", texto);
    }

    QString Localizacion::Texto(const QString& texto)
    {
        const QByteArray fuente = texto.toUtf8();
        return QCoreApplication::translate("Vesta", fuente.constData());
    }
} // namespace Aplicacion
