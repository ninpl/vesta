#pragma once

#include <QDateTime>
#include <QString>
#include <QVector>

namespace Base { class Configuracion; }

namespace Multimedia
{
    struct EntradaHistorialMultimedia
    {
        QString contenido;
        QString aplicacion;
        QDateTime fecha;
    };

    class HistorialMultimedia final
    {
    public:
        static constexpr qsizetype MaximoEntradas = 250;

        explicit HistorialMultimedia(Base::Configuracion& configuracion);
        [[nodiscard]] const QVector<EntradaHistorialMultimedia>& Entradas() const noexcept;

        /// <summary>
        /// Registra una notificación del monitor multimedia y la persiste en el historial local.
        /// </summary>
        [[nodiscard]] bool Registrar(
            const QString& aplicacion,
            const QString& contenido,
            const QDateTime& fecha = QDateTime::currentDateTime(),
            QString* error = nullptr
        );

        /// <summary>
        /// Retira una detección concreta conservando el resto del historial local.
        /// </summary>
        [[nodiscard]] bool Eliminar(qsizetype indice, QString* error = nullptr);

        /// <summary>
        /// Vacía el historial local sin afectar a los archivos multimedia.
        /// </summary>
        [[nodiscard]] bool Limpiar(QString* error = nullptr);

        /// <summary>
        /// Exporta las detecciones en CSV UTF-8 mediante escritura atómica.
        /// </summary>
        [[nodiscard]] bool ExportarCsv(const QString& archivo, QString* error = nullptr) const;

    private:
        void Cargar();
        [[nodiscard]] bool Guardar(
            const QVector<EntradaHistorialMultimedia>& entradas,
            QString* error
        ) const;

        Base::Configuracion& configuracion_;
        QVector<EntradaHistorialMultimedia> entradas_;
    };
}
