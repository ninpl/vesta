#include <cstdio>
#include <QApplication>
#include <QStackedWidget>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include "Aplicacion/DialogoConfiguracion.h"

namespace
{
    bool Comprobar(const bool condicion, const char* nombre)
    {
        std::fprintf(condicion ? stdout : stderr, "[%s] %s\n", condicion ? "OK" : "ERROR", nombre);
        return condicion;
    }
}

int main(int argc, char* argv[])
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication aplicacion(argc, argv);
    Aplicacion::DialogoConfiguracion dialogo;
    auto* categorias = dialogo.findChild<QTreeWidget*>(QStringLiteral("CategoriasConfiguracion"));
    auto* paginas = dialogo.findChild<QStackedWidget*>(QStringLiteral("PaginasConfiguracion"));
    bool correcto = true;
    correcto &= Comprobar(categorias && paginas, "Crear navegación y páginas de configuración");
    correcto &= Comprobar(paginas && paginas->count() == 9, "Crear las nueve páginas de configuración");
    if (categorias)
    {
        const auto buscar = [](QTreeWidget* arbol, const QString& nombre)
        {
            const auto recorrer = [&nombre](auto&& self, QTreeWidgetItem* item) -> QTreeWidgetItem*
            {
                if (item->text(0) == nombre) return item;
                for (int i = 0; i < item->childCount(); ++i)
                    if (auto* resultado = self(self, item->child(i))) return resultado;
                return nullptr;
            };
            for (int i = 0; i < arbol->topLevelItemCount(); ++i)
                if (auto* resultado = recorrer(recorrer, arbol->topLevelItem(i))) return resultado;
            return static_cast<QTreeWidgetItem*>(nullptr);
        };
        correcto &= Comprobar(
            buscar(categorias, QStringLiteral("Cuentas")) &&
            buscar(categorias, QStringLiteral("Aplicación")) &&
            buscar(categorias, QStringLiteral("Biblioteca")) &&
            buscar(categorias, QStringLiteral("Reconocimiento")) &&
            buscar(categorias, QStringLiteral("Reproductores")) &&
            buscar(categorias, QStringLiteral("Streaming")) &&
            buscar(categorias, QStringLiteral("Compartir")) &&
            buscar(categorias, QStringLiteral("Avanzado")) &&
            buscar(categorias, QStringLiteral("Caché")),
            "Reproducir la jerarquía de configuración de Taiga");
        const auto* listaAnime = buscar(categorias, QStringLiteral("Lista de anime"));
        const auto* torrents = buscar(categorias, QStringLiteral("Torrents"));
        correcto &= Comprobar(listaAnime && listaAnime->isDisabled() && torrents && torrents->isDisabled(),
            "Mantener deshabilitados los apartados que Taiga deja como marcadores");
        if (auto* streaming = buscar(categorias, QStringLiteral("Streaming")))
        {
            categorias->setCurrentItem(streaming);
            correcto &= Comprobar(paginas && paginas->currentIndex() == 5,
                "Cambiar la página al seleccionar una subcategoría");
        }
    }
    return correcto ? 0 : 1;
}
