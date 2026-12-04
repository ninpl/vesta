#include <cstdio>

#include <QCoreApplication>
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
    return correcto ? 0 : 1;
}
