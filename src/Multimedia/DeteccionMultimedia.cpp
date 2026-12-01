#include "Multimedia/DeteccionMultimedia.h"

#include <utility>

#include <QFile>
#include <QFileInfo>
#include <QIODevice>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QJsonValue>
#include <QRegularExpression>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <array>
#include <vector>
#endif

namespace Multimedia
{
    namespace
    {
        bool CoincidePatron(const QString& patron, const QString& valor)
        {
            if (patron.isEmpty() || valor.isEmpty())
                return false;

            if (!patron.startsWith(u'^'))
                return QString::compare(patron, valor, Qt::CaseInsensitive) == 0;

            const QRegularExpression expresion(
                patron, QRegularExpression::CaseInsensitiveOption
            );
            if (!expresion.isValid())
                return false;

            const auto coincidencia = expresion.match(valor);
            return coincidencia.hasMatch() &&
                coincidencia.capturedStart() == 0 &&
                coincidencia.capturedLength() == valor.size();
        }

        bool LeerLista(const QJsonValue& valor, QStringList& salida)
        {
            if (!valor.isArray())
                return false;

            const QJsonArray elementos = valor.toArray();
            if (elementos.isEmpty())
                return false;

            for (const QJsonValue& elemento : elementos)
            {
                if (!elemento.isString())
                    return false;

                const QString texto = elemento.toString().trimmed();
                if (texto.isEmpty())
                    return false;

                if (texto.startsWith(u'^'))
                {
                    const QRegularExpression expresion(
                        texto, QRegularExpression::CaseInsensitiveOption
                    );
                    if (!expresion.isValid())
                        return false;
                }

                salida.push_back(texto);
            }

            return true;
        }

#ifdef Q_OS_WIN
        struct ContextoEnumeracion
        {
            const QVector<PerfilMultimedia>& perfiles;
            ResultadoDeteccionMultimedia& resultado;
        };

        BOOL CALLBACK EnumerarVentana(const HWND ventana, const LPARAM parametro)
        {
            auto& contexto = *reinterpret_cast<ContextoEnumeracion*>(parametro);

            if (!::IsWindowVisible(ventana))
                return TRUE;

            const LONG_PTR estiloExtendido = ::GetWindowLongPtrW(ventana, GWL_EXSTYLE);
            if ((estiloExtendido & WS_EX_TOOLWINDOW) != 0)
                return TRUE;

            ++contexto.resultado.ventanasExaminadas;

            DWORD idProceso = 0;
            ::GetWindowThreadProcessId(ventana, &idProceso);
            if (idProceso == 0)
                return TRUE;

            HANDLE proceso = ::OpenProcess(
                PROCESS_QUERY_LIMITED_INFORMATION, FALSE, idProceso
            );
            if (!proceso)
                return TRUE;

            std::vector<wchar_t> ruta(32768);
            DWORD longitudRuta = static_cast<DWORD>(ruta.size());
            const BOOL rutaObtenida = ::QueryFullProcessImageNameW(
                proceso, 0, ruta.data(), &longitudRuta
            );
            ::CloseHandle(proceso);

            if (!rutaObtenida || longitudRuta == 0)
                return TRUE;

            const QString rutaEjecutable = QString::fromWCharArray(
                ruta.data(), static_cast<qsizetype>(longitudRuta)
            );
            const QString ejecutable = QFileInfo(rutaEjecutable).completeBaseName();
            if (ejecutable.isEmpty())
                return TRUE;

            std::array<wchar_t, 256> nombreClase{};
            const int longitudClase = ::GetClassNameW(
                ventana, nombreClase.data(), static_cast<int>(nombreClase.size())
            );
            if (longitudClase <= 0)
                return TRUE;

            const QString claseVentana = QString::fromWCharArray(
                nombreClase.data(), longitudClase
            );

            const int longitudTitulo = qBound(0, ::GetWindowTextLengthW(ventana), 32767);
            std::vector<wchar_t> titulo(static_cast<size_t>(longitudTitulo) + 1);
            const int caracteresTitulo = ::GetWindowTextW(
                ventana, titulo.data(), static_cast<int>(titulo.size())
            );
            const QString tituloVentana = caracteresTitulo > 0
                ? QString::fromWCharArray(titulo.data(), caracteresTitulo)
                : QString();

            for (const PerfilMultimedia& perfil : contexto.perfiles)
            {
                if (!DeteccionMultimedia::Coincide(perfil, ejecutable, claseVentana))
                    continue;

                contexto.resultado.instancias.push_back({
                    perfil.nombre,
                    perfil.tipo,
                    static_cast<quint32>(idProceso),
                    reinterpret_cast<quintptr>(ventana),
                    ejecutable,
                    rutaEjecutable,
                    claseVentana,
                    tituloVentana,
                    DeteccionMultimedia::ExtraerTituloMultimedia(perfil, tituloVentana)
                });
                break;
            }

            return TRUE;
        }
#endif
    }

    ResultadoCargaCatalogo DeteccionMultimedia::CargarDesdeRecurso()
    {
        QFile archivo(QStringLiteral(":/Datos/ReproductoresMultimedia.json"));
        if (!archivo.open(QIODevice::ReadOnly))
            return {false, 0, archivo.errorString()};

        return Cargar(archivo.readAll());
    }

    ResultadoCargaCatalogo DeteccionMultimedia::Cargar(const QByteArray& contenido)
    {
        ResultadoCargaCatalogo resultado;
        QJsonParseError errorJson;
        const QJsonDocument documento = QJsonDocument::fromJson(contenido, &errorJson);

        if (errorJson.error != QJsonParseError::NoError || !documento.isObject())
        {
            resultado.error = QStringLiteral("El catálogo no contiene un objeto JSON válido: %1")
                .arg(errorJson.errorString());
            return resultado;
        }

        const QJsonObject raiz = documento.object();
        if (raiz.value(QStringLiteral("formato")).toInt(-1) != 1)
        {
            resultado.error = QStringLiteral("La versión del formato del catálogo no es compatible.");
            return resultado;
        }

        const QJsonValue valorPerfiles = raiz.value(QStringLiteral("perfiles"));
        if (!valorPerfiles.isArray() || valorPerfiles.toArray().isEmpty())
        {
            resultado.error = QStringLiteral("El catálogo no contiene perfiles.");
            return resultado;
        }

        QVector<PerfilMultimedia> nuevosPerfiles;
        const QJsonArray perfiles = valorPerfiles.toArray();
        nuevosPerfiles.reserve(perfiles.size());

        for (qsizetype i = 0; i < perfiles.size(); ++i)
        {
            const QJsonValue valorPerfil = perfiles.at(i);
            if (!valorPerfil.isObject())
            {
                resultado.error = QStringLiteral("El perfil %1 no es un objeto JSON.").arg(i);
                return resultado;
            }

            const QJsonObject objeto = valorPerfil.toObject();
            const QString nombre = objeto.value(QStringLiteral("nombre")).toString().trimmed();
            const QString tipo = objeto.value(QStringLiteral("tipo")).toString();
            if (nombre.isEmpty() ||
                (tipo != QStringLiteral("reproductor") && tipo != QStringLiteral("navegador")))
            {
                resultado.error = QStringLiteral("El perfil %1 tiene un nombre o tipo no válido.").arg(i);
                return resultado;
            }

            PerfilMultimedia perfil;
            perfil.nombre = nombre;
            perfil.tipo = tipo == QStringLiteral("navegador")
                ? TipoAplicacionMultimedia::Navegador
                : TipoAplicacionMultimedia::Reproductor;

            if (!LeerLista(objeto.value(QStringLiteral("ventanas")), perfil.clasesVentana) ||
                !LeerLista(objeto.value(QStringLiteral("ejecutables")), perfil.ejecutables))
            {
                resultado.error = QStringLiteral(
                    "El perfil %1 debe definir clases de ventana y ejecutables válidos."
                ).arg(i);
                return resultado;
            }

            const QJsonValue valorFormatoTitulo = objeto.value(QStringLiteral("formatoTitulo"));
            if (!valorFormatoTitulo.isUndefined())
            {
                if (!valorFormatoTitulo.isString())
                {
                    resultado.error = QStringLiteral("El formato del título del perfil %1 no es texto.").arg(i);
                    return resultado;
                }

                const QString formatoTitulo = valorFormatoTitulo.toString();
                if (!formatoTitulo.isEmpty())
                {
                    perfil.formatoTitulo = QRegularExpression(formatoTitulo);
                    if (!perfil.formatoTitulo.isValid())
                    {
                        resultado.error = QStringLiteral("El formato del título del perfil %1 no es válido.").arg(i);
                        return resultado;
                    }
                }
            }

            nuevosPerfiles.push_back(std::move(perfil));
        }

        perfiles_ = std::move(nuevosPerfiles);
        resultado.correcto = true;
        resultado.perfilesCargados = perfiles_.size();
        return resultado;
    }

    bool DeteccionMultimedia::Coincide(
        const PerfilMultimedia& perfil,
        const QString& ejecutable,
        const QString& claseVentana)
    {
        if (ejecutable.isEmpty() || claseVentana.isEmpty())
            return false;

        bool ejecutableCoincide = false;
        for (const QString& patron : perfil.ejecutables)
        {
            if (CoincidePatron(patron, ejecutable))
            {
                ejecutableCoincide = true;
                break;
            }
        }

        if (!ejecutableCoincide)
            return false;

        for (const QString& patron : perfil.clasesVentana)
        {
            if (CoincidePatron(patron, claseVentana))
                return true;
        }

        return false;
    }

    QString DeteccionMultimedia::ExtraerTituloMultimedia(
        const PerfilMultimedia& perfil, const QString& tituloVentana)
    {
        if (perfil.formatoTitulo.pattern().isEmpty())
            return tituloVentana;

        const auto coincidencia = perfil.formatoTitulo.match(tituloVentana);
        if (!coincidencia.hasMatch() || coincidencia.capturedStart() != 0 ||
            coincidencia.capturedLength() != tituloVentana.size())
            return tituloVentana;

        for (qsizetype i = 1; i <= coincidencia.lastCapturedIndex(); ++i)
        {
            const QString captura = coincidencia.captured(i);
            if (!captura.isEmpty())
                return captura;
        }

        return {};
    }

    ResultadoDeteccionMultimedia DeteccionMultimedia::Detectar() const
    {
        ResultadoDeteccionMultimedia resultado;
        if (perfiles_.isEmpty())
        {
            resultado.error = QStringLiteral("Primero debe cargarse el catálogo de aplicaciones multimedia.");
            return resultado;
        }

#ifdef Q_OS_WIN
        resultado.soportado = true;
        ContextoEnumeracion contexto{perfiles_, resultado};
        ::SetLastError(ERROR_SUCCESS);

        if (!::EnumWindows(EnumerarVentana, reinterpret_cast<LPARAM>(&contexto)))
        {
            const DWORD codigoError = ::GetLastError();
            resultado.error = codigoError == ERROR_SUCCESS
                ? QStringLiteral("No se pudieron enumerar las ventanas de Windows.")
                : QStringLiteral("EnumWindows falló con el código %1.").arg(codigoError);
            return resultado;
        }

        resultado.correcto = true;
#else
        resultado.error = QStringLiteral(
            "La detección de procesos y ventanas solo está disponible en Windows."
        );
#endif
        return resultado;
    }

    const QVector<PerfilMultimedia>& DeteccionMultimedia::Perfiles() const noexcept
    {
        return perfiles_;
    }
}
