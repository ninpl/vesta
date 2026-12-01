#pragma once

#include <QMainWindow>

namespace Aplicacion
{
    class VentanaPrincipal final : public QMainWindow
    {
    public:
        explicit VentanaPrincipal(QWidget *padre = nullptr);
    };
}
