#pragma once

#include <functional>
#include <memory>

#include <QFutureWatcher>
#include <QObject>
#include <QString>
#include <QTimer>

#include "Multimedia/DeteccionMultimedia.h"

namespace Multimedia
{
    struct ResultadoConsultaMonitorMultimedia
    {
        ResultadoDeteccionMultimedia deteccion;
        ResultadoAnalisisInstanciaMultimedia contenido;
        QString error;
    };

    using FuncionConsultaMonitorMultimedia = std::function<
        ResultadoConsultaMonitorMultimedia(quintptr identificadorVentanaAnterior, quint32 idProcesoAnterior)
    >;

    class MonitorMultimedia final : public QObject
    {
        Q_OBJECT

    public:
        explicit MonitorMultimedia(QObject* padre = nullptr);
        /// <summary>
        /// Permite sustituir la consulta del sistema; la función se ejecuta en un hilo de trabajo.
        /// Sus capturas deben permanecer válidas hasta que termine cada consulta.
        /// El monitor no ejecuta dos consultas simultáneas de la misma instancia.
        /// </summary>
        explicit MonitorMultimedia(
            FuncionConsultaMonitorMultimedia funcionConsulta,
            QObject* padre = nullptr
        );
        ~MonitorMultimedia() override;

        /// <summary>
        /// Inicia el sondeo periódico. Los intervalos inferiores a un segundo se elevan a un segundo.
        /// </summary>
        [[nodiscard]] bool Iniciar(int intervaloMs = 2000, QString* error = nullptr);

        /// <summary>
        /// Detiene los sondeos y descarta los resultados de trabajos anteriores.
        /// Las consultas ya iniciadas terminan en segundo plano; no se cancelan.
        /// </summary>
        void Detener();

        [[nodiscard]] bool EstaActivo() const noexcept;

        /// <summary>
        /// Indica si una consulta sigue en curso o pendiente de procesarse en el hilo de la interfaz.
        /// </summary>
        [[nodiscard]] bool ConsultaPendiente() const noexcept;

        [[nodiscard]] int IntervaloMs() const noexcept;

        /// <summary>
        /// Establece los reproductores que el detector debe omitir en el siguiente sondeo.
        /// Si cambia la lista, invalida la consulta preparada para reconstruirla al iniciar.
        /// </summary>
        void EstablecerPerfilesDesactivados(const QStringList& nombres);

        /// <summary>Devuelve los nombres de perfil excluidos actualmente.</summary>
        [[nodiscard]] const QStringList& PerfilesDesactivados() const noexcept;

    signals:
        /// <summary>
        /// Publica cambios en reproductor, contenido, error o identidad de la instancia.
        /// Los sondeos idénticos no vuelven a emitir esta señal.
        /// </summary>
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
            ResultadoConsultaMonitorMultimedia resultado;
        };

        void Consultar();
        void ProcesarConsulta();
        void NotificarError(const QString& error);
        void RestablecerEstadoPublicado();

        [[nodiscard]] static ResultadoConsultaMonitorMultimedia EjecutarConsulta(
            const DeteccionMultimedia& detector,
            quintptr identificadorVentanaAnterior,
            quint32 idProcesoAnterior
        );

        QTimer temporizador_;
        QFutureWatcher<ResultadoConsulta> observador_;
        DeteccionMultimedia detector_;
        SeguimientoMultimedia seguimiento_;
        std::shared_ptr<FuncionConsultaMonitorMultimedia> funcionConsulta_;
        QStringList _perfilesDesactivados;
        quint64 generacion_{};
        int intervaloMs_{};
        bool activo_{};
        bool consultaPendiente_{};
        bool sinInstanciasNotificado_{};
        bool _consultaPersonalizada{};
        QString ultimoError_;
        QString ultimaAplicacion_;
        QString ultimoContenido_;
        QString ultimoErrorContenido_;
        quintptr ultimoIdentificadorVentana_{};
        quint32 ultimoIdProceso_{};
    };
}
