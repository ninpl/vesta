#pragma once

#include <QDialog>
#include <QString>
#include <QStringList>

class QLabel;
class QStackedWidget;
class QTreeWidget;
class QTreeWidgetItem;
class QWidget;

namespace Aplicacion
{
    class DialogoConfiguracion final : public QDialog
    {
    public:
        explicit DialogoConfiguracion(QWidget* padre = nullptr);

    private:
        [[nodiscard]] QWidget* CrearPagina(
            const QString& titulo,
            const QString& descripcion,
            const QStringList& secciones
        );
        [[nodiscard]] QTreeWidgetItem* AgregarCategoria(
            QTreeWidgetItem* padre,
            const QString& texto,
            int pagina,
            bool disponible = true
        );
        void CambiarCategoria(QTreeWidgetItem* elemento);

        QTreeWidget* categorias_{};
        QStackedWidget* paginas_{};
        QLabel* tituloPagina_{};
        QLabel* descripcionPagina_{};
        QLabel* estado_{};
    };
}
