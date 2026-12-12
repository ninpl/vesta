#include "Multimedia/HistorialMultimedia.h"

#include <algorithm>
#include <utility>

#include <QSaveFile>
#include <QStringConverter>
#include <QTextStream>
#include <QVariant>
#include <QVariantList>
#include <QVariantMap>

#include "Base/Configuracion.h"

namespace
{
    constexpr auto ClaveHistorialMultimedia = "Historial/DeteccionesMultimedia";

    QString CampoCsv(const QString& valor)
    {
        QString resultado = valor;
        resultado.replace(QLatin1Char('"'), QStringLiteral("\"\""));
        return QStringLiteral("\"") + resultado + QStringLiteral("\"");
    }

    QVariantList SerializarEntradas(const QVector<Multimedia::EntradaHistorialMultimedia>& entradas)
    {
        QVariantList resultado;
        resultado.reserve(entradas.size());
        for (const Multimedia::EntradaHistorialMultimedia& entrada : entradas)
        {
            QVariantMap registro;
            registro.insert(QStringLiteral("contenido"), entrada.contenido);
            registro.insert(QStringLiteral("aplicacion"), entrada.aplicacion);
            registro.insert(QStringLiteral("fecha"), entrada.fecha.toString(Qt::ISODateWithMs));
            resultado.append(registro);
        }
        return resultado;
    }
}

namespace Multimedia
{
    HistorialMultimedia::HistorialMultimedia(Base::Configuracion& configuracion)
        : configuracion_(configuracion)
    {
        Cargar();
    }

    const QVector<EntradaHistorialMultimedia>& HistorialMultimedia::Entradas() const noexcept
    {
        return entradas_;
    }

    bool HistorialMultimedia::Registrar(
        const QString& aplicacion,
        const QString& contenido,
        const QDateTime& fecha,
        QString* error)
    {
        if (error)
            error->clear();

        const QString aplicacionLimpia = aplicacion.trimmed();
        const QString contenidoLimpio = contenido.trimmed();
        if (aplicacionLimpia.isEmpty() || contenidoLimpio.isEmpty() || !fecha.isValid())
        {
            if (error)
                *error = QStringLiteral("La detección necesita una aplicación, un contenido y una fecha válidos.");
            return false;
        }

        QVector<EntradaHistorialMultimedia> nuevasEntradas = entradas_;
        EntradaHistorialMultimedia nueva{contenidoLimpio, aplicacionLimpia, fecha};
        nuevasEntradas.prepend(std::move(nueva));
        while (nuevasEntradas.size() > MaximoEntradas)
            nuevasEntradas.removeLast();

        if (!Guardar(nuevasEntradas, error))
            return false;

        entradas_ = std::move(nuevasEntradas);
        return true;
    }

    bool HistorialMultimedia::Eliminar(const qsizetype indice, QString* error)
    {
        if (error) error->clear();
        if (indice < 0 || indice >= entradas_.size())
        {
            if (error) *error = QStringLiteral("La detección seleccionada ya no existe en el historial.");
            return false;
        }

        QVector<EntradaHistorialMultimedia> nuevasEntradas = entradas_;
        nuevasEntradas.removeAt(indice);
        if (!Guardar(nuevasEntradas, error)) return false;

        entradas_ = std::move(nuevasEntradas);
        return true;
    }

    bool HistorialMultimedia::Limpiar(QString* error)
    {
        if (error)
            error->clear();
        if (!Guardar(QVector<EntradaHistorialMultimedia>{}, error))
            return false;
        entradas_.clear();
        return true;
    }

    bool HistorialMultimedia::ExportarCsv(const QString& archivo, QString* error) const
    {
        if (error)
            error->clear();
        if (archivo.trimmed().isEmpty())
        {
            if (error)
                *error = QStringLiteral("La ruta del archivo CSV está vacía.");
            return false;
        }

        QSaveFile destino(archivo);
        if (!destino.open(QIODevice::WriteOnly | QIODevice::Text))
        {
            if (error)
                *error = QStringLiteral("No se pudo crear el archivo CSV: %1").arg(destino.errorString());
            return false;
        }

        QTextStream salida(&destino);
        salida.setEncoding(QStringConverter::Utf8);
        salida.setGenerateByteOrderMark(true);
        salida << CampoCsv(QStringLiteral("Contenido")) << ','
               << CampoCsv(QStringLiteral("Aplicación")) << ','
               << CampoCsv(QStringLiteral("Detectado")) << '\n';
        for (const EntradaHistorialMultimedia& entrada : entradas_)
        {
            salida << CampoCsv(entrada.contenido) << ','
                   << CampoCsv(entrada.aplicacion) << ','
                   << CampoCsv(entrada.fecha.toString(Qt::ISODateWithMs)) << '\n';
        }

        salida.flush();
        if (salida.status() != QTextStream::Ok)
        {
            if (error)
                *error = QStringLiteral("No se pudo escribir todo el contenido del archivo CSV.");
            return false;
        }
        if (!destino.commit())
        {
            if (error)
                *error = QStringLiteral("No se pudo completar el archivo CSV: %1").arg(destino.errorString());
            return false;
        }
        return true;
    }

    void HistorialMultimedia::Cargar()
    {
        const QVariantList registros = configuracion_.Obtener(
            QString::fromLatin1(ClaveHistorialMultimedia), QVariantList{}
        ).toList();
        entradas_.reserve(std::min(registros.size(), MaximoEntradas));

        for (const QVariant& valor : registros)
        {
            const QVariantMap registro = valor.toMap();
            const QString contenido = registro.value(QStringLiteral("contenido")).toString().trimmed();
            const QString aplicacion = registro.value(QStringLiteral("aplicacion")).toString().trimmed();
            const QString textoFecha = registro.value(QStringLiteral("fecha")).toString();
            QDateTime fecha = QDateTime::fromString(textoFecha, Qt::ISODateWithMs);
            if (!fecha.isValid())
                fecha = QDateTime::fromString(textoFecha, Qt::ISODate);
            if (contenido.isEmpty() || aplicacion.isEmpty() || !fecha.isValid())
                continue;
            EntradaHistorialMultimedia entrada{contenido, aplicacion, fecha};
            entradas_.append(std::move(entrada));
        }

        std::sort(entradas_.begin(), entradas_.end(),
            [](const EntradaHistorialMultimedia& primera, const EntradaHistorialMultimedia& segunda)
            {
                return primera.fecha > segunda.fecha;
            });
        while (entradas_.size() > MaximoEntradas)
            entradas_.removeLast();
    }

    bool HistorialMultimedia::Guardar(
        const QVector<EntradaHistorialMultimedia>& entradas,
        QString* error) const
    {
        const QString clave = QString::fromLatin1(ClaveHistorialMultimedia);
        const bool existia = configuracion_.Contiene(clave);
        const QVariant anterior = configuracion_.Obtener(clave);
        configuracion_.Establecer(clave, SerializarEntradas(entradas));

        QString errorGuardado;
        if (configuracion_.Sincronizar(&errorGuardado))
            return true;
        if (existia)
            configuracion_.Establecer(clave, anterior);
        else
            configuracion_.Eliminar(clave);
        QString errorRestauracion;
        const bool restauracionCorrecta = configuracion_.Sincronizar(&errorRestauracion);
        if (error)
        {
            *error = errorGuardado;
            if (!restauracionCorrecta)
                *error += QStringLiteral(" Tampoco se pudo restaurar la configuración anterior: %1")
                    .arg(errorRestauracion);
        }
        return false;
    }
}
