#include <cstdio>

#include <QApplication>
#include <QDir>
#include <QEventLoop>
#include <QFile>
#include <QLabel>
#include <QPushButton>
#include <QStackedWidget>
#include <QTemporaryDir>
#include <QTimer>

#include "Aplicacion/VentanaPrincipal.h"
#include "Aplicacion/VistaBiblioteca.h"
#include "Base/Configuracion.h"

namespace
{
    bool Comprobar(const bool condicion, const char* nombre)
    {
        std::fprintf(condicion ? stdout : stderr, "[%s] %s\n", condicion ? "OK" : "ERROR", nombre);
        return condicion;
    }

    bool EsperarIndexacion(Aplicacion::VistaBiblioteca& biblioteca, const int cantidadEsperada)
    {
        const auto terminada = [&]()
        {
            return !biblioteca.EstaIndexando() &&
                biblioteca.CantidadArchivos() == cantidadEsperada;
        };
        if (terminada())
            return true;

        QEventLoop bucle;
        QTimer comprobacion;
        comprobacion.setInterval(10);
        QTimer limite;
        limite.setSingleShot(true);

        QObject::connect(&comprobacion, &QTimer::timeout, &bucle, [&]()
        {
            if (terminada())
                bucle.quit();
        });
        QObject::connect(&limite, &QTimer::timeout, &bucle, &QEventLoop::quit);
        comprobacion.start();
        limite.start(5000);
        bucle.exec();
        return terminada();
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

    const QString directorioBiblioteca = temporal.filePath(QStringLiteral("Biblioteca"));
    if (!QDir().mkpath(directorioBiblioteca))
    {
        std::fprintf(stderr, "[ERROR] No se pudo crear la carpeta de biblioteca.\n");
        return 1;
    }

    const QString archivoVideo = QDir(directorioBiblioteca).filePath(QStringLiteral("Frieren - S01E01.mkv"));
    QFile video(archivoVideo);
    if (!video.open(QIODevice::WriteOnly))
    {
        std::fprintf(stderr, "[ERROR] No se pudo crear el vídeo de prueba.\n");
        return 1;
    }
    video.write("video", 5);
    video.close();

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

        auto* vistaBiblioteca = ventana.findChild<Aplicacion::VistaBiblioteca*>();
        correcto &= Comprobar(
            vistaBiblioteca && vistaBiblioteca->AgregarDirectorio(directorioBiblioteca),
            "Añadir una carpeta desde la vista de biblioteca"
        );
        if (vistaBiblioteca)
        {
            correcto &= Comprobar(
                EsperarIndexacion(*vistaBiblioteca, 1),
                "Completar el indexado iniciado desde la biblioteca"
            );
            correcto &= Comprobar(
                resumenBiblioteca && resumenBiblioteca->text().contains(QStringLiteral("1 vídeo indexado")),
                "Actualizar el resumen de Inicio con el número de vídeos"
            );
            correcto &= Comprobar(
                vistaBiblioteca->EliminarDirectorio(directorioBiblioteca) &&
                resumenBiblioteca->text() == QStringLiteral("Tu biblioteca está vacía.") &&
                QFile::exists(archivoVideo),
                "Actualizar el resumen al quitar una carpeta sin borrar sus archivos"
            );
        }

        ventana.close();
    }

    QString error;
    correcto &= Comprobar(
        configuracion.Obtener(QStringLiteral("Interfaz/VentanaPrincipal/Pagina")).toInt() == 2,
        "Guardar la última página seleccionada al cerrar"
    );
    correcto &= Comprobar(configuracion.Sincronizar(&error), "Sincronizar la página seleccionada");

    configuracion.Establecer(
        QStringLiteral("Biblioteca/Directorios"),
        QStringList{directorioBiblioteca}
    );
    correcto &= Comprobar(configuracion.Sincronizar(&error), "Preparar una biblioteca persistida para el siguiente arranque");

    {
        Aplicacion::VentanaPrincipal ventana(configuracion);
        auto* paginas = ventana.findChild<QStackedWidget*>(QStringLiteral("PaginasPrincipales"));
        auto* actividad = ventana.findChild<QPushButton*>(QStringLiteral("NavegacionActividad"));
        auto* resumen = ventana.findChild<QLabel*>(QStringLiteral("ResumenBiblioteca"));
        auto* vista = ventana.findChild<Aplicacion::VistaBiblioteca*>();
        correcto &= Comprobar(
            paginas && actividad && paginas->currentIndex() == 2 && actividad->isChecked(),
            "Restaurar la sección seleccionada al abrir de nuevo"
        );
        correcto &= Comprobar(
            vista && EsperarIndexacion(*vista, 1) &&
            resumen && resumen->text().contains(QStringLiteral("1 vídeo indexado")),
            "Restaurar y resumir una biblioteca ya configurada durante el arranque"
        );
        ventana.close();
    }

    configuracion.Eliminar(QStringLiteral("Biblioteca/Directorios"));
    correcto &= Comprobar(configuracion.Sincronizar(&error), "Limpiar la biblioteca de prueba antes del último arranque");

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
