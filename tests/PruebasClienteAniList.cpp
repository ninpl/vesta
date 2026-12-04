#include <cstdio>

#include <algorithm>

#include <QCoreApplication>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QUrlQuery>

#include "Anime/ClienteAniList.h"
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
        return 1;

    Base::Configuracion configuracion(temporal.filePath(QStringLiteral("configuracion.ini")));
    Anime::ClienteAniList cliente(configuracion);
    bool correcto = true;

    const QUrl url = Anime::ClienteAniList::UrlAutorizacion(QStringLiteral("16123"));
    const QUrlQuery consulta(url);
    correcto &= Comprobar(url.isValid() && url.host() == QStringLiteral("anilist.co") &&
        url.path() == QStringLiteral("/api/v2/oauth/authorize") &&
        consulta.queryItemValue(QStringLiteral("client_id")) == QStringLiteral("16123") &&
        consulta.queryItemValue(QStringLiteral("response_type")) == QStringLiteral("token"),
        "Crear la URL OAuth con el identificador de Vesta");
    correcto &= Comprobar(
        Anime::ClienteAniList::UrlAutorizacion(QStringLiteral("abc")).isEmpty(),
        "No generar una URL OAuth con un identificador no numérico");

    const QString token = QStringLiteral("eyJhbGciOiJIUzI1NiJ9.payload.signature");
    const QString urlRetorno = QStringLiteral(
        "https://anilist.co/api/v2/oauth/pin#access_token=eyJhbGciOiJIUzI1NiJ9.payload.signature"
        "&token_type=Bearer&expires_in=31536000");
    correcto &= Comprobar(Anime::ClienteAniList::ExtraerToken(token) == token,
        "Aceptar un token pegado directamente");
    correcto &= Comprobar(Anime::ClienteAniList::ExtraerToken(urlRetorno) == token,
        "Extraer el token desde la URL de retorno OAuth");
    correcto &= Comprobar(
        Anime::ClienteAniList::ExtraerToken(QStringLiteral("https://anilist.co/api/v2/oauth/pin")).isEmpty(),
        "Rechazar una URL de retorno que no contiene token");

    QString error;
    correcto &= Comprobar(!cliente.EstablecerIdentificadorAplicacion(QStringLiteral("abc"), &error) &&
        !error.isEmpty(), "Rechazar un identificador de aplicación incorrecto");
    correcto &= Comprobar(cliente.EstablecerIdentificadorAplicacion(QStringLiteral("16123"), &error) &&
        error.isEmpty() && cliente.IdentificadorAplicacion() == QStringLiteral("16123"),
        "Guardar el identificador de la aplicación");
    correcto &= Comprobar(!cliente.EstaAutenticado() && cliente.Usuario().isEmpty(),
        "No declarar una sesión antes de validar el token");

    Anime::EntradaListaAnime entradaEscritura;
    entradaEscritura.identificador = QStringLiteral("local-1");
    entradaEscritura.identificadorAniList = 1;
    entradaEscritura.identificadorEntradaAniList = 101;
    entradaEscritura.titulo = QStringLiteral("Cowboy Bebop");
    entradaEscritura.estado = Anime::EstadoListaAnime::Viendo;
    entradaEscritura.episodiosVistos = 8;
    entradaEscritura.episodiosTotales = 26;
    entradaEscritura.puntuacion = 9;
    QJsonObject variablesEntrada;
    correcto &= Comprobar(Anime::ClienteAniList::PrepararDatosEntrada(
        entradaEscritura, variablesEntrada, &error) &&
        variablesEntrada.value(QStringLiteral("id")).toInt() == 101 &&
        variablesEntrada.value(QStringLiteral("mediaId")).toInt() == 1 &&
        variablesEntrada.value(QStringLiteral("status")).toString() == QStringLiteral("CURRENT") &&
        variablesEntrada.value(QStringLiteral("scoreRaw")).toInt() == 90 &&
        variablesEntrada.value(QStringLiteral("progress")).toInt() == 8,
        "Preparar una actualización remota con ID, estado, progreso y puntuación en escala 100");

    entradaEscritura.estado = Anime::EstadoListaAnime::Completado;
    entradaEscritura.puntuacion = -1;
    entradaEscritura.identificadorEntradaAniList = 0;
    correcto &= Comprobar(Anime::ClienteAniList::PrepararDatosEntrada(
        entradaEscritura, variablesEntrada, &error) &&
        !variablesEntrada.contains(QStringLiteral("id")) &&
        variablesEntrada.value(QStringLiteral("status")).toString() == QStringLiteral("COMPLETED") &&
        variablesEntrada.value(QStringLiteral("scoreRaw")).toInt() == 0,
        "Preparar una alta remota sin ID previo y limpiar una puntuación no establecida");

    entradaEscritura.identificadorAniList = 0;
    correcto &= Comprobar(!Anime::ClienteAniList::PrepararDatosEntrada(
        entradaEscritura, variablesEntrada, &error) && !error.isEmpty(),
        "Impedir la escritura si la entrada aún no tiene un anime vinculado en AniList");

    const QByteArray entradaGuardada = R"json({
        "data": {"SaveMediaListEntry": {"id": 505}}
    })json";
    int identificadorGuardado = 0;
    correcto &= Comprobar(Anime::ClienteAniList::AnalizarEntradaGuardada(
        entradaGuardada, identificadorGuardado, &error) &&
        identificadorGuardado == 505,
        "Leer el identificador de entrada devuelto al guardar en AniList");

    const QByteArray entradaEliminada = R"json({
        "data": {"DeleteMediaListEntry": {"deleted": true}}
    })json";
    correcto &= Comprobar(Anime::ClienteAniList::AnalizarEntradaEliminada(
        entradaEliminada, &error),
        "Confirmar una eliminación remota");

    const QByteArray eliminacionNoConfirmada = R"json({
        "data": {"DeleteMediaListEntry": {"deleted": false}}
    })json";
    correcto &= Comprobar(!Anime::ClienteAniList::AnalizarEntradaEliminada(
        eliminacionNoConfirmada, &error) && !error.isEmpty(),
        "No declarar eliminada una entrada si AniList no lo confirma");

    bool recibioResultado = false;
    bool resultadoCorrecto = true;
    QObject::connect(&cliente, &Anime::ClienteAniList::AutorizacionTerminada,
        [&recibioResultado, &resultadoCorrecto](const bool autenticado, const QString&)
        {
            recibioResultado = true;
            resultadoCorrecto = autenticado;
        });
    cliente.Autorizar({});
    correcto &= Comprobar(recibioResultado && !resultadoCorrecto,
        "Rechazar tokens vacíos sin iniciar una petición de red");

    correcto &= Comprobar(cliente.Desconectar(&error) && !cliente.EstaAutenticado(),
        "Eliminar la sesión local de AniList");

    const QByteArray respuestaLista = R"json({
        "data": {
            "MediaListCollection": {
                "hasNextChunk": true,
                "lists": [
                    {
                        "entries": [
                            {
                                "id": 101,
                                "status": "CURRENT",
                                "score": 9,
                                "progress": 8,
                                "media": {
                                    "id": 1,
                                    "episodes": 26,
                                    "title": {"english": "Cowboy Bebop", "romaji": "Cowboy Bebop", "native": "カウボーイビバップ"}
                                }
                            }
                        ]
                    },
                    {
                        "entries": [
                            {
                                "id": 101,
                                "status": "CURRENT",
                                "score": 9,
                                "progress": 8,
                                "media": {
                                    "id": 1,
                                    "episodes": 26,
                                    "title": {"english": "Cowboy Bebop", "romaji": "Cowboy Bebop", "native": "カウボーイビバップ"}
                                }
                            },
                            {
                                "id": 202,
                                "status": "COMPLETED",
                                "score": 0,
                                "progress": 12,
                                "media": {
                                    "id": 2,
                                    "episodes": 12,
                                    "title": {"english": "", "romaji": "K-On!", "native": "けいおん!"}
                                }
                            }
                        ]
                    }
                ]
            }
        }
    })json";
    QVector<Anime::EntradaListaAnime> entradas;
    bool haySiguiente = false;
    correcto &= Comprobar(Anime::ClienteAniList::AnalizarLista(
        respuestaLista, entradas, haySiguiente, &error) &&
        haySiguiente && entradas.size() == 2,
        "Leer la colección paginada y deduplicar una entrada repetida en listas personalizadas");
    if (entradas.size() == 2)
    {
        const auto cowboy = std::find_if(entradas.cbegin(), entradas.cend(),
            [](const Anime::EntradaListaAnime& entrada) { return entrada.identificadorAniList == 1; });
        const auto kon = std::find_if(entradas.cbegin(), entradas.cend(),
            [](const Anime::EntradaListaAnime& entrada) { return entrada.identificadorAniList == 2; });
        correcto &= Comprobar(cowboy != entradas.cend() &&
            cowboy->identificadorEntradaAniList == 101 &&
            cowboy->estado == Anime::EstadoListaAnime::Viendo &&
            cowboy->puntuacion == 9 && cowboy->episodiosVistos == 8,
            "Mapear los IDs, estado, progreso y puntuación del registro AniList");
        correcto &= Comprobar(kon != entradas.cend() &&
            kon->titulo == QStringLiteral("K-On!") &&
            kon->estado == Anime::EstadoListaAnime::Completado &&
            kon->puntuacion == -1,
            "Usar el título romaji alternativo y representar una puntuación cero como no puntuada");
    }

    const QByteArray listaVacia = R"json({
        "data": {"MediaListCollection": {"hasNextChunk": false, "lists": []}}
    })json";
    correcto &= Comprobar(Anime::ClienteAniList::AnalizarLista(
        listaVacia, entradas, haySiguiente, &error) &&
        !haySiguiente && entradas.isEmpty(),
        "Aceptar una colección vacía como una respuesta completa");

    const QByteArray errorGraphQl = R"json({
        "data": null, "errors": [{"message": "Token expired"}]
    })json";
    correcto &= Comprobar(!Anime::ClienteAniList::AnalizarLista(
        errorGraphQl, entradas, haySiguiente, &error) &&
        !error.isEmpty() && entradas.isEmpty(),
        "Rechazar errores GraphQL aunque el servidor entregue JSON válido");

    const QByteArray estadoDesconocido = R"json({
        "data": {
            "MediaListCollection": {
                "hasNextChunk": false,
                "lists": [{"entries": [{
                    "id": 1, "status": "UNKNOWN", "score": 0, "progress": 0,
                    "media": {"id": 1, "episodes": 0, "title": {"romaji": "Anime"}}
                }]}]
            }
        }
    })json";
    correcto &= Comprobar(!Anime::ClienteAniList::AnalizarLista(
        estadoDesconocido, entradas, haySiguiente, &error) && !error.isEmpty(),
        "Rechazar estados remotos que Vesta no sabe representar");

    recibioResultado = false;
    QObject::connect(&cliente, &Anime::ClienteAniList::ListaDescargada,
        [&recibioResultado, &resultadoCorrecto](const bool correcta,
            const QVector<Anime::EntradaListaAnime>&, const QString&)
        {
            recibioResultado = true;
            resultadoCorrecto = correcta;
        });
    cliente.DescargarLista();
    correcto &= Comprobar(recibioResultado && !resultadoCorrecto,
        "No iniciar la descarga de la lista cuando no hay una cuenta validada");

    return correcto ? 0 : 1;
}
