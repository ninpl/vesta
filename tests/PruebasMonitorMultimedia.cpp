#include <cstdio>

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QString>
#include <QThread>

#include "Multimedia/MonitorMultimedia.h"

namespace
{
    bool Comprobar(const bool condicion, const char* nombre)
    {
        std::fprintf(condicion ? stdout : stderr, "[%s] %s\n", condicion ? "OK" : "ERROR", nombre);
        return condicion;
    }
}

int main(int argc, char* argv[])
{
    QCoreApplication aplicacion(argc, argv);
    bool correcto = true;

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
        "Iniciar el monitor y cargar el catálogo integrado"
    );
    correcto &= Comprobar(
        monitor.IntervaloMs() == 1000,
        "Aplicar un intervalo mínimo de un segundo"
    );

    correcto &= Comprobar(
        !monitor.Iniciar(0) && monitor.EstaActivo() && monitor.IntervaloMs() == 1000,
        "Rechazar un intervalo inválido sin detener ni alterar un monitor activo"
    );

    correcto &= Comprobar(
        monitor.Iniciar(2500) && monitor.IntervaloMs() == 1000,
        "No reiniciar ni alterar el intervalo al iniciar un monitor activo"
    );

    monitor.Detener();
    correcto &= Comprobar(
        !monitor.EstaActivo(),
        "Detener el temporizador y el estado del monitor"
    );

    correcto &= Comprobar(
        monitor.Iniciar(1500) && monitor.IntervaloMs() == 1500,
        "Permitir iniciar de nuevo un monitor detenido"
    );
    QCoreApplication::processEvents(QEventLoop::AllEvents, 10);

    const int notificacionesAntesDeDetener = notificaciones;
    monitor.Detener();

    QElapsedTimer espera;
    espera.start();
    while (monitor.ConsultaPendiente() && espera.elapsed() < 5000)
    {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
        QThread::msleep(1);
    }
    QCoreApplication::processEvents(QEventLoop::AllEvents, 10);

    correcto &= Comprobar(
        !monitor.EstaActivo() && !monitor.ConsultaPendiente(),
        "Esperar la finalización segura de la consulta en curso"
    );
    correcto &= Comprobar(
        notificaciones == notificacionesAntesDeDetener,
        "Descartar resultados tardíos después de detener el monitor"
    );

    return correcto ? 0 : 1;
}
