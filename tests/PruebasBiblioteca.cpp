#include <cstdio>

#include <QApplication>
#include <QDir>
#include <QEventLoop>
#include <QFile>
#include <QFileInfo>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTimer>

#include "Aplicacion/VistaBiblioteca.h"
#include "Base/Configuracion.h"

namespace
{
    bool Comprobar(const bool condicion, const char* nombre)
    {
        std::fprintf(condicion ? stdout : stderr, "[%s] %s\n", condicion ? "OK" : "ERROR", nombre);
        return condicion;
    }

    bool EsperarIndexacion(
        Aplicacion::VistaBiblioteca& biblioteca,
        QListWidget* lista,
        const int cantidadEsperada)
    {
        if (lista && lista->count() == cantidadEsperada)
            return true;

        QEventLoop bucle;
        QTimer limite;
        limite.setSingleShot(true);

        QObject::connect(
            &biblioteca,
            &Aplicacion::VistaBiblioteca::IndexacionTerminada,
            &bucle,
            [&]()
            {
                if (lista && lista->count() == cantidadEsperada)
                    bucle.quit();
            }
        );
        QObject::connect(&limite, &QTimer::timeout, &bucle, &QEventLoop::quit);
        limite.start(5000);
        bucle.exec();
        return lista && lista->count() == cantidadEsperada;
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

    const QString directorioA = QDir(temporal.path()).filePath(QStringLiteral("Anime"));
    const QString directorioB = QDir(temporal.path()).filePath(QStringLiteral("Peliculas"));
    const QString directorioC = QDir(temporal.path()).filePath(QStringLiteral("Desconectable"));
    const QString archivo = QDir(temporal.path()).filePath(QStringLiteral("no-es-carpeta.txt"));
    const QString archivoVideo = QDir(directorioB).filePath(QStringLiteral("Frieren - S01E02.mkv"));

    QDir().mkpath(directorioA);
    QDir().mkpath(directorioB);
    QDir().mkpath(directorioC);

    QFile videoPrueba(archivoVideo);
    if (!videoPrueba.open(QIODevice::WriteOnly))
    {
        std::fprintf(stderr, "[ERROR] No se pudo crear el vídeo de prueba.\n");
        return 1;
    }
    videoPrueba.write("video", 5);
    videoPrueba.close();

    QFile archivoPrueba(archivo);
    if (!archivoPrueba.open(QIODevice::WriteOnly | QIODevice::Text))
    {
        std::fprintf(stderr, "[ERROR] No se pudo crear el archivo de prueba.\n");
        return 1;
    }
    archivoPrueba.close();

    Base::Configuracion configuracion(
        QDir(temporal.path()).filePath(QStringLiteral("configuracion.ini"))
    );
    bool correcto = true;
    QString error;

    {
        Aplicacion::VistaBiblioteca biblioteca(configuracion);
        auto* lista = biblioteca.findChild<QListWidget*>(QStringLiteral("ListaDirectoriosBiblioteca"));
        auto* quitar = biblioteca.findChild<QPushButton*>(QStringLiteral("QuitarCarpetaBiblioteca"));
        auto* estado = biblioteca.findChild<QLabel*>(QStringLiteral("EstadoBiblioteca"));
        auto* listaArchivos = biblioteca.findChild<QListWidget*>(QStringLiteral("ListaArchivosBiblioteca"));

        correcto &= Comprobar(
            biblioteca.Directorios().isEmpty() && lista && lista->count() == 0 &&
            estado && estado->text() == QStringLiteral("Tu biblioteca está vacía"),
            "Iniciar con una biblioteca vacía"
        );
        correcto &= Comprobar(quitar && !quitar->isEnabled(), "Deshabilitar quitar cuando no hay selección");

        correcto &= Comprobar(
            biblioteca.AgregarDirectorio(directorioA, &error) && biblioteca.Directorios().size() == 1,
            "Añadir una carpeta existente"
        );
        correcto &= Comprobar(
            lista && lista->count() == 1 &&
            lista->item(0)->data(Qt::UserRole).toString() == QFileInfo(directorioA).canonicalFilePath(),
            "Mostrar y almacenar la ruta canónica de la carpeta"
        );

        correcto &= Comprobar(
            !biblioteca.AgregarDirectorio(directorioA, &error) && !error.isEmpty() &&
            biblioteca.Directorios().size() == 1,
            "Rechazar carpetas duplicadas sin alterar la biblioteca"
        );
        correcto &= Comprobar(
            !biblioteca.AgregarDirectorio(archivo, &error) && !error.isEmpty(),
            "Rechazar archivos que no sean directorios"
        );
        correcto &= Comprobar(
            !biblioteca.AgregarDirectorio(QDir(temporal.path()).filePath(QStringLiteral("inexistente")), &error),
            "Rechazar rutas inexistentes"
        );

        correcto &= Comprobar(
            biblioteca.AgregarDirectorio(directorioB, &error) && biblioteca.Directorios().size() == 2,
            "Añadir una segunda carpeta a la colección"
        );
        correcto &= Comprobar(
            biblioteca.EliminarDirectorio(QDir(temporal.path()).filePath(QStringLiteral("no-en-lista")), &error) == false,
            "Rechazar la eliminación de una carpeta no registrada"
        );

        if (lista && quitar)
        {
            lista->setCurrentRow(0);
            correcto &= Comprobar(quitar->isEnabled(), "Habilitar quitar al seleccionar una carpeta");
            quitar->click();
            correcto &= Comprobar(
                biblioteca.Directorios().size() == 1 &&
                biblioteca.Directorios().front() == QFileInfo(directorioB).canonicalFilePath(),
                "Quitar la carpeta seleccionada sin borrar su contenido del disco"
            );
        }

        correcto &= Comprobar(
            biblioteca.AgregarDirectorio(directorioC, &error),
            "Añadir una carpeta que puede dejar de estar disponible"
        );
        correcto &= Comprobar(
            configuracion.Obtener(QStringLiteral("Biblioteca/Directorios")).toStringList() ==
                biblioteca.Directorios(),
            "Persistir la lista de carpetas en la configuración"
        );
        correcto &= Comprobar(
            listaArchivos && EsperarIndexacion(biblioteca, listaArchivos, 1),
            "Completar el escaneo automático tras modificar las carpetas"
        );
    }

    QDir(directorioC).removeRecursively();
    correcto &= Comprobar(configuracion.Sincronizar(&error), "Sincronizar los directorios de biblioteca");

    {
        Aplicacion::VistaBiblioteca biblioteca(configuracion);
        auto* lista = biblioteca.findChild<QListWidget*>(QStringLiteral("ListaDirectoriosBiblioteca"));
        auto* listaArchivos = biblioteca.findChild<QListWidget*>(QStringLiteral("ListaArchivosBiblioteca"));
        auto* estadoContenido = biblioteca.findChild<QLabel*>(QStringLiteral("EstadoContenidoBiblioteca"));
        auto* actualizar = biblioteca.findChild<QPushButton*>(QStringLiteral("ActualizarBiblioteca"));
        correcto &= Comprobar(
            biblioteca.Directorios().size() == 2 && lista && lista->count() == 2,
            "Restaurar las carpetas después de recrear la vista"
        );
        correcto &= Comprobar(
            listaArchivos && EsperarIndexacion(biblioteca, listaArchivos, 1) &&
            listaArchivos->item(0) &&
            listaArchivos->item(0)->data(Qt::UserRole).toString() ==
                QDir::cleanPath(QDir::fromNativeSeparators(QFileInfo(archivoVideo).canonicalFilePath())) &&
            listaArchivos->item(0)->text().contains(QStringLiteral("Frieren")) &&
            estadoContenido && estadoContenido->text().contains(QStringLiteral("1 carpeta no disponible")),
            "Indexar vídeos, mostrar el título y advertir de carpetas desconectadas"
        );

        if (listaArchivos)
            listaArchivos->clear();
        if (actualizar)
            actualizar->click();
        correcto &= Comprobar(
            actualizar && EsperarIndexacion(biblioteca, listaArchivos, 1),
            "Permitir una actualización manual del índice"
        );
        correcto &= Comprobar(
            lista && lista->count() > 1 && lista->item(1) &&
            lista->item(1)->text().contains(QStringLiteral("no disponible"), Qt::CaseInsensitive),
            "Marcar una carpeta desconectada sin eliminar su ruta guardada"
        );

        if (listaArchivos)
            listaArchivos->clear();
        if (lista)
        {
            lista->setCurrentRow(1);
            auto* quitar = biblioteca.findChild<QPushButton*>(QStringLiteral("QuitarCarpetaBiblioteca"));
            if (quitar)
                quitar->click();
        }
        correcto &= Comprobar(
            listaArchivos && EsperarIndexacion(biblioteca, listaArchivos, 1),
            "Reindexar automáticamente después de quitar una carpeta"
        );

        correcto &= Comprobar(
            biblioteca.Directorios().size() == 1 &&
            biblioteca.Directorios().front() == QFileInfo(directorioB).canonicalFilePath(),
            "Permitir quitar una carpeta aunque ya no esté disponible"
        );
    }

    correcto &= Comprobar(configuracion.Sincronizar(&error), "Guardar los cambios finales de la biblioteca");

    {
        Aplicacion::VistaBiblioteca biblioteca(configuracion);
        auto* listaArchivos = biblioteca.findChild<QListWidget*>(QStringLiteral("ListaArchivosBiblioteca"));
        correcto &= Comprobar(
            listaArchivos && EsperarIndexacion(biblioteca, listaArchivos, 1),
            "Reconstruir el índice al restaurar la biblioteca"
        );
        correcto &= Comprobar(
            biblioteca.Directorios().size() == 1 &&
            biblioteca.Directorios().front() == QFileInfo(directorioB).canonicalFilePath(),
            "Restaurar la lista actualizada después de quitar una carpeta desconectada"
        );
    }

    return correcto ? 0 : 1;
}
