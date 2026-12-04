#pragma once

#include <QNetworkAccessManager>
#include <QObject>
#include <QString>
#include <QUrl>

namespace Base
{
    class Configuracion;
}

class QNetworkReply;

namespace Anime
{
    class ClienteAniList final : public QObject
    {
        Q_OBJECT

    public:
        explicit ClienteAniList(Base::Configuracion& configuracion, QObject* padre = nullptr);

        [[nodiscard]] QString IdentificadorAplicacion() const;
        [[nodiscard]] QString Usuario() const;
        [[nodiscard]] bool EstaAutenticado() const;

        /// <summary>
        /// Guarda el identificador numérico de la aplicación registrada en AniList.
        /// </summary>
        [[nodiscard]] bool EstablecerIdentificadorAplicacion(
            const QString& identificador, QString* error = nullptr);

        /// <summary>
        /// Valida un token consultando el usuario autenticado mediante la API GraphQL.
        /// </summary>
        void Autorizar(const QString& tokenOUrl);

        /// <summary>
        /// Elimina la sesión local de AniList sin modificar la lista personal de Vesta.
        /// </summary>
        [[nodiscard]] bool Desconectar(QString* error = nullptr);

        [[nodiscard]] static QUrl UrlAutorizacion(const QString& identificadorAplicacion);
        [[nodiscard]] static QString ExtraerToken(const QString& texto);

    signals:
        void AutorizacionTerminada(bool correcta, const QString& error);
        void CuentaCambiada();

    private:
        [[nodiscard]] QString Token() const;
        [[nodiscard]] bool GuardarCuenta(
            const QString& token, const QString& idUsuario, const QString& usuario, QString* error);

        Base::Configuracion& configuracion_;
        QNetworkAccessManager red_;
        QNetworkReply* solicitud_{};
    };
}
