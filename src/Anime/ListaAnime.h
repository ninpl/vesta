#pragma once

#include <optional>

#include <QDateTime>
#include <QString>
#include <QVector>

namespace Base
{
    class Configuracion;
}

namespace Anime
{
    enum class EstadoListaAnime : unsigned char
    {
        Viendo,
        Completado,
        EnEspera,
        Abandonado,
        PorVer
    };

    struct EntradaListaAnime
    {
        QString identificador;
        int identificadorAniList{};
        int identificadorEntradaAniList{};
        QString titulo;
        EstadoListaAnime estado{EstadoListaAnime::PorVer};
        int episodiosVistos{};
        int episodiosTotales{};
        int puntuacion{-1};
        QDateTime ultimaActualizacion;
    };

    class ListaAnime final
    {
    public:
        explicit ListaAnime(Base::Configuracion& configuracion);

        [[nodiscard]] const QVector<EntradaListaAnime>& Entradas() const noexcept;
        [[nodiscard]] std::optional<EntradaListaAnime> Buscar(const QString& identificador) const;

        /// <summary>
        /// Añade un título a la lista local y genera su identificador y fecha de actualización.
        /// </summary>
        [[nodiscard]] bool Agregar(EntradaListaAnime entrada, QString* error = nullptr);

        /// <summary>
        /// Actualiza los datos de una entrada existente sin cambiar su identificador.
        /// </summary>
        [[nodiscard]] bool Actualizar(EntradaListaAnime entrada, QString* error = nullptr);

        /// <summary>
        /// Elimina una entrada sin afectar a los archivos de la biblioteca multimedia.
        /// </summary>
        [[nodiscard]] bool Eliminar(const QString& identificador, QString* error = nullptr);

        /// <summary>
        /// Importa una instantánea completa de AniList y conserva las entradas exclusivamente locales.
        /// </summary>
        [[nodiscard]] bool SincronizarAniList(
            const QVector<EntradaListaAnime>& entradasRemotas,
            int* agregadas = nullptr, int* actualizadas = nullptr,
            int* eliminadas = nullptr, QString* error = nullptr);

    private:
        void Cargar();
        [[nodiscard]] bool Guardar(const QVector<EntradaListaAnime>& entradas, QString* error);
        [[nodiscard]] static bool Validar(const EntradaListaAnime& entrada, QString* error);

        Base::Configuracion& configuracion_;
        QVector<EntradaListaAnime> entradas_;
    };
}
