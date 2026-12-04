#include "Multimedia/MonitorMultimedia.h"

#include <algorithm>
#include <exception>
#include <utility>

#include <QtConcurrentRun>

namespace Multimedia
{
    namespace
    {
        constexpr int IntervaloMinimoMs = 1000;

        QString ErrorGenerico(const QString& error, const QString& alternativo)
        {
            return error.isEmpty() ? alternativo : error;
        }
    }

    MonitorMultimedia::MonitorMultimedia(QObject* padre)
        : QObject(padre)
    {
        connect(&temporizador_, &QTimer::timeout, this, &MonitorMultimedia::Consultar);
        connect(
            &observador_, &QFutureWatcher<ResultadoConsulta>::finished,
            this, &MonitorMultimedia::ProcesarConsulta
        );
    }

    MonitorMultimedia::~MonitorMultimedia()
    {
        Detener();
    }

    bool MonitorMultimedia::Iniciar(const int intervaloMs, QString* error)
    {
        if (error)
            error->clear();

        if (intervaloMs <= 0)
        {
            if (error)
                *error = QStringLiteral("El intervalo del monitor debe ser mayor que cero.");
            return false;
        }

        if (activo_)
            return true;

        if (detector_.Perfiles().isEmpty())
        {
            const ResultadoCargaCatalogo carga = detector_.CargarDesdeRecurso();
            if (!carga.correcto)
            {
                if (error)
                    *error = carga.error;
                return false;
            }
        }

        intervaloMs_ = std::max(intervaloMs, IntervaloMinimoMs);
        activo_ = true;
        sinInstanciasNotificado_ = false;
        ultimoError_.clear();
        ++generacion_;

        temporizador_.start(intervaloMs_);
        const quint64 generacion = generacion_;
        QTimer::singleShot(0, this, [this, generacion]()
        {
            if (activo_ && generacion == generacion_)
                Consultar();
        });
        return true;
    }

    void MonitorMultimedia::Detener()
    {
        activo_ = false;
        temporizador_.stop();
        seguimiento_.Reiniciar();
        sinInstanciasNotificado_ = false;
        ultimoError_.clear();
        ++generacion_;
    }

    bool MonitorMultimedia::EstaActivo() const noexcept
    {
        return activo_;
    }

    bool MonitorMultimedia::ConsultaPendiente() const noexcept
    {
        return consultaPendiente_;
    }

    int MonitorMultimedia::IntervaloMs() const noexcept
    {
        return intervaloMs_;
    }

    void MonitorMultimedia::Consultar()
    {
        if (!activo_ || consultaPendiente_)
            return;

        const InstanciaMultimedia* anterior = seguimiento_.InstanciaActual();
        const quintptr identificadorVentanaAnterior =
            anterior ? anterior->identificadorVentana : 0;
        const quint32 idProcesoAnterior = anterior ? anterior->idProceso : 0;
        const quint64 generacion = generacion_;

        try
        {
            consultaPendiente_ = true;
            observador_.setFuture(QtConcurrent::run(
                [detector = detector_, generacion, identificadorVentanaAnterior, idProcesoAnterior]() mutable
                {
                    return MonitorMultimedia::EjecutarConsulta(
                        std::move(detector),
                        generacion,
                        identificadorVentanaAnterior,
                        idProcesoAnterior
                    );
                }
            ));
        }
        catch (const std::exception& excepcion)
        {
            consultaPendiente_ = false;
            NotificarError(QString::fromLocal8Bit(excepcion.what()));
        }
        catch (...)
        {
            consultaPendiente_ = false;
            NotificarError(QStringLiteral("No se pudo iniciar la consulta multimedia en segundo plano."));
        }
    }

    MonitorMultimedia::ResultadoConsulta MonitorMultimedia::EjecutarConsulta(
        DeteccionMultimedia detector,
        const quint64 generacion,
        const quintptr identificadorVentanaAnterior,
        const quint32 idProcesoAnterior)
    {
        ResultadoConsulta resultado;
        resultado.generacion = generacion;

        try
        {
            resultado.deteccion = detector.Detectar();
            if (!resultado.deteccion.correcto)
                return resultado;

            const ResultadoSeleccionInstanciaMultimedia seleccion =
                DeteccionMultimedia::SeleccionarInstancia(
                    resultado.deteccion,
                    identificadorVentanaAnterior,
                    idProcesoAnterior
                );
            if (!seleccion.correcto || !seleccion.seleccionada)
                return resultado;

            resultado.contenido = detector.AnalizarInstancia(seleccion.instancia);
        }
        catch (const std::exception& excepcion)
        {
            resultado.deteccion.soportado = true;
            resultado.deteccion.correcto = false;
            resultado.error = QString::fromLocal8Bit(excepcion.what());
        }
        catch (...)
        {
            resultado.deteccion.soportado = true;
            resultado.deteccion.correcto = false;
            resultado.error = QStringLiteral("Error inesperado durante la consulta multimedia.");
        }

        return resultado;
    }

    void MonitorMultimedia::ProcesarConsulta()
    {
        consultaPendiente_ = false;
        if (!activo_)
            return;

        ResultadoConsulta consulta;
        try
        {
            consulta = observador_.result();
        }
        catch (const std::exception& excepcion)
        {
            NotificarError(QString::fromLocal8Bit(excepcion.what()));
            return;
        }
        catch (...)
        {
            NotificarError(QStringLiteral("No se pudo recuperar el resultado de la consulta multimedia."));
            return;
        }

        if (consulta.generacion != generacion_)
            return;

        if (!consulta.error.isEmpty())
        {
            NotificarError(consulta.error);
            return;
        }

        if (!consulta.deteccion.soportado)
        {
            activo_ = false;
            temporizador_.stop();
            seguimiento_.Reiniciar();
            ++generacion_;
            NotificarError(ErrorGenerico(
                consulta.deteccion.error,
                QStringLiteral("La detección multimedia no está disponible en esta plataforma.")
            ));
            return;
        }

        if (!consulta.deteccion.correcto)
        {
            NotificarError(ErrorGenerico(
                consulta.deteccion.error,
                QStringLiteral("No se pudo completar la detección multimedia.")
            ));
            return;
        }

        const ResultadoSeguimientoMultimedia seguimiento = seguimiento_.Actualizar(
            consulta.deteccion
        );
        if (!seguimiento.correcto)
        {
            NotificarError(seguimiento.error);
            return;
        }

        ultimoError_.clear();
        if (!seguimiento.tieneInstancia)
        {
            if (!sinInstanciasNotificado_)
            {
                emit SinInstanciasDetectadas();
                sinInstanciasNotificado_ = true;
            }
            return;
        }

        sinInstanciasNotificado_ = false;
        const InstanciaMultimedia* instancia = seguimiento_.InstanciaActual();
        if (!instancia)
            return;

        QString contenido = consulta.contenido.tituloContenido.trimmed();
        if (contenido.isEmpty())
            contenido = consulta.contenido.nombre.titulo.trimmed();
        if (contenido.isEmpty())
            contenido = instancia->tituloMultimedia.trimmed();
        if (contenido.isEmpty())
            contenido = instancia->tituloVentana.trimmed();
        if (contenido.isEmpty())
            contenido = QStringLiteral("Contenido no identificado");

        emit InstanciaActualizada(
            instancia->nombre,
            contenido,
            consulta.contenido.error
        );
    }

    void MonitorMultimedia::NotificarError(const QString& error)
    {
        const QString mensaje = ErrorGenerico(
            error,
            QStringLiteral("Se produjo un error al consultar las aplicaciones multimedia.")
        );
        if (mensaje == ultimoError_)
            return;

        ultimoError_ = mensaje;
        emit ErrorDeteccion(mensaje);
    }
}
