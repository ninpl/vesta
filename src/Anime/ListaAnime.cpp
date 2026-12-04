#include "Anime/ListaAnime.h"

#include <algorithm>
#include <iterator>

#include <QDateTime>
#include <utility>

#include <QSet>
#include <QUuid>
#include <QVariantList>
#include <QVariantMap>

#include "Base/Configuracion.h"

namespace
{
    constexpr auto ClaveListaAnime = "ListaAnime/Entradas";

    QString ClaveTitulo(const QString& titulo)
    {
        return titulo.trimmed().normalized(QString::NormalizationForm_C).toCaseFolded();
    }

    QVariantList SerializarEntradas(const QVector<Anime::EntradaListaAnime>& entradas)
    {
        QVariantList resultado;
        resultado.reserve(entradas.size());

        for (const Anime::EntradaListaAnime& entrada : entradas)
        {
            QVariantMap registro;
            registro.insert(QStringLiteral("id"), entrada.identificador);
            registro.insert(QStringLiteral("idAniList"), entrada.identificadorAniList);
            registro.insert(QStringLiteral("idEntradaAniList"), entrada.identificadorEntradaAniList);
            registro.insert(QStringLiteral("titulo"), entrada.titulo);
            registro.insert(QStringLiteral("estado"), static_cast<int>(entrada.estado));
            registro.insert(QStringLiteral("episodiosVistos"), entrada.episodiosVistos);
            registro.insert(QStringLiteral("episodiosTotales"), entrada.episodiosTotales);
            registro.insert(QStringLiteral("puntuacion"), entrada.puntuacion);
            registro.insert(QStringLiteral("ultimaActualizacion"),
                entrada.ultimaActualizacion.toString(Qt::ISODateWithMs));
            resultado.append(registro);
        }

        return resultado;
    }
}

namespace Anime
{
    ListaAnime::ListaAnime(Base::Configuracion& configuracion)
        : configuracion_(configuracion)
    {
        Cargar();
    }

    const QVector<EntradaListaAnime>& ListaAnime::Entradas() const noexcept
    {
        return entradas_;
    }

    std::optional<EntradaListaAnime> ListaAnime::Buscar(const QString& identificador) const
    {
        const auto encontrado = std::find_if(
            entradas_.cbegin(), entradas_.cend(),
            [&identificador](const EntradaListaAnime& entrada)
            {
                return entrada.identificador == identificador;
            }
        );

        if (encontrado == entradas_.cend())
            return std::nullopt;

        return *encontrado;
    }

    bool ListaAnime::Agregar(EntradaListaAnime entrada, QString* error)
    {
        if (error)
            error->clear();

        entrada.titulo = entrada.titulo.trimmed();
        if (!Validar(entrada, error))
            return false;

        const QString clave = ClaveTitulo(entrada.titulo);
        const auto duplicado = std::find_if(
            entradas_.cbegin(), entradas_.cend(),
            [&clave](const EntradaListaAnime& existente)
            {
                return ClaveTitulo(existente.titulo) == clave;
            }
        );
        if (duplicado != entradas_.cend())
        {
            if (error)
                *error = QStringLiteral("Ese anime ya forma parte de tu lista.");
            return false;
        }

        entrada.identificador = QUuid::createUuid().toString(QUuid::WithoutBraces);
        entrada.ultimaActualizacion = QDateTime::currentDateTime();

        QVector<EntradaListaAnime> nuevasEntradas = entradas_;
        nuevasEntradas.prepend(std::move(entrada));
        if (!Guardar(nuevasEntradas, error))
            return false;

        entradas_ = std::move(nuevasEntradas);
        return true;
    }

    bool ListaAnime::Actualizar(EntradaListaAnime entrada, QString* error)
    {
        if (error)
            error->clear();

        const auto encontrado = std::find_if(
            entradas_.cbegin(), entradas_.cend(),
            [&entrada](const EntradaListaAnime& existente)
            {
                return existente.identificador == entrada.identificador;
            }
        );
        if (encontrado == entradas_.cend())
        {
            if (error)
                *error = QStringLiteral("El anime indicado ya no está en tu lista.");
            return false;
        }

        entrada.titulo = entrada.titulo.trimmed();
        if (!Validar(entrada, error))
            return false;

        const QString clave = ClaveTitulo(entrada.titulo);
        const auto duplicado = std::find_if(
            entradas_.cbegin(), entradas_.cend(),
            [&entrada, &clave](const EntradaListaAnime& existente)
            {
                return existente.identificador != entrada.identificador &&
                    ClaveTitulo(existente.titulo) == clave;
            }
        );
        if (duplicado != entradas_.cend())
        {
            if (error)
                *error = QStringLiteral("Otro anime de tu lista ya utiliza ese título.");
            return false;
        }

        const qsizetype indice = std::distance(entradas_.cbegin(), encontrado);
        entrada.ultimaActualizacion = QDateTime::currentDateTime();

        QVector<EntradaListaAnime> nuevasEntradas = entradas_;
        nuevasEntradas[indice] = std::move(entrada);
        if (!Guardar(nuevasEntradas, error))
            return false;

        entradas_ = std::move(nuevasEntradas);
        return true;
    }

    bool ListaAnime::Eliminar(const QString& identificador, QString* error)
    {
        if (error)
            error->clear();

        const auto encontrado = std::find_if(
            entradas_.cbegin(), entradas_.cend(),
            [&identificador](const EntradaListaAnime& entrada)
            {
                return entrada.identificador == identificador;
            }
        );
        if (encontrado == entradas_.cend())
        {
            if (error)
                *error = QStringLiteral("El anime indicado ya no está en tu lista.");
            return false;
        }

        QVector<EntradaListaAnime> nuevasEntradas = entradas_;
        nuevasEntradas.removeAt(std::distance(entradas_.cbegin(), encontrado));
        if (!Guardar(nuevasEntradas, error))
            return false;

        entradas_ = std::move(nuevasEntradas);
        return true;
    }

    bool ListaAnime::SincronizarAniList(
        const QVector<EntradaListaAnime>& entradasRemotas,
        int* agregadas, int* actualizadas, int* eliminadas, QString* error)
    {
        if (error)
            error->clear();
        if (agregadas) *agregadas = 0;
        if (actualizadas) *actualizadas = 0;
        if (eliminadas) *eliminadas = 0;

        QSet<int> identificadoresAnime;
        QSet<int> identificadoresEntrada;
        for (const EntradaListaAnime& remotaOriginal : entradasRemotas)
        {
            EntradaListaAnime remota = remotaOriginal;
            remota.titulo = remota.titulo.trimmed();
            if (remota.identificadorAniList <= 0 || remota.identificadorEntradaAniList <= 0 ||
                !Validar(remota, error))
            {
                if (error && error->isEmpty())
                    *error = QStringLiteral("La respuesta de AniList contiene una entrada sin identidad remota válida.");
                return false;
            }
            if (identificadoresAnime.contains(remota.identificadorAniList) ||
                identificadoresEntrada.contains(remota.identificadorEntradaAniList))
            {
                if (error)
                    *error = QStringLiteral("La respuesta de AniList contiene identificadores duplicados.");
                return false;
            }
            identificadoresAnime.insert(remota.identificadorAniList);
            identificadoresEntrada.insert(remota.identificadorEntradaAniList);
        }

        QVector<EntradaListaAnime> nuevasEntradas = entradas_;
        int cantidadAgregadas = 0;
        int cantidadActualizadas = 0;
        int cantidadEliminadas = 0;

        for (const EntradaListaAnime& remotaOriginal : entradasRemotas)
        {
            EntradaListaAnime remota = remotaOriginal;
            remota.titulo = remota.titulo.trimmed();

            qsizetype indiceAniList = -1;
            qsizetype indiceTitulo = -1;
            for (qsizetype indice = 0; indice < nuevasEntradas.size(); ++indice)
            {
                const EntradaListaAnime& existente = nuevasEntradas.at(indice);
                if (existente.identificadorAniList == remota.identificadorAniList)
                    indiceAniList = indice;
                if (ClaveTitulo(existente.titulo) == ClaveTitulo(remota.titulo))
                    indiceTitulo = indice;
            }

            if (indiceAniList >= 0 && indiceTitulo >= 0 && indiceAniList != indiceTitulo)
            {
                if (error)
                    *error = QStringLiteral("La sincronización produciría títulos duplicados en tu lista local.");
                return false;
            }

            qsizetype indiceExistente = indiceAniList;
            if (indiceExistente < 0 && indiceTitulo >= 0)
            {
                const EntradaListaAnime& coincidencia = nuevasEntradas.at(indiceTitulo);
                if (coincidencia.identificadorAniList > 0 &&
                    coincidencia.identificadorAniList != remota.identificadorAniList)
                {
                    if (error)
                        *error = QStringLiteral("El título «%1» ya está vinculado a otro anime de AniList.")
                            .arg(remota.titulo);
                    return false;
                }
                indiceExistente = indiceTitulo;
            }

            if (indiceExistente >= 0)
            {
                const EntradaListaAnime& existente = nuevasEntradas.at(indiceExistente);
                if (existente.identificadorEntradaAniList > 0 &&
                    existente.identificadorEntradaAniList != remota.identificadorEntradaAniList)
                {
                    if (error)
                        *error = QStringLiteral("AniList ha cambiado la identidad de una entrada vinculada.");
                    return false;
                }

                const bool cambio = existente.identificadorAniList != remota.identificadorAniList ||
                    existente.identificadorEntradaAniList != remota.identificadorEntradaAniList ||
                    existente.titulo != remota.titulo ||
                    existente.estado != remota.estado ||
                    existente.episodiosVistos != remota.episodiosVistos ||
                    existente.episodiosTotales != remota.episodiosTotales ||
                    existente.puntuacion != remota.puntuacion;
                remota.identificador = existente.identificador;
                remota.ultimaActualizacion = cambio
                    ? QDateTime::currentDateTime() : existente.ultimaActualizacion;
                nuevasEntradas[indiceExistente] = std::move(remota);
                if (cambio)
                    ++cantidadActualizadas;
            }
            else
            {
                remota.identificador = QUuid::createUuid().toString(QUuid::WithoutBraces);
                remota.ultimaActualizacion = QDateTime::currentDateTime();
                nuevasEntradas.prepend(std::move(remota));
                ++cantidadAgregadas;
            }
        }

        for (qsizetype indice = nuevasEntradas.size(); indice > 0; --indice)
        {
            const EntradaListaAnime& existente = nuevasEntradas.at(indice - 1);
            if (existente.identificadorAniList > 0 &&
                !identificadoresAnime.contains(existente.identificadorAniList))
            {
                nuevasEntradas.removeAt(indice - 1);
                ++cantidadEliminadas;
            }
        }

        if (cantidadAgregadas > 0 || cantidadActualizadas > 0 || cantidadEliminadas > 0)
        {
            if (!Guardar(nuevasEntradas, error))
                return false;
            entradas_ = std::move(nuevasEntradas);
        }

        if (agregadas) *agregadas = cantidadAgregadas;
        if (actualizadas) *actualizadas = cantidadActualizadas;
        if (eliminadas) *eliminadas = cantidadEliminadas;
        return true;
    }

    void ListaAnime::Cargar()
    {
        const QVariantList registros = configuracion_.Obtener(
            QString::fromLatin1(ClaveListaAnime), QVariantList{}
        ).toList();

        QSet<QString> identificadores;
        QSet<QString> titulos;
        entradas_.reserve(registros.size());

        for (const QVariant& valor : registros)
        {
            const QVariantMap registro = valor.toMap();
            EntradaListaAnime entrada;
            entrada.identificador = registro.value(QStringLiteral("id")).toString().trimmed();
            entrada.titulo = registro.value(QStringLiteral("titulo")).toString().trimmed();

            bool identificadorAniListValido = false;
            entrada.identificadorAniList = registro.value(
                QStringLiteral("idAniList"), 0).toInt(&identificadorAniListValido);
            bool identificadorEntradaAniListValido = false;
            entrada.identificadorEntradaAniList = registro.value(
                QStringLiteral("idEntradaAniList"), 0).toInt(&identificadorEntradaAniListValido);

            bool estadoValido = false;
            const int estado = registro.value(QStringLiteral("estado")).toInt(&estadoValido);
            bool episodiosVistosValidos = false;
            entrada.episodiosVistos = registro.value(QStringLiteral("episodiosVistos"))
                .toInt(&episodiosVistosValidos);
            bool episodiosTotalesValidos = false;
            entrada.episodiosTotales = registro.value(QStringLiteral("episodiosTotales"))
                .toInt(&episodiosTotalesValidos);
            bool puntuacionValida = false;
            entrada.puntuacion = registro.value(QStringLiteral("puntuacion")).toInt(&puntuacionValida);

            const QString fecha = registro.value(QStringLiteral("ultimaActualizacion")).toString();
            entrada.ultimaActualizacion = QDateTime::fromString(fecha, Qt::ISODateWithMs);
            if (!entrada.ultimaActualizacion.isValid())
                entrada.ultimaActualizacion = QDateTime::fromString(fecha, Qt::ISODate);

            if (entrada.identificador.isEmpty() || !identificadorAniListValido ||
                !identificadorEntradaAniListValido || !estadoValido || !episodiosVistosValidos ||
                !episodiosTotalesValidos || !puntuacionValida || estado < 0 || estado > 4 ||
                !entrada.ultimaActualizacion.isValid())
                continue;

            entrada.estado = static_cast<EstadoListaAnime>(estado);
            QString error;
            if (!Validar(entrada, &error))
                continue;

            const QString claveTitulo = ClaveTitulo(entrada.titulo);
            if (identificadores.contains(entrada.identificador) || titulos.contains(claveTitulo))
                continue;

            identificadores.insert(entrada.identificador);
            titulos.insert(claveTitulo);
            entradas_.append(std::move(entrada));
        }
    }

    bool ListaAnime::Guardar(const QVector<EntradaListaAnime>& entradas, QString* error)
    {
        const QString clave = QString::fromLatin1(ClaveListaAnime);
        const bool existia = configuracion_.Contiene(clave);
        const QVariant anterior = configuracion_.Obtener(clave);
        configuracion_.Establecer(clave, SerializarEntradas(entradas));

        QString errorGuardado;
        if (configuracion_.Sincronizar(&errorGuardado))
            return true;

        if (existia)
            configuracion_.Establecer(clave, anterior);
        else
            configuracion_.Eliminar(clave);

        QString errorRestauracion;
        (void)configuracion_.Sincronizar(&errorRestauracion);
        if (error)
            *error = errorGuardado;
        return false;
    }

    bool ListaAnime::Validar(const EntradaListaAnime& entrada, QString* error)
    {
        const int estado = static_cast<int>(entrada.estado);
        if (entrada.titulo.trimmed().isEmpty())
        {
            if (error)
                *error = QStringLiteral("El título del anime no puede estar vacío.");
            return false;
        }
        if (estado < 0 || estado > 4)
        {
            if (error)
                *error = QStringLiteral("El estado seleccionado no es válido.");
            return false;
        }
        if (entrada.episodiosVistos < 0 || entrada.episodiosTotales < 0 ||
            (entrada.episodiosTotales > 0 && entrada.episodiosVistos > entrada.episodiosTotales))
        {
            if (error)
                *error = QStringLiteral("El progreso debe ser válido y no puede superar el total de episodios conocido.");
            return false;
        }
        if (entrada.identificadorAniList < 0 || entrada.identificadorEntradaAniList < 0 ||
            ((entrada.identificadorAniList == 0) != (entrada.identificadorEntradaAniList == 0)))
        {
            if (error)
                *error = QStringLiteral("La vinculación con AniList no contiene identificadores coherentes.");
            return false;
        }
        if (entrada.puntuacion < -1 || entrada.puntuacion > 10)
        {
            if (error)
                *error = QStringLiteral("La puntuación debe estar entre 0 y 10, o quedar sin puntuar.");
            return false;
        }

        if (error)
            error->clear();
        return true;
    }
}
