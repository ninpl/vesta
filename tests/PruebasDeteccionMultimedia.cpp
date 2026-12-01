#include <algorithm>
#include <cstdio>

#include <QByteArray>
#include <QCoreApplication>
#include <QFile>
#include <QString>
#include <QTemporaryDir>

#include "Multimedia/DeteccionMultimedia.h"

namespace
{
    bool Comprobar(const bool condicion, const char* nombre)
    {
        std::fprintf(condicion ? stdout : stderr, "[%s] %s\n", condicion ? "OK" : "ERROR", nombre);
        return condicion;
    }
}

int main()
{
    using Multimedia::DeteccionMultimedia;
    using Multimedia::PerfilMultimedia;
    using Multimedia::TipoAplicacionMultimedia;

    bool correcto = true;

    DeteccionMultimedia detector;
    const auto carga = detector.CargarDesdeRecurso();
    correcto &= Comprobar(carga.correcto, "Catalogo multimedia cargado desde recursos");
    correcto &= Comprobar(carga.perfilesCargados == 43, "Perfiles de aplicaciones multimedia");
    correcto &= Comprobar(!detector.Perfiles().isEmpty(), "Perfiles disponibles tras la carga");

    const auto deteccion = detector.Detectar();
#ifdef Q_OS_WIN
    correcto &= Comprobar(deteccion.soportado, "Deteccion nativa disponible en Windows");
    correcto &= Comprobar(deteccion.correcto, "Enumeracion de ventanas completada");
#else
    correcto &= Comprobar(!deteccion.soportado && !deteccion.correcto,
        "La deteccion indica que la plataforma no esta soportada");
#endif

#ifdef Q_OS_WIN
    QTemporaryDir directorioTemporal;
    const QString rutaArchivoPrueba = directorioTemporal.filePath(QStringLiteral("Vesta_ArchivoAbierto_Prueba.mkv"));
    QFile creadorArchivo(rutaArchivoPrueba);
    const bool archivoCreado = creadorArchivo.open(QIODevice::WriteOnly) &&
        creadorArchivo.write("video", 5) == 5;
    creadorArchivo.close();

    QFile archivoAbierto(rutaArchivoPrueba);
    const bool archivoAbiertoCorrectamente = archivoAbierto.open(QIODevice::ReadOnly);
    QFile segundoManejador(rutaArchivoPrueba);
    const bool segundoManejadorAbierto = segundoManejador.open(QIODevice::ReadOnly);
    correcto &= Comprobar(
        archivoCreado && archivoAbiertoCorrectamente && segundoManejadorAbierto,
        "Archivo temporal creado y abierto dos veces en solo lectura"
    );

    const auto archivosAbiertos = detector.EnumerarArchivosAbiertos(
        static_cast<quint32>(QCoreApplication::applicationPid())
    );
    correcto &= Comprobar(
        archivosAbiertos.soportado && archivosAbiertos.correcto,
        "Consulta de manejadores del proceso actual"
    );

    qsizetype coincidenciasArchivo = 0;
    for (const QString& ruta : archivosAbiertos.rutas)
    {
        if (ruta.contains(QStringLiteral("Vesta_ArchivoAbierto_Prueba.mkv"), Qt::CaseInsensitive))
            ++coincidenciasArchivo;
    }
    correcto &= Comprobar(
        coincidenciasArchivo == 1,
        "Ruta recuperada y duplicados del mismo archivo eliminados"
    );
    archivoAbierto.close();
    segundoManejador.close();

    const auto procesoInvalido = detector.EnumerarArchivosAbiertos(0);
    correcto &= Comprobar(!procesoInvalido.correcto, "Rechazar identificador de proceso cero");
#else
    const auto archivosNoSoportados = detector.EnumerarArchivosAbiertos(1);
    correcto &= Comprobar(
        !archivosNoSoportados.soportado && !archivosNoSoportados.correcto,
        "Consulta de archivos informa plataforma no soportada"
    );
#endif



    Multimedia::InstanciaMultimedia instanciaReproductor;
    const auto consultaReproductor = detector.ConsultarInformacionNavegador(instanciaReproductor);
#ifdef Q_OS_WIN
    correcto &= Comprobar(
        consultaReproductor.soportado && !consultaReproductor.correcto,
        "La consulta UI Automation rechaza reproductores"
    );

    Multimedia::InstanciaMultimedia navegadorSinVentana;
    navegadorSinVentana.tipo = TipoAplicacionMultimedia::Navegador;
    navegadorSinVentana.idProceso = static_cast<quint32>(QCoreApplication::applicationPid());
    const auto consultaSinVentana = detector.ConsultarInformacionNavegador(navegadorSinVentana);
    correcto &= Comprobar(
        consultaSinVentana.soportado && !consultaSinVentana.correcto,
        "La consulta UI Automation rechaza identificadores de ventana nulos"
    );
#else
    correcto &= Comprobar(
        !consultaReproductor.soportado && !consultaReproductor.correcto,
        "La consulta UI Automation indica que Windows no está soportado"
    );
#endif

    Multimedia::ResultadoArchivosAbiertos archivosPrueba;
    archivosPrueba.soportado = true;
    archivosPrueba.correcto = true;
    archivosPrueba.rutas = {
        QStringLiteral("C:/Anime/[SubsPlease] Sousou no Frieren - 28 (1080p) [A1B2C3D4].mkv"),
        QStringLiteral("C:/Anime/[SubsPlease] Sousou no Frieren - 28 [1080p].ass"),
        QStringLiteral("C:/Anime/Extras/Frieren - Audio.flac"),
        QStringLiteral("C:/Anime/Extras/Frieren.nfo"),
        QStringLiteral("C:/Anime/Sousou no Frieren - 29.MP4")
    };

    const auto analisisArchivos = DeteccionMultimedia::AnalizarArchivosAbiertos(archivosPrueba);
    correcto &= Comprobar(
        analisisArchivos.correcto && analisisArchivos.archivosAnalizados == 5,
        "Analizar nombres de todos los archivos abiertos"
    );

    qsizetype videos = 0;
    qsizetype audios = 0;
    qsizetype subtitulos = 0;
    qsizetype auxiliares = 0;
    qsizetype seleccionados = 0;
    bool tituloReconocido = false;
    for (const auto& archivo : analisisArchivos.archivos)
    {
        switch (archivo.tipo)
        {
            case Multimedia::TipoArchivoMultimedia::Video: ++videos; break;
            case Multimedia::TipoArchivoMultimedia::Audio: ++audios; break;
            case Multimedia::TipoArchivoMultimedia::Subtitulo: ++subtitulos; break;
            case Multimedia::TipoArchivoMultimedia::Auxiliar: ++auxiliares; break;
        }

        if (archivo.seleccionado)
        {
            ++seleccionados;
            if (archivo.nombre.titulo == QStringLiteral("Sousou no Frieren"))
                tituloReconocido = true;
        }
    }

    correcto &= Comprobar(
        videos == 2 && audios == 1 && subtitulos == 1 && auxiliares == 1,
        "Clasificar video, audio, subtitulos y archivos auxiliares"
    );
    correcto &= Comprobar(
        seleccionados == 2 && tituloReconocido,
        "Seleccionar videos y extraer su titulo reconocible"
    );

    Multimedia::ResultadoArchivosAbiertos soloAudio;
    soloAudio.soportado = true;
    soloAudio.correcto = true;
    soloAudio.rutas = {
        QStringLiteral("C:/Musica/Artista - Tema 01.flac"),
        QStringLiteral("C:/Musica/Artista - Tema 02.mp3"),
        QStringLiteral("C:/Musica/Artista - Letras.srt")
    };
    const auto analisisAudio = DeteccionMultimedia::AnalizarArchivosAbiertos(soloAudio);
    qsizetype audiosSeleccionados = 0;
    for (const auto& archivo : analisisAudio.archivos)
        if (archivo.seleccionado && archivo.tipo == Multimedia::TipoArchivoMultimedia::Audio)
            ++audiosSeleccionados;

    correcto &= Comprobar(
        analisisAudio.correcto && audiosSeleccionados == 2,
        "Seleccionar audio cuando no hay archivos de video"
    );

    Multimedia::ResultadoArchivosAbiertos sinContenido;
    sinContenido.soportado = true;
    sinContenido.correcto = true;
    sinContenido.rutas = {
        QStringLiteral("C:/Anime/portada.jpg"),
        QStringLiteral("C:/Anime/informacion.nfo")
    };
    const auto analisisAuxiliares = DeteccionMultimedia::AnalizarArchivosAbiertos(sinContenido);
    bool seleccionAuxiliar = false;
    for (const auto& archivo : analisisAuxiliares.archivos)
        seleccionAuxiliar |= archivo.seleccionado;
    correcto &= Comprobar(
        analisisAuxiliares.correcto && !seleccionAuxiliar,
        "No seleccionar imagenes ni archivos auxiliares"
    );

    Multimedia::ResultadoArchivosAbiertos enumeracionFallida;
    enumeracionFallida.soportado = true;
    enumeracionFallida.error = QStringLiteral("Error de prueba");
    const auto analisisFallido = DeteccionMultimedia::AnalizarArchivosAbiertos(enumeracionFallida);
    correcto &= Comprobar(
        !analisisFallido.correcto && analisisFallido.error == enumeracionFallida.error,
        "Propagar errores de enumeracion sin analizar rutas parciales"
    );

    const auto vlc = std::find_if(
        detector.Perfiles().cbegin(), detector.Perfiles().cend(),
        [](const PerfilMultimedia& perfil) { return perfil.nombre == QStringLiteral("VLC media player"); }
    );
    correcto &= Comprobar(vlc != detector.Perfiles().cend(), "Perfil de VLC disponible");
    if (vlc != detector.Perfiles().cend())
    {
        correcto &= Comprobar(
            DeteccionMultimedia::Coincide(*vlc, QStringLiteral("vlc"), QStringLiteral("QWidget")),
            "Coincidencia exacta sin distinguir mayusculas"
        );
        correcto &= Comprobar(
            !DeteccionMultimedia::Coincide(*vlc, QStringLiteral("vlc"), QStringLiteral("OtraVentana")),
            "La clase de ventana debe coincidir"
        );
        correcto &= Comprobar(
            !DeteccionMultimedia::Coincide(*vlc, QStringLiteral("otro"), QStringLiteral("QWidget")),
            "El ejecutable debe coincidir"
        );
    }

    const auto haruna = std::find_if(
        detector.Perfiles().cbegin(), detector.Perfiles().cend(),
        [](const PerfilMultimedia& perfil) { return perfil.nombre == QStringLiteral("Haruna"); }
    );
    correcto &= Comprobar(haruna != detector.Perfiles().cend(), "Perfil de Haruna disponible");
    if (haruna != detector.Perfiles().cend())
    {
        correcto &= Comprobar(
            DeteccionMultimedia::Coincide(*haruna, QStringLiteral("haruna"), QStringLiteral("Qt6QWindowIcon")),
            "Patron de clase de ventana"
        );
    }

    const auto mpc = std::find_if(
        detector.Perfiles().cbegin(), detector.Perfiles().cend(),
        [](const PerfilMultimedia& perfil) { return perfil.nombre == QStringLiteral("MPC-HC"); }
    );
    correcto &= Comprobar(mpc != detector.Perfiles().cend(), "Perfil de MPC-HC disponible");
    if (mpc != detector.Perfiles().cend())
    {
        correcto &= Comprobar(
            DeteccionMultimedia::Coincide(*mpc, QStringLiteral("mpc-hc-nvo"), QStringLiteral("MediaPlayerClassicW")),
            "Patron de ejecutable"
        );
    }

    const auto vlcTitulo = std::find_if(
        detector.Perfiles().cbegin(), detector.Perfiles().cend(),
        [](const PerfilMultimedia& perfil) { return perfil.nombre == QStringLiteral("VLC media player"); }
    );
    if (vlcTitulo != detector.Perfiles().cend())
    {
        correcto &= Comprobar(
            DeteccionMultimedia::ExtraerTituloMultimedia(
                *vlcTitulo, QStringLiteral("Naruto Shippuden - VLC media player")
            ) == QStringLiteral("Naruto Shippuden"),
            "Extraer contenido de titulo de VLC"
        );
        correcto &= Comprobar(
            DeteccionMultimedia::ExtraerTituloMultimedia(
                *vlcTitulo, QStringLiteral("VLC media player")
            ).isEmpty(),
            "Omitir titulo que solo identifica al reproductor"
        );
    }

    const auto chromeTitulo = std::find_if(
        detector.Perfiles().cbegin(), detector.Perfiles().cend(),
        [](const PerfilMultimedia& perfil) { return perfil.nombre == QStringLiteral("Google Chrome"); }
    );
    if (chromeTitulo != detector.Perfiles().cend())
    {
        correcto &= Comprobar(
            DeteccionMultimedia::ExtraerTituloMultimedia(
                *chromeTitulo, QStringLiteral("MyAnimeList - Google Chrome")
            ) == QStringLiteral("MyAnimeList"),
            "Extraer titulo de pestaña del navegador"
        );
        correcto &= Comprobar(
            DeteccionMultimedia::ExtraerTituloMultimedia(
                *chromeTitulo, QStringLiteral("MyAnimeList (Incognito) - Google Chrome")
            ) == QStringLiteral("MyAnimeList"),
            "Extraer titulo de pestaña en modo privado"
        );
    }

    const auto winampTitulo = std::find_if(
        detector.Perfiles().cbegin(), detector.Perfiles().cend(),
        [](const PerfilMultimedia& perfil) { return perfil.nombre == QStringLiteral("Winamp"); }
    );
    if (winampTitulo != detector.Perfiles().cend())
    {
        correcto &= Comprobar(
            DeteccionMultimedia::ExtraerTituloMultimedia(
                *winampTitulo, QStringLiteral("Título sin formato reconocido")
            ) == QStringLiteral("Título sin formato reconocido"),
            "Conservar el titulo cuando el patron no coincide"
        );
    }

    const auto navegador = std::find_if(
        detector.Perfiles().cbegin(), detector.Perfiles().cend(),
        [](const PerfilMultimedia& perfil) { return perfil.nombre == QStringLiteral("Google Chrome"); }
    );
    correcto &= Comprobar(
        navegador != detector.Perfiles().cend() &&
        navegador->tipo == TipoAplicacionMultimedia::Navegador,
        "Los navegadores tienen un tipo diferenciado"
    );

    const qsizetype perfilesAnteriores = detector.Perfiles().size();
    const auto cargaInvalida = detector.Cargar(QByteArray("{ JSON incorrecto"));
    correcto &= Comprobar(
        !cargaInvalida.correcto && detector.Perfiles().size() == perfilesAnteriores,
        "JSON invalido conserva el catalogo anterior"
    );

    const QByteArray perfilInvalido = R"({
        "formato": 1,
        "perfiles": [{
            "nombre": "Perfil incorrecto",
            "tipo": "reproductor",
            "ventanas": ["Ventana"],
            "ejecutables": ["programa"],
            "formatoTitulo": "^["
        }]
    })";
    const auto cargaPatronInvalido = detector.Cargar(perfilInvalido);
    correcto &= Comprobar(
        !cargaPatronInvalido.correcto && detector.Perfiles().size() == perfilesAnteriores,
        "Patron regular invalido rechazado sin sustituir el catalogo"
    );

    const QByteArray catalogoPrueba = R"({
        "formato": 1,
        "perfiles": [{
            "nombre": "Reproductor de prueba",
            "tipo": "reproductor",
            "ventanas": ["VentanaPrueba"],
            "ejecutables": ["Prueba"],
            "formatoTitulo": "^(.+) - Prueba$"
        }]
    })";
    const auto cargaPrueba = detector.Cargar(catalogoPrueba);
    correcto &= Comprobar(
        cargaPrueba.correcto && cargaPrueba.perfilesCargados == 1,
        "Catalogo alternativo valido cargado"
    );
    correcto &= Comprobar(
        DeteccionMultimedia::Coincide(
            detector.Perfiles().front(), QStringLiteral("prueba"), QStringLiteral("ventanaprueba")
        ),
        "Coincidencia de un perfil personalizado"
    );
    correcto &= Comprobar(
        DeteccionMultimedia::ExtraerTituloMultimedia(
            detector.Perfiles().front(), QStringLiteral("Mi vídeo - Prueba")
        ) == QStringLiteral("Mi vídeo"),
        "Extraer titulo mediante formato personalizado"
    );

    return correcto ? 0 : 1;
}
