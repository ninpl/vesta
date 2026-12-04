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

            if (entrada.identificador.isEmpty() || !estadoValido || !episodiosVistosValidos ||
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
