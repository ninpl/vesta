#include <cstdio>

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QTemporaryDir>
#include <QVariantList>
#include <QVariantMap>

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
        QString error;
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

    return correcto ? 0 : 1;
}
