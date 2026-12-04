#include <algorithm>
#include <cstdio>

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>

#include "Multimedia/IndexadorBiblioteca.h"

namespace
{
    bool Comprobar(const bool condicion, const char* nombre)
    {
        std::fprintf(condicion ? stdout : stderr, "[%s] %s\n", condicion ? "OK" : "ERROR", nombre);
        return condicion;
    }

    bool CrearArchivo(const QString& ruta)
    {
        if (!QDir().mkpath(QFileInfo(ruta).absolutePath()))
            return false;

        QFile archivo(ruta);
        if (!archivo.open(QIODevice::WriteOnly))
            return false;

        archivo.write("contenido", 9);
        archivo.close();
        return true;
    }
}

int main()
{
    QTemporaryDir temporal;
    if (!temporal.isValid())
    {
        std::fprintf(stderr, "[ERROR] No se pudo crear el directorio temporal.\n");
        return 1;
    }

    const QString raiz = QDir(temporal.path()).filePath(QStringLiteral("Anime"));
    const QString temporada = QDir(raiz).filePath(QStringLiteral("Temporada 1"));
    const QString especiales = QDir(raiz).filePath(QStringLiteral("Especiales"));
    const QString faltante = QDir(temporal.path()).filePath(QStringLiteral("Desconectado"));

    bool correcto = true;
    correcto &= Comprobar(
        CrearArchivo(QDir(temporada).filePath(QStringLiteral("[SubsPlease] Sousou no Frieren - 01 (1080p).mkv"))),
        "Preparar un episodio MKV con etiquetas técnicas"
    );
    correcto &= Comprobar(
        CrearArchivo(QDir(temporada).filePath(QStringLiteral("Frieren - S01E02.mp4"))),
        "Preparar un episodio MP4 con temporada y episodio"
    );
    correcto &= Comprobar(
        CrearArchivo(QDir(especiales).filePath(QStringLiteral("Zeta especial de Frieren.WEBM"))),
        "Preparar un vídeo WEBM anidado"
    );
    correcto &= Comprobar(
        CrearArchivo(QDir(raiz).filePath(QStringLiteral("subtitulos.srt"))) &&
        CrearArchivo(QDir(raiz).filePath(QStringLiteral("portada.jpg"))) &&
        CrearArchivo(QDir(raiz).filePath(QStringLiteral("notas.txt"))) &&
        CrearArchivo(QDir(raiz).filePath(QStringLiteral("instalador.exe"))),
        "Preparar archivos auxiliares que deben excluirse"
    );

    const auto resultado = Multimedia::IndexadorBiblioteca::Indexar({
        raiz,
        temporada,
        raiz,
        faltante,
        faltante
    });

    correcto &= Comprobar(
        resultado.archivos.size() == 3,
        "Indexar solo los tres vídeos y evitar duplicados de carpetas solapadas"
    );
    correcto &= Comprobar(
        resultado.directoriosNoDisponibles.size() == 1,
        "Informar de una carpeta desconectada sin detener el índice"
    );

    const auto frieren = std::find_if(
        resultado.archivos.cbegin(),
        resultado.archivos.cend(),
        [](const Multimedia::ArchivoMultimediaBiblioteca& archivo)
        {
            return archivo.analisis.titulo == QStringLiteral("Frieren");
        }
    );
    correcto &= Comprobar(
        frieren != resultado.archivos.cend() &&
        frieren->analisis.temporada == 1 &&
        frieren->analisis.episodioInicial == 2 &&
        frieren->analisis.extension == QStringLiteral("mp4"),
        "Reutilizar AnalizadorNombres para extraer temporada y episodio"
    );

    const auto sousou = std::find_if(
        resultado.archivos.cbegin(),
        resultado.archivos.cend(),
        [](const Multimedia::ArchivoMultimediaBiblioteca& archivo)
        {
            return archivo.analisis.titulo == QStringLiteral("Sousou no Frieren");
        }
    );
    correcto &= Comprobar(
        sousou != resultado.archivos.cend() &&
        sousou->analisis.grupo == QStringLiteral("SubsPlease") &&
        sousou->analisis.episodioInicial == 1 &&
        sousou->analisis.resolucion == QStringLiteral("1080p"),
        "Conservar el análisis del título, grupo, episodio y resolución"
    );
    correcto &= Comprobar(
        resultado.archivos.size() == 3 &&
        resultado.archivos.front().analisis.titulo == QStringLiteral("Frieren"),
        "Ordenar el índice por título y datos de episodio"
    );

    const auto vacio = Multimedia::IndexadorBiblioteca::Indexar({});
    correcto &= Comprobar(
        vacio.archivos.isEmpty() && vacio.directoriosNoDisponibles.isEmpty(),
        "Aceptar una biblioteca sin carpetas"
    );

    return correcto ? 0 : 1;
}
