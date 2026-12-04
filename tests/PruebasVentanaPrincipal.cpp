#include <cstdio>

#include <QApplication>
#include <QLabel>
#include <QPushButton>
#include <QStackedWidget>
#include <QTemporaryDir>

#include "Aplicacion/VentanaPrincipal.h"
#include "Base/Configuracion.h"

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

    QTemporaryDir temporal;
    if (!temporal.isValid())
    {
        std::fprintf(stderr, "[ERROR] No se pudo crear el directorio temporal de pruebas.\n");
        return 1;
    }

    Base::Configuracion configuracion(
        temporal.filePath(QStringLiteral("configuracion.ini"))
    );
    bool correcto = true;

    {
        Aplicacion::VentanaPrincipal ventana(configuracion);
        auto* paginas = ventana.findChild<QStackedWidget*>(QStringLiteral("PaginasPrincipales"));
        auto* inicio = ventana.findChild<QPushButton*>(QStringLiteral("NavegacionInicio"));
        auto* biblioteca = ventana.findChild<QPushButton*>(QStringLiteral("NavegacionBiblioteca"));
        auto* actividad = ventana.findChild<QPushButton*>(QStringLiteral("NavegacionActividad"));
        auto* estadoBiblioteca = ventana.findChild<QLabel*>(QStringLiteral("EstadoBiblioteca"));
        auto* resumenBiblioteca = ventana.findChild<QLabel*>(QStringLiteral("ResumenBiblioteca"));
        auto* abrirBiblioteca = ventana.findChild<QPushButton*>(QStringLiteral("AbrirBiblioteca"));

        correcto &= Comprobar(
            paginas && paginas->count() == 3,
            "Crear las páginas de inicio, biblioteca y actividad"
        );
        correcto &= Comprobar(
            inicio && biblioteca && actividad && estadoBiblioteca && resumenBiblioteca && abrirBiblioteca,
            "Crear los controles de navegación y el estado vacío de biblioteca"
        );

        if (paginas && inicio && biblioteca && actividad)
        {
            correcto &= Comprobar(
                paginas->currentIndex() == 0 && inicio->isChecked(),
                "Abrir Inicio como página predeterminada"
            );

            biblioteca->click();
            correcto &= Comprobar(
                paginas->currentIndex() == 1 && biblioteca->isChecked(),
                "Navegar a Biblioteca y actualizar la selección"
            );
            correcto &= Comprobar(
                estadoBiblioteca->text() == QStringLiteral("Tu biblioteca está vacía") &&
                resumenBiblioteca->text() == QStringLiteral("Tu biblioteca está vacía."),
                "Mostrar el estado vacío real de la biblioteca y su resumen"
            );

            abrirBiblioteca->click();
            correcto &= Comprobar(
                paginas->currentIndex() == 1 && biblioteca->isChecked(),
                "Abrir la biblioteca desde el acceso rápido de Inicio"
            );

            actividad->click();
            correcto &= Comprobar(
                paginas->currentIndex() == 2 && actividad->isChecked(),
                "Navegar a Actividad multimedia"
            );

            inicio->click();
            correcto &= Comprobar(
                paginas->currentIndex() == 0 && inicio->isChecked(),
                "Volver a Inicio desde otra sección"
            );

            actividad->click();
        }

        ventana.close();
    }

    QString error;
    correcto &= Comprobar(
        configuracion.Obtener(QStringLiteral("Interfaz/VentanaPrincipal/Pagina")).toInt() == 2,
        "Guardar la última página seleccionada al cerrar"
    );
    correcto &= Comprobar(configuracion.Sincronizar(&error), "Sincronizar la página seleccionada");

    {
        Aplicacion::VentanaPrincipal ventana(configuracion);
        auto* paginas = ventana.findChild<QStackedWidget*>(QStringLiteral("PaginasPrincipales"));
        auto* actividad = ventana.findChild<QPushButton*>(QStringLiteral("NavegacionActividad"));
        correcto &= Comprobar(
            paginas && actividad && paginas->currentIndex() == 2 && actividad->isChecked(),
            "Restaurar la sección seleccionada al abrir de nuevo"
        );
        ventana.close();
    }

    configuracion.Establecer(
        QStringLiteral("Interfaz/VentanaPrincipal/Pagina"),
        99
    );
    correcto &= Comprobar(configuracion.Sincronizar(&error), "Preparar un índice de navegación no válido");

    {
        Aplicacion::VentanaPrincipal ventana(configuracion);
        auto* paginas = ventana.findChild<QStackedWidget*>(QStringLiteral("PaginasPrincipales"));
        correcto &= Comprobar(
            paginas && paginas->currentIndex() == 0,
            "Recuperar Inicio cuando la página guardada no existe"
        );
        ventana.close();
    }

    return correcto ? 0 : 1;
}
