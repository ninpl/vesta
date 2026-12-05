#include "Anime/ClienteAniList.h"

#include <QByteArray>
#include <QDateTime>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QJsonValue>
#include <QList>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QStringList>
#include <QTimer>
#include <QUrlQuery>
#include <QVariant>

#include <limits>
#include <utility>

#include "Base/Configuracion.h"

namespace
{
    constexpr auto ClaveIdentificadorAplicacion = "Cuentas/AniList/IdentificadorAplicacion";
    constexpr auto ClaveToken = "Cuentas/AniList/Token";
    constexpr auto ClaveIdUsuario = "Cuentas/AniList/IdUsuario";
    constexpr auto ClaveUsuario = "Cuentas/AniList/Usuario";
    constexpr int ResultadosPorPaginaAniList = 20;
    constexpr int EntradasPorTrozoAniList = 500;
    constexpr int EsperaEntreTrozosAniListMs = 2100;
    constexpr int MaximoTrozosAniList = 32;
    constexpr int MaximoEntradasAniList = 11000;

    bool LeerEnteroJson(const QJsonValue& valor, int& resultado, const bool permitirNulo = false)
    {
        if (permitirNulo && (valor.isNull() || valor.isUndefined()))
        {
            resultado = 0;
            return true;
        }
        if (!valor.isDouble())
            return false;

        const double numero = valor.toDouble();
        if (numero < std::numeric_limits<int>::min() ||
            numero > std::numeric_limits<int>::max() ||
            numero != static_cast<int>(numero))
            return false;

        resultado = static_cast<int>(numero);
        return true;
    }

    bool MismasDatosAniList(const Anime::EntradaListaAnime& izquierda,
        const Anime::EntradaListaAnime& derecha)
    {
        return izquierda.identificadorAniList == derecha.identificadorAniList &&
            izquierda.identificadorEntradaAniList == derecha.identificadorEntradaAniList &&
            izquierda.titulo == derecha.titulo &&
            izquierda.estado == derecha.estado &&
            izquierda.episodiosVistos == derecha.episodiosVistos &&
            izquierda.episodiosTotales == derecha.episodiosTotales &&
            izquierda.puntuacion == derecha.puntuacion;
    }

    bool ConvertirEstadoAniList(const QString& estado, Anime::EstadoListaAnime& resultado)
    {
        if (estado == QStringLiteral("CURRENT") || estado == QStringLiteral("REPEATING"))
            resultado = Anime::EstadoListaAnime::Viendo;
        else if (estado == QStringLiteral("COMPLETED"))
            resultado = Anime::EstadoListaAnime::Completado;
        else if (estado == QStringLiteral("PAUSED"))
            resultado = Anime::EstadoListaAnime::EnEspera;
        else if (estado == QStringLiteral("DROPPED"))
            resultado = Anime::EstadoListaAnime::Abandonado;
        else if (estado == QStringLiteral("PLANNING"))
            resultado = Anime::EstadoListaAnime::PorVer;
        else
            return false;
        return true;
    }

    bool AnalizarRespuestaGraphQL(
        const QByteArray& respuesta, QJsonObject& datos, QString* error)
    {
        QJsonParseError errorJson;
        const QJsonDocument documento = QJsonDocument::fromJson(respuesta, &errorJson);
        if (errorJson.error != QJsonParseError::NoError || !documento.isObject())
        {
            if (error)
                *error = QStringLiteral("AniList devolvió una respuesta JSON no válida.");
            return false;
        }

        const QJsonObject objeto = documento.object();
        const QJsonArray errores = objeto.value(QStringLiteral("errors")).toArray();
        if (!errores.isEmpty())
        {
            const QString detalle = errores.first().toObject()
                .value(QStringLiteral("message")).toString();
            if (error)
                *error = detalle.isEmpty()
                    ? QStringLiteral("AniList rechazó la operación solicitada.")
                    : QStringLiteral("AniList rechazó la operación: %1").arg(detalle);
            return false;
        }

        const QJsonValue valorDatos = objeto.value(QStringLiteral("data"));
        if (!valorDatos.isObject())
        {
            if (error)
                *error = QStringLiteral("AniList no devolvió los datos de la operación.");
            return false;
        }

        datos = valorDatos.toObject();
        if (error)
            error->clear();
        return true;
    }

    bool GuardarValor(
        Base::Configuracion& configuracion,
        const QString& clave,
        const QVariant& valor,
        QString* error)
    {
        const bool existia = configuracion.Contiene(clave);
        const QVariant anterior = configuracion.Obtener(clave);
        configuracion.Establecer(clave, valor);

        QString errorGuardado;
        if (configuracion.Sincronizar(&errorGuardado))
        {
            if (error)
                error->clear();
            return true;
        }

        if (existia)
            configuracion.Establecer(clave, anterior);
        else
            configuracion.Eliminar(clave);

        QString errorRestauracion;
        (void)configuracion.Sincronizar(&errorRestauracion);
        if (error)
            *error = errorGuardado;
        return false;
    }
}

namespace Anime
{
    ClienteAniList::ClienteAniList(Base::Configuracion& configuracion, QObject* padre)
        : QObject(padre), configuracion_(configuracion)
    {
    }

    QString ClienteAniList::IdentificadorAplicacion() const
    {
        return configuracion_.Obtener(
            QString::fromLatin1(ClaveIdentificadorAplicacion)).toString();
    }

    QString ClienteAniList::Usuario() const
    {
        return configuracion_.Obtener(QString::fromLatin1(ClaveUsuario)).toString();
    }

    bool ClienteAniList::EstaAutenticado() const
    {
        return !Token().isEmpty() && !Usuario().isEmpty();
    }

    bool ClienteAniList::EstablecerIdentificadorAplicacion(
        const QString& identificador, QString* error)
    {
        const QString valor = identificador.trimmed();
        if (!valor.isEmpty())
        {
            bool correcto = false;
            const qulonglong numero = valor.toULongLong(&correcto);
            if (!correcto || numero == 0)
            {
                if (error)
                    *error = QStringLiteral("El identificador de AniList debe ser un número entero positivo.");
                return false;
            }
        }

        return GuardarValor(
            configuracion_,
            QString::fromLatin1(ClaveIdentificadorAplicacion),
            valor,
            error);
    }

    void ClienteAniList::Autorizar(const QString& tokenOUrl)
    {
        const QString token = ExtraerToken(tokenOUrl);
        if (token.isEmpty())
        {
            emit AutorizacionTerminada(
                false, QStringLiteral("No se encontró un token de acceso de AniList."));
            return;
        }

        if (_sincronizandoLista || solicitud_)
        {
            emit AutorizacionTerminada(
                false, QStringLiteral("Hay otra operación de AniList en curso."));
            return;
        }

        QNetworkRequest peticion(QUrl(QStringLiteral("https://graphql.anilist.co")));
        peticion.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
        peticion.setRawHeader("Accept", "application/json");
        peticion.setRawHeader("Authorization", QByteArrayLiteral("Bearer ") + token.toUtf8());

        const QJsonObject datos{
            {QStringLiteral("query"), QStringLiteral("query { Viewer { id name } }")}
        };
        solicitud_ = red_.post(
            peticion, QJsonDocument(datos).toJson(QJsonDocument::Compact));

        connect(solicitud_, &QNetworkReply::finished, this, [this, token]()
        {
            QNetworkReply* respuesta = solicitud_;
            solicitud_ = nullptr;
            if (!respuesta)
                return;

            const int codigoHttp = respuesta->attribute(
                QNetworkRequest::HttpStatusCodeAttribute).toInt();
            const auto errorRed = respuesta->error();
            const QString detalleRed = respuesta->errorString();
            const int segundosReintento = respuesta->rawHeader("Retry-After").toInt();
            const QByteArray contenido = respuesta->readAll();
            respuesta->deleteLater();

            if (errorRed != QNetworkReply::NoError)
            {
                const QString mensaje = codigoHttp == 401
                    ? QStringLiteral("AniList rechazó el token. Autoriza Vesta de nuevo.")
                    : codigoHttp == 429
                        ? QStringLiteral("AniList ha limitado las peticiones. Vuelve a intentarlo en %1 s.")
                            .arg(segundosReintento > 0 ? segundosReintento : 60)
                        : QStringLiteral("No se pudo validar la cuenta de AniList: %1").arg(detalleRed);
                emit AutorizacionTerminada(false, mensaje);
                return;
            }

            QJsonParseError errorJson;
            const QJsonDocument documento = QJsonDocument::fromJson(contenido, &errorJson);
            if (errorJson.error != QJsonParseError::NoError || !documento.isObject())
            {
                emit AutorizacionTerminada(
                    false, QStringLiteral("AniList devolvió una respuesta JSON no válida."));
                return;
            }

            const QJsonObject objeto = documento.object();
            const QJsonArray errores = objeto.value(QStringLiteral("errors")).toArray();
            if (!errores.isEmpty())
            {
                const QString detalle = errores.first().toObject()
                    .value(QStringLiteral("message")).toString();
                emit AutorizacionTerminada(
                    false,
                    detalle.isEmpty()
                        ? QStringLiteral("AniList no pudo autenticar la cuenta.")
                        : QStringLiteral("AniList no pudo autenticar la cuenta: %1").arg(detalle));
                return;
            }

            const QJsonObject visor = objeto.value(QStringLiteral("data")).toObject()
                .value(QStringLiteral("Viewer")).toObject();
            const int idUsuario = visor.value(QStringLiteral("id")).toInt();
            const QString usuario = visor.value(QStringLiteral("name")).toString().trimmed();
            if (idUsuario <= 0 || usuario.isEmpty())
            {
                emit AutorizacionTerminada(
                    false, QStringLiteral("La respuesta de AniList no contiene un usuario válido."));
                return;
            }

            QString error;
            if (!GuardarCuenta(token, QString::number(idUsuario), usuario, &error))
            {
                emit AutorizacionTerminada(false, error);
                return;
            }

            emit CuentaCambiada();
            emit AutorizacionTerminada(true, {});
        });
    }

    bool ClienteAniList::PrepararDatosEntrada(
        const EntradaListaAnime& entrada, QJsonObject& variables, QString* error)
    {
        variables = {};
        if (error)
            error->clear();

        if (entrada.identificador.trimmed().isEmpty() ||
            entrada.identificadorAniList <= 0 ||
            entrada.identificadorEntradaAniList < 0 ||
            entrada.episodiosVistos < 0 || entrada.episodiosTotales < 0 ||
            (entrada.episodiosTotales > 0 && entrada.episodiosVistos > entrada.episodiosTotales) ||
            entrada.puntuacion < -1 || entrada.puntuacion > 10)
        {
            if (error)
                *error = QStringLiteral("La entrada no contiene datos válidos para sincronizar con AniList.");
            return false;
        }

        QString estado;
        switch (entrada.estado)
        {
        case EstadoListaAnime::Viendo: estado = QStringLiteral("CURRENT"); break;
        case EstadoListaAnime::Completado: estado = QStringLiteral("COMPLETED"); break;
        case EstadoListaAnime::EnEspera: estado = QStringLiteral("PAUSED"); break;
        case EstadoListaAnime::Abandonado: estado = QStringLiteral("DROPPED"); break;
        case EstadoListaAnime::PorVer: estado = QStringLiteral("PLANNING"); break;
        default:
            if (error)
                *error = QStringLiteral("El estado de la entrada no es compatible con AniList.");
            return false;
        }

        variables.insert(QStringLiteral("mediaId"), entrada.identificadorAniList);
        variables.insert(QStringLiteral("status"), estado);
        variables.insert(QStringLiteral("scoreRaw"),
            entrada.puntuacion < 0 ? 0 : entrada.puntuacion * 10);
        variables.insert(QStringLiteral("progress"), entrada.episodiosVistos);
        if (entrada.identificadorEntradaAniList > 0)
            variables.insert(QStringLiteral("id"), entrada.identificadorEntradaAniList);
        return true;
    }

    bool ClienteAniList::AnalizarEntradaGuardada(
        const QByteArray& respuesta, int& identificadorEntrada, QString* error)
    {
        identificadorEntrada = 0;
        QJsonObject datos;
        if (!AnalizarRespuestaGraphQL(respuesta, datos, error))
            return false;

        const QJsonValue valorId = datos.value(QStringLiteral("SaveMediaListEntry"))
            .toObject().value(QStringLiteral("id"));
        if (!LeerEnteroJson(valorId, identificadorEntrada) || identificadorEntrada <= 0)
        {
            if (error)
                *error = QStringLiteral("AniList no devolvió un identificador de entrada válido.");
            return false;
        }
        return true;
    }

    bool ClienteAniList::AnalizarEntradaEliminada(
        const QByteArray& respuesta, QString* error)
    {
        QJsonObject datos;
        if (!AnalizarRespuestaGraphQL(respuesta, datos, error))
            return false;

        const QJsonValue valorEliminada = datos.value(QStringLiteral("DeleteMediaListEntry"))
            .toObject().value(QStringLiteral("deleted"));
        if (!valorEliminada.isBool() || !valorEliminada.toBool())
        {
            if (error)
                *error = QStringLiteral("AniList no confirmó la eliminación de la entrada.");
            return false;
        }
        return true;
    }

    void ClienteAniList::GuardarEntrada(const EntradaListaAnime& entrada)
    {
        const QString identificadorLocal = entrada.identificador;
        if (!EstaAutenticado())
        {
            emit EntradaGuardada(identificadorLocal, false, 0,
                QStringLiteral("Conecta una cuenta de AniList antes de guardar cambios."));
            return;
        }

        QJsonObject variables;
        QString error;
        if (!PrepararDatosEntrada(entrada, variables, &error))
        {
            emit EntradaGuardada(identificadorLocal, false, 0, error);
            return;
        }
        if (_sincronizandoLista || solicitud_)
        {
            emit EntradaGuardada(identificadorLocal, false, 0,
                QStringLiteral("Ya hay una operación de AniList en curso."));
            return;
        }

        static const QString consulta = QString::fromUtf8(R"graphql(
            mutation ($id: Int, $mediaId: Int!, $status: MediaListStatus, $scoreRaw: Int, $progress: Int) {
              SaveMediaListEntry(
                id: $id,
                mediaId: $mediaId,
                status: $status,
                scoreRaw: $scoreRaw,
                progress: $progress
              ) {
                id
              }
            }
        )graphql");

        const QJsonObject datos{
            {QStringLiteral("query"), consulta},
            {QStringLiteral("variables"), variables}
        };
        QNetworkRequest peticion(QUrl(QStringLiteral("https://graphql.anilist.co")));
        peticion.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
        peticion.setRawHeader("Accept", "application/json");
        peticion.setRawHeader("Authorization", QByteArrayLiteral("Bearer ") + Token().toUtf8());
        solicitud_ = red_.post(
            peticion, QJsonDocument(datos).toJson(QJsonDocument::Compact));

        connect(solicitud_, &QNetworkReply::finished, this, [this, identificadorLocal, idActual = entrada.identificadorEntradaAniList]()
        {
            QNetworkReply* respuesta = solicitud_;
            solicitud_ = nullptr;
            if (!respuesta)
                return;

            const int codigoHttp = respuesta->attribute(
                QNetworkRequest::HttpStatusCodeAttribute).toInt();
            const auto errorRed = respuesta->error();
            const QString detalleRed = respuesta->errorString();
            const int segundosReintento = respuesta->rawHeader("Retry-After").toInt();
            const QByteArray contenido = respuesta->readAll();
            respuesta->deleteLater();

            if (errorRed != QNetworkReply::NoError)
            {
                const QString mensaje = codigoHttp == 401
                    ? QStringLiteral("AniList rechazó la sesión. Vuelve a autorizar Vesta.")
                    : codigoHttp == 429
                        ? QStringLiteral("AniList ha limitado las peticiones. Vuelve a intentarlo en %1 s.")
                            .arg(segundosReintento > 0 ? segundosReintento : 60)
                        : QStringLiteral("No se pudo guardar la entrada en AniList: %1").arg(detalleRed);
                emit EntradaGuardada(identificadorLocal, false, 0, mensaje);
                return;
            }

            int identificadorEntrada = 0;
            QString error;
            if (!AnalizarEntradaGuardada(contenido, identificadorEntrada, &error))
            {
                emit EntradaGuardada(identificadorLocal, false, 0, error);
                return;
            }
            if (idActual > 0 && identificadorEntrada != idActual)
            {
                emit EntradaGuardada(identificadorLocal, false, 0,
                    QStringLiteral("AniList devolvió una identidad distinta a la entrada actual."));
                return;
            }

            emit EntradaGuardada(identificadorLocal, true, identificadorEntrada, {});
        });
    }

    void ClienteAniList::EliminarEntrada(const EntradaListaAnime& entrada)
    {
        const QString identificadorLocal = entrada.identificador;
        if (!EstaAutenticado())
        {
            emit EntradaEliminada(identificadorLocal, false,
                QStringLiteral("Conecta una cuenta de AniList antes de eliminar entradas remotas."));
            return;
        }
        if (entrada.identificadorEntradaAniList <= 0)
        {
            emit EntradaEliminada(identificadorLocal, false,
                QStringLiteral("La entrada no está vinculada a un registro de AniList."));
            return;
        }
        if (_sincronizandoLista || solicitud_)
        {
            emit EntradaEliminada(identificadorLocal, false,
                QStringLiteral("Ya hay una operación de AniList en curso."));
            return;
        }

        static const QString consulta = QString::fromUtf8(R"graphql(
            mutation ($id: Int!) {
              DeleteMediaListEntry(id: $id) {
                deleted
              }
            }
        )graphql");
        const QJsonObject datos{
            {QStringLiteral("query"), consulta},
            {QStringLiteral("variables"), QJsonObject{
                {QStringLiteral("id"), entrada.identificadorEntradaAniList}
            }}
        };

        QNetworkRequest peticion(QUrl(QStringLiteral("https://graphql.anilist.co")));
        peticion.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
        peticion.setRawHeader("Accept", "application/json");
        peticion.setRawHeader("Authorization", QByteArrayLiteral("Bearer ") + Token().toUtf8());
        solicitud_ = red_.post(
            peticion, QJsonDocument(datos).toJson(QJsonDocument::Compact));

        connect(solicitud_, &QNetworkReply::finished, this, [this, identificadorLocal]()
        {
            QNetworkReply* respuesta = solicitud_;
            solicitud_ = nullptr;
            if (!respuesta)
                return;

            const int codigoHttp = respuesta->attribute(
                QNetworkRequest::HttpStatusCodeAttribute).toInt();
            const auto errorRed = respuesta->error();
            const QString detalleRed = respuesta->errorString();
            const int segundosReintento = respuesta->rawHeader("Retry-After").toInt();
            const QByteArray contenido = respuesta->readAll();
            respuesta->deleteLater();

            if (errorRed != QNetworkReply::NoError)
            {
                const QString mensaje = codigoHttp == 401
                    ? QStringLiteral("AniList rechazó la sesión. Vuelve a autorizar Vesta.")
                    : codigoHttp == 429
                        ? QStringLiteral("AniList ha limitado las peticiones. Vuelve a intentarlo en %1 s.")
                            .arg(segundosReintento > 0 ? segundosReintento : 60)
                        : QStringLiteral("No se pudo eliminar la entrada de AniList: %1").arg(detalleRed);
                emit EntradaEliminada(identificadorLocal, false, mensaje);
                return;
            }

            QString error;
            if (!AnalizarEntradaEliminada(contenido, &error))
            {
                emit EntradaEliminada(identificadorLocal, false, error);
                return;
            }
            emit EntradaEliminada(identificadorLocal, true, {});
        });
    }

    void ClienteAniList::BuscarAnime(const QString& consulta)
    {
        const QString texto = consulta.trimmed();
        if (texto.isEmpty())
        {
            emit BusquedaTerminada(
                false, texto, {}, QStringLiteral("Escribe un título para buscar en AniList."));
            return;
        }
        if (_sincronizandoLista || solicitud_)
        {
            emit BusquedaTerminada(
                false, texto, {}, QStringLiteral("Ya hay otra operación de AniList en curso."));
            return;
        }

        static const QString consultaGraphQl = QString::fromUtf8(R"graphql(
            query ($search: String!, $page: Int!, $perPage: Int!) {
              Page(page: $page, perPage: $perPage) {
                media(search: $search, type: ANIME, sort: [SEARCH_MATCH]) {
                  id
                  title {
                    english
                    userPreferred
                    romaji
                    native
                  }
                  format
                  status
                  season
                  seasonYear
                  episodes
                  weightedScore
                }
              }
            }
        )graphql");

        const QJsonObject datos{
            {QStringLiteral("query"), consultaGraphQl},
            {QStringLiteral("variables"), QJsonObject{
                {QStringLiteral("search"), texto},
                {QStringLiteral("page"), 1},
                {QStringLiteral("perPage"), ResultadosPorPaginaAniList}
            }}
        };
        QNetworkRequest peticion(QUrl(QStringLiteral("https://graphql.anilist.co")));
        peticion.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
        peticion.setRawHeader("Accept", "application/json");

        solicitud_ = red_.post(
            peticion, QJsonDocument(datos).toJson(QJsonDocument::Compact));
        connect(solicitud_, &QNetworkReply::finished, this, [this, texto]()
        {
            QNetworkReply* respuesta = solicitud_;
            solicitud_ = nullptr;
            if (!respuesta)
                return;

            const int codigoHttp = respuesta->attribute(
                QNetworkRequest::HttpStatusCodeAttribute).toInt();
            const auto errorRed = respuesta->error();
            const QString detalleRed = respuesta->errorString();
            const int segundosReintento = respuesta->rawHeader("Retry-After").toInt();
            const QByteArray contenido = respuesta->readAll();
            respuesta->deleteLater();

            if (errorRed != QNetworkReply::NoError)
            {
                const QString mensaje = codigoHttp == 429
                    ? QStringLiteral("AniList ha limitado las búsquedas. Vuelve a intentarlo en %1 s.")
                        .arg(segundosReintento > 0 ? segundosReintento : 60)
                    : QStringLiteral("No se pudo buscar en AniList: %1").arg(detalleRed);
                emit BusquedaTerminada(false, texto, {}, mensaje);
                return;
            }

            QVector<ResultadoBusquedaAniList> resultados;
            QString error;
            if (!AnalizarBusqueda(contenido, resultados, &error))
            {
                emit BusquedaTerminada(false, texto, {}, error);
                return;
            }
            emit BusquedaTerminada(true, texto, resultados, {});
        });
    }

    bool ClienteAniList::AnalizarBusqueda(
        const QByteArray& respuesta, QVector<ResultadoBusquedaAniList>& resultados, QString* error)
    {
        resultados.clear();
        if (error)
            error->clear();

        QJsonObject datos;
        if (!AnalizarRespuestaGraphQL(respuesta, datos, error))
            return false;

        const QJsonValue valorPagina = datos.value(QStringLiteral("Page"));
        const QJsonValue valorMedia = valorPagina.toObject().value(QStringLiteral("media"));
        if (!valorPagina.isObject() || !valorMedia.isArray())
        {
            if (error)
                *error = QStringLiteral("AniList no devolvió una página de resultados válida.");
            return false;
        }

        QHash<int, bool> identificadores;
        const QJsonArray medios = valorMedia.toArray();
        resultados.reserve(medios.size());
        for (const QJsonValue& valor : medios)
        {
            if (!valor.isObject())
            {
                resultados.clear();
                if (error)
                    *error = QStringLiteral("AniList devolvió un resultado de búsqueda incompleto.");
                return false;
            }

            const QJsonObject medio = valor.toObject();
            int identificador = 0;
            int episodios = 0;
            int anio = 0;
            if (!LeerEnteroJson(medio.value(QStringLiteral("id")), identificador) ||
                identificador <= 0 ||
                !LeerEnteroJson(medio.value(QStringLiteral("episodes")), episodios, true) ||
                episodios < 0 ||
                !LeerEnteroJson(medio.value(QStringLiteral("seasonYear")), anio, true) ||
                anio < 0 ||
                identificadores.contains(identificador))
            {
                resultados.clear();
                if (error)
                    *error = QStringLiteral("AniList devolvió identificadores o metadatos no válidos.");
                return false;
            }

            const QJsonObject tituloObjeto = medio.value(QStringLiteral("title")).toObject();
            QString titulo = tituloObjeto.value(QStringLiteral("english")).toString().trimmed();
            if (titulo.isEmpty())
                titulo = tituloObjeto.value(QStringLiteral("userPreferred")).toString().trimmed();
            if (titulo.isEmpty())
                titulo = tituloObjeto.value(QStringLiteral("romaji")).toString().trimmed();
            if (titulo.isEmpty())
                titulo = tituloObjeto.value(QStringLiteral("native")).toString().trimmed();
            if (titulo.isEmpty())
            {
                resultados.clear();
                if (error)
                    *error = QStringLiteral("AniList devolvió un anime sin título utilizable.");
                return false;
            }

            int puntuacionMedia = -1;
            QJsonValue valorPuntuacion = medio.value(QStringLiteral("weightedScore"));
            if (valorPuntuacion.isUndefined())
                valorPuntuacion = medio.value(QStringLiteral("averageScore"));
            if (!valorPuntuacion.isNull() && !valorPuntuacion.isUndefined() &&
                (!LeerEnteroJson(valorPuntuacion, puntuacionMedia) ||
                    puntuacionMedia < 0 || puntuacionMedia > 100))
            {
                resultados.clear();
                if (error)
                    *error = QStringLiteral("AniList devolvió una puntuación media no válida.");
                return false;
            }

            ResultadoBusquedaAniList resultado;
            resultado.identificador = identificador;
            resultado.titulo = std::move(titulo);
            resultado.formato = medio.value(QStringLiteral("format")).toString();
            resultado.temporada = medio.value(QStringLiteral("season")).toString();
            resultado.estado = medio.value(QStringLiteral("status")).toString();
            resultado.anio = anio;
            resultado.episodios = episodios;
            resultado.puntuacionMedia = puntuacionMedia;
            resultados.append(std::move(resultado));
            identificadores.insert(identificador, true);
        }

        return true;
    }

    bool ClienteAniList::AnalizarPerfil(const QByteArray& respuesta, PerfilAniList& perfil, QString* error)
    {
        perfil = {};
        if (error) error->clear();

        QJsonObject datos;
        if (!AnalizarRespuestaGraphQL(respuesta, datos, error)) return false;

        const QJsonValue valorVisor = datos.value(QStringLiteral("Viewer"));
        if (!valorVisor.isObject())
        {
            if (error) *error = QStringLiteral("AniList no devolvió un perfil de usuario válido.");
            return false;
        }

        const QJsonObject visor = valorVisor.toObject();
        PerfilAniList resultado;
        if (!LeerEnteroJson(visor.value(QStringLiteral("id")), resultado.identificador) ||
            resultado.identificador <= 0 || !visor.value(QStringLiteral("name")).isString())
        {
            if (error) *error = QStringLiteral("El perfil de AniList no contiene una identidad válida.");
            return false;
        }

        resultado.usuario = visor.value(QStringLiteral("name")).toString().trimmed();
        if (resultado.usuario.isEmpty())
        {
            if (error) *error = QStringLiteral("El perfil de AniList no contiene un nombre de usuario.");
            return false;
        }

        const auto leerTextoOpcional = [](const QJsonValue& valor, QString& destino)
        {
            if (valor.isUndefined() || valor.isNull()) return true;
            if (!valor.isString()) return false;
            destino = valor.toString();
            return true;
        };

        const QJsonValue valorAvatar = visor.value(QStringLiteral("avatar"));
        if (!valorAvatar.isUndefined() && !valorAvatar.isNull())
        {
            if (!valorAvatar.isObject() ||
                !leerTextoOpcional(valorAvatar.toObject().value(QStringLiteral("large")), resultado.avatar))
            {
                if (error) *error = QStringLiteral("AniList devolvió un avatar con formato no válido.");
                return false;
            }
        }

        if (!leerTextoOpcional(visor.value(QStringLiteral("about")), resultado.biografia) ||
            !leerTextoOpcional(visor.value(QStringLiteral("siteUrl")), resultado.url))
        {
            if (error) *error = QStringLiteral("AniList devolvió datos de texto no válidos en el perfil.");
            return false;
        }

        const QJsonValue valorEstadisticas = visor.value(QStringLiteral("statistics"));
        const QJsonValue valorAnime = valorEstadisticas.toObject().value(QStringLiteral("anime"));
        if (!valorEstadisticas.isObject() || !valorAnime.isObject())
        {
            if (error) *error = QStringLiteral("AniList no devolvió las estadísticas de anime del perfil.");
            return false;
        }

        const QJsonObject estadisticas = valorAnime.toObject();
        if (!LeerEnteroJson(estadisticas.value(QStringLiteral("count")), resultado.animesRegistrados, true) ||
            !LeerEnteroJson(estadisticas.value(QStringLiteral("episodesWatched")), resultado.episodiosVistos, true) ||
            !LeerEnteroJson(estadisticas.value(QStringLiteral("minutesWatched")), resultado.minutosVistos, true) ||
            resultado.animesRegistrados < 0 || resultado.episodiosVistos < 0 || resultado.minutosVistos < 0)
        {
            if (error) *error = QStringLiteral("AniList devolvió estadísticas de anime no válidas.");
            return false;
        }

        perfil = std::move(resultado);
        return true;
    }

    void ClienteAniList::DescargarPerfil()
    {
        if (!EstaAutenticado())
        {
            emit PerfilDescargado(false, {}, QStringLiteral("Conecta una cuenta de AniList para consultar el perfil."));
            return;
        }
        if (_sincronizandoLista || solicitud_)
        {
            emit PerfilDescargado(false, {}, QStringLiteral("Ya hay otra operación de AniList en curso."));
            return;
        }

        static const QString consulta = QString::fromUtf8(R"graphql(
            query {
              Viewer {
                id
                name
                about
                avatar {
                  large
                }
                siteUrl
                statistics {
                  anime {
                    count
                    episodesWatched
                    minutesWatched
                  }
                }
              }
            }
        )graphql");

        const QJsonObject datos{{QStringLiteral("query"), consulta}};
        QNetworkRequest peticion(QUrl(QStringLiteral("https://graphql.anilist.co")));
        peticion.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
        peticion.setRawHeader("Accept", "application/json");
        peticion.setRawHeader("Authorization", QByteArrayLiteral("Bearer ") + Token().toUtf8());
        solicitud_ = red_.post(peticion, QJsonDocument(datos).toJson(QJsonDocument::Compact));

        connect(solicitud_,
                &QNetworkReply::finished,
                this,
                [this]()
                {
                    QNetworkReply* respuesta = solicitud_;
                    solicitud_ = nullptr;
                    if (!respuesta) return;

                    const int codigoHttp = respuesta->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
                    const auto errorRed = respuesta->error();
                    const QString detalleRed = respuesta->errorString();
                    const int segundosReintento = respuesta->rawHeader("Retry-After").toInt();
                    const QByteArray contenido = respuesta->readAll();
                    respuesta->deleteLater();

                    if (errorRed != QNetworkReply::NoError)
                    {
                        const QString mensaje =
                            codigoHttp == 401 ? QStringLiteral("AniList rechazó la sesión. Vuelve a autorizar Vesta.")
                            : codigoHttp == 429
                                ? QStringLiteral("AniList ha limitado las peticiones. Vuelve a intentarlo en %1 s.")
                                      .arg(segundosReintento > 0 ? segundosReintento : 60)
                                : QStringLiteral("No se pudo descargar el perfil de AniList: %1").arg(detalleRed);
                        emit PerfilDescargado(false, {}, mensaje);
                        return;
                    }

                    PerfilAniList perfil;
                    QString error;
                    if (!AnalizarPerfil(contenido, perfil, &error))
                    {
                        emit PerfilDescargado(false, {}, error);
                        return;
                    }
                    emit PerfilDescargado(true, perfil, {});
                });
    }

    void ClienteAniList::DescargarLista()
    {
        if (!EstaAutenticado())
        {
            emit ListaDescargada(
                false, {}, QStringLiteral("Conecta una cuenta de AniList antes de sincronizar."));
            return;
        }
        if (_sincronizandoLista || solicitud_)
        {
            emit ListaDescargada(
                false, {}, QStringLiteral("Ya hay una operación de AniList en curso."));
            return;
        }

        _sincronizandoLista = true;
        SolicitarLista(1, {});
    }

    void ClienteAniList::SolicitarLista(
        const int trozo, QVector<EntradaListaAnime> entradas)
    {
        if (trozo > MaximoTrozosAniList)
        {
            _sincronizandoLista = false;
            emit ListaDescargada(
                false, {}, QStringLiteral("La lista de AniList supera el límite seguro de bloques."));
            return;
        }

        static const QString consulta = QString::fromUtf8(R"graphql(
            query ($userName: String!, $type: MediaType!, $chunk: Int, $perChunk: Int) {
              MediaListCollection(
                userName: $userName,
                type: $type,
                chunk: $chunk,
                perChunk: $perChunk
              ) {
                hasNextChunk
                lists {
                  entries {
                    id
                    status
                    score(format: POINT_10)
                    progress
                    media {
                      id
                      episodes
                      title {
                        english
                        romaji
                        native
                      }
                    }
                  }
                }
              }
            }
        )graphql");

        const QJsonObject variables{
            {QStringLiteral("userName"), Usuario()},
            {QStringLiteral("type"), QStringLiteral("ANIME")},
            {QStringLiteral("chunk"), trozo},
            {QStringLiteral("perChunk"), EntradasPorTrozoAniList}
        };
        const QJsonObject datos{
            {QStringLiteral("query"), consulta},
            {QStringLiteral("variables"), variables}
        };

        QNetworkRequest peticion(QUrl(QStringLiteral("https://graphql.anilist.co")));
        peticion.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
        peticion.setRawHeader("Accept", "application/json");
        peticion.setRawHeader("Authorization", QByteArrayLiteral("Bearer ") + Token().toUtf8());
        solicitud_ = red_.post(
            peticion, QJsonDocument(datos).toJson(QJsonDocument::Compact));

        connect(solicitud_, &QNetworkReply::finished, this,
            [this, trozo, entradas = std::move(entradas)]() mutable
            {
                QNetworkReply* respuesta = solicitud_;
                solicitud_ = nullptr;
                if (!respuesta)
                    return;

                const int codigoHttp = respuesta->attribute(
                    QNetworkRequest::HttpStatusCodeAttribute).toInt();
                const auto errorRed = respuesta->error();
                const QString detalleRed = respuesta->errorString();
                const int segundosReintento = respuesta->rawHeader("Retry-After").toInt();
                const QByteArray contenido = respuesta->readAll();
                respuesta->deleteLater();

                if (errorRed != QNetworkReply::NoError)
                {
                    const QString mensaje = codigoHttp == 401
                        ? QStringLiteral("AniList rechazó la sesión. Vuelve a autorizar Vesta.")
                        : codigoHttp == 429
                            ? QStringLiteral("AniList ha limitado las peticiones. Vuelve a intentarlo en %1 s.")
                                .arg(segundosReintento > 0 ? segundosReintento : 60)
                            : QStringLiteral("No se pudo descargar la lista de AniList: %1").arg(detalleRed);
                    _sincronizandoLista = false;
                    emit ListaDescargada(false, {}, mensaje);
                    return;
                }

                QVector<EntradaListaAnime> recibidas;
                bool haySiguiente = false;
                QString error;
                if (!AnalizarLista(contenido, recibidas, haySiguiente, &error))
                {
                    _sincronizandoLista = false;
                    emit ListaDescargada(false, {}, error);
                    return;
                }

                QHash<int, qsizetype> indicesEntradas;
                QHash<int, qsizetype> indicesAnime;
                indicesEntradas.reserve(entradas.size() + recibidas.size());
                indicesAnime.reserve(entradas.size() + recibidas.size());
                for (qsizetype indice = 0; indice < entradas.size(); ++indice)
                {
                    indicesEntradas.insert(entradas.at(indice).identificadorEntradaAniList, indice);
                    indicesAnime.insert(entradas.at(indice).identificadorAniList, indice);
                }

                for (const EntradaListaAnime& entrada : recibidas)
                {
                    if (indicesEntradas.contains(entrada.identificadorEntradaAniList))
                    {
                        const qsizetype indice = indicesEntradas.value(entrada.identificadorEntradaAniList);
                        if (!MismasDatosAniList(entradas.at(indice), entrada))
                        {
                            _sincronizandoLista = false;
                            emit ListaDescargada(false, {},
                                QStringLiteral("AniList devolvió datos contradictorios para una misma entrada."));
                            return;
                        }
                        continue;
                    }
                    if (indicesAnime.contains(entrada.identificadorAniList))
                    {
                        _sincronizandoLista = false;
                        emit ListaDescargada(false, {},
                            QStringLiteral("AniList devolvió más de una entrada para el mismo anime."));
                        return;
                    }

                    const qsizetype indice = entradas.size();
                    entradas.append(entrada);
                    indicesEntradas.insert(entrada.identificadorEntradaAniList, indice);
                    indicesAnime.insert(entrada.identificadorAniList, indice);
                }

                if (haySiguiente)
                {
                    if (trozo >= MaximoTrozosAniList)
                    {
                        _sincronizandoLista = false;
                        emit ListaDescargada(false, {},
                            QStringLiteral("AniList indicó más bloques de los permitidos para una sincronización."));
                        return;
                    }
                    QTimer::singleShot(EsperaEntreTrozosAniListMs, this,
                        [this, trozo, entradas = std::move(entradas)]() mutable
                        {
                            SolicitarLista(trozo + 1, std::move(entradas));
                        });
                    return;
                }

                if (entradas.size() >= MaximoEntradasAniList)
                {
                    _sincronizandoLista = false;
                    emit ListaDescargada(false, {},
                        QStringLiteral("AniList limita esta consulta a 11.000 entradas. "
                            "Vesta no aplicará una instantánea posiblemente incompleta para evitar retirar elementos."));
                    return;
                }

                _sincronizandoLista = false;
                emit ListaDescargada(true, entradas, {});
            });
    }

    bool ClienteAniList::AnalizarLista(
        const QByteArray& respuesta,
        QVector<EntradaListaAnime>& entradas,
        bool& haySiguiente,
        QString* error)
    {
        entradas.clear();
        haySiguiente = false;
        if (error)
            error->clear();

        QJsonParseError errorJson;
        const QJsonDocument documento = QJsonDocument::fromJson(respuesta, &errorJson);
        if (errorJson.error != QJsonParseError::NoError || !documento.isObject())
        {
            if (error)
                *error = QStringLiteral("AniList devolvió una respuesta JSON no válida.");
            return false;
        }

        const QJsonObject objeto = documento.object();
        const QJsonArray errores = objeto.value(QStringLiteral("errors")).toArray();
        if (!errores.isEmpty())
        {
            const QString detalle = errores.first().toObject()
                .value(QStringLiteral("message")).toString();
            if (error)
                *error = detalle.isEmpty()
                    ? QStringLiteral("AniList devolvió un error al consultar la lista.")
                    : QStringLiteral("AniList no pudo consultar la lista: %1").arg(detalle);
            return false;
        }

        const QJsonObject datos = objeto.value(QStringLiteral("data")).toObject();
        const QJsonObject coleccion = datos.value(QStringLiteral("MediaListCollection")).toObject();
        const QJsonValue valorListas = coleccion.value(QStringLiteral("lists"));
        const QJsonValue valorSiguiente = coleccion.value(QStringLiteral("hasNextChunk"));
        if (!datos.contains(QStringLiteral("MediaListCollection")) ||
            !valorListas.isArray() || !valorSiguiente.isBool())
        {
            if (error)
                *error = QStringLiteral("La respuesta de AniList no contiene una colección de listas completa.");
            return false;
        }

        haySiguiente = valorSiguiente.toBool();
        QHash<int, qsizetype> indicesEntradas;
        QHash<int, qsizetype> indicesAnime;
        const QJsonArray listas = valorListas.toArray();

        for (const QJsonValue& valorLista : listas)
        {
            if (!valorLista.isObject() ||
                !valorLista.toObject().value(QStringLiteral("entries")).isArray())
            {
                if (error)
                    *error = QStringLiteral("AniList devolvió un grupo de lista incompleto.");
                return false;
            }

            const QJsonArray registros = valorLista.toObject()
                .value(QStringLiteral("entries")).toArray();
            for (const QJsonValue& valorRegistro : registros)
            {
                if (!valorRegistro.isObject())
                {
                    if (error)
                        *error = QStringLiteral("AniList devolvió una entrada de lista no válida.");
                    return false;
                }

                const QJsonObject registro = valorRegistro.toObject();
                const QJsonObject media = registro.value(QStringLiteral("media")).toObject();
                const QJsonObject titulo = media.value(QStringLiteral("title")).toObject();

                EntradaListaAnime entrada;
                if (!LeerEnteroJson(registro.value(QStringLiteral("id")), entrada.identificadorEntradaAniList) ||
                    !LeerEnteroJson(media.value(QStringLiteral("id")), entrada.identificadorAniList) ||
                    !LeerEnteroJson(registro.value(QStringLiteral("progress")), entrada.episodiosVistos) ||
                    !LeerEnteroJson(media.value(QStringLiteral("episodes")), entrada.episodiosTotales, true) ||
                    entrada.identificadorEntradaAniList <= 0 || entrada.identificadorAniList <= 0 ||
                    entrada.episodiosVistos < 0 || entrada.episodiosTotales < 0)
                {
                    if (error)
                        *error = QStringLiteral("AniList devolvió identificadores o progreso no válidos.");
                    return false;
                }

                if (!ConvertirEstadoAniList(
                    registro.value(QStringLiteral("status")).toString(), entrada.estado))
                {
                    if (error)
                        *error = QStringLiteral("AniList devolvió un estado de lista no reconocido.");
                    return false;
                }

                const QJsonValue valorPuntuacion = registro.value(QStringLiteral("score"));
                if (valorPuntuacion.isNull() || valorPuntuacion.isUndefined())
                    entrada.puntuacion = -1;
                else
                {
                    if (!valorPuntuacion.isDouble() || valorPuntuacion.toDouble() < 0.0 ||
                        valorPuntuacion.toDouble() > 10.0)
                    {
                        if (error)
                            *error = QStringLiteral("AniList devolvió una puntuación fuera del intervalo 0-10.");
                        return false;
                    }
                    const double puntuacion = valorPuntuacion.toDouble();
                    entrada.puntuacion = puntuacion == 0.0
                        ? -1 : static_cast<int>(puntuacion + 0.5);
                }

                entrada.titulo = titulo.value(QStringLiteral("english")).toString().trimmed();
                if (entrada.titulo.isEmpty())
                    entrada.titulo = titulo.value(QStringLiteral("romaji")).toString().trimmed();
                if (entrada.titulo.isEmpty())
                    entrada.titulo = titulo.value(QStringLiteral("native")).toString().trimmed();
                if (entrada.titulo.isEmpty())
                {
                    if (error)
                        *error = QStringLiteral("AniList devolvió un anime sin título utilizable.");
                    return false;
                }

                entrada.ultimaActualizacion = QDateTime::currentDateTime();
                if (indicesEntradas.contains(entrada.identificadorEntradaAniList))
                {
                    const qsizetype indice = indicesEntradas.value(entrada.identificadorEntradaAniList);
                    if (!MismasDatosAniList(entradas.at(indice), entrada))
                    {
                        if (error)
                            *error = QStringLiteral("AniList devolvió datos contradictorios para una entrada repetida.");
                        entradas.clear();
                        return false;
                    }
                    continue;
                }
                if (indicesAnime.contains(entrada.identificadorAniList))
                {
                    if (error)
                        *error = QStringLiteral("AniList devolvió varias entradas para el mismo anime.");
                    entradas.clear();
                    return false;
                }

                const qsizetype indice = entradas.size();
                entradas.append(std::move(entrada));
                indicesEntradas.insert(entradas.at(indice).identificadorEntradaAniList, indice);
                indicesAnime.insert(entradas.at(indice).identificadorAniList, indice);
            }
        }

        return true;
    }

    bool ClienteAniList::Desconectar(QString* error)
    {
        if (_sincronizandoLista || solicitud_)
        {
            if (error)
                *error = QStringLiteral("No se puede desconectar mientras hay una operación de AniList en curso.");
            return false;
        }
        if (!GuardarCuenta({}, {}, {}, error))
            return false;

        emit CuentaCambiada();
        return true;
    }

    bool ClienteAniList::UrlAvatarSegura(const QUrl& url)
    {
        const QString host = url.host().toLower();
        const bool hostAniList = host == QStringLiteral("anilist.co") ||
            host.endsWith(QStringLiteral(".anilist.co"));
        const int puerto = url.port(-1);

        return url.isValid() && !url.isRelative() &&
            url.scheme().compare(QStringLiteral("https"), Qt::CaseInsensitive) == 0 &&
            hostAniList && (puerto == -1 || puerto == 443) &&
            url.userInfo().isEmpty() && !url.hasFragment();
    }

    QUrl ClienteAniList::UrlAutorizacion(const QString& identificadorAplicacion)
    {
        bool correcto = false;
        const qulonglong numero = identificadorAplicacion.trimmed().toULongLong(&correcto);
        if (!correcto || numero == 0)
            return {};

        QUrl url(QStringLiteral("https://anilist.co/api/v2/oauth/authorize"));
        QUrlQuery consulta;
        consulta.addQueryItem(QStringLiteral("client_id"), QString::number(numero));
        consulta.addQueryItem(QStringLiteral("response_type"), QStringLiteral("token"));
        url.setQuery(consulta);
        return url;
    }

    QString ClienteAniList::ExtraerToken(const QString& texto)
    {
        const QString valor = texto.trimmed();
        if (valor.isEmpty())
            return {};

        QString fragmento;
        if (valor.startsWith(QStringLiteral("https://"), Qt::CaseInsensitive) ||
            valor.startsWith(QStringLiteral("http://"), Qt::CaseInsensitive))
        {
            const QUrl url(valor);
            fragmento = url.fragment(QUrl::FullyDecoded);
            if (fragmento.isEmpty())
                fragmento = url.query(QUrl::FullyDecoded);
        }
        else if (valor.startsWith(u'#'))
        {
            fragmento = valor.mid(1);
        }
        else if (valor.startsWith(QStringLiteral("access_token=")))
        {
            fragmento = valor;
        }
        else if (!valor.contains(u'='))
        {
            return valor;
        }
        else
        {
            return {};
        }

        const QUrlQuery consulta(fragmento);
        return consulta.queryItemValue(
            QStringLiteral("access_token"), QUrl::FullyDecoded).trimmed();
    }

    QString ClienteAniList::Token() const
    {
        return configuracion_.Obtener(QString::fromLatin1(ClaveToken)).toString();
    }

    bool ClienteAniList::GuardarCuenta(
        const QString& token,
        const QString& idUsuario,
        const QString& usuario,
        QString* error)
    {
        const QStringList claves{
            QString::fromLatin1(ClaveToken),
            QString::fromLatin1(ClaveIdUsuario),
            QString::fromLatin1(ClaveUsuario)
        };
        const QStringList valores{token, idUsuario, usuario};

        QList<bool> existian;
        QList<QVariant> anteriores;
        existian.reserve(claves.size());
        anteriores.reserve(claves.size());

        for (const QString& clave : claves)
        {
            existian.append(configuracion_.Contiene(clave));
            anteriores.append(configuracion_.Obtener(clave));
        }

        for (qsizetype indice = 0; indice < claves.size(); ++indice)
            configuracion_.Establecer(claves.at(indice), valores.at(indice));

        QString errorGuardado;
        if (configuracion_.Sincronizar(&errorGuardado))
        {
            if (error)
                error->clear();
            return true;
        }

        for (qsizetype indice = 0; indice < claves.size(); ++indice)
        {
            if (existian.at(indice))
                configuracion_.Establecer(claves.at(indice), anteriores.at(indice));
            else
                configuracion_.Eliminar(claves.at(indice));
        }

        QString errorRestauracion;
        (void)configuracion_.Sincronizar(&errorRestauracion);
        if (error)
            *error = errorGuardado;
        return false;
    }
}
