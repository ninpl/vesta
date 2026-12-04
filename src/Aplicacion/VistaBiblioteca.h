#pragma once

#include <QWidget>
#include <QStringList>

namespace Base
{
    class Configuracion;
}

class QLabel;
class QListWidget;
class QPushButton;

namespace Aplicacion
{
    class VistaBiblioteca final : public QWidget
    {
        Q_OBJECT

    public:
        explicit VistaBiblioteca(Base::Configuracion& configuracion, QWidget* padre = nullptr);

        [[nodiscard]] const QStringList& Directorios() const noexcept;
        [[nodiscard]] bool AgregarDirectorio(const QString& directorio, QString* error = nullptr);
        [[nodiscard]] bool EliminarDirectorio(const QString& directorio, QString* error = nullptr);

    signals:
        void DirectoriosActualizados(const QStringList& directorios);

    private:
        [[nodiscard]] bool GuardarDirectorios(const QStringList& directorios, QString* error);
        void SeleccionarDirectorio();
        void ActualizarLista();
        void MostrarError(const QString& error);

        Base::Configuracion& configuracion_;
        QStringList directorios_;
        QListWidget* lista_{};
        QLabel* estado_{};
        QPushButton* botonEliminar_{};
    };
}
