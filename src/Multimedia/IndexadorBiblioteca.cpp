#include "Multimedia/IndexadorBiblioteca.h"

#include <algorithm>
#include <utility>

#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QSet>

namespace Multimedia
{
    namespace
    {
        bool EsFormatoVideo(const QString& extension)
        {
            static const QSet<QString> extensiones{
                QStringLiteral("3gp"), QStringLiteral("asf"), QStringLiteral("avi"),
                QStringLiteral("flv"), QStringLiteral("m2ts"), QStringLiteral("m2v"),
                QStringLiteral("m4v"), QStringLiteral("mkv"), QStringLiteral("mov"),
                QStringLiteral("mp4"), QStringLiteral("mpeg"), QStringLiteral("mpg"),
                QStringLiteral("mts"), QStringLiteral("ogv"), QStringLiteral("ts"),
                QStringLiteral("vob"), QStringLiteral("webm"), QStringLiteral("wmv"),
                QStringLiteral("wtv")
            };

            return extensiones.contains(extension.toLower());
        }

        QString NormalizarRuta(const QString& ruta)
        {
            QString resultado = QFileInfo(ruta).canonicalFilePath();
            if (resultado.isEmpty())
                resultado = QFileInfo(ruta).absoluteFilePath();

            return QDir::cleanPath(QDir::fromNativeSeparators(resultado));
        }

        QString ClaveRuta(const QString& ruta)
        {
#ifdef Q_OS_WIN
            return ruta.toCaseFolded();
#else
            return ruta;
#endif
        }

        bool OrdenarArchivos(
            const ArchivoMultimediaBiblioteca& primero,
            const ArchivoMultimediaBiblioteca& segundo)
        {
            const int comparacionTitulo = QString::compare(
                primero.analisis.titulo,
                segundo.analisis.titulo,
                Qt::CaseInsensitive
            );
            if (comparacionTitulo != 0)
                return comparacionTitulo < 0;

            if (primero.analisis.temporada != segundo.analisis.temporada)
                return primero.analisis.temporada < segundo.analisis.temporada;

            if (primero.analisis.episodioInicial != segundo.analisis.episodioInicial)
                return primero.analisis.episodioInicial < segundo.analisis.episodioInicial;

            return QString::compare(primero.ruta, segundo.ruta, Qt::CaseInsensitive) < 0;
        }
    }

    ResultadoIndexacionBiblioteca IndexadorBiblioteca::Indexar(const QStringList& directorios)
    {
        ResultadoIndexacionBiblioteca resultado;
        QSet<QString> rutasProcesadas;
        QSet<QString> directoriosNoDisponibles;

        for (const QString& directorio : directorios)
        {
            const QFileInfo informacionRaiz(directorio);
            if (!informacionRaiz.exists() || !informacionRaiz.isDir() || !informacionRaiz.isReadable())
            {
                const QString ruta = QDir::cleanPath(QDir::fromNativeSeparators(
                    informacionRaiz.absoluteFilePath()
                ));
                const QString clave = ClaveRuta(ruta);
                if (!directoriosNoDisponibles.contains(clave))
                {
                    directoriosNoDisponibles.insert(clave);
                    resultado.directoriosNoDisponibles.append(ruta);
                }
                continue;
            }

            QDirIterator iterador(
                NormalizarRuta(directorio),
                QDir::Files | QDir::Readable | QDir::NoDotAndDotDot,
                QDirIterator::Subdirectories
            );

            while (iterador.hasNext())
            {
                iterador.next();
                const QFileInfo informacion = iterador.fileInfo();
                if (!informacion.isFile() || !informacion.isReadable())
                    continue;

                const QString extension = informacion.suffix().toLower();
                if (!EsFormatoVideo(extension))
                    continue;

                const QString ruta = NormalizarRuta(informacion.filePath());
                if (ruta.isEmpty())
                    continue;

                const QString clave = ClaveRuta(ruta);
                if (rutasProcesadas.contains(clave))
                    continue;

                rutasProcesadas.insert(clave);

                ArchivoMultimediaBiblioteca archivo;
                archivo.ruta = ruta;
                archivo.tamanoBytes = informacion.size();
                archivo.analisis = Texto::AnalizadorNombres::Analizar(informacion.fileName());
                if (archivo.analisis.titulo.isEmpty())
                    archivo.analisis.titulo = informacion.completeBaseName();

                resultado.archivos.append(std::move(archivo));
            }
        }

        std::sort(resultado.archivos.begin(), resultado.archivos.end(), OrdenarArchivos);
        return resultado;
    }
}
