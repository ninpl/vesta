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

    Multimedia::ResultadoDeteccionMultimedia candidatos;
    candidatos.soportado = true;
    candidatos.correcto = true;
    Multimedia::InstanciaMultimedia primeraInstancia;
    primeraInstancia.nombre = QStringLiteral("VLC media player");
    primeraInstancia.idProceso = 1001;
    primeraInstancia.identificadorVentana = 101;
    Multimedia::InstanciaMultimedia segundaInstancia;
    segundaInstancia.nombre = QStringLiteral("MPC-HC");
    segundaInstancia.idProceso = 2002;
    segundaInstancia.identificadorVentana = 202;
    candidatos.instancias = {primeraInstancia, segundaInstancia};

    const auto primeraSeleccion = DeteccionMultimedia::SeleccionarInstancia(candidatos);
    correcto &= Comprobar(
        primeraSeleccion.correcto && primeraSeleccion.seleccionada &&
        !primeraSeleccion.conservada &&
        primeraSeleccion.instancia.identificadorVentana == 101,
        "Seleccionar la primera instancia detectada al iniciar el seguimiento"
    );

    const auto seleccionConservada = DeteccionMultimedia::SeleccionarInstancia(candidatos, 202, 2002);
    correcto &= Comprobar(
        seleccionConservada.correcto && seleccionConservada.seleccionada &&
        seleccionConservada.conservada &&
        seleccionConservada.instancia.nombre == QStringLiteral("MPC-HC"),
        "Conservar la instancia seguida por ventana y proceso"
    );

    const auto seleccionVentanaReutilizada =
        DeteccionMultimedia::SeleccionarInstancia(candidatos, 202, 9999);
    correcto &= Comprobar(
        seleccionVentanaReutilizada.correcto && seleccionVentanaReutilizada.seleccionada &&
        !seleccionVentanaReutilizada.conservada &&
        seleccionVentanaReutilizada.instancia.identificadorVentana == 101,
        "No confundir una ventana reutilizada por otro proceso con la instancia anterior"
    );

    const auto seleccionAlternativa = DeteccionMultimedia::SeleccionarInstancia(candidatos, 303);
    correcto &= Comprobar(
        seleccionAlternativa.correcto && seleccionAlternativa.seleccionada &&
        !seleccionAlternativa.conservada &&
        seleccionAlternativa.instancia.identificadorVentana == 101,
        "Volver a la primera instancia cuando desaparece la anterior"
    );

    Multimedia::ResultadoDeteccionMultimedia sinCandidatos;
    sinCandidatos.soportado = true;
    sinCandidatos.correcto = true;
    const auto seleccionVacia = DeteccionMultimedia::SeleccionarInstancia(sinCandidatos, 101);
    correcto &= Comprobar(
        seleccionVacia.correcto && !seleccionVacia.seleccionada,
        "Aceptar una detección válida sin instancias"
    );

    Multimedia::ResultadoDeteccionMultimedia deteccionFallida;
    deteccionFallida.soportado = true;
    deteccionFallida.error = QStringLiteral("Error de enumeración");
    const auto seleccionFallida = DeteccionMultimedia::SeleccionarInstancia(deteccionFallida, 101);
    correcto &= Comprobar(
        !seleccionFallida.correcto && !seleccionFallida.seleccionada &&
        seleccionFallida.error == deteccionFallida.error,
        "Propagar errores de detección sin seleccionar una instancia"
    );

    Multimedia::SeguimientoMultimedia seguimiento;
    const auto falloInicial = seguimiento.Actualizar(deteccionFallida);
    correcto &= Comprobar(
        !falloInicial.correcto && !falloInicial.tieneInstancia &&
        seguimiento.InstanciaActual() == nullptr,
        "No iniciar el seguimiento con una detección fallida"
    );

    const auto seguimientoIniciado = seguimiento.Actualizar(candidatos);
    correcto &= Comprobar(
        seguimientoIniciado.correcto && seguimientoIniciado.tieneInstancia &&
        seguimientoIniciado.cambio == Multimedia::CambioSeguimientoMultimedia::Iniciado &&
        seguimiento.InstanciaActual() &&
        seguimiento.InstanciaActual()->identificadorVentana == 101,
        "Iniciar el seguimiento con la primera instancia válida"
    );

    Multimedia::ResultadoDeteccionMultimedia ordenInvertido = candidatos;
    ordenInvertido.instancias = {segundaInstancia, primeraInstancia};
    const auto seguimientoEstable = seguimiento.Actualizar(ordenInvertido);
    correcto &= Comprobar(
        seguimientoEstable.correcto &&
        seguimientoEstable.cambio == Multimedia::CambioSeguimientoMultimedia::Ninguno &&
        seguimiento.InstanciaActual() &&
        seguimiento.InstanciaActual()->idProceso == 1001,
        "Conservar la misma instancia aunque cambie el orden de enumeración"
    );

    Multimedia::InstanciaMultimedia procesoNuevo = primeraInstancia;
    procesoNuevo.idProceso = 3003;
    Multimedia::ResultadoDeteccionMultimedia ventanaReutilizada = candidatos;
    ventanaReutilizada.instancias = {procesoNuevo, segundaInstancia};
    const auto seguimientoSustituido = seguimiento.Actualizar(ventanaReutilizada);
    correcto &= Comprobar(
        seguimientoSustituido.correcto &&
        seguimientoSustituido.cambio == Multimedia::CambioSeguimientoMultimedia::Sustituido &&
        seguimiento.InstanciaActual() &&
        seguimiento.InstanciaActual()->idProceso == 3003,
        "Detectar un proceso nuevo aunque reutilice el mismo identificador de ventana"
    );

    Multimedia::ResultadoDeteccionMultimedia soloSegunda = candidatos;
    soloSegunda.instancias = {segundaInstancia};
    const auto seguimientoAlternativo = seguimiento.Actualizar(soloSegunda);
    correcto &= Comprobar(
        seguimientoAlternativo.correcto &&
        seguimientoAlternativo.cambio == Multimedia::CambioSeguimientoMultimedia::Sustituido &&
        seguimiento.InstanciaActual() &&
        seguimiento.InstanciaActual()->identificadorVentana == 202,
        "Cambiar a la siguiente instancia cuando desaparece la seguida"
    );

    const auto seguimientoTrasError = seguimiento.Actualizar(deteccionFallida);
    correcto &= Comprobar(
        !seguimientoTrasError.correcto && seguimientoTrasError.tieneInstancia &&
        seguimientoTrasError.error == deteccionFallida.error &&
        seguimiento.InstanciaActual() &&
        seguimiento.InstanciaActual()->identificadorVentana == 202,
        "Mantener la última instancia válida cuando falla un sondeo"
    );

    const auto seguimientoFinalizado = seguimiento.Actualizar(sinCandidatos);
    correcto &= Comprobar(
        seguimientoFinalizado.correcto && !seguimientoFinalizado.tieneInstancia &&
        seguimientoFinalizado.cambio == Multimedia::CambioSeguimientoMultimedia::Finalizado &&
        seguimiento.InstanciaActual() == nullptr,
        "Finalizar el seguimiento cuando la detección válida queda vacía"
    );

    const auto seguimientoVacio = seguimiento.Actualizar(sinCandidatos);
    correcto &= Comprobar(
        seguimientoVacio.correcto && !seguimientoVacio.tieneInstancia &&
        seguimientoVacio.cambio == Multimedia::CambioSeguimientoMultimedia::Ninguno,
        "No emitir otra finalización si el seguimiento ya estaba vacío"
    );

    static_cast<void>(seguimiento.Actualizar(candidatos));
    seguimiento.Reiniciar();
    correcto &= Comprobar(
        seguimiento.InstanciaActual() == nullptr,
        "Reiniciar explícitamente la instancia seguida"
    );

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

    const auto analisisInstanciaSinProceso = detector.AnalizarInstancia(instanciaReproductor);
    correcto &= Comprobar(
        !analisisInstanciaSinProceso.correcto,
        "Rechazar el análisis integrado de un reproductor sin identificador de proceso"
    );

    Multimedia::InstanciaMultimedia instanciaNavegador;
    instanciaNavegador.nombre = QStringLiteral("Google Chrome");
    instanciaNavegador.tipo = Multimedia::TipoAplicacionMultimedia::Navegador;
    instanciaNavegador.tituloMultimedia = QStringLiteral("Título de ventana");
    Multimedia::ResultadoConsultaNavegador consultaVideo;
    consultaVideo.correcto = true;
    consultaVideo.direccion = QStringLiteral("https://www.youtube.com/watch?v=abc123");
    consultaVideo.tituloVentana = QStringLiteral("Sousou no Frieren - Episode 12 - Google Chrome");
    consultaVideo.pestanas = {
        {QStringLiteral("MyAnimeList"), false},
        {QStringLiteral("Sousou no Frieren - Episode 12 - YouTube"), true},
        {QStringLiteral("Otra pestaña"), false}
    };
    const auto videoNavegador = DeteccionMultimedia::AnalizarContenidoNavegador(
        instanciaNavegador, consultaVideo
    );
    correcto &= Comprobar(
        videoNavegador.correcto &&
        videoNavegador.tipo == Multimedia::TipoContenidoNavegador::VideoEnLinea &&
        videoNavegador.dominio == QStringLiteral("youtube.com"),
        "Reconocer una ruta de vídeo online y normalizar el dominio"
    );
    correcto &= Comprobar(
        videoNavegador.tituloContenido == QStringLiteral("Sousou no Frieren - Episode 12") &&
        videoNavegador.nombre.titulo == QStringLiteral("Sousou no Frieren") &&
        videoNavegador.nombre.episodioInicial == 12,
        "Priorizar la pestaña activa y analizar el anime y episodio"
    );

    Multimedia::ResultadoConsultaNavegador consultaPagina;
    consultaPagina.correcto = true;
    consultaPagina.direccion = QStringLiteral("https://example.org/search?q=video");
    consultaPagina.tituloVentana = QStringLiteral("Resultados de búsqueda");
    const auto paginaNavegador = DeteccionMultimedia::AnalizarContenidoNavegador(
        instanciaNavegador, consultaPagina
    );
    correcto &= Comprobar(
        paginaNavegador.correcto &&
        paginaNavegador.tipo == Multimedia::TipoContenidoNavegador::PaginaWeb,
        "No confundir una página de búsqueda con una página de vídeo"
    );

    Multimedia::ResultadoConsultaNavegador consultaEpisodio;
    consultaEpisodio.correcto = true;
    consultaEpisodio.direccion = QStringLiteral(
        "https://anime.example/watch/sousou-no-frieren-episode-12"
    );
    Multimedia::InstanciaMultimedia instanciaSoloRuta = instanciaNavegador;
    instanciaSoloRuta.tituloMultimedia.clear();
    const auto episodioDesdeRuta = DeteccionMultimedia::AnalizarContenidoNavegador(
        instanciaSoloRuta, consultaEpisodio
    );
    correcto &= Comprobar(
        episodioDesdeRuta.tipo == Multimedia::TipoContenidoNavegador::VideoEnLinea,
        "Clasificar la ruta del episodio como vídeo online"
    );
    correcto &= Comprobar(
        QString::compare(
            episodioDesdeRuta.nombre.titulo,
            QStringLiteral("Sousou no Frieren"),
            Qt::CaseInsensitive
        ) == 0,
        "Extraer el título del anime desde el slug de la URL sin exigir mayúsculas"
    );
    correcto &= Comprobar(
        episodioDesdeRuta.nombre.episodioInicial == 12,
        "Extraer el número de episodio desde el slug de la URL"
    );

    Multimedia::ResultadoConsultaNavegador consultaArchivo;
    consultaArchivo.correcto = true;
    consultaArchivo.direccion = QStringLiteral("https://cdn.example/anime/episodio-12.m3u8");
    const auto archivoDirecto = DeteccionMultimedia::AnalizarContenidoNavegador(
        instanciaNavegador, consultaArchivo
    );
    correcto &= Comprobar(
        archivoDirecto.tipo == Multimedia::TipoContenidoNavegador::ArchivoMultimedia,
        "Reconocer manifiestos y archivos multimedia directos"
    );

    Multimedia::ResultadoConsultaNavegador consultaInterna;
    consultaInterna.correcto = true;
    consultaInterna.direccion = QStringLiteral("chrome://settings/");
    const auto paginaInterna = DeteccionMultimedia::AnalizarContenidoNavegador(
        instanciaNavegador, consultaInterna
    );
    correcto &= Comprobar(
        paginaInterna.correcto &&
        paginaInterna.tipo == Multimedia::TipoContenidoNavegador::Desconocido &&
        paginaInterna.dominio.isEmpty(),
        "No tratar páginas internas del navegador como contenido web"
    );

    Multimedia::ResultadoConsultaNavegador consultaSinPestanaActiva;
    consultaSinPestanaActiva.correcto = true;
    consultaSinPestanaActiva.direccion = QStringLiteral("https://example.org/article");
    consultaSinPestanaActiva.tituloVentana = QStringLiteral("Título de ventana - Google Chrome");
    const auto tituloVentanaFallback = DeteccionMultimedia::AnalizarContenidoNavegador(
        instanciaNavegador, consultaSinPestanaActiva
    );
    correcto &= Comprobar(
        tituloVentanaFallback.tituloContenido == QStringLiteral("Título de ventana"),
        "Usar el título de ventana cuando no se informa la pestaña seleccionada"
    );

    Multimedia::InstanciaMultimedia instanciaNoNavegador;
    instanciaNoNavegador.tipo = Multimedia::TipoAplicacionMultimedia::Reproductor;
    const auto rechazoNoNavegador = DeteccionMultimedia::AnalizarContenidoNavegador(
        instanciaNoNavegador, consultaVideo
    );
    correcto &= Comprobar(
        !rechazoNoNavegador.correcto,
        "Rechazar el análisis web de instancias que no son navegadores"
    );

    Multimedia::ResultadoConsultaNavegador consultaFallida;
    consultaFallida.error = QStringLiteral("Error de accesibilidad");
    const auto rechazoConsultaFallida = DeteccionMultimedia::AnalizarContenidoNavegador(
        instanciaNavegador, consultaFallida
    );
    correcto &= Comprobar(
        !rechazoConsultaFallida.correcto &&
        rechazoConsultaFallida.error == consultaFallida.error,
        "Propagar errores de UI Automation"
    );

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
    bool primerVideoSeleccionado = false;
    for (const auto& archivo : analisisArchivos.archivos)
        if (archivo.seleccionado)
            primerVideoSeleccionado = archivo.ruta.contains(QStringLiteral("Frieren - 28"));

    correcto &= Comprobar(
        seleccionados == 1 && tituloReconocido && primerVideoSeleccionado,
        "Seleccionar un unico video principal y extraer su titulo reconocible"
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
    QString rutaAudioPrincipal;
    for (const auto& archivo : analisisAudio.archivos)
    {
        if (!archivo.seleccionado || archivo.tipo != Multimedia::TipoArchivoMultimedia::Audio)
            continue;

        ++audiosSeleccionados;
        rutaAudioPrincipal = archivo.ruta;
    }

    correcto &= Comprobar(
        analisisAudio.correcto && audiosSeleccionados == 1 &&
        rutaAudioPrincipal.endsWith(QStringLiteral("Artista - Tema 01.flac")),
        "Seleccionar un unico audio principal cuando no hay videos"
    );

    Multimedia::ResultadoArchivosAbiertos videoSinTitulo;
    videoSinTitulo.soportado = true;
    videoSinTitulo.correcto = true;
    videoSinTitulo.rutas = {
        QStringLiteral("C:/Anime/1080p.mkv"),
        QStringLiteral("C:/Musica/Artista - Tema.flac")
    };
    const auto analisisVideoSinTitulo = DeteccionMultimedia::AnalizarArchivosAbiertos(
        videoSinTitulo
    );
    bool seleccionAudioSecundario = false;
    for (const auto& archivo : analisisVideoSinTitulo.archivos)
        seleccionAudioSecundario |= archivo.seleccionado &&
            archivo.tipo == Multimedia::TipoArchivoMultimedia::Audio;

    correcto &= Comprobar(
        analisisVideoSinTitulo.correcto && !seleccionAudioSecundario,
        "No seleccionar audio secundario cuando hay un video sin titulo reconocible"
    );

    Multimedia::InstanciaMultimedia instanciaLocal;
    instanciaLocal.tipo = Multimedia::TipoAplicacionMultimedia::Reproductor;
    instanciaLocal.tituloMultimedia = QStringLiteral("Título del reproductor - 07");
    const auto contenidoLocal = DeteccionMultimedia::AnalizarResultadosInstancia(
        instanciaLocal, archivosPrueba, {}
    );
    correcto &= Comprobar(
        contenidoLocal.correcto &&
        contenidoLocal.origen == Multimedia::OrigenContenidoMultimedia::ArchivoLocal &&
        contenidoLocal.tipoArchivo == Multimedia::TipoArchivoMultimedia::Video &&
        contenidoLocal.ruta.endsWith(QStringLiteral("Sousou no Frieren - 28 (1080p) [A1B2C3D4].mkv")) &&
        contenidoLocal.nombre.titulo == QStringLiteral("Sousou no Frieren") &&
        contenidoLocal.nombre.episodioInicial == 28,
        "Resolver un reproductor a partir del primer archivo de video reconocible"
    );

    const auto contenidoSoloAudio = DeteccionMultimedia::AnalizarResultadosInstancia(
        instanciaLocal, soloAudio, {}
    );
    correcto &= Comprobar(
        contenidoSoloAudio.correcto &&
        contenidoSoloAudio.origen == Multimedia::OrigenContenidoMultimedia::ArchivoLocal &&
        contenidoSoloAudio.tipoArchivo == Multimedia::TipoArchivoMultimedia::Audio &&
        contenidoSoloAudio.nombre.titulo == QStringLiteral("Artista - Tema") &&
        contenidoSoloAudio.nombre.episodioInicial == 1,
        "Resolver audio local cuando el reproductor no tiene archivos de video"
    );

    Multimedia::ResultadoArchivosAbiertos sinArchivos;
    sinArchivos.soportado = true;
    sinArchivos.correcto = true;
    const auto contenidoPorTitulo = DeteccionMultimedia::AnalizarResultadosInstancia(
        instanciaLocal, sinArchivos, {}
    );
    correcto &= Comprobar(
        contenidoPorTitulo.correcto &&
        contenidoPorTitulo.origen == Multimedia::OrigenContenidoMultimedia::TituloVentana &&
        contenidoPorTitulo.nombre.titulo == QStringLiteral("Título del reproductor") &&
        contenidoPorTitulo.nombre.episodioInicial == 7,
        "Usar el título de ventana solo cuando el reproductor no tiene archivos abiertos"
    );

    Multimedia::ResultadoArchivosAbiertos soloSecundarios;
    soloSecundarios.soportado = true;
    soloSecundarios.correcto = true;
    soloSecundarios.rutas = {QStringLiteral("C:/Anime/subtitulos.srt")};
    const auto contenidoSecundario = DeteccionMultimedia::AnalizarResultadosInstancia(
        instanciaLocal, soloSecundarios, {}
    );
    correcto &= Comprobar(
        contenidoSecundario.correcto &&
        contenidoSecundario.origen == Multimedia::OrigenContenidoMultimedia::Ninguno,
        "No recurrir al título si hay archivos abiertos pero ninguno es un medio reconocible"
    );

    const auto contenidoNavegador = DeteccionMultimedia::AnalizarResultadosInstancia(
        instanciaNavegador, {}, consultaVideo
    );
    correcto &= Comprobar(
        contenidoNavegador.correcto &&
        contenidoNavegador.origen == Multimedia::OrigenContenidoMultimedia::Navegador &&
        contenidoNavegador.tipoNavegador == Multimedia::TipoContenidoNavegador::VideoEnLinea &&
        contenidoNavegador.nombre.titulo == QStringLiteral("Sousou no Frieren") &&
        contenidoNavegador.nombre.episodioInicial == 12,
        "Resolver un navegador a partir de la pestaña activa y su dirección"
    );

    const auto paginaNormalUnificada = DeteccionMultimedia::AnalizarResultadosInstancia(
        instanciaNavegador, {}, consultaPagina
    );
    correcto &= Comprobar(
        paginaNormalUnificada.correcto &&
        paginaNormalUnificada.origen == Multimedia::OrigenContenidoMultimedia::Ninguno &&
        paginaNormalUnificada.tipoNavegador == Multimedia::TipoContenidoNavegador::PaginaWeb,
        "No tratar una página web normal como contenido multimedia"
    );

    const auto consultaNavegadorFallida = DeteccionMultimedia::AnalizarResultadosInstancia(
        instanciaNavegador, {}, consultaFallida
    );
    correcto &= Comprobar(
        !consultaNavegadorFallida.correcto &&
        consultaNavegadorFallida.error == consultaFallida.error,
        "Propagar errores al resolver el contenido de un navegador"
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

    detector.EstablecerPerfilesDesactivados(
        {QStringLiteral("  REPRODUCTOR DE PRUEBA "), QStringLiteral("reproductor de prueba")});
    correcto &= Comprobar(detector.EstaPerfilDesactivado(QStringLiteral("Reproductor de prueba")) &&
                              detector.EstaPerfilDesactivado(QStringLiteral(" REPRODUCTOR DE PRUEBA")),
                          "Excluir perfiles sin distinguir mayúsculas, espacios ni duplicados");
    detector.EstablecerPerfilesDesactivados({});
    correcto &= Comprobar(!detector.EstaPerfilDesactivado(QStringLiteral("Reproductor de prueba")),
                          "Restaurar un perfil a la detección");

    return correcto ? 0 : 1;
}
