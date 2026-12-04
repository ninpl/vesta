#pragma once

#include <QStringList>
#include <QVector>

#include "Texto/AnalizadorNombres.h"

namespace Multimedia
{
    struct ArchivoMultimediaBiblioteca
    {
        QString ruta;
        qint64 tamanoBytes{};
        Texto::ResultadoAnalisisNombre analisis;
    };

    struct ResultadoIndexacionBiblioteca
    {
        QVector<ArchivoMultimediaBiblioteca> archivos;
        QStringList directoriosNoDisponibles;
    };

    class IndexadorBiblioteca final
    {
    public:
        /// <summary>
        /// Recorre las carpetas configuradas y devuelve los archivos de vídeo reconocidos.
        /// No recorre enlaces simbólicos de directorio internos y elimina rutas repetidas entre carpetas solapadas.
        /// </summary>
        [[nodiscard]] static ResultadoIndexacionBiblioteca Indexar(const QStringList& directorios);
    };
}
