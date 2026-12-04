#include <atomic>
#include <cstdio>
#include <functional>
#include <memory>
#include <stdexcept>

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QString>
#include <QThread>
#include <QThreadPool>

#include "Multimedia/MonitorMultimedia.h"

namespace
{
    bool Comprobar(const bool condicion, const char* nombre)
    {
        std::fprintf(condicion ? stdout : stderr, "[%s] %s\n", condicion ? "OK" : "ERROR", nombre);
        return condicion;
    }

    bool Esperar(const std::function<bool()>& condicion, const int limiteMs)
    {
        QElapsedTimer espera;
        espera.start();
        while (!condicion() && espera.elapsed() < limiteMs)
        {
            QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
            QThread::msleep(1);
        }
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
        return condicion();
    }

    Multimedia::ResultadoConsultaMonitorMultimedia CrearConsultaValida()
    {
        Multimedia::ResultadoConsultaMonitorMultimedia resultado;
        resultado.deteccion.soportado = true;
        resultado.deteccion.correcto = true;

        Multimedia::InstanciaMultimedia instancia;
        instancia.nombre = QStringLiteral("Reproductor de prueba");
        instancia.idProceso = 4321;
        instancia.identificadorVentana = 1234;
        instancia.tituloVentana = QStringLiteral("Frieren - Reproductor de prueba");
        instancia.tituloMultimedia = QStringLiteral("Frieren");
        resultado.deteccion.instancias.push_back(instancia);

        resultado.contenido.correcto = true;
        resultado.contenido.tituloContenido = QStringLiteral("Sousou no Frieren");
        return resultado;
    }

    Multimedia::ResultadoConsultaMonitorMultimedia CrearConsultaVacia()
    {
        Multimedia::ResultadoConsultaMonitorMultimedia resultado;
        resultado.deteccion.soportado = true;
        resultado.deteccion.correcto = true;
        return resultado;
    }

    Multimedia::ResultadoConsultaMonitorMultimedia CrearConsultaFallida()
    {
        Multimedia::ResultadoConsultaMonitorMultimedia resultado;
        resultado.deteccion.soportado = true;
        resultado.deteccion.error = QStringLiteral("Fallo de prueba");
        return resultado;
    }

}

int main(int argc, char* argv[])
{
    QCoreApplication aplicacion(argc, argv);
    QThread* hiloPrincipal = aplicacion.thread();
    bool correcto = true;

    {
        Multimedia::MonitorMultimedia monitor;
        int notificaciones = 0;
        QObject::connect(
            &monitor, &Multimedia::MonitorMultimedia::InstanciaActualizada,
            [&notificaciones](const QString&, const QString&, const QString&) { ++notificaciones; }
        );
        QObject::connect(
            &monitor, &Multimedia::MonitorMultimedia::SinInstanciasDetectadas,
            [&notificaciones]() { ++notificaciones; }
        );
        QObject::connect(
            &monitor, &Multimedia::MonitorMultimedia::ErrorDeteccion,
            [&notificaciones](const QString&) { ++notificaciones; }
        );

        correcto &= Comprobar(!monitor.EstaActivo(), "El monitor comienza detenido");
        correcto &= Comprobar(!monitor.ConsultaPendiente(), "El monitor comienza sin consultas pendientes");

        QString error;
        correcto &= Comprobar(
            !monitor.Iniciar(0, &error) && !monitor.EstaActivo() && !error.isEmpty(),
            "Rechazar un intervalo no positivo"
        );

        error.clear();
        correcto &= Comprobar(
            monitor.Iniciar(100, &error) && error.isEmpty() && monitor.EstaActivo(),
            "Iniciar el monitor real y cargar el catálogo integrado"
        );
        correcto &= Comprobar(
            monitor.IntervaloMs() == 1000,
            "Aplicar un intervalo mínimo de un segundo"
        );

        correcto &= Comprobar(
            !monitor.Iniciar(0) && monitor.EstaActivo() && monitor.IntervaloMs() == 1000,
            "Rechazar un intervalo inválido sin alterar un monitor activo"
        );

        correcto &= Comprobar(
            monitor.Iniciar(2500) && monitor.IntervaloMs() == 1000,
            "No alterar el intervalo al iniciar un monitor activo"
        );

        const int notificacionesAntesDeDetener = notificaciones;
        monitor.Detener();
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);

        correcto &= Comprobar(
            !monitor.EstaActivo() && !monitor.ConsultaPendiente() &&
            notificaciones == notificacionesAntesDeDetener,
            "Detener antes del primer sondeo y descartar su activación pendiente"
        );

        correcto &= Comprobar(
            monitor.Iniciar(1500) && monitor.IntervaloMs() == 1500,
            "Permitir iniciar de nuevo un monitor detenido"
        );
        monitor.Detener();
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
        correcto &= Comprobar(
            !monitor.ConsultaPendiente(),
            "Cancelar la activación del segundo ciclo antes de iniciar una consulta"
        );
    }

    {
        std::atomic_int llamadas{};
        std::atomic<quintptr> ultimaVentana{};
        std::atomic<quint32> ultimoProceso{};
        std::atomic_bool consultaEnHiloTrabajo{};
        std::atomic_bool notificacionEnHiloPrincipal{};
        Multimedia::MonitorMultimedia monitor(
            [&llamadas, &ultimaVentana, &ultimoProceso, &consultaEnHiloTrabajo, hiloPrincipal](
                const quintptr ventanaAnterior,
                const quint32 procesoAnterior)
            {
                ++llamadas;
                consultaEnHiloTrabajo = QThread::currentThread() != hiloPrincipal;
                ultimaVentana = ventanaAnterior;
                ultimoProceso = procesoAnterior;
                return CrearConsultaValida();
            }
        );

        int actualizaciones = 0;
        QString aplicacionDetectada;
        QString contenidoDetectado;
        QObject::connect(
            &monitor, &Multimedia::MonitorMultimedia::InstanciaActualizada,
            [&actualizaciones, &aplicacionDetectada, &contenidoDetectado, &notificacionEnHiloPrincipal, hiloPrincipal](
                const QString& aplicacionActual,
                const QString& contenidoActual,
                const QString&)
            {
                notificacionEnHiloPrincipal = QThread::currentThread() == hiloPrincipal;
                ++actualizaciones;
                aplicacionDetectada = aplicacionActual;
                contenidoDetectado = contenidoActual;
            }
        );

        correcto &= Comprobar(monitor.Iniciar(1000), "Iniciar una consulta inyectada");
        correcto &= Comprobar(
            Esperar([&actualizaciones]() { return actualizaciones >= 1; }, 2500),
            "Procesar el resultado asíncrono y publicar la instancia detectada"
        );
        correcto &= Comprobar(
            aplicacionDetectada == QStringLiteral("Reproductor de prueba") &&
            contenidoDetectado == QStringLiteral("Sousou no Frieren"),
            "Publicar el reproductor y el contenido resuelto"
        );
        correcto &= Comprobar(
            consultaEnHiloTrabajo.load() && notificacionEnHiloPrincipal.load(),
            "Ejecutar la detección en segundo plano y emitir la señal en el hilo de Qt"
        );
        correcto &= Comprobar(
            Esperar([&llamadas]() { return llamadas.load() >= 2; }, 2500),
            "Ejecutar las consultas periódicas posteriores"
        );
        correcto &= Comprobar(
            ultimaVentana.load() == 1234 && ultimoProceso.load() == 4321,
            "Entregar la identidad de la instancia seguida a la consulta siguiente"
        );

        monitor.Detener();
        correcto &= Comprobar(
            Esperar([&monitor]() { return !monitor.ConsultaPendiente(); }, 2500),
            "Completar el trabajo antes de destruir el monitor"
        );
    }


    {
        std::atomic_int llamadas{};
        std::atomic<quintptr> ultimaVentanaRecibida{};
        std::atomic<quint32> ultimoProcesoRecibido{};
        Multimedia::MonitorMultimedia monitor(
            [&llamadas, &ultimaVentanaRecibida, &ultimoProcesoRecibido](
                const quintptr ventanaAnterior,
                const quint32 procesoAnterior)
            {
                const int llamada = ++llamadas;
                ultimaVentanaRecibida = ventanaAnterior;
                ultimoProcesoRecibido = procesoAnterior;

                auto resultado = CrearConsultaValida();
                if (llamada == 3)
                    resultado.contenido.tituloContenido = QStringLiteral("Sousou no Frieren - Parte 2");
                else if (llamada >= 6)
                    resultado.contenido.error = QStringLiteral("Metadatos parciales");

                if (llamada >= 4)
                    resultado.deteccion.instancias.front().idProceso = 9876;
                return resultado;
            }
        );

        int actualizaciones = 0;
        QString ultimoContenido;
        QString ultimoErrorContenido;
        QObject::connect(
            &monitor, &Multimedia::MonitorMultimedia::InstanciaActualizada,
            [&actualizaciones, &ultimoContenido, &ultimoErrorContenido](
                const QString&,
                const QString& contenido,
                const QString& errorContenido)
            {
                ++actualizaciones;
                ultimoContenido = contenido;
                ultimoErrorContenido = errorContenido;
            }
        );

        correcto &= Comprobar(monitor.Iniciar(1000), "Iniciar la prueba de deduplicación de cambios");
        correcto &= Comprobar(
            Esperar(
                [&llamadas, &monitor]()
                {
                    return llamadas.load() >= 7 && !monitor.ConsultaPendiente();
                },
                8500
            ),
            "Completar siete sondeos consecutivos"
        );
        correcto &= Comprobar(
            actualizaciones == 4 &&
            ultimoContenido == QStringLiteral("Sousou no Frieren - Parte 2") &&
            ultimoErrorContenido == QStringLiteral("Metadatos parciales"),
            "Emitir ante cambios de contenido, identidad y error, pero no ante sondeos idénticos"
        );
        correcto &= Comprobar(
            ultimaVentanaRecibida.load() == 1234 &&
            ultimoProcesoRecibido.load() == 9876,
            "Actualizar la identidad persistente cuando cambia el proceso seguido"
        );

        monitor.Detener();
        correcto &= Comprobar(
            monitor.Iniciar(1000),
            "Reiniciar el monitor tras limpiar el estado publicado"
        );
        correcto &= Comprobar(
            Esperar(
                [&llamadas, &monitor]()
                {
                    return llamadas.load() >= 8 && !monitor.ConsultaPendiente();
                },
                2500
            ),
            "Completar el primer sondeo del monitor reiniciado"
        );
        correcto &= Comprobar(
            actualizaciones == 5,
            "Volver a publicar el mismo estado después de detener e iniciar"
        );
        monitor.Detener();
    }

    {
        std::atomic_int llamadas{};
        Multimedia::MonitorMultimedia monitor(
            [&llamadas](const quintptr, const quint32)
            {
                const int llamada = ++llamadas;
                auto resultado = CrearConsultaValida();
                if (llamada == 1)
                    resultado.contenido.error = QStringLiteral("Metadatos parciales");
                return resultado;
            }
        );

        int actualizaciones = 0;
        QString ultimoError;
        QObject::connect(
            &monitor, &Multimedia::MonitorMultimedia::InstanciaActualizada,
            [&actualizaciones, &ultimoError](
                const QString&,
                const QString&,
                const QString& errorContenido)
            {
                ++actualizaciones;
                ultimoError = errorContenido;
            }
        );

        correcto &= Comprobar(monitor.Iniciar(1000), "Iniciar la prueba de resolución de errores de contenido");
        correcto &= Comprobar(
            Esperar(
                [&llamadas, &monitor]()
                {
                    return llamadas.load() >= 3 && !monitor.ConsultaPendiente();
                },
                3500
            ),
            "Completar tres sondeos con error, resolución y estado idéntico"
        );
        correcto &= Comprobar(
            actualizaciones == 2 && ultimoError.isEmpty(),
            "Publicar la resolución del error y deduplicar el sondeo siguiente"
        );
        monitor.Detener();
    }

    {
        std::atomic_int llamadas{};
        std::atomic_int consultasActivas{};
        std::atomic_int maximoConcurrente{};
        Multimedia::MonitorMultimedia monitor(
            [&llamadas, &consultasActivas, &maximoConcurrente](
                const quintptr,
                const quint32)
            {
                ++llamadas;
                const int activas = ++consultasActivas;
                int maximo = maximoConcurrente.load();
                while (activas > maximo &&
                    !maximoConcurrente.compare_exchange_weak(maximo, activas))
                {
                }

                QThread::msleep(1200);
                --consultasActivas;
                return CrearConsultaValida();
            }
        );

        int actualizaciones = 0;
        QObject::connect(
            &monitor, &Multimedia::MonitorMultimedia::InstanciaActualizada,
            [&actualizaciones](const QString&, const QString&, const QString&) { ++actualizaciones; }
        );

        correcto &= Comprobar(monitor.Iniciar(1000), "Iniciar la prueba de exclusión de consultas");
        correcto &= Comprobar(
            Esperar([&actualizaciones]() { return actualizaciones >= 1; }, 2500),
            "Completar la consulta lenta"
        );
        correcto &= Comprobar(
            llamadas.load() == 1 && maximoConcurrente.load() == 1,
            "No solapar consultas cuando el sondeo supera el intervalo"
        );

        monitor.Detener();
        correcto &= Comprobar(
            Esperar([&monitor]() { return !monitor.ConsultaPendiente(); }, 2500),
            "Detener el monitor después de la consulta lenta"
        );
    }

    {
        std::atomic_bool iniciada{};
        std::atomic_bool liberar{};
        Multimedia::MonitorMultimedia monitor(
            [&iniciada, &liberar](const quintptr, const quint32)
            {
                iniciada = true;
                while (!liberar.load())
                    QThread::msleep(1);
                return CrearConsultaValida();
            }
        );

        int notificaciones = 0;
        QObject::connect(
            &monitor, &Multimedia::MonitorMultimedia::InstanciaActualizada,
            [&notificaciones](const QString&, const QString&, const QString&) { ++notificaciones; }
        );
        QObject::connect(
            &monitor, &Multimedia::MonitorMultimedia::SinInstanciasDetectadas,
            [&notificaciones]() { ++notificaciones; }
        );
        QObject::connect(
            &monitor, &Multimedia::MonitorMultimedia::ErrorDeteccion,
            [&notificaciones](const QString&) { ++notificaciones; }
        );

        correcto &= Comprobar(monitor.Iniciar(1000), "Iniciar una consulta bloqueada para la prueba");
        const bool consultaIniciada = Esperar([&iniciada]() { return iniciada.load(); }, 2500);
        monitor.Detener();
        liberar = true;

        correcto &= Comprobar(consultaIniciada, "La consulta de prueba llegó al hilo de trabajo");
        correcto &= Comprobar(
            Esperar([&monitor]() { return !monitor.ConsultaPendiente(); }, 2500),
            "Recoger el resultado del trabajo detenido"
        );
        correcto &= Comprobar(
            notificaciones == 0,
            "No publicar resultados de consultas pertenecientes a una generación detenida"
        );
    }


    {
        std::atomic_int llamadas{};
        std::atomic_bool primeraIniciada{};
        std::atomic_bool liberarPrimera{};
        Multimedia::MonitorMultimedia monitor(
            [&llamadas, &primeraIniciada, &liberarPrimera](
                const quintptr,
                const quint32)
            {
                const int llamada = ++llamadas;
                if (llamada == 1)
                {
                    primeraIniciada = true;
                    while (!liberarPrimera.load())
                        QThread::msleep(1);
                }

                auto resultado = CrearConsultaValida();
                resultado.contenido.tituloContenido = llamada == 1
                    ? QStringLiteral("Resultado obsoleto")
                    : QStringLiteral("Resultado vigente");
                return resultado;
            }
        );

        int actualizaciones = 0;
        QString ultimoContenido;
        QObject::connect(
            &monitor, &Multimedia::MonitorMultimedia::InstanciaActualizada,
            [&actualizaciones, &ultimoContenido](
                const QString&,
                const QString& contenido,
                const QString&)
            {
                ++actualizaciones;
                ultimoContenido = contenido;
            }
        );

        correcto &= Comprobar(monitor.Iniciar(1000), "Iniciar la prueba de reinicio con una consulta en curso");
        const bool primeraConsultaIniciada = Esperar(
            [&primeraIniciada]() { return primeraIniciada.load(); },
            2500
        );
        monitor.Detener();
        correcto &= Comprobar(
            monitor.Iniciar(1000),
            "Reiniciar el monitor mientras termina el trabajo anterior"
        );
        liberarPrimera = true;

        correcto &= Comprobar(
            primeraConsultaIniciada &&
            Esperar([&actualizaciones]() { return actualizaciones >= 1; }, 3500),
            "Procesar una nueva consulta después de finalizar la generación anterior"
        );
        correcto &= Comprobar(
            llamadas.load() >= 2 && actualizaciones == 1 &&
            ultimoContenido == QStringLiteral("Resultado vigente"),
            "Descartar el resultado obsoleto y publicar solo el de la nueva generación"
        );

        monitor.Detener();
        correcto &= Comprobar(
            Esperar([&monitor]() { return !monitor.ConsultaPendiente(); }, 2500),
            "Finalizar la consulta de la generación activa"
        );
    }

    {
        Multimedia::MonitorMultimedia monitor(
            [llamadas = 0](const quintptr, const quint32) mutable
            {
                if (++llamadas == 1)
                    throw std::runtime_error("Excepcion simulada");
                return CrearConsultaValida();
            }
        );

        int errores = 0;
        int actualizaciones = 0;
        QObject::connect(
            &monitor, &Multimedia::MonitorMultimedia::ErrorDeteccion,
            [&errores](const QString& mensaje)
            {
                if (mensaje.contains(QStringLiteral("Excepcion simulada")))
                    ++errores;
            }
        );
        QObject::connect(
            &monitor, &Multimedia::MonitorMultimedia::InstanciaActualizada,
            [&actualizaciones](const QString&, const QString&, const QString&) { ++actualizaciones; }
        );

        correcto &= Comprobar(monitor.Iniciar(1000), "Iniciar la prueba de recuperación de errores");
        correcto &= Comprobar(
            Esperar([&actualizaciones]() { return actualizaciones >= 1; }, 3500),
            "Recuperarse de una excepción y procesar la siguiente consulta"
        );
        correcto &= Comprobar(
            errores == 1,
            "Conservar el estado de la consulta y recuperarse sin detener el monitor"
        );

        monitor.Detener();
        correcto &= Comprobar(
            Esperar([&monitor]() { return !monitor.ConsultaPendiente(); }, 2500),
            "Finalizar la consulta tras la recuperación"
        );
    }

    {
        std::atomic_int llamadas{};
        Multimedia::MonitorMultimedia monitor(
            [&llamadas](const quintptr, const quint32)
            {
                const int llamada = ++llamadas;
                return llamada == 2 || llamada == 4
                    ? CrearConsultaValida()
                    : CrearConsultaVacia();
            }
        );

        int avisosSinInstancias = 0;
        int actualizaciones = 0;
        QObject::connect(
            &monitor, &Multimedia::MonitorMultimedia::SinInstanciasDetectadas,
            [&avisosSinInstancias]() { ++avisosSinInstancias; }
        );
        QObject::connect(
            &monitor, &Multimedia::MonitorMultimedia::InstanciaActualizada,
            [&actualizaciones](const QString&, const QString&, const QString&) { ++actualizaciones; }
        );

        correcto &= Comprobar(monitor.Iniciar(1000), "Iniciar la prueba de aparición y desaparición");
        correcto &= Comprobar(
            Esperar(
                [&llamadas, &monitor]()
                {
                    return llamadas.load() >= 4 && !monitor.ConsultaPendiente();
                },
                3500
            ),
            "Procesar ausencia, aparición, desaparición y reaparición de una instancia"
        );
        correcto &= Comprobar(
            avisosSinInstancias == 2 && actualizaciones == 2,
            "Restablecer el estado publicado en cada desaparición y notificar la reaparición"
        );

        monitor.Detener();
        correcto &= Comprobar(
            Esperar([&monitor]() { return !monitor.ConsultaPendiente(); }, 2500),
            "Detener la prueba de aparición y desaparición"
        );
    }


    {
        Multimedia::MonitorMultimedia monitor(
            [llamadas = 0](const quintptr, const quint32) mutable
            {
                return ++llamadas <= 2 ? CrearConsultaFallida() : CrearConsultaValida();
            }
        );

        int errores = 0;
        int actualizaciones = 0;
        QObject::connect(
            &monitor, &Multimedia::MonitorMultimedia::ErrorDeteccion,
            [&errores](const QString& mensaje)
            {
                if (mensaje.contains(QStringLiteral("Fallo de prueba")))
                    ++errores;
            }
        );
        QObject::connect(
            &monitor, &Multimedia::MonitorMultimedia::InstanciaActualizada,
            [&actualizaciones](const QString&, const QString&, const QString&) { ++actualizaciones; }
        );

        correcto &= Comprobar(monitor.Iniciar(1000), "Iniciar la prueba de errores de enumeración");
        correcto &= Comprobar(
            Esperar([&actualizaciones]() { return actualizaciones >= 1; }, 3500),
            "Recuperar la detección después de dos errores consecutivos"
        );
        correcto &= Comprobar(
            errores == 1,
            "Agrupar notificaciones de un mismo error mientras se repite"
        );

        monitor.Detener();
        correcto &= Comprobar(
            Esperar([&monitor]() { return !monitor.ConsultaPendiente(); }, 2500),
            "Finalizar la prueba de recuperación de enumeración"
        );
    }

    {
        Multimedia::MonitorMultimedia monitor(
            [](const quintptr, const quint32)
            {
                return Multimedia::ResultadoConsultaMonitorMultimedia{};
            }
        );

        int errores = 0;
        QObject::connect(
            &monitor, &Multimedia::MonitorMultimedia::ErrorDeteccion,
            [&errores](const QString&) { ++errores; }
        );

        correcto &= Comprobar(monitor.Iniciar(1000), "Iniciar la prueba de plataforma no soportada");
        correcto &= Comprobar(
            Esperar([&monitor, &errores]() { return errores == 1 && !monitor.EstaActivo(); }, 2500),
            "Detener el monitor cuando la consulta informa plataforma no soportada"
        );
        correcto &= Comprobar(
            !monitor.ConsultaPendiente(),
            "Liberar el estado pendiente al cerrar por plataforma no soportada"
        );
    }


    {
        std::atomic_bool iniciada{};
        std::atomic_bool liberar{};
        int notificaciones = 0;

        auto propietario = std::make_unique<Multimedia::MonitorMultimedia>(
            [&iniciada, &liberar](const quintptr, const quint32)
            {
                iniciada = true;
                while (!liberar.load())
                    QThread::msleep(1);
                return CrearConsultaValida();
            }
        );

        QObject::connect(
            propietario.get(), &Multimedia::MonitorMultimedia::InstanciaActualizada,
            [&notificaciones](const QString&, const QString&, const QString&) { ++notificaciones; }
        );
        QObject::connect(
            propietario.get(), &Multimedia::MonitorMultimedia::SinInstanciasDetectadas,
            [&notificaciones]() { ++notificaciones; }
        );
        QObject::connect(
            propietario.get(), &Multimedia::MonitorMultimedia::ErrorDeteccion,
            [&notificaciones](const QString&) { ++notificaciones; }
        );

        correcto &= Comprobar(propietario->Iniciar(1000), "Iniciar una consulta para probar la destrucción");
        const bool consultaIniciada = Esperar([&iniciada]() { return iniciada.load(); }, 2500);
        propietario.reset();
        liberar = true;

        bool trabajoFinalizado = QThreadPool::globalInstance()->waitForDone(2500);
        if (!trabajoFinalizado)
        {
            QThreadPool::globalInstance()->waitForDone();
            trabajoFinalizado = true;
        }
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
        correcto &= Comprobar(
            consultaIniciada && trabajoFinalizado,
            "Completar el trabajo aunque el monitor ya se haya destruido"
        );
        correcto &= Comprobar(
            notificaciones == 0,
            "No emitir señales ni acceder al monitor destruido desde el trabajo"
        );
    }

    return correcto ? 0 : 1;
}
