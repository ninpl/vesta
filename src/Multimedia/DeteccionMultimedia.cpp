#include "Multimedia/DeteccionMultimedia.h"

#include <cstddef>
#include <memory>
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
#include <QSet>
#include <QUrl>
#include <QUrlQuery>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <objbase.h>
#include <oleauto.h>
#include <uiautomation.h>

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


        TipoArchivoMultimedia ClasificarArchivo(const QString& extension)
        {
            static const QSet<QString> extensionesVideo{
                QStringLiteral("3g2"), QStringLiteral("3gp"), QStringLiteral("asf"),
                QStringLiteral("avi"), QStringLiteral("divx"), QStringLiteral("flv"),
                QStringLiteral("m2ts"), QStringLiteral("m2v"), QStringLiteral("m4v"),
                QStringLiteral("mkv"), QStringLiteral("mov"), QStringLiteral("mp4"),
                QStringLiteral("mpe"), QStringLiteral("mpeg"), QStringLiteral("mpg"),
                QStringLiteral("mts"), QStringLiteral("mxf"), QStringLiteral("ogm"),
                QStringLiteral("ogv"), QStringLiteral("qt"), QStringLiteral("rm"),
                QStringLiteral("rmvb"), QStringLiteral("ts"), QStringLiteral("vob"),
                QStringLiteral("webm"), QStringLiteral("wmv"), QStringLiteral("wtv")
            };
            static const QSet<QString> extensionesAudio{
                QStringLiteral("aac"), QStringLiteral("ac3"), QStringLiteral("aif"),
                QStringLiteral("aiff"), QStringLiteral("alac"), QStringLiteral("amr"),
                QStringLiteral("ape"), QStringLiteral("au"), QStringLiteral("caf"),
                QStringLiteral("dff"), QStringLiteral("dsf"), QStringLiteral("flac"),
                QStringLiteral("m4a"), QStringLiteral("mid"), QStringLiteral("midi"),
                QStringLiteral("mka"), QStringLiteral("mp2"), QStringLiteral("mp3"),
                QStringLiteral("mpc"), QStringLiteral("ogg"), QStringLiteral("opus"),
                QStringLiteral("tak"), QStringLiteral("tta"), QStringLiteral("wav"),
                QStringLiteral("wma"), QStringLiteral("wv")
            };
            static const QSet<QString> extensionesSubtitulo{
                QStringLiteral("ass"), QStringLiteral("idx"), QStringLiteral("lrc"),
                QStringLiteral("mpl"), QStringLiteral("sami"), QStringLiteral("scc"),
                QStringLiteral("sbv"), QStringLiteral("smi"), QStringLiteral("srt"),
                QStringLiteral("ssa"), QStringLiteral("sub"), QStringLiteral("sup"),
                QStringLiteral("vtt")
            };

            if (extensionesVideo.contains(extension))
                return TipoArchivoMultimedia::Video;
            if (extensionesAudio.contains(extension))
                return TipoArchivoMultimedia::Audio;
            if (extensionesSubtitulo.contains(extension))
                return TipoArchivoMultimedia::Subtitulo;

            return TipoArchivoMultimedia::Auxiliar;
        }


        QString SeleccionarTituloNavegador(
            const InstanciaMultimedia& instancia,
            const ResultadoConsultaNavegador& consulta,
            const QUrl& url)
        {
            QString titulo;
            for (const PestanaNavegador& pestana : consulta.pestanas)
            {
                if (pestana.seleccionada && !pestana.titulo.trimmed().isEmpty())
                {
                    titulo = pestana.titulo.trimmed();
                    break;
                }
            }

            if (titulo.isEmpty())
                titulo = consulta.tituloVentana.trimmed();
            if (titulo.isEmpty())
                titulo = instancia.tituloMultimedia.trimmed();

            const QString dominio = url.host(QUrl::FullyEncoded).toLower();
            const QStringList etiquetasDominio = dominio.split(
                QLatin1Char('.'), Qt::SkipEmptyParts
            );
            const QString etiquetaDominio = etiquetasDominio.size() >= 2
                ? etiquetasDominio.at(etiquetasDominio.size() - 2)
                : QString();

            QStringList sufijos;
            if (!instancia.nombre.trimmed().isEmpty())
                sufijos.push_back(instancia.nombre.trimmed());
            if (!etiquetaDominio.isEmpty() && etiquetaDominio != QStringLiteral("www"))
                sufijos.push_back(etiquetaDominio);

            for (const QString& sufijo : sufijos)
            {
                for (const QString& separador : {QStringLiteral(" - "), QStringLiteral(" | "), QStringLiteral(" — ")})
                {
                    const QString final = separador + sufijo;
                    if (titulo.endsWith(final, Qt::CaseInsensitive))
                    {
                        titulo.chop(final.size());
                        titulo = titulo.trimmed();
                        break;
                    }
                }
            }

            return titulo;
        }

        bool EsRutaDeVideo(const QUrl& url)
        {
            static const QSet<QString> rutasVideo{
                QStringLiteral("watch"), QStringLiteral("video"), QStringLiteral("videos"),
                QStringLiteral("episode"), QStringLiteral("episodes"), QStringLiteral("stream"),
                QStringLiteral("embed"), QStringLiteral("player"), QStringLiteral("playback"),
                QStringLiteral("shorts"), QStringLiteral("live")
            };

            const QStringList segmentos = url.path(QUrl::PrettyDecoded)
                .split(QLatin1Char('/'), Qt::SkipEmptyParts);
            if (segmentos.isEmpty())
                return false;

            bool hayRutaDeVideo = false;
            for (qsizetype i = 0; i < segmentos.size(); ++i)
            {
                if (!rutasVideo.contains(segmentos.at(i).toLower()))
                    continue;

                hayRutaDeVideo = true;
                if (i + 1 < segmentos.size())
                    return true;
            }

            if (!hayRutaDeVideo)
                return false;

            const QUrlQuery consulta(url);
            static const QStringList parametrosVideo{
                QStringLiteral("v"), QStringLiteral("video"), QStringLiteral("video_id"),
                QStringLiteral("episode"), QStringLiteral("episode_id"), QStringLiteral("content_id")
            };
            for (const QString& parametro : parametrosVideo)
                if (consulta.hasQueryItem(parametro) && !consulta.queryItemValue(parametro).isEmpty())
                    return true;

            return false;
        }

        bool EsArchivoMultimediaDirecto(const QUrl& url)
        {
            static const QSet<QString> extensionesVideo{
                QStringLiteral("avi"), QStringLiteral("m4v"), QStringLiteral("mkv"),
                QStringLiteral("mov"), QStringLiteral("mp4"), QStringLiteral("mpe"),
                QStringLiteral("mpeg"), QStringLiteral("mpg"), QStringLiteral("m2ts"),
                QStringLiteral("ogv"), QStringLiteral("ts"), QStringLiteral("webm"),
                QStringLiteral("wmv"), QStringLiteral("m3u8"), QStringLiteral("mpd")
            };
            return extensionesVideo.contains(QFileInfo(url.path()).suffix().toLower());
        }

        QString TituloDesdeRuta(const QUrl& url)
        {
            static const QSet<QString> segmentosGenericos{
                QStringLiteral("watch"), QStringLiteral("video"), QStringLiteral("videos"),
                QStringLiteral("episode"), QStringLiteral("episodes"), QStringLiteral("stream"),
                QStringLiteral("embed"), QStringLiteral("player"), QStringLiteral("playback"),
                QStringLiteral("shorts"), QStringLiteral("live"), QStringLiteral("watching")
            };

            const QStringList segmentos = url.path(QUrl::PrettyDecoded)
                .split(QLatin1Char('/'), Qt::SkipEmptyParts);
            for (qsizetype i = segmentos.size(); i > 0; --i)
            {
                const QString segmento = segmentos.at(i - 1).trimmed();
                const QString minusculas = segmento.toLower();
                if (segmento.isEmpty() || segmentosGenericos.contains(minusculas))
                    continue;

                static const QRegularExpression identificador(
                    R"(^[a-z0-9]{8,}$)", QRegularExpression::CaseInsensitiveOption
                );
                if (identificador.match(segmento).hasMatch())
                    continue;

                QString titulo = segmento;
                titulo.replace(u'-', u' ');
                titulo.replace(u'_', u' ');
                titulo = titulo.simplified();
                if (!titulo.isEmpty() && Texto::AnalizadorNombres::Analizar(titulo).EsValido())
                    return titulo;
            }

            return {};
        }

#ifdef Q_OS_WIN

        struct CerrarManejadorWindows
        {
            void operator()(void* manejador) const noexcept
            {
                if (manejador)
                    ::CloseHandle(manejador);
            }
        };

        using ManejadorWindows = std::unique_ptr<void, CerrarManejadorWindows>;

        struct EntradaManejadorSistema
        {
            PVOID objeto;
            ULONG_PTR idProceso;
            HANDLE manejador;
            ULONG accesoConcedido;
            USHORT indiceTraza;
            USHORT indiceTipo;
            ULONG atributos;
            ULONG reservado;
        };

        struct CabeceraTablaManejadores
        {
            ULONG_PTR cantidad;
            ULONG_PTR reservado;
        };

        using ConsultarInformacionSistema = LONG (NTAPI*)(
            ULONG clase, PVOID informacion, ULONG longitud, PULONG longitudDevuelta
        );

        // SystemExtendedHandleInformation: API nativa de Windows, resuelta dinámicamente.
        constexpr ULONG ClaseInformacionManejadoresExtendida = 64;
        constexpr LONG EstadoLongitudInsuficiente = static_cast<LONG>(0xC0000004U);
        constexpr LONG EstadoBufferInsuficiente = static_cast<LONG>(0xC0000023U);
        constexpr ULONG CapacidadInicialTabla = 1U << 20;
        constexpr ULONG CapacidadMaximaTabla = 1U << 27;

        QString TextoErrorWindows(const QString& operacion, const DWORD codigo)
        {
            return QStringLiteral("%1 (error de Windows %2).").arg(operacion).arg(codigo);
        }

        bool ConsultarTablaManejadores(
            ConsultarInformacionSistema consulta,
            std::vector<std::byte>& tabla,
            QString& error)
        {
            ULONG capacidad = CapacidadInicialTabla;

            while (capacidad <= CapacidadMaximaTabla)
            {
                tabla.resize(capacidad);
                ULONG longitudDevuelta = 0;
                const LONG estado = consulta(
                    ClaseInformacionManejadoresExtendida,
                    tabla.data(),
                    capacidad,
                    &longitudDevuelta
                );

                if (estado >= 0)
                    return true;

                if (estado != EstadoLongitudInsuficiente && estado != EstadoBufferInsuficiente)
                {
                    const QString codigo = QString::number(static_cast<quint32>(estado), 16)
                        .rightJustified(8, QLatin1Char('0'));
                    error = QStringLiteral("NtQuerySystemInformation falló (NTSTATUS 0x%1).")
                        .arg(codigo);
                    return false;
                }

                const ULONG siguiente = longitudDevuelta > capacidad
                    ? longitudDevuelta
                    : capacidad * 2;

                if (siguiente <= capacidad || siguiente > CapacidadMaximaTabla)
                    break;

                capacidad = siguiente;
            }

            error = QStringLiteral(
                "La tabla de manejadores de Windows supera el límite de memoria permitido."
            );
            return false;
        }

        QString ObtenerRutaFinalManejador(HANDLE manejador)
        {
            constexpr DWORD CapacidadMaximaRuta = 32768;
            DWORD capacidad = 512;

            while (capacidad <= CapacidadMaximaRuta)
            {
                std::vector<wchar_t> buffer(capacidad);
                const DWORD longitud = ::GetFinalPathNameByHandleW(
                    manejador,
                    buffer.data(),
                    capacidad,
                    FILE_NAME_NORMALIZED | VOLUME_NAME_DOS
                );

                if (longitud == 0)
                    return {};

                if (longitud < capacidad)
                {
                    QString ruta = QString::fromWCharArray(buffer.data(), static_cast<qsizetype>(longitud));
                    if (ruta.startsWith(QStringLiteral("\\\\?\\UNC\\"), Qt::CaseInsensitive))
                        ruta = QStringLiteral("\\\\") + ruta.mid(8);
                    else if (ruta.startsWith(QStringLiteral("\\\\?\\"), Qt::CaseInsensitive) &&
                        ruta.size() > 6 && ruta.at(4).isLetter() && ruta.at(5) == u':' &&
                        ruta.at(6) == u'\\')
                        ruta = ruta.mid(4);

                    return ruta;
                }

                if (longitud >= CapacidadMaximaRuta)
                    return {};

                capacidad = longitud + 1;
            }

            return {};
        }

        bool TieneAccesoDeLectura(const ULONG acceso)
        {
            constexpr ULONG DerechosLectura = FILE_READ_DATA | FILE_READ_ATTRIBUTES;
            constexpr ULONG DerechosEscritura =
                FILE_WRITE_DATA | FILE_APPEND_DATA | FILE_WRITE_EA | FILE_WRITE_ATTRIBUTES;

            return (acceso & DerechosLectura) != 0 && (acceso & DerechosEscritura) == 0;
        }

        struct ContextoEnumeracion
        {
            const DeteccionMultimedia& detector;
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
                if (contexto.detector.EstaPerfilDesactivado(perfil.nombre) ||
                    !DeteccionMultimedia::Coincide(perfil, ejecutable, claseVentana))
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


        template<typename T>
        struct LiberarInterfazCOM
        {
            void operator()(T* interfaz) const noexcept
            {
                if (interfaz)
                    interfaz->Release();
            }
        };

        template<typename T>
        using InterfazCOM = std::unique_ptr<T, LiberarInterfazCOM<T>>;

        struct FinalizarCOM
        {
            bool necesario{};

            ~FinalizarCOM()
            {
                if (necesario)
                    ::CoUninitialize();
            }
        };

        QString ErrorUIAutomation(const QString& operacion, const HRESULT codigo)
        {
            const QString hexadecimal = QString::number(
                static_cast<quint32>(codigo), 16
            ).rightJustified(8, QLatin1Char('0'));
            return QStringLiteral("%1 falló (HRESULT 0x%2).").arg(operacion, hexadecimal);
        }

        QString LeerNombreAccesible(IUIAutomationElement* elemento)
        {
            BSTR texto = nullptr;
            if (FAILED(elemento->get_CurrentName(&texto)) || !texto)
                return {};

            const QString nombre = QString::fromWCharArray(
                texto, static_cast<qsizetype>(::SysStringLen(texto))
            );
            ::SysFreeString(texto);
            return nombre.trimmed();
        }

        bool PropiedadBooleana(
            IUIAutomationElement* elemento, const PROPERTYID propiedad, const bool esperado)
        {
            VARIANT valor{};
            ::VariantInit(&valor);
            const HRESULT estado = elemento->GetCurrentPropertyValue(propiedad, &valor);
            const bool coincide = SUCCEEDED(estado) && valor.vt == VT_BOOL &&
                (valor.boolVal != VARIANT_FALSE) == esperado;
            ::VariantClear(&valor);
            return coincide;
        }

        bool EsBarraDireccionAccesible(IUIAutomationElement* elemento)
        {
            return PropiedadBooleana(elemento, UIA_IsEnabledPropertyId, true) &&
                PropiedadBooleana(elemento, UIA_IsKeyboardFocusablePropertyId, true) &&
                PropiedadBooleana(elemento, UIA_IsValuePatternAvailablePropertyId, true) &&
                PropiedadBooleana(elemento, UIA_ValueIsReadOnlyPropertyId, false);
        }

        QString LeerValorAccesible(IUIAutomationElement* elemento)
        {
            IUIAutomationValuePattern* patronRaw = nullptr;
            if (FAILED(elemento->GetCurrentPatternAs(
                UIA_ValuePatternId, IID_IUIAutomationValuePattern,
                reinterpret_cast<void**>(&patronRaw)
            )))
                return {};

            InterfazCOM<IUIAutomationValuePattern> patron(patronRaw);
            if (!patron)
                return {};

            BSTR texto = nullptr;
            if (FAILED(patron->get_CurrentValue(&texto)) || !texto)
                return {};

            const QString valor = QString::fromWCharArray(
                texto, static_cast<qsizetype>(::SysStringLen(texto))
            );
            ::SysFreeString(texto);
            return valor.trimmed();
        }

        bool EstaPestanaSeleccionada(IUIAutomationElement* elemento)
        {
            IUIAutomationSelectionItemPattern* patronRaw = nullptr;
            if (FAILED(elemento->GetCurrentPatternAs(
                UIA_SelectionItemPatternId, IID_IUIAutomationSelectionItemPattern,
                reinterpret_cast<void**>(&patronRaw)
            )))
                return false;

            InterfazCOM<IUIAutomationSelectionItemPattern> patron(patronRaw);
            if (!patron)
                return false;

            BOOL seleccionada = FALSE;
            return SUCCEEDED(patron->get_CurrentIsSelected(&seleccionada)) &&
                seleccionada != FALSE;
        }

        void RecorrerArbolNavegador(
            IUIAutomationTreeWalker* recorrido,
            IUIAutomationElement* padre,
            const qsizetype profundidad,
            ResultadoConsultaNavegador& resultado)
        {
            constexpr qsizetype ProfundidadMaxima = 12;
            constexpr qsizetype ElementosMaximos = 128;

            if (profundidad >= ProfundidadMaxima)
            {
                resultado.exploracionLimitada = true;
                return;
            }

            IUIAutomationElement* primerHijoRaw = nullptr;
            if (FAILED(recorrido->GetFirstChildElement(padre, &primerHijoRaw)))
                return;

            InterfazCOM<IUIAutomationElement> hijo(primerHijoRaw);
            while (hijo)
            {
                if (resultado.elementosInspeccionados >= ElementosMaximos)
                {
                    resultado.exploracionLimitada = true;
                    break;
                }

                ++resultado.elementosInspeccionados;
                CONTROLTYPEID tipoControl = 0;
                hijo->get_CurrentControlType(&tipoControl);

                bool recorrerHijos = true;
                if (tipoControl == UIA_DocumentControlTypeId ||
                    tipoControl == UIA_MenuBarControlTypeId ||
                    tipoControl == UIA_TitleBarControlTypeId)
                {
                    // El contenido del documento no forma parte de la interfaz del navegador.
                    recorrerHijos = false;
                }
                else if (tipoControl == UIA_EditControlTypeId ||
                    tipoControl == UIA_ComboBoxControlTypeId)
                {
                    if (resultado.direccion.isEmpty() && EsBarraDireccionAccesible(hijo.get()))
                    {
                        resultado.direccion = LeerValorAccesible(hijo.get());
                        recorrerHijos = false;
                    }
                }
                else if (tipoControl == UIA_TabItemControlTypeId)
                {
                    const QString titulo = LeerNombreAccesible(hijo.get());
                    if (!titulo.isEmpty())
                        resultado.pestanas.push_back({titulo, EstaPestanaSeleccionada(hijo.get())});
                    recorrerHijos = false;
                }

                if (recorrerHijos)
                    RecorrerArbolNavegador(recorrido, hijo.get(), profundidad + 1, resultado);

                IUIAutomationElement* siguienteRaw = nullptr;
                if (FAILED(recorrido->GetNextSiblingElement(hijo.get(), &siguienteRaw)))
                    break;
                hijo.reset(siguienteRaw);
            }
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
        ContextoEnumeracion contexto{*this, perfiles_, resultado};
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

    ResultadoSeleccionInstanciaMultimedia DeteccionMultimedia::SeleccionarInstancia(
        const ResultadoDeteccionMultimedia& deteccion,
        const quintptr identificadorVentanaAnterior,
        const quint32 idProcesoAnterior)
    {
        ResultadoSeleccionInstanciaMultimedia resultado;
        if (!deteccion.soportado || !deteccion.correcto)
        {
            resultado.error = deteccion.error.isEmpty()
                ? QStringLiteral("No hay una detección válida de aplicaciones multimedia.")
                : deteccion.error;
            return resultado;
        }

        resultado.correcto = true;
        if (deteccion.instancias.isEmpty())
            return resultado;

        if (identificadorVentanaAnterior != 0)
        {
            for (const InstanciaMultimedia& instancia : deteccion.instancias)
            {
                if (instancia.identificadorVentana != identificadorVentanaAnterior ||
                    (idProcesoAnterior != 0 && instancia.idProceso != idProcesoAnterior))
                    continue;

                resultado.instancia = instancia;
                resultado.seleccionada = true;
                resultado.conservada = true;
                return resultado;
            }
        }

        resultado.instancia = deteccion.instancias.front();
        resultado.seleccionada = true;
        return resultado;
    }

    ResultadoSeguimientoMultimedia SeguimientoMultimedia::Actualizar(
        const ResultadoDeteccionMultimedia& deteccion)
    {
        ResultadoSeguimientoMultimedia resultado;
        const ResultadoSeleccionInstanciaMultimedia seleccion =
            DeteccionMultimedia::SeleccionarInstancia(
                deteccion,
                tieneInstancia_ ? instancia_.identificadorVentana : 0,
                tieneInstancia_ ? instancia_.idProceso : 0
            );

        if (!seleccion.correcto)
        {
            resultado.error = seleccion.error;
            resultado.tieneInstancia = tieneInstancia_;
            return resultado;
        }

        resultado.correcto = true;
        if (!seleccion.seleccionada)
        {
            if (tieneInstancia_)
            {
                resultado.cambio = CambioSeguimientoMultimedia::Finalizado;
                Reiniciar();
            }
            return resultado;
        }

        if (!tieneInstancia_)
            resultado.cambio = CambioSeguimientoMultimedia::Iniciado;
        else if (!seleccion.conservada)
            resultado.cambio = CambioSeguimientoMultimedia::Sustituido;

        instancia_ = seleccion.instancia;
        tieneInstancia_ = true;
        resultado.tieneInstancia = true;
        return resultado;
    }

    void SeguimientoMultimedia::Reiniciar()
    {
        instancia_ = {};
        tieneInstancia_ = false;
    }

    const InstanciaMultimedia* SeguimientoMultimedia::InstanciaActual() const noexcept
    {
        return tieneInstancia_ ? &instancia_ : nullptr;
    }

    ResultadoArchivosAbiertos DeteccionMultimedia::EnumerarArchivosAbiertos(
        const quint32 idProceso) const
    {
        ResultadoArchivosAbiertos resultado;
#ifdef Q_OS_WIN
        resultado.soportado = true;
        if (idProceso == 0)
        {
            resultado.error = QStringLiteral("El identificador del proceso no es válido.");
            return resultado;
        }

        const HMODULE ntdll = ::GetModuleHandleW(L"ntdll.dll");
        const auto consultar = ntdll
            ? reinterpret_cast<ConsultarInformacionSistema>(
                ::GetProcAddress(ntdll, "NtQuerySystemInformation")
            )
            : nullptr;
        if (!consultar)
        {
            resultado.error = QStringLiteral("No está disponible NtQuerySystemInformation.");
            return resultado;
        }

        ManejadorWindows proceso(::OpenProcess(PROCESS_DUP_HANDLE, FALSE, idProceso));
        if (!proceso)
        {
            resultado.error = TextoErrorWindows(
                QStringLiteral("No se pudo abrir el proceso para consultar sus archivos"),
                ::GetLastError()
            );
            return resultado;
        }

        std::vector<std::byte> tabla;
        if (!ConsultarTablaManejadores(consultar, tabla, resultado.error))
            return resultado;

        if (tabla.size() < sizeof(CabeceraTablaManejadores))
        {
            resultado.error = QStringLiteral("La tabla de manejadores devuelta por Windows está incompleta.");
            return resultado;
        }

        const auto* cabecera = reinterpret_cast<const CabeceraTablaManejadores*>(tabla.data());
        const size_t desplazamiento = sizeof(CabeceraTablaManejadores);
        const size_t cantidadMaxima = (tabla.size() - desplazamiento) / sizeof(EntradaManejadorSistema);
        if (cabecera->cantidad > cantidadMaxima)
        {
            resultado.error = QStringLiteral("La tabla de manejadores de Windows contiene datos incoherentes.");
            return resultado;
        }

        const auto* entradas = reinterpret_cast<const EntradaManejadorSistema*>(
            tabla.data() + desplazamiento
        );
        QSet<QString> rutasVistas;

        for (ULONG_PTR i = 0; i < cabecera->cantidad; ++i)
        {
            const EntradaManejadorSistema& entrada = entradas[i];
            if (entrada.idProceso != static_cast<ULONG_PTR>(idProceso) ||
                !TieneAccesoDeLectura(entrada.accesoConcedido))
                continue;

            ++resultado.manejadoresInspeccionados;

            HANDLE manejadorDuplicado = nullptr;
            if (!::DuplicateHandle(
                proceso.get(),
                entrada.manejador,
                ::GetCurrentProcess(),
                &manejadorDuplicado,
                0,
                FALSE,
                DUPLICATE_SAME_ACCESS
            ))
                continue;

            ManejadorWindows archivo(manejadorDuplicado);
            if (::GetFileType(archivo.get()) != FILE_TYPE_DISK)
                continue;

            const QString ruta = ObtenerRutaFinalManejador(archivo.get());
            if (ruta.isEmpty())
                continue;

            const DWORD atributos = ::GetFileAttributesW(
                reinterpret_cast<LPCWSTR>(ruta.utf16())
            );
            if (atributos == INVALID_FILE_ATTRIBUTES ||
                (atributos & FILE_ATTRIBUTE_DIRECTORY) != 0)
                continue;

            const QString clave = ruta.toCaseFolded();
            if (rutasVistas.contains(clave))
                continue;

            rutasVistas.insert(clave);
            resultado.rutas.push_back(ruta);
        }

        resultado.correcto = true;
#else
        Q_UNUSED(idProceso);
        resultado.error = QStringLiteral(
            "La consulta de archivos abiertos solo está disponible en Windows."
        );
#endif
        return resultado;
    }



    ResultadoConsultaNavegador DeteccionMultimedia::ConsultarInformacionNavegador(
        const InstanciaMultimedia& instancia) const
    {
        ResultadoConsultaNavegador resultado;
#ifdef Q_OS_WIN
        resultado.soportado = true;

        if (instancia.tipo != TipoAplicacionMultimedia::Navegador)
        {
            resultado.error = QStringLiteral("La instancia indicada no es un navegador.");
            return resultado;
        }

        if (instancia.idProceso == 0 || instancia.identificadorVentana == 0)
        {
            resultado.error = QStringLiteral("La instancia no contiene un proceso y una ventana válidos.");
            return resultado;
        }

        const HWND ventana = reinterpret_cast<HWND>(instancia.identificadorVentana);
        if (!::IsWindow(ventana))
        {
            resultado.error = QStringLiteral("La ventana del navegador ya no existe.");
            return resultado;
        }

        DWORD idProceso = 0;
        ::GetWindowThreadProcessId(ventana, &idProceso);
        if (idProceso == 0 || idProceso != instancia.idProceso)
        {
            resultado.error = QStringLiteral("La ventana ya no pertenece al proceso detectado.");
            return resultado;
        }

        const HRESULT estadoCOM = ::CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        if (FAILED(estadoCOM) && estadoCOM != RPC_E_CHANGED_MODE)
        {
            resultado.error = ErrorUIAutomation(QStringLiteral("CoInitializeEx"), estadoCOM);
            return resultado;
        }
        const FinalizarCOM finalizar{SUCCEEDED(estadoCOM)};

        IUIAutomation* automatizacionRaw = nullptr;
        const HRESULT creacion = ::CoCreateInstance(
            CLSID_CUIAutomation, nullptr, CLSCTX_INPROC_SERVER,
            IID_IUIAutomation, reinterpret_cast<void**>(&automatizacionRaw)
        );
        InterfazCOM<IUIAutomation> automatizacion(automatizacionRaw);
        if (FAILED(creacion) || !automatizacion)
        {
            resultado.error = ErrorUIAutomation(QStringLiteral("CoCreateInstance de UI Automation"), creacion);
            return resultado;
        }

        IUIAutomation2* automatizacionAvanzadaRaw = nullptr;
        if (SUCCEEDED(automatizacion->QueryInterface(
            IID_IUIAutomation2, reinterpret_cast<void**>(&automatizacionAvanzadaRaw)
        )) && automatizacionAvanzadaRaw)
        {
            InterfazCOM<IUIAutomation2> automatizacionAvanzada(automatizacionAvanzadaRaw);
            automatizacionAvanzada->put_ConnectionTimeout(1000);
            automatizacionAvanzada->put_TransactionTimeout(1000);
        }

        IUIAutomationElement* ventanaAccesibleRaw = nullptr;
        const HRESULT obtencionVentana = automatizacion->ElementFromHandle(
            ventana, &ventanaAccesibleRaw
        );
        InterfazCOM<IUIAutomationElement> ventanaAccesible(ventanaAccesibleRaw);
        if (FAILED(obtencionVentana) || !ventanaAccesible)
        {
            resultado.error = ErrorUIAutomation(
                QStringLiteral("Obtener el elemento accesible de la ventana"), obtencionVentana
            );
            return resultado;
        }

        resultado.tituloVentana = LeerNombreAccesible(ventanaAccesible.get());
        if (resultado.tituloVentana.isEmpty())
            resultado.tituloVentana = instancia.tituloVentana;

        IUIAutomationTreeWalker* recorridoRaw = nullptr;
        const HRESULT obtencionRecorrido = automatizacion->get_ControlViewWalker(&recorridoRaw);
        InterfazCOM<IUIAutomationTreeWalker> recorrido(recorridoRaw);
        if (FAILED(obtencionRecorrido) || !recorrido)
        {
            resultado.error = ErrorUIAutomation(
                QStringLiteral("Obtener el recorrido de controles accesibles"), obtencionRecorrido
            );
            return resultado;
        }

        RecorrerArbolNavegador(recorrido.get(), ventanaAccesible.get(), 0, resultado);
        resultado.correcto = true;
#else
        Q_UNUSED(instancia);
        resultado.error = QStringLiteral(
            "La consulta de accesibilidad de navegadores solo está disponible en Windows."
        );
#endif
        return resultado;
    }


    ResultadoAnalisisNavegador DeteccionMultimedia::AnalizarContenidoNavegador(
        const InstanciaMultimedia& instancia,
        const ResultadoConsultaNavegador& consulta)
    {
        ResultadoAnalisisNavegador resultado;
        if (instancia.tipo != TipoAplicacionMultimedia::Navegador)
        {
            resultado.error = QStringLiteral("La instancia indicada no es un navegador.");
            return resultado;
        }

        if (!consulta.correcto)
        {
            resultado.error = consulta.error.isEmpty()
                ? QStringLiteral("No hay información accesible del navegador para analizar.")
                : consulta.error;
            return resultado;
        }

        const QString direccion = consulta.direccion.trimmed();
        if (direccion.isEmpty())
        {
            resultado.error = QStringLiteral("El navegador no ha proporcionado una dirección.");
            return resultado;
        }

        const QUrl url(direccion, QUrl::StrictMode);
        if (!url.isValid())
        {
            resultado.error = QStringLiteral("La dirección del navegador no es una URL válida.");
            return resultado;
        }

        const QString esquema = url.scheme().toLower();
        if ((esquema != QStringLiteral("http") && esquema != QStringLiteral("https")) ||
            url.host().isEmpty())
        {
            resultado.correcto = true;
            resultado.direccion = url.toString(QUrl::FullyEncoded);
            resultado.tituloContenido = SeleccionarTituloNavegador(instancia, consulta, url);
            if (!resultado.tituloContenido.isEmpty())
                resultado.nombre = Texto::AnalizadorNombres::Analizar(resultado.tituloContenido);
            return resultado;
        }

        resultado.correcto = true;
        resultado.direccion = url.toString(QUrl::FullyEncoded);
        resultado.dominio = url.host(QUrl::FullyEncoded).toLower();
        if (resultado.dominio.startsWith(QStringLiteral("www.")))
            resultado.dominio.remove(0, 4);

        resultado.tipo = EsArchivoMultimediaDirecto(url)
            ? TipoContenidoNavegador::ArchivoMultimedia
            : EsRutaDeVideo(url)
                ? TipoContenidoNavegador::VideoEnLinea
                : TipoContenidoNavegador::PaginaWeb;

        resultado.tituloContenido = SeleccionarTituloNavegador(instancia, consulta, url);
        if (resultado.tituloContenido.isEmpty() &&
            resultado.tipo != TipoContenidoNavegador::PaginaWeb)
            resultado.tituloContenido = TituloDesdeRuta(url);

        if (!resultado.tituloContenido.isEmpty())
            resultado.nombre = Texto::AnalizadorNombres::Analizar(resultado.tituloContenido);

        return resultado;
    }

    ResultadoAnalisisArchivosAbiertos DeteccionMultimedia::AnalizarArchivosAbiertos(
        const ResultadoArchivosAbiertos& archivos)
    {
        ResultadoAnalisisArchivosAbiertos resultado;
        if (!archivos.soportado || !archivos.correcto)
        {
            resultado.error = archivos.error.isEmpty()
                ? QStringLiteral("No hay una enumeración válida de archivos abiertos.")
                : archivos.error;
            return resultado;
        }

        resultado.archivos.reserve(archivos.rutas.size());
        for (const QString& ruta : archivos.rutas)
        {
            ArchivoAbiertoAnalizado archivo;
            archivo.ruta = ruta;
            archivo.nombre = Texto::AnalizadorNombres::Analizar(ruta);
            archivo.tipo = ClasificarArchivo(archivo.nombre.extension);
            resultado.archivos.push_back(std::move(archivo));
        }

        resultado.archivosAnalizados = resultado.archivos.size();

        bool hayVideo = false;
        for (const ArchivoAbiertoAnalizado& archivo : resultado.archivos)
        {
            if (archivo.tipo == TipoArchivoMultimedia::Video)
            {
                hayVideo = true;
                break;
            }
        }

        const TipoArchivoMultimedia tipoPrincipal = hayVideo
            ? TipoArchivoMultimedia::Video
            : TipoArchivoMultimedia::Audio;

        for (ArchivoAbiertoAnalizado& archivo : resultado.archivos)
        {
            if (archivo.tipo != tipoPrincipal || !archivo.nombre.EsValido())
                continue;

            archivo.seleccionado = true;
            break;
        }

        resultado.correcto = true;
        return resultado;
    }

    ResultadoAnalisisInstanciaMultimedia DeteccionMultimedia::AnalizarInstancia(
        const InstanciaMultimedia& instancia) const
    {
        if (instancia.tipo == TipoAplicacionMultimedia::Reproductor)
        {
            const ResultadoArchivosAbiertos archivos = EnumerarArchivosAbiertos(instancia.idProceso);
            return AnalizarResultadosInstancia(instancia, archivos, {});
        }

        const ResultadoConsultaNavegador consulta = ConsultarInformacionNavegador(instancia);
        return AnalizarResultadosInstancia(instancia, {}, consulta);
    }

    ResultadoAnalisisInstanciaMultimedia DeteccionMultimedia::AnalizarResultadosInstancia(
        const InstanciaMultimedia& instancia,
        const ResultadoArchivosAbiertos& archivos,
        const ResultadoConsultaNavegador& consulta)
    {
        ResultadoAnalisisInstanciaMultimedia resultado;

        if (instancia.tipo == TipoAplicacionMultimedia::Reproductor)
        {
            if (!archivos.soportado || !archivos.correcto)
            {
                resultado.error = archivos.error.isEmpty()
                    ? QStringLiteral("No hay una enumeración válida de archivos abiertos.")
                    : archivos.error;
                return resultado;
            }

            if (archivos.rutas.isEmpty())
            {
                const QString titulo = instancia.tituloMultimedia.trimmed();
                resultado.correcto = true;
                if (titulo.isEmpty())
                    return resultado;

                resultado.nombre = Texto::AnalizadorNombres::Analizar(titulo);
                if (!resultado.nombre.EsValido())
                    return resultado;

                resultado.origen = OrigenContenidoMultimedia::TituloVentana;
                resultado.tituloContenido = titulo;
                return resultado;
            }

            const ResultadoAnalisisArchivosAbiertos analisis = AnalizarArchivosAbiertos(archivos);
            if (!analisis.correcto)
            {
                resultado.error = analisis.error;
                return resultado;
            }

            resultado.correcto = true;
            for (const ArchivoAbiertoAnalizado& archivo : analisis.archivos)
            {
                if (!archivo.seleccionado)
                    continue;

                resultado.origen = OrigenContenidoMultimedia::ArchivoLocal;
                resultado.tipoArchivo = archivo.tipo;
                resultado.ruta = archivo.ruta;
                resultado.tituloContenido = archivo.nombre.titulo;
                resultado.nombre = archivo.nombre;
                break;
            }

            return resultado;
        }

        const ResultadoAnalisisNavegador analisis = AnalizarContenidoNavegador(instancia, consulta);
        if (!analisis.correcto)
        {
            resultado.error = analisis.error;
            return resultado;
        }

        resultado.correcto = true;
        resultado.tipoNavegador = analisis.tipo;
        resultado.direccion = analisis.direccion;
        resultado.dominio = analisis.dominio;
        resultado.tituloContenido = analisis.tituloContenido;
        resultado.nombre = analisis.nombre;

        if (analisis.tipo == TipoContenidoNavegador::VideoEnLinea ||
            analisis.tipo == TipoContenidoNavegador::ArchivoMultimedia)
            resultado.origen = OrigenContenidoMultimedia::Navegador;

        return resultado;
    }

    const QVector<PerfilMultimedia>& DeteccionMultimedia::Perfiles() const noexcept
    {
        return perfiles_;
    }

    void DeteccionMultimedia::EstablecerPerfilesDesactivados(const QStringList& nombres)
    {
        _perfilesDesactivados.clear();
        for (const QString& nombre : nombres)
        {
            const QString clave = nombre.trimmed().toCaseFolded();
            if (!clave.isEmpty())
                _perfilesDesactivados.insert(clave);
        }
    }

    bool DeteccionMultimedia::EstaPerfilDesactivado(const QString& nombre) const
    {
        return _perfilesDesactivados.contains(nombre.trimmed().toCaseFolded());
    }
}
