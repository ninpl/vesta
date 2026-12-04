#pragma once

#include <QMainWindow>

#include "Multimedia/MonitorMultimedia.h"

namespace Base
{
    class Configuracion;
}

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
    };
}
