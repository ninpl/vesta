#pragma once

#include <QMainWindow>

#include "Multimedia/MonitorMultimedia.h"

namespace Base
{
    class Configuracion;
}

class QLabel;
class QCloseEvent;

namespace Aplicacion
{
    class VentanaPrincipal final : public QMainWindow
    {
    public:
        explicit VentanaPrincipal(Base::Configuracion& configuracion, QWidget* padre = nullptr);

    protected:
        void closeEvent(QCloseEvent* evento) override;

    private:
        Base::Configuracion& configuracion_;
        Multimedia::MonitorMultimedia monitor_;
        QLabel* etiquetaAplicacion_{};
        QLabel* etiquetaContenido_{};
        QLabel* etiquetaEstado_{};
        QLabel* etiquetaError_{};
    };
}
