#pragma once

#include <QDialog>
#include "Anime/ClienteAniList.h"
#include <QString>
#include <QString>
#include <QStringList>

class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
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
        explicit DialogoConfiguracion(Base::Configuracion& configuracion, QWidget* padre = nullptr);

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
