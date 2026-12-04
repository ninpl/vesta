#include "Anime/ClienteAniList.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QByteArray>
#include <QList>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QStringList>
#include <QUrlQuery>
#include <QVariant>

#include "Base/Configuracion.h"

namespace
{
    constexpr auto ClaveIdentificadorAplicacion = "Cuentas/AniList/IdentificadorAplicacion";
    constexpr auto ClaveToken = "Cuentas/AniList/Token";
    constexpr auto ClaveIdUsuario = "Cuentas/AniList/IdUsuario";
    constexpr auto ClaveUsuario = "Cuentas/AniList/Usuario";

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

        if (solicitud_)
        {
            emit AutorizacionTerminada(
                false, QStringLiteral("Ya hay una solicitud de autorización en curso."));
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
            const QByteArray contenido = respuesta->readAll();
            respuesta->deleteLater();

            if (errorRed != QNetworkReply::NoError)
            {
                const QString mensaje = codigoHttp == 401 || codigoHttp == 403
                    ? QStringLiteral("AniList rechazó el token. Autoriza Vesta de nuevo.")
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

    bool ClienteAniList::Desconectar(QString* error)
    {
        if (!GuardarCuenta({}, {}, {}, error))
            return false;

        emit CuentaCambiada();
        return true;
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
