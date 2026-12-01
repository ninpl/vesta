#pragma once

#include <QFile>
#include <QMutex>
#include <QString>
#include <QLoggingCategory>

namespace Base
{
    class Registro final
    {
    public:
        explicit Registro(QString archivo);
        ~Registro();

        Registro(const Registro&) = delete;
        Registro& operator=(const Registro&) = delete;

        /// <summary>
        /// Abre el archivo de registro e instala el receptor de mensajes de Qt.
        /// </summary>
        [[nodiscard]] bool Iniciar(QString* error = nullptr);

        /// <summary>
        /// Restaura el receptor anterior de Qt y cierra el archivo.
        /// </summary>
        void Detener();

    private:
        static void ManejarMensaje(QtMsgType tipo, const QMessageLogContext& contexto,
                                   const QString& mensaje);
        static QString NombreTipo(QtMsgType tipo);

        QFile archivo_;

        static QMutex mutex_;
        static Registro* activo_;
        static QtMessageHandler manejadorAnterior_;
    };
}
