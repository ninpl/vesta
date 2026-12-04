#pragma once

#include <QFutureWatcher>
#include <QObject>
#include <QString>
#include <QTimer>

#include "Multimedia/DeteccionMultimedia.h"

namespace Multimedia
{
    class MonitorMultimedia final : public QObject
    {
        Q_OBJECT

    public:
        explicit MonitorMultimedia(QObject* padre = nullptr);
        ~MonitorMultimedia() override;

        /// <summary>
        /// Inicia el sondeo periódico. Los intervalos inferiores a un segundo se elevan a un segundo.
        /// </summary>
        [[nodiscard]] bool Iniciar(int intervaloMs = 2000, QString* error = nullptr);

        /// <summary>
        /// Detiene los sondeos y descarta los resultados de trabajos anteriores.
        /// </summary>
        void Detener();

        [[nodiscard]] bool EstaActivo() const noexcept;

        /// <summary>
        /// Indica si una consulta sigue en curso o pendiente de procesarse en el hilo de la interfaz.
        /// </summary>
        [[nodiscard]] bool ConsultaPendiente() const noexcept;

        [[nodiscard]] int IntervaloMs() const noexcept;

    signals:
        void InstanciaActualizada(
            const QString& aplicacion,
            const QString& contenido,
            const QString& errorContenido
        );
        void SinInstanciasDetectadas();
        void ErrorDeteccion(const QString& error);

    private:
        struct ResultadoConsulta
        {
            quint64 generacion{};
            ResultadoDeteccionMultimedia deteccion;
            ResultadoAnalisisInstanciaMultimedia contenido;
            QString error;
        };

        void Consultar();
        void ProcesarConsulta();
        void NotificarError(const QString& error);

        [[nodiscard]] static ResultadoConsulta EjecutarConsulta(
            DeteccionMultimedia detector,
            quint64 generacion,
            quintptr identificadorVentanaAnterior,
            quint32 idProcesoAnterior
        );

        QTimer temporizador_;
        QFutureWatcher<ResultadoConsulta> observador_;
        DeteccionMultimedia detector_;
        SeguimientoMultimedia seguimiento_;
        quint64 generacion_{};
        int intervaloMs_{};
        bool activo_{};
        bool consultaPendiente_{};
        bool sinInstanciasNotificado_{};
        QString ultimoError_;
    };
}
