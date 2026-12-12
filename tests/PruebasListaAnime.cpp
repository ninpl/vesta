#include <algorithm>
#include <cstdio>

#include <QByteArray>
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QTemporaryDir>
#include <QTimeZone>
#include <QVariantList>
#include <QVariantMap>
#include <QXmlStreamReader>

#include "Anime/ExportadorListaAnime.h"
#include "Anime/ListaAnime.h"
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
    QCoreApplication aplicacion(argc, argv);
    QTemporaryDir temporal;
    if (!temporal.isValid())
    {
        std::fprintf(stderr, "[ERROR] No se pudo crear el directorio temporal.\n");
        return 1;
    }

    const QString archivoConfiguracion = temporal.filePath(QStringLiteral("configuracion.ini"));
    Base::Configuracion configuracion(archivoConfiguracion);
    bool correcto = true;
    QString error;

    {
        Anime::EntradaListaAnime entrada;
        entrada.identificador = QStringLiteral("entrada-123");
        entrada.identificadorAniList = 123;
        entrada.identificadorEntradaAniList = 456;
        entrada.titulo = QStringLiteral("Akira | Rebuild *Edition* & <Special>\nCut");
        entrada.estado = Anime::EstadoListaAnime::Viendo;
        entrada.episodiosVistos = 5;
        entrada.episodiosTotales = 12;
        entrada.puntuacion = 9;
        entrada.ultimaActualizacion = QDateTime(
            QDate(2026, 12, 5),
            QTime(14, 30, 0),
            QTimeZone(QByteArrayLiteral("UTC")));

        Anime::EtiquetasExportacionListaAnime etiquetas;
        etiquetas.tituloDocumento = QStringLiteral("Mi lista de anime");
        etiquetas.columnas = {QStringLiteral("Título"),
                              QStringLiteral("Estado"),
                              QStringLiteral("Episodios"),
                              QStringLiteral("Puntuación"),
                              QStringLiteral("Última actualización")};
        etiquetas.estados = {QStringLiteral("Viendo"),
                             QStringLiteral("Completado"),
                             QStringLiteral("En espera"),
                             QStringLiteral("Abandonado"),
                             QStringLiteral("Por ver")};
        etiquetas.sinDato = QStringLiteral("—");

        const QByteArray markdown = Anime::ExportadorListaAnime::Markdown({entrada}, etiquetas);
        const QString textoMarkdown = QString::fromUtf8(markdown);
        correcto &= Comprobar(
            textoMarkdown.startsWith(QStringLiteral("# Mi lista de anime")) &&
                textoMarkdown.contains(QStringLiteral("Akira \\| Rebuild \\*Edition\\* & \\<Special\\> Cut")) &&
                textoMarkdown.contains(QStringLiteral("| Viendo | 5 / 12 | 9/10 |")) &&
                textoMarkdown.contains(QStringLiteral("2026-12-05T14:30:00")),
            "Exportar Markdown con escape de tablas, estado, progreso, puntuación y fecha");

        const QByteArray xml = Anime::ExportadorListaAnime::Xml({entrada});
        QXmlStreamReader lector(xml);
        while (!lector.atEnd()) lector.readNext();
        correcto &= Comprobar(!lector.hasError() && xml.contains("anilist-id=\"123\"") &&
                                  xml.contains("anilist-entry-id=\"456\"") && xml.contains("&amp; &lt;Special&gt;") &&
                                  xml.contains("<status>watching</status>") && xml.contains("watched=\"5\"") &&
                                  xml.contains("total=\"12\"") && xml.contains("<score>9</score>"),
                              "Exportar XML válido con identidades AniList y caracteres escapados");

        Anime::EntradaListaAnime sinDatos;
        sinDatos.titulo = QStringLiteral("Sin datos");
        sinDatos.estado = Anime::EstadoListaAnime::PorVer;
        const QString markdownSinDatos =
            QString::fromUtf8(Anime::ExportadorListaAnime::Markdown({sinDatos}, etiquetas));
        correcto &= Comprobar(markdownSinDatos.contains(QStringLiteral("0 / ?")) &&
                                  markdownSinDatos.contains(QStringLiteral("| Por ver | 0 / ? | — | — |")),
                              "Representar explícitamente progreso, puntuación y fecha desconocidos");
    }

    {
        Base::Configuracion configuracionUnicode(temporal.filePath(QStringLiteral("unicode.ini")));
        Anime::ListaAnime listaUnicode(configuracionUnicode);
        Anime::EntradaListaAnime cafe;
        cafe.titulo = QStringLiteral("Café");
        Anime::EntradaListaAnime duplicadoUnicode;
        duplicadoUnicode.titulo = QStringLiteral("Cafe\u0301");
        correcto &= Comprobar(listaUnicode.Agregar(cafe) && !listaUnicode.Agregar(duplicadoUnicode) &&
            listaUnicode.Entradas().size() == 1,
            "Evitar duplicados con diferencias de composición Unicode");
    }

    {
        Anime::ListaAnime lista(configuracion);
        correcto &= Comprobar(lista.Entradas().isEmpty(), "Iniciar con una lista personal vacía");

        Anime::EntradaListaAnime invalida;
        invalida.titulo = QStringLiteral("   ");
        correcto &= Comprobar(!lista.Agregar(invalida, &error) && !error.isEmpty(),
            "Rechazar títulos vacíos");

        invalida.titulo = QStringLiteral("Frieren");
        invalida.episodiosVistos = 5;
        invalida.episodiosTotales = 4;
        correcto &= Comprobar(!lista.Agregar(invalida, &error),
            "Rechazar un progreso superior al total conocido");

        invalida.episodiosVistos = 0;
        invalida.episodiosTotales = 0;
        invalida.estado = static_cast<Anime::EstadoListaAnime>(99);
        correcto &= Comprobar(!lista.Agregar(invalida, &error),
            "Rechazar estados fuera del catálogo");
        invalida.estado = Anime::EstadoListaAnime::PorVer;
        invalida.puntuacion = 11;
        correcto &= Comprobar(!lista.Agregar(invalida, &error),
            "Rechazar puntuaciones fuera del intervalo permitido");

        Anime::EntradaListaAnime frieren;
        frieren.titulo = QStringLiteral("  Frieren: Beyond Journey's End  ");
        frieren.estado = Anime::EstadoListaAnime::Viendo;
        frieren.episodiosVistos = 3;
        frieren.episodiosTotales = 28;
        correcto &= Comprobar(lista.Agregar(frieren, &error) && error.isEmpty(),
            "Añadir un anime con progreso inicial");
        correcto &= Comprobar(lista.Entradas().size() == 1 &&
            lista.Entradas().front().titulo == QStringLiteral("Frieren: Beyond Journey's End") &&
            !lista.Entradas().front().identificador.isEmpty() &&
            lista.Entradas().front().ultimaActualizacion.isValid(),
            "Normalizar el título y generar identidad y fecha de actualización");

        const QString identificadorFrieren = lista.Entradas().front().identificador;
        Anime::EntradaListaAnime duplicado;
        duplicado.titulo = QStringLiteral(" frieren: BEYOND JOURNEY'S END ");
        correcto &= Comprobar(!lista.Agregar(duplicado, &error) && lista.Entradas().size() == 1,
            "Evitar duplicados de título sin distinguir mayúsculas");

        Anime::EntradaListaAnime zeta;
        zeta.titulo = QStringLiteral("Zeta");
        zeta.estado = Anime::EstadoListaAnime::PorVer;
        zeta.episodiosVistos = 15;
        zeta.episodiosTotales = 0;
        zeta.puntuacion = -1;
        correcto &= Comprobar(lista.Agregar(zeta, &error) && lista.Entradas().size() == 2,
            "Añadir una segunda entrada sin puntuación");
        correcto &= Comprobar(lista.Entradas().front().titulo == QStringLiteral("Zeta") &&
            lista.Entradas().front().episodiosVistos == 15 &&
            lista.Entradas().front().episodiosTotales == 0,
            "Permitir progreso cuando el total de episodios es desconocido y situar las altas recientes al principio");

        auto actualizada = lista.Buscar(identificadorFrieren);
        correcto &= Comprobar(actualizada.has_value(), "Buscar una entrada por su identificador");
        if (actualizada)
        {
            actualizada->episodiosVistos = 4;
            actualizada->puntuacion = 9;
            actualizada->estado = Anime::EstadoListaAnime::Completado;
            correcto &= Comprobar(lista.Actualizar(*actualizada, &error) && error.isEmpty(),
                "Actualizar estado, progreso y puntuación");
        }

        auto progresoInvalido = lista.Buscar(identificadorFrieren);
        if (progresoInvalido)
        {
            progresoInvalido->episodiosVistos = 30;
            correcto &= Comprobar(!lista.Actualizar(*progresoInvalido, &error),
                "Rechazar actualizaciones con progreso fuera de rango");
        }

        auto tituloDuplicado = lista.Buscar(identificadorFrieren);
        const QString identificadorZeta = lista.Entradas().front().identificador;
        if (tituloDuplicado)
        {
            tituloDuplicado->titulo = QStringLiteral("Zeta");
            correcto &= Comprobar(!lista.Actualizar(*tituloDuplicado, &error),
                "Evitar que una edición duplique otro título de la lista");
        }

        correcto &= Comprobar(lista.Buscar(QStringLiteral("no-existe")) == std::nullopt,
            "Devolver ausencia para identificadores desconocidos");
        correcto &= Comprobar(!lista.Eliminar(QStringLiteral("no-existe"), &error),
            "Rechazar eliminaciones de entradas inexistentes");
        correcto &= Comprobar(configuracion.Sincronizar(&error),
            "Persistir las modificaciones de la lista personal");

        Anime::ListaAnime restaurada(configuracion);
        correcto &= Comprobar(restaurada.Entradas().size() == 2,
            "Restaurar las entradas desde la configuración");
        const auto frierenRestaurado = restaurada.Buscar(identificadorFrieren);
        correcto &= Comprobar(frierenRestaurado &&
            frierenRestaurado->estado == Anime::EstadoListaAnime::Completado &&
            frierenRestaurado->episodiosVistos == 4 &&
            frierenRestaurado->puntuacion == 9,
            "Conservar el estado, el progreso y la puntuación al reiniciar");
        correcto &= Comprobar(restaurada.Eliminar(identificadorZeta, &error) &&
            restaurada.Entradas().size() == 1,
            "Eliminar una entrada sin afectar a las demás");
    }

    {
        Base::Configuracion configuracionRestaurada(archivoConfiguracion);
        Anime::ListaAnime restaurada(configuracionRestaurada);
        correcto &= Comprobar(restaurada.Entradas().size() == 1,
            "Persistir también las eliminaciones");

        QVariantMap registroInvalido;
        registroInvalido.insert(QStringLiteral("id"), QString{});
        registroInvalido.insert(QStringLiteral("titulo"), QStringLiteral("Registro sin identidad"));
        registroInvalido.insert(QStringLiteral("estado"), 0);
        registroInvalido.insert(QStringLiteral("episodiosVistos"), 0);
        registroInvalido.insert(QStringLiteral("episodiosTotales"), 0);
        registroInvalido.insert(QStringLiteral("puntuacion"), -1);
        registroInvalido.insert(QStringLiteral("ultimaActualizacion"),
            QDateTime::currentDateTime().toString(Qt::ISODateWithMs));

        QVariantMap registroValido;
        registroValido.insert(QStringLiteral("id"), QStringLiteral("entrada-valida"));
        registroValido.insert(QStringLiteral("titulo"), QStringLiteral("K-On!"));
        registroValido.insert(QStringLiteral("estado"), 4);
        registroValido.insert(QStringLiteral("episodiosVistos"), 0);
        registroValido.insert(QStringLiteral("episodiosTotales"), 12);
        registroValido.insert(QStringLiteral("puntuacion"), -1);
        registroValido.insert(QStringLiteral("ultimaActualizacion"),
            QDateTime::currentDateTime().toString(Qt::ISODateWithMs));

        QVariantMap duplicadoTitulo = registroValido;
        duplicadoTitulo.insert(QStringLiteral("id"), QStringLiteral("entrada-titulo-duplicado"));
        QVariantMap duplicadoId = registroValido;
        duplicadoId.insert(QStringLiteral("titulo"), QStringLiteral("K-On! otra vez"));
        QVariantList registros{registroInvalido, registroValido, duplicadoTitulo, duplicadoId};
        configuracionRestaurada.Establecer(QStringLiteral("ListaAnime/Entradas"), registros);
        correcto &= Comprobar(configuracionRestaurada.Sincronizar(&error),
            "Preparar registros persistidos válidos e inválidos");
    }

    {
        Base::Configuracion configuracionFinal(archivoConfiguracion);
        Anime::ListaAnime restaurada(configuracionFinal);
        correcto &= Comprobar(restaurada.Entradas().size() == 1 &&
            restaurada.Entradas().front().titulo == QStringLiteral("K-On!"),
            "Ignorar entradas dañadas y títulos duplicados al cargar");
    }

    {
        Base::Configuracion configuracionAniList(temporal.filePath(QStringLiteral("sincronizacion-anilist.ini")));
        Anime::ListaAnime lista(configuracionAniList);

        Anime::EntradaListaAnime local;
        local.titulo = QStringLiteral("Mi anime solo local");
        correcto &= Comprobar(lista.Agregar(local, &error),
            "Preparar una entrada que no está vinculada a AniList");

        Anime::EntradaListaAnime cowboy;
        cowboy.titulo = QStringLiteral("Cowboy Bebop");
        cowboy.estado = Anime::EstadoListaAnime::PorVer;
        cowboy.episodiosTotales = 26;
        correcto &= Comprobar(lista.Agregar(cowboy, &error),
            "Preparar una entrada local que después se vinculará por título");
        const QString uuidCowboy = lista.Entradas().front().titulo == QStringLiteral("Cowboy Bebop")
            ? lista.Entradas().front().identificador : lista.Entradas().back().identificador;

        Anime::EntradaListaAnime cowboyRemoto;
        cowboyRemoto.identificadorAniList = 1;
        cowboyRemoto.identificadorEntradaAniList = 101;
        cowboyRemoto.titulo = QStringLiteral("Cowboy Bebop");
        cowboyRemoto.estado = Anime::EstadoListaAnime::Viendo;
        cowboyRemoto.episodiosVistos = 8;
        cowboyRemoto.episodiosTotales = 26;
        cowboyRemoto.puntuacion = 9;

        Anime::EntradaListaAnime frierenRemoto;
        frierenRemoto.identificadorAniList = 2;
        frierenRemoto.identificadorEntradaAniList = 202;
        frierenRemoto.titulo = QStringLiteral("Frieren: Beyond Journey's End");
        frierenRemoto.estado = Anime::EstadoListaAnime::Completado;
        frierenRemoto.episodiosVistos = 28;
        frierenRemoto.episodiosTotales = 28;
        frierenRemoto.puntuacion = 10;

        int agregadas = -1;
        int actualizadas = -1;
        int eliminadas = -1;
        correcto &= Comprobar(lista.SincronizarAniList(
            {cowboyRemoto, frierenRemoto}, &agregadas, &actualizadas, &eliminadas, &error),
            "Importar la instantánea inicial de AniList");
        correcto &= Comprobar(agregadas == 1 && actualizadas == 1 && eliminadas == 0 &&
            lista.Entradas().size() == 3,
            "Contabilizar nuevas entradas y vincular por título sin duplicar la entrada local");
        const auto cowboyImportado = lista.Buscar(uuidCowboy);
        correcto &= Comprobar(cowboyImportado &&
            cowboyImportado->identificadorAniList == 1 &&
            cowboyImportado->identificadorEntradaAniList == 101 &&
            cowboyImportado->episodiosVistos == 8 && cowboyImportado->puntuacion == 9,
            "Conservar el UUID local y asociar las dos identidades de AniList");
        correcto &= Comprobar(std::any_of(lista.Entradas().cbegin(), lista.Entradas().cend(),
            [](const Anime::EntradaListaAnime& entrada)
            {
                return entrada.titulo == QStringLiteral("Mi anime solo local") &&
                    entrada.identificadorAniList == 0;
            }), "Mantener intactas las entradas exclusivamente locales");

        auto cowboyActualizado = cowboyRemoto;
        cowboyActualizado.episodiosVistos = 26;
        cowboyActualizado.estado = Anime::EstadoListaAnime::Completado;
        cowboyActualizado.puntuacion = 10;
        correcto &= Comprobar(lista.SincronizarAniList(
            {cowboyActualizado}, &agregadas, &actualizadas, &eliminadas, &error),
            "Actualizar una entrada vinculada y retirar elementos borrados en AniList");
        correcto &= Comprobar(agregadas == 0 && actualizadas == 1 && eliminadas == 1 &&
            lista.Entradas().size() == 2,
            "Actualizar la entrada remota y retirar solo la que ya no existe en AniList");
        const auto cowboyFinal = lista.Buscar(uuidCowboy);
        correcto &= Comprobar(cowboyFinal &&
            cowboyFinal->estado == Anime::EstadoListaAnime::Completado &&
            cowboyFinal->episodiosVistos == 26 && cowboyFinal->puntuacion == 10,
            "Aplicar estado, progreso y puntuación desde AniList");
        correcto &= Comprobar(std::any_of(lista.Entradas().cbegin(), lista.Entradas().cend(),
            [](const Anime::EntradaListaAnime& entrada)
            {
                return entrada.titulo == QStringLiteral("Mi anime solo local") &&
                    entrada.identificadorAniList == 0;
            }), "No eliminar una entrada local al depurar las ausentes del origen remoto");

        Anime::EntradaListaAnime repetida = cowboyActualizado;
        repetida.identificadorEntradaAniList = 303;
        QVector<Anime::EntradaListaAnime> duplicadas{cowboyActualizado, repetida};
        const qsizetype cantidadAntes = lista.Entradas().size();
        correcto &= Comprobar(!lista.SincronizarAniList(
            duplicadas, &agregadas, &actualizadas, &eliminadas, &error) &&
            lista.Entradas().size() == cantidadAntes && !error.isEmpty(),
            "Rechazar IDs de anime duplicados sin modificar la lista");

        Anime::EntradaListaAnime conflicto;
        conflicto.identificadorAniList = 99;
        conflicto.identificadorEntradaAniList = 999;
        conflicto.titulo = QStringLiteral("Cowboy Bebop");
        conflicto.estado = Anime::EstadoListaAnime::Viendo;
        conflicto.episodiosTotales = 26;
        correcto &= Comprobar(!lista.SincronizarAniList(
            {conflicto}, &agregadas, &actualizadas, &eliminadas, &error) &&
            lista.Entradas().size() == cantidadAntes,
            "Rechazar un título vinculado a otra identidad remota sin aplicar cambios parciales");

        Anime::ListaAnime restaurada(configuracionAniList);
        const auto cowboyPersistido = restaurada.Buscar(uuidCowboy);
        correcto &= Comprobar(cowboyPersistido &&
            cowboyPersistido->identificadorAniList == 1 &&
            cowboyPersistido->identificadorEntradaAniList == 101 &&
            restaurada.Entradas().size() == 2,
            "Persistir las identidades AniList y el UUID local tras reiniciar");

        correcto &= Comprobar(restaurada.SincronizarAniList(
            {}, &agregadas, &actualizadas, &eliminadas, &error) &&
            agregadas == 0 && actualizadas == 0 && eliminadas == 1 &&
            restaurada.Entradas().size() == 1 &&
            restaurada.Entradas().front().titulo == QStringLiteral("Mi anime solo local"),
            "Una lista remota vacía retira solo los vínculos AniList y conserva la lista local");
    }

    return correcto ? 0 : 1;
}
