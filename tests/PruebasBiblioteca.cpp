#include <cstdio>

#include <QApplication>
#include <QClipboard>
#include <QDir>
#include <QEventLoop>
#include <QFile>
#include <QFileInfo>
#include <QLabel>
#include <QLineEdit>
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
    const QString archivoAlternativo = QDir(directorioB).filePath(QStringLiteral("Cowboy Bebop - S01E01.mp4"));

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

    QFile videoAlternativo(archivoAlternativo);
    if (!videoAlternativo.open(QIODevice::WriteOnly))
    {
        std::fprintf(stderr, "[ERROR] No se pudo crear el segundo vídeo de prueba.\n");
        return 1;
    }
    videoAlternativo.write("video", 5);
    videoAlternativo.close();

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
            listaArchivos && EsperarIndexacion(biblioteca, listaArchivos, 2) &&
            biblioteca.CantidadArchivos() == 2 && !biblioteca.EstaIndexando(),
            "Completar el escaneo automático y publicar el recuento indexado"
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
        auto* filtro = biblioteca.findChild<QLineEdit*>(QStringLiteral("FiltroBiblioteca"));
        auto* abrirVideo = biblioteca.findChild<QPushButton*>(QStringLiteral("AbrirVideoBiblioteca"));
        auto* abrirUbicacion = biblioteca.findChild<QPushButton*>(QStringLiteral("AbrirUbicacionBiblioteca"));
        auto* copiarRuta = biblioteca.findChild<QPushButton*>(QStringLiteral("CopiarRutaBiblioteca"));
        correcto &= Comprobar(
            biblioteca.Directorios().size() == 2 && lista && lista->count() == 2,
            "Restaurar las carpetas después de recrear la vista"
        );
        correcto &= Comprobar(
            listaArchivos && EsperarIndexacion(biblioteca, listaArchivos, 2) &&
            estadoContenido && estadoContenido->text().contains(QStringLiteral("2 vídeos encontrados")) &&
            estadoContenido->text().contains(QStringLiteral("1 carpeta no disponible")),
            "Indexar vídeos y advertir de carpetas desconectadas"
        );
        correcto &= Comprobar(
            abrirVideo && !abrirVideo->isEnabled() &&
            abrirUbicacion && !abrirUbicacion->isEnabled() &&
            copiarRuta && !copiarRuta->isEnabled(),
            "Mantener deshabilitadas las acciones sin selección"
        );

        if (filtro && listaArchivos)
        {
            filtro->setText(QStringLiteral("frieren"));
            int visibles = 0;
            for (int indice = 0; indice < listaArchivos->count(); ++indice)
                if (!listaArchivos->item(indice)->isHidden())
                    ++visibles;

            correcto &= Comprobar(
                listaArchivos->count() == 2 && visibles == 1 &&
                estadoContenido && estadoContenido->text().contains(QStringLiteral("Mostrando 1 de 2 vídeos")),
                "Filtrar por título sin eliminar elementos del índice"
            );

            filtro->setText(QStringLiteral("peliculas"));
            visibles = 0;
            for (int indice = 0; indice < listaArchivos->count(); ++indice)
                if (!listaArchivos->item(indice)->isHidden())
                    ++visibles;

            correcto &= Comprobar(
                visibles == 2,
                "Buscar también por la ruta de la carpeta"
            );

            filtro->setText(QStringLiteral("no-existe"));
            correcto &= Comprobar(
                estadoContenido && estadoContenido->text().contains(QStringLiteral("No hay vídeos que coincidan")),
                "Informar cuando una búsqueda no devuelve resultados"
            );
            filtro->clear();
        }

        int filaFrieren = -1;
        if (listaArchivos)
        {
            for (int indice = 0; indice < listaArchivos->count(); ++indice)
            {
                if (listaArchivos->item(indice)->text().contains(QStringLiteral("Frieren")))
                {
                    filaFrieren = indice;
                    break;
                }
            }
        }
        if (listaArchivos && filaFrieren >= 0)
            listaArchivos->setCurrentRow(filaFrieren);

        if (filtro)
            filtro->setText(QStringLiteral("cowboy"));
        correcto &= Comprobar(
            abrirVideo && !abrirVideo->isEnabled() &&
            abrirUbicacion && !abrirUbicacion->isEnabled() &&
            copiarRuta && !copiarRuta->isEnabled(),
            "Deshabilitar las acciones cuando el filtro oculta el vídeo seleccionado"
        );
        if (filtro)
            filtro->clear();
        if (listaArchivos && filaFrieren >= 0)
            listaArchivos->setCurrentRow(filaFrieren);

        correcto &= Comprobar(
            abrirVideo && abrirVideo->isEnabled() &&
            abrirUbicacion && abrirUbicacion->isEnabled() &&
            copiarRuta && copiarRuta->isEnabled(),
            "Habilitar las acciones cuando hay un vídeo seleccionado"
        );
        if (copiarRuta)
            copiarRuta->click();
        QClipboard* portapapeles = QApplication::clipboard();
        correcto &= Comprobar(
            portapapeles && portapapeles->text() ==
                QDir::cleanPath(QDir::fromNativeSeparators(QFileInfo(archivoVideo).canonicalFilePath())),
            "Copiar la ruta absoluta del vídeo seleccionado"
        );

        if (listaArchivos)
            listaArchivos->clear();
        if (actualizar)
            actualizar->click();
        correcto &= Comprobar(
            actualizar && EsperarIndexacion(biblioteca, listaArchivos, 2),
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
            listaArchivos && EsperarIndexacion(biblioteca, listaArchivos, 2),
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
            listaArchivos && EsperarIndexacion(biblioteca, listaArchivos, 2),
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
