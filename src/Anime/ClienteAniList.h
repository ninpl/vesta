#pragma once

#include <QByteArray>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QObject>
#include <QString>
#include <QUrl>
#include <QVector>

#include "Anime/ListaAnime.h"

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
        /// Descarga todos los bloques de la lista de anime, incluidas las listas personalizadas.
        /// </summary>
        void DescargarLista();

        /// <summary>
        /// <para>Envía a AniList los cambios de una entrada que ya está vinculada a un anime remoto.</para>
        /// </summary>
        void GuardarEntrada(const EntradaListaAnime& entrada);

        /// <summary>
        /// <para>Elimina de AniList una entrada previamente vinculada.</para>
        /// </summary>
        void EliminarEntrada(const EntradaListaAnime& entrada);

        [[nodiscard]] static bool PrepararDatosEntrada(
            const EntradaListaAnime& entrada, QJsonObject& variables, QString* error = nullptr);

        [[nodiscard]] static bool AnalizarEntradaGuardada(
            const QByteArray& respuesta, int& identificadorEntrada, QString* error = nullptr);

        [[nodiscard]] static bool AnalizarEntradaEliminada(
            const QByteArray& respuesta, QString* error = nullptr);

        [[nodiscard]] static bool AnalizarLista(
            const QByteArray& respuesta, QVector<EntradaListaAnime>& entradas,
            bool& haySiguiente, QString* error = nullptr);

        /// <summary>
        /// Elimina la sesión local de AniList sin modificar la lista personal de Vesta.
        /// </summary>
        [[nodiscard]] bool Desconectar(QString* error = nullptr);

        [[nodiscard]] static QUrl UrlAutorizacion(const QString& identificadorAplicacion);
        [[nodiscard]] static QString ExtraerToken(const QString& texto);

    signals:
        void AutorizacionTerminada(bool correcta, const QString& error);
        void CuentaCambiada();
        void ListaDescargada(bool correcta, const QVector<EntradaListaAnime>& entradas, const QString& error);
        void EntradaGuardada(const QString& identificadorLocal, bool correcta,
            int identificadorEntradaAniList, const QString& error);
        void EntradaEliminada(const QString& identificadorLocal, bool correcta, const QString& error);

    private:
        [[nodiscard]] QString Token() const;
        void SolicitarLista(int trozo, QVector<EntradaListaAnime> entradas);
        [[nodiscard]] bool GuardarCuenta(
            const QString& token, const QString& idUsuario, const QString& usuario, QString* error);

        Base::Configuracion& configuracion_;
        QNetworkAccessManager red_;
        QNetworkReply* solicitud_{};
        bool _sincronizandoLista{};
    };
}
