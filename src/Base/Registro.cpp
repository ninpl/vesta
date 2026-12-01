#include "Registro.h"

#include <QDateTime>
#include <QLoggingCategory>
#include <QMutexLocker>

#include <cstddef>
#include <cstdio>
#include <utility>

namespace Base
{
    QMutex Registro::mutex_;
    Registro* Registro::activo_ = nullptr;
    QtMessageHandler Registro::manejadorAnterior_ = nullptr;

    Registro::Registro(QString archivo)
        : archivo_(std::move(archivo))
    {
    }

    Registro::~Registro()
    {
        Detener();
    }

    bool Registro::Iniciar(QString* error)
    {
        QMutexLocker bloqueo(&mutex_);

        if (activo_)
        {
            if (error)
                *error = QStringLiteral("Ya existe un registro activo en Vesta.");

            return false;
        }

        if (!archivo_.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
        {
            if (error)
                *error = QStringLiteral("No se pudo abrir el archivo de registro '%1': %2")
                    .arg(archivo_.fileName(), archivo_.errorString());

            return false;
        }

        activo_ = this;
        manejadorAnterior_ = qInstallMessageHandler(ManejarMensaje);

        if (error)
            error->clear();

        return true;
    }

    void Registro::Detener()
    {
        QMutexLocker bloqueo(&mutex_);

        if (activo_ != this)
            return;

        qInstallMessageHandler(manejadorAnterior_);
        manejadorAnterior_ = nullptr;
        activo_ = nullptr;

        archivo_.flush();
        archivo_.close();
    }

    void Registro::ManejarMensaje(const QtMsgType tipo, const QMessageLogContext& contexto,
                                  const QString& mensaje)
    {
        const QString linea = QStringLiteral("[%1] [%2] %3\n")
            .arg(QDateTime::currentDateTime().toString(Qt::ISODateWithMs),
                 NombreTipo(tipo), mensaje);

        const QByteArray datos = linea.toUtf8();
        QtMessageHandler manejadorAnterior = nullptr;

        {
            QMutexLocker bloqueo(&mutex_);

            if (activo_ && activo_->archivo_.isOpen())
            {
                activo_->archivo_.write(datos);
                activo_->archivo_.flush();
            }

            manejadorAnterior = manejadorAnterior_;
        }

        if (manejadorAnterior)
        {
            manejadorAnterior(tipo, contexto, mensaje);
        }
        else
        {
            FILE* salida = tipo == QtDebugMsg ? stdout : stderr;
            std::fwrite(datos.constData(), sizeof(char), static_cast<std::size_t>(datos.size()), salida);
            std::fflush(salida);
        }
    }

    QString Registro::NombreTipo(const QtMsgType tipo)
    {
        switch (tipo)
        {
            case QtDebugMsg: return QStringLiteral("DEBUG");
            case QtInfoMsg: return QStringLiteral("INFO");
            case QtWarningMsg: return QStringLiteral("WARNING");
            case QtCriticalMsg: return QStringLiteral("CRITICAL");
            case QtFatalMsg: return QStringLiteral("FATAL");
        }

        return QStringLiteral("UNKNOWN");
    }
}
