#pragma once

#include <functional>

#include <QDialog>
#include <QString>
#include <QStringList>

#include "Anime/ClienteAniList.h"

class QCheckBox;
class QComboBox;
class QLabel;
class QListWidget;
class QLineEdit;
class QPushButton;
class QSpinBox;
class QStackedWidget;
class QTreeWidget;
class QTreeWidgetItem;
class QWidget;

namespace Base { class Configuracion; }

namespace Aplicacion
{
    class DialogoConfiguracion final : public QDialog
    {
    public:
        /// <summary>
        /// Crea el diálogo y aplica los cambios del monitor cuando las preferencias se guardan.
        /// </summary>
        explicit DialogoConfiguracion(Base::Configuracion& configuracion,
                                      QWidget* padre = nullptr,
                                      std::function<void()> aplicarConfiguracionMonitor = {});

    private:
        [[nodiscard]] QWidget* CrearPagina(
            const QString& titulo,
            const QString& descripcion,
            const QStringList& secciones
        );
        QTreeWidgetItem* AgregarCategoria(
            QTreeWidgetItem* padre,
            const QString& texto,
            int pagina,
            bool disponible = true
        );
        void CambiarCategoria(QTreeWidgetItem* elemento);
        void AutorizarAniList();
        void DesconectarAniList();
        void ActualizarEstadoAniList();
        [[nodiscard]] bool GuardarConfiguracion();

        Base::Configuracion& configuracion_;
        Anime::ClienteAniList clienteAniList_;
        /// <summary>Callback del propietario para aplicar las preferencias del monitor multimedia.</summary>
        std::function<void()> _aplicarConfiguracionMonitor{};
        /// <summary>Indica si Vesta debe supervisar las aplicaciones multimedia compatibles.</summary>
        QCheckBox* _deteccionActivada{};
        /// <summary>Frecuencia de consulta del monitor, expresada en segundos.</summary>
        QSpinBox* _intervaloDeteccion{};
        QListWidget* _listaReproductores{};
        QComboBox* esquemaColor_{};
        QComboBox* idiomaInterfaz_{};
        QLineEdit* identificadorAniList_{};
        QLineEdit* usuarioAniList_{};
        QPushButton* botonAutorizarAniList_{};
        QPushButton* botonDesconectarAniList_{};
        QLabel* estadoAniList_{};
        bool autorizandoAniList_{};

        QTreeWidget* categorias_{};
        QStackedWidget* paginas_{};
        QLabel* tituloPagina_{};
        QLabel* descripcionPagina_{};
        QLabel* estado_{};
    };
}
