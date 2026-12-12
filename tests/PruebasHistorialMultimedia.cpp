#include <cstdio>

#include <QByteArray>
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QVariantList>

#include "Base/Configuracion.h"
#include "Multimedia/HistorialMultimedia.h"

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
    QCoreApplication aplicacion(argc, argv);
    QTemporaryDir temporal;
    if (!temporal.isValid())
    {
        std::fprintf(stderr, "[ERROR] No se pudo crear el directorio temporal.\n");
        return 1;
    }

    const QString archivoConfiguracion = temporal.filePath(QStringLiteral("configuracion.ini"));
    Base::Configuracion configuracion(archivoConfiguracion);
    Multimedia::HistorialMultimedia historial(configuracion);
    const QDateTime fecha = QDateTime::fromString(
        QStringLiteral("2026-12-04T10:15:30.000+01:00"), Qt::ISODateWithMs);
    bool correcto = true;
    QString error;

    correcto &= Comprobar(historial.Entradas().isEmpty(), "Iniciar con el historial vacío");
    correcto &= Comprobar(
        !historial.Registrar(QStringLiteral(""), QStringLiteral("Frieren"), fecha, &error) &&
        !error.isEmpty() && historial.Entradas().isEmpty(),
        "Rechazar detecciones incompletas sin alterar el historial"
    );
    correcto &= Comprobar(
        !historial.Registrar(QStringLiteral("VLC"), QStringLiteral("Frieren"), QDateTime{}, &error) &&
        !error.isEmpty() && historial.Entradas().isEmpty(),
        "Rechazar fechas inválidas sin crear entradas"
    );
    correcto &= Comprobar(
        historial.Registrar(QStringLiteral("VLC"), QStringLiteral("Anime, \"Especial\""), fecha, &error) &&
        historial.Entradas().size() == 1 && error.isEmpty(),
        "Registrar y persistir una detección con metadatos completos"
    );
    correcto &= Comprobar(
        historial.Registrar(QStringLiteral("mpv"), QStringLiteral("Sousou no Frieren"),
            fecha.addSecs(60), &error) &&
        historial.Entradas().size() == 2 &&
        historial.Entradas().front().contenido == QStringLiteral("Sousou no Frieren"),
        "Insertar las detecciones nuevas al principio del historial"
    );

    const QString archivoCsv = temporal.filePath(QStringLiteral("historial.csv"));
    correcto &= Comprobar(historial.ExportarCsv(archivoCsv, &error) && error.isEmpty(),
        "Exportar el historial en CSV UTF-8");
    QFile csv(archivoCsv);
    QByteArray bytesCsv;
    if (csv.open(QIODevice::ReadOnly))
        bytesCsv = csv.readAll();
    const QByteArray marcaUtf8 = QByteArray::fromHex("efbbbf");
    const QByteArray encabezadoUtf8 = QStringLiteral("\"Contenido\",\"Aplicación\",\"Detectado\"").toUtf8();
    const QString textoCsv = QString::fromUtf8(bytesCsv);
    correcto &= Comprobar(
        bytesCsv.startsWith(marcaUtf8) &&
        bytesCsv.mid(marcaUtf8.size()).startsWith(encabezadoUtf8),
        "Comprobar el BOM y el encabezado UTF-8 directamente sobre el archivo"
    );
    correcto &= Comprobar(
        textoCsv.contains(QStringLiteral("\"Anime, \"\"Especial\"\"\",\"VLC\"")) &&
        textoCsv.contains(QStringLiteral("\"Sousou no Frieren\",\"mpv\"")),
        "Escapar comas y comillas en los campos CSV"
    );
    correcto &= Comprobar(
        !historial.ExportarCsv(QString{}, &error) && !error.isEmpty(),
        "Rechazar una ruta de exportación vacía"
    );

    {
        Base::Configuracion configuracionRestaurada(archivoConfiguracion);
        Multimedia::HistorialMultimedia restaurado(configuracionRestaurada);
        correcto &= Comprobar(
            restaurado.Entradas().size() == 2 &&
            restaurado.Entradas().front().aplicacion == QStringLiteral("mpv") &&
            restaurado.Entradas().back().contenido == QStringLiteral("Anime, \"Especial\""),
            "Restaurar las detecciones guardadas desde la configuración"
        );
    }

    for (int indice = 0; indice < 255; ++indice)
    {
        const QString contenido = QStringLiteral("Elemento %1").arg(indice);
        correcto &= historial.Registrar(QStringLiteral("Reproductor"), contenido, fecha.addSecs(120 + indice), &error);
    }
    correcto &= Comprobar(
        historial.Entradas().size() == Multimedia::HistorialMultimedia::MaximoEntradas &&
        historial.Entradas().front().contenido == QStringLiteral("Elemento 254") &&
        historial.Entradas().back().contenido == QStringLiteral("Elemento 5"),
        "Limitar el historial a 250 entradas y descartar primero las más antiguas"
    );

    const QString contenidoEliminado = historial.Entradas().at(10).contenido;
    correcto &= Comprobar(!historial.Eliminar(-1, &error) && !error.isEmpty() &&
                              historial.Entradas().size() == Multimedia::HistorialMultimedia::MaximoEntradas,
                          "Rechazar índices negativos sin alterar el historial");
    correcto &= Comprobar(historial.Eliminar(10, &error) && error.isEmpty() &&
                              historial.Entradas().size() == Multimedia::HistorialMultimedia::MaximoEntradas - 1,
                          "Eliminar una detección concreta y conservar las restantes");
    bool conservaOtrasEntradas = false;
    bool conservaDeteccionEliminada = false;
    for (const Multimedia::EntradaHistorialMultimedia& entrada : historial.Entradas())
    {
        conservaOtrasEntradas |= entrada.contenido == QStringLiteral("Elemento 254");
        conservaDeteccionEliminada |= entrada.contenido == contenidoEliminado;
    }
    correcto &=
        Comprobar(conservaOtrasEntradas && !conservaDeteccionEliminada, "Retirar únicamente la detección indicada");
    {
        Base::Configuracion configuracionRestaurada(archivoConfiguracion);
        Multimedia::HistorialMultimedia restaurado(configuracionRestaurada);
        bool apareceEliminada = false;
        for (const Multimedia::EntradaHistorialMultimedia& entrada : restaurado.Entradas())
            apareceEliminada |= entrada.contenido == contenidoEliminado;
        correcto &= Comprobar(restaurado.Entradas().size() == Multimedia::HistorialMultimedia::MaximoEntradas - 1 &&
                                  !apareceEliminada,
                              "Persistir la eliminación individual al reconstruir el historial");
    }
    correcto &= Comprobar(!historial.Eliminar(historial.Entradas().size(), &error) && !error.isEmpty(),
                          "Rechazar índices fuera del historial sin alterar sus entradas");

    correcto &= Comprobar(historial.Limpiar(&error) && historial.Entradas().isEmpty(),
        "Limpiar el historial y persistir el cambio");
    {
        Base::Configuracion configuracionRestaurada(archivoConfiguracion);
        Multimedia::HistorialMultimedia restaurado(configuracionRestaurada);
        correcto &= Comprobar(restaurado.Entradas().isEmpty(),
            "Conservar el historial vacío después de reconstruir el componente");
    }

    configuracion.Establecer(QStringLiteral("Historial/DeteccionesMultimedia"),
        QVariantList{QStringLiteral("registro dañado")});
    correcto &= Comprobar(configuracion.Sincronizar(&error),
        "Preparar datos de historial persistidos no válidos");
    {
        Base::Configuracion configuracionRestaurada(archivoConfiguracion);
        Multimedia::HistorialMultimedia restaurado(configuracionRestaurada);
        correcto &= Comprobar(restaurado.Entradas().isEmpty(),
            "Ignorar registros persistidos con formato incorrecto");
        correcto &= Comprobar(restaurado.Limpiar(&error),
            "Permitir limpiar el almacenamiento cuando no hay entradas válidas");
    }
    Base::Configuracion configuracionFinal(archivoConfiguracion);
    correcto &= Comprobar(
        configuracionFinal.Obtener(QStringLiteral("Historial/DeteccionesMultimedia")).toList().isEmpty(),
        "Eliminar también los datos persistidos dañados al limpiar"
    );

    const QString rutaBloqueo = temporal.filePath(QStringLiteral("bloqueo-configuracion"));
    QFile bloqueo(rutaBloqueo);
    correcto &= Comprobar(
        bloqueo.open(QIODevice::WriteOnly) && bloqueo.write("bloqueo", 7) == 7,
        "Preparar un archivo que impide crear el directorio de configuración"
    );
    bloqueo.close();
    Base::Configuracion configuracionBloqueada(
        QDir(rutaBloqueo).filePath(QStringLiteral("configuracion.ini")));
    Multimedia::HistorialMultimedia historialBloqueado(configuracionBloqueada);
    correcto &= Comprobar(
        !historialBloqueado.Registrar(QStringLiteral("VLC"), QStringLiteral("Frieren"), fecha, &error) &&
            historialBloqueado.Entradas().isEmpty() &&
            error.contains(QStringLiteral("Tampoco se pudo restaurar")),
        "Informar del fallo al guardar y también al restaurar la configuración anterior"
    );

    return correcto ? 0 : 1;
}
