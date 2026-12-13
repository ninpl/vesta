#include "Multimedia/MonitorMultimedia.h"

#include <algorithm>
#include <exception>
#include <memory>
#include <utility>

#include <QSet>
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
        : MonitorMultimedia(FuncionConsultaMonitorMultimedia{}, padre)
    {
    }

    MonitorMultimedia::MonitorMultimedia(
        FuncionConsultaMonitorMultimedia funcionConsulta,
        QObject* padre)
        : QObject(padre)
    {
        if (funcionConsulta)
        {
            funcionConsulta_ = std::make_shared<FuncionConsultaMonitorMultimedia>(
                std::move(funcionConsulta)
            );
            _consultaPersonalizada = true;
        }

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

        if (!funcionConsulta_)
        {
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

            try
            {
                DeteccionMultimedia detector = detector_;
                funcionConsulta_ = std::make_shared<FuncionConsultaMonitorMultimedia>(
                    [detector = std::move(detector)](
                        const quintptr ventanaAnterior,
                        const quint32 procesoAnterior)
                    {
                        return MonitorMultimedia::EjecutarConsulta(
                            detector,
                            ventanaAnterior,
                            procesoAnterior
                        );
                    }
                );
            }
            catch (const std::exception& excepcion)
            {
                if (error)
                    *error = QString::fromLocal8Bit(excepcion.what());
                return false;
            }
            catch (...)
            {
                if (error)
                    *error = QStringLiteral("No se pudo preparar la consulta multimedia.");
                return false;
            }
        }

        intervaloMs_ = std::max(intervaloMs, IntervaloMinimoMs);
        activo_ = true;
        sinInstanciasNotificado_ = false;
        ultimoError_.clear();
        RestablecerEstadoPublicado();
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
        RestablecerEstadoPublicado();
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

    void MonitorMultimedia::EstablecerPerfilesDesactivados(const QStringList& nombres)
    {
        QStringList normalizados;
        QSet<QString> vistos;
        for (const QString& nombre : nombres)
        {
            const QString limpio = nombre.trimmed();
            const QString clave = limpio.toCaseFolded();
            if (clave.isEmpty() || vistos.contains(clave))
                continue;

            vistos.insert(clave);
            normalizados.push_back(limpio);
        }

        if (_perfilesDesactivados == normalizados)
            return;

        _perfilesDesactivados = std::move(normalizados);
        detector_.EstablecerPerfilesDesactivados(_perfilesDesactivados);
        if (!_consultaPersonalizada)
            funcionConsulta_.reset();
    }

    const QStringList& MonitorMultimedia::PerfilesDesactivados() const noexcept
    {
        return _perfilesDesactivados;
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
            const auto funcion = funcionConsulta_;
            consultaPendiente_ = true;
            observador_.setFuture(QtConcurrent::run(
                [funcion, generacion,
                    identificadorVentanaAnterior, idProcesoAnterior]()
                {
                    ResultadoConsulta resultado;
                    resultado.generacion = generacion;
                    try
                    {
                        resultado.resultado = (*funcion)(
                            identificadorVentanaAnterior,
                            idProcesoAnterior
                        );
                    }
                    catch (const std::exception& excepcion)
                    {
                        resultado.resultado.error = QString::fromLocal8Bit(excepcion.what());
                    }
                    catch (...)
                    {
                        resultado.resultado.error = QStringLiteral(
                            "Error inesperado durante la consulta multimedia."
                        );
                    }
                    return resultado;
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

    ResultadoConsultaMonitorMultimedia MonitorMultimedia::EjecutarConsulta(
        const DeteccionMultimedia& detector,
        const quintptr identificadorVentanaAnterior,
        const quint32 idProcesoAnterior)
    {
        ResultadoConsultaMonitorMultimedia resultado;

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

        const ResultadoConsultaMonitorMultimedia& resultado = consulta.resultado;
        if (!resultado.error.isEmpty())
        {
            NotificarError(resultado.error);
            return;
        }

        if (!resultado.deteccion.soportado)
        {
            activo_ = false;
            temporizador_.stop();
            seguimiento_.Reiniciar();
            RestablecerEstadoPublicado();
            ++generacion_;
            NotificarError(ErrorGenerico(
                resultado.deteccion.error,
                QStringLiteral("La detección multimedia no está disponible en esta plataforma.")
            ));
            return;
        }

        if (!resultado.deteccion.correcto)
        {
            NotificarError(ErrorGenerico(
                resultado.deteccion.error,
                QStringLiteral("No se pudo completar la detección multimedia.")
            ));
            return;
        }

        const ResultadoSeguimientoMultimedia seguimiento = seguimiento_.Actualizar(
            resultado.deteccion
        );
        if (!seguimiento.correcto)
        {
            NotificarError(seguimiento.error);
            return;
        }

        ultimoError_.clear();
        if (!seguimiento.tieneInstancia)
        {
            RestablecerEstadoPublicado();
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

        QString contenido = resultado.contenido.tituloContenido.trimmed();
        if (contenido.isEmpty())
            contenido = resultado.contenido.nombre.titulo.trimmed();
        if (contenido.isEmpty())
            contenido = instancia->tituloMultimedia.trimmed();
        if (contenido.isEmpty())
            contenido = instancia->tituloVentana.trimmed();
        if (contenido.isEmpty())
            contenido = QStringLiteral("Contenido no identificado");

        const QString errorContenido = resultado.contenido.error;
        if (instancia->nombre == ultimaAplicacion_ &&
            contenido == ultimoContenido_ &&
            errorContenido == ultimoErrorContenido_ &&
            instancia->identificadorVentana == ultimoIdentificadorVentana_ &&
            instancia->idProceso == ultimoIdProceso_)
            return;

        ultimaAplicacion_ = instancia->nombre;
        ultimoContenido_ = contenido;
        ultimoErrorContenido_ = errorContenido;
        ultimoIdentificadorVentana_ = instancia->identificadorVentana;
        ultimoIdProceso_ = instancia->idProceso;

        emit InstanciaActualizada(
            ultimaAplicacion_,
            ultimoContenido_,
            ultimoErrorContenido_
        );
    }

    void MonitorMultimedia::RestablecerEstadoPublicado()
    {
        ultimaAplicacion_.clear();
        ultimoContenido_.clear();
        ultimoErrorContenido_.clear();
        ultimoIdentificadorVentana_ = 0;
        ultimoIdProceso_ = 0;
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
