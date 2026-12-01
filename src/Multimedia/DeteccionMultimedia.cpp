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

        bool hayVideoReconocible = false;
        for (const ArchivoAbiertoAnalizado& archivo : resultado.archivos)
        {
            if (archivo.tipo == TipoArchivoMultimedia::Video && archivo.nombre.EsValido())
            {
                hayVideoReconocible = true;
                break;
            }
        }

        const TipoArchivoMultimedia tipoPrincipal = hayVideoReconocible
            ? TipoArchivoMultimedia::Video
            : TipoArchivoMultimedia::Audio;

        for (ArchivoAbiertoAnalizado& archivo : resultado.archivos)
        {
            archivo.seleccionado =
                archivo.tipo == tipoPrincipal && archivo.nombre.EsValido();
        }

        resultado.correcto = true;
        return resultado;
    }

    const QVector<PerfilMultimedia>& DeteccionMultimedia::Perfiles() const noexcept
    {
        return perfiles_;
    }
}
