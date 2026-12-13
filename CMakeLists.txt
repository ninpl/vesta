cmake_minimum_required(VERSION 3.25)

project(Vesta
    VERSION 0.1.0
    DESCRIPTION "Gestor multimedia de escritorio"
    LANGUAGES CXX
)

include(CTest)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 6.10 REQUIRED COMPONENTS
    Concurrent
    Core
    Gui
    LinguistTools
    Network
    Sql
    Svg
    Widgets
)

add_executable(Vesta
    src/main.cpp
    src/Multimedia/DeteccionMultimedia.cpp
    src/Multimedia/DeteccionMultimedia.h
    src/Multimedia/MonitorMultimedia.cpp
    src/Multimedia/MonitorMultimedia.h
    src/Multimedia/HistorialMultimedia.cpp
    src/Multimedia/HistorialMultimedia.h
    src/Multimedia/IndexadorBiblioteca.cpp
    src/Multimedia/IndexadorBiblioteca.h
    src/Anime/RelacionesAnime.cpp
    src/Anime/RelacionesAnime.h
    src/Anime/ListaAnime.cpp
    src/Anime/ListaAnime.h
    src/Anime/ExportadorListaAnime.cpp
    src/Anime/ExportadorListaAnime.h
    src/Anime/ClienteAniList.cpp
    src/Anime/ClienteAniList.h
    res/Recursos.qrc
    src/Texto/NormalizacionUnicode.cpp
    src/Texto/NormalizacionUnicode.h
    src/Texto/AnalizadorNombres.cpp
    src/Texto/AnalizadorNombres.h
    src/Aplicacion/Aplicacion.cpp
    src/Aplicacion/Tema.cpp
    src/Aplicacion/Tema.h
    src/Aplicacion/IconoSvg.cpp
    src/Aplicacion/IconoSvg.h
    src/Aplicacion/Localizacion.cpp
    src/Aplicacion/Localizacion.h
    src/Aplicacion/DialogoConfiguracion.cpp
    src/Aplicacion/DialogoConfiguracion.h
    src/Aplicacion/Aplicacion.h
    src/Aplicacion/VentanaPrincipal.cpp
    src/Aplicacion/VentanaPrincipal.h
    src/Aplicacion/VistaBiblioteca.cpp
    src/Aplicacion/VistaBiblioteca.h
    src/Base/Configuracion.cpp
    src/Base/Configuracion.h
    src/Base/Registro.cpp
    src/Base/Registro.h
    src/Base/RutasAplicacion.cpp
    src/Base/RutasAplicacion.h
    src/Base/Tiempo.cpp
    src/Base/Tiempo.h
)

target_include_directories(Vesta PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
)

target_link_libraries(Vesta PRIVATE
    Qt6::Concurrent
    Qt6::Core
    Qt6::Gui
    Qt6::Network
    Qt6::Sql
    Qt6::Svg
    Qt6::Widgets
)

qt_add_translations(Vesta
    TS_FILES translations/vesta_en.ts
    RESOURCE_PREFIX "/i18n"
)

if(WIN32)
    target_link_libraries(Vesta PRIVATE user32 uiautomationcore ole32 oleaut32)
endif()

target_compile_features(Vesta PRIVATE cxx_std_23)

if(MSVC)
    target_compile_options(Vesta PRIVATE
        /W4
        /permissive-
        /Zc:__cplusplus
        /utf-8
    )
else()
    target_compile_options(Vesta PRIVATE
        -Wall
        -Wextra
        -Wpedantic
    )
endif()

if(BUILD_TESTING)
    add_executable(PruebasBase
        tests/PruebasBase.cpp
        src/Base/Configuracion.cpp
        src/Base/Configuracion.h
        src/Base/Registro.cpp
        src/Base/Registro.h
        src/Base/RutasAplicacion.cpp
        src/Base/RutasAplicacion.h
    )

    target_include_directories(PruebasBase PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
    )

    target_link_libraries(PruebasBase PRIVATE Qt6::Core)
    target_compile_features(PruebasBase PRIVATE cxx_std_23)

    if(MSVC)
        target_compile_options(PruebasBase PRIVATE
            /W4
            /permissive-
            /Zc:__cplusplus
            /utf-8
        )
    else()
        target_compile_options(PruebasBase PRIVATE
            -Wall
            -Wextra
            -Wpedantic
        )
    endif()

    add_test(NAME PruebasBase COMMAND PruebasBase)

    add_executable(PruebasNormalizacionUnicode
        tests/PruebasNormalizacionUnicode.cpp
        src/Texto/NormalizacionUnicode.cpp
        src/Texto/NormalizacionUnicode.h
    )

    target_include_directories(PruebasNormalizacionUnicode PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
    )

    target_link_libraries(PruebasNormalizacionUnicode PRIVATE Qt6::Core)
    target_compile_features(PruebasNormalizacionUnicode PRIVATE cxx_std_23)

    if(MSVC)
        target_compile_options(PruebasNormalizacionUnicode PRIVATE
            /W4
            /permissive-
            /Zc:__cplusplus
            /utf-8
        )
    else()
        target_compile_options(PruebasNormalizacionUnicode PRIVATE
            -Wall
            -Wextra
            -Wpedantic
        )
    endif()

    add_test(NAME PruebasNormalizacionUnicode COMMAND PruebasNormalizacionUnicode)

    add_executable(PruebasAnalizadorNombres
        tests/PruebasAnalizadorNombres.cpp
        src/Texto/AnalizadorNombres.cpp
        src/Texto/AnalizadorNombres.h
    )

    target_include_directories(PruebasAnalizadorNombres PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
    )

    target_link_libraries(PruebasAnalizadorNombres PRIVATE Qt6::Core)
    target_compile_features(PruebasAnalizadorNombres PRIVATE cxx_std_23)

    if(MSVC)
        target_compile_options(PruebasAnalizadorNombres PRIVATE
            /W4
            /permissive-
            /Zc:__cplusplus
            /utf-8
        )
    else()
        target_compile_options(PruebasAnalizadorNombres PRIVATE
            -Wall
            -Wextra
            -Wpedantic
        )
    endif()

    add_test(NAME PruebasAnalizadorNombres COMMAND PruebasAnalizadorNombres)

    add_executable(PruebasRelacionesAnime
        tests/PruebasRelacionesAnime.cpp
        src/Anime/RelacionesAnime.cpp
        src/Anime/RelacionesAnime.h
        res/Recursos.qrc
    )

    target_include_directories(PruebasRelacionesAnime PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
    )

    target_link_libraries(PruebasRelacionesAnime PRIVATE Qt6::Core)
    target_compile_features(PruebasRelacionesAnime PRIVATE cxx_std_23)

    if(MSVC)
        target_compile_options(PruebasRelacionesAnime PRIVATE
            /W4
            /permissive-
            /Zc:__cplusplus
            /utf-8
        )
    else()
        target_compile_options(PruebasRelacionesAnime PRIVATE
            -Wall
            -Wextra
            -Wpedantic
        )
    endif()

    add_test(NAME PruebasRelacionesAnime COMMAND PruebasRelacionesAnime)

    add_executable(PruebasDeteccionMultimedia
        tests/PruebasDeteccionMultimedia.cpp
        src/Multimedia/DeteccionMultimedia.cpp
        src/Multimedia/DeteccionMultimedia.h
        src/Texto/AnalizadorNombres.cpp
        src/Texto/AnalizadorNombres.h
        res/Recursos.qrc
    )

    target_include_directories(PruebasDeteccionMultimedia PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
    )

    target_link_libraries(PruebasDeteccionMultimedia PRIVATE Qt6::Core)

    if(WIN32)
        target_link_libraries(PruebasDeteccionMultimedia PRIVATE user32 uiautomationcore ole32 oleaut32)
    endif()

    target_compile_features(PruebasDeteccionMultimedia PRIVATE cxx_std_23)

    if(MSVC)
        target_compile_options(PruebasDeteccionMultimedia PRIVATE
            /W4
            /permissive-
            /Zc:__cplusplus
            /utf-8
        )
    else()
        target_compile_options(PruebasDeteccionMultimedia PRIVATE
            -Wall
            -Wextra
            -Wpedantic
        )
    endif()

    add_test(NAME PruebasDeteccionMultimedia COMMAND PruebasDeteccionMultimedia)

    add_executable(PruebasMonitorMultimedia
        tests/PruebasMonitorMultimedia.cpp
        src/Multimedia/MonitorMultimedia.cpp
        src/Multimedia/MonitorMultimedia.h
        src/Multimedia/DeteccionMultimedia.cpp
        src/Multimedia/DeteccionMultimedia.h
        src/Texto/AnalizadorNombres.cpp
        src/Texto/AnalizadorNombres.h
        res/Recursos.qrc
    )

    target_include_directories(PruebasMonitorMultimedia PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
    )

    target_link_libraries(PruebasMonitorMultimedia PRIVATE
        Qt6::Concurrent
        Qt6::Core
    )

    if(WIN32)
        target_link_libraries(PruebasMonitorMultimedia PRIVATE user32 uiautomationcore ole32 oleaut32)
    endif()

    target_compile_features(PruebasMonitorMultimedia PRIVATE cxx_std_23)

    if(MSVC)
        target_compile_options(PruebasMonitorMultimedia PRIVATE
            /W4
            /permissive-
            /Zc:__cplusplus
            /utf-8
        )
    else()
        target_compile_options(PruebasMonitorMultimedia PRIVATE
            -Wall
            -Wextra
            -Wpedantic
        )
    endif()

    add_test(NAME PruebasMonitorMultimedia COMMAND PruebasMonitorMultimedia)

    add_executable(PruebasVentanaPrincipal
        tests/PruebasVentanaPrincipal.cpp
        src/Aplicacion/DialogoConfiguracion.cpp
        src/Aplicacion/DialogoConfiguracion.h
        src/Aplicacion/Tema.cpp
        src/Aplicacion/Tema.h
        src/Aplicacion/IconoSvg.cpp
        src/Aplicacion/IconoSvg.h
        src/Aplicacion/Localizacion.cpp
        src/Aplicacion/Localizacion.h
        src/Anime/ClienteAniList.cpp
        src/Anime/ClienteAniList.h
        src/Aplicacion/VentanaPrincipal.cpp
        src/Aplicacion/VentanaPrincipal.h
        src/Anime/ListaAnime.cpp
        src/Anime/ListaAnime.h
        src/Anime/ExportadorListaAnime.cpp
        src/Anime/ExportadorListaAnime.h
        src/Aplicacion/VistaBiblioteca.cpp
        src/Aplicacion/VistaBiblioteca.h
        src/Multimedia/IndexadorBiblioteca.cpp
        src/Multimedia/IndexadorBiblioteca.h
        src/Base/Configuracion.cpp
        src/Base/Configuracion.h
        src/Multimedia/MonitorMultimedia.cpp
        src/Multimedia/MonitorMultimedia.h
        src/Multimedia/HistorialMultimedia.cpp
        src/Multimedia/HistorialMultimedia.h
        src/Multimedia/DeteccionMultimedia.cpp
        src/Multimedia/DeteccionMultimedia.h
        src/Texto/AnalizadorNombres.cpp
        src/Texto/AnalizadorNombres.h
        res/Recursos.qrc
    )

    target_include_directories(PruebasVentanaPrincipal PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
    )

    target_link_libraries(PruebasVentanaPrincipal PRIVATE
        Qt6::Concurrent
        Qt6::Core
        Qt6::Gui
        Qt6::Network
        Qt6::Svg
        Qt6::Widgets
    )

    qt_add_translations(PruebasVentanaPrincipal
        TS_FILES translations/vesta_en.ts
        RESOURCE_PREFIX "/i18n"
    )

    if(WIN32)
        target_link_libraries(PruebasVentanaPrincipal PRIVATE user32 uiautomationcore ole32 oleaut32)
    endif()

    target_compile_features(PruebasVentanaPrincipal PRIVATE cxx_std_23)

    if(MSVC)
        target_compile_options(PruebasVentanaPrincipal PRIVATE
            /W4
            /permissive-
            /Zc:__cplusplus
            /utf-8
        )
    else()
        target_compile_options(PruebasVentanaPrincipal PRIVATE
            -Wall
            -Wextra
            -Wpedantic
        )
    endif()

    add_test(NAME PruebasVentanaPrincipal COMMAND PruebasVentanaPrincipal)
    set_tests_properties(PruebasVentanaPrincipal PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    )

    add_executable(PruebasBiblioteca
        tests/PruebasBiblioteca.cpp
        src/Aplicacion/VistaBiblioteca.cpp
        src/Aplicacion/VistaBiblioteca.h
        src/Aplicacion/Localizacion.cpp
        src/Aplicacion/Localizacion.h
        src/Multimedia/IndexadorBiblioteca.cpp
        src/Multimedia/IndexadorBiblioteca.h
        src/Texto/AnalizadorNombres.cpp
        src/Texto/AnalizadorNombres.h
        src/Base/Configuracion.cpp
        src/Base/Configuracion.h
    )

    target_include_directories(PruebasBiblioteca PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
    )

    target_link_libraries(PruebasBiblioteca PRIVATE
        Qt6::Concurrent
        Qt6::Core
        Qt6::Gui
        Qt6::Widgets
    )

    qt_add_translations(PruebasBiblioteca
        TS_FILES translations/vesta_en.ts
        RESOURCE_PREFIX "/i18n"
    )

    target_compile_features(PruebasBiblioteca PRIVATE cxx_std_23)

    if(MSVC)
        target_compile_options(PruebasBiblioteca PRIVATE
            /W4
            /permissive-
            /Zc:__cplusplus
            /utf-8
        )
    else()
        target_compile_options(PruebasBiblioteca PRIVATE
            -Wall
            -Wextra
            -Wpedantic
        )
    endif()

    add_test(NAME PruebasBiblioteca COMMAND PruebasBiblioteca)
    set_tests_properties(PruebasBiblioteca PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    )

    add_executable(PruebasIndexadorBiblioteca
        tests/PruebasIndexadorBiblioteca.cpp
        src/Multimedia/IndexadorBiblioteca.cpp
        src/Multimedia/IndexadorBiblioteca.h
        src/Texto/AnalizadorNombres.cpp
        src/Texto/AnalizadorNombres.h
    )

    target_include_directories(PruebasIndexadorBiblioteca PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
    )

    target_link_libraries(PruebasIndexadorBiblioteca PRIVATE Qt6::Core)
    target_compile_features(PruebasIndexadorBiblioteca PRIVATE cxx_std_23)

    if(MSVC)
        target_compile_options(PruebasIndexadorBiblioteca PRIVATE
            /W4
            /permissive-
            /Zc:__cplusplus
            /utf-8
        )
    else()
        target_compile_options(PruebasIndexadorBiblioteca PRIVATE
            -Wall
            -Wextra
            -Wpedantic
        )
    endif()

    add_test(NAME PruebasIndexadorBiblioteca COMMAND PruebasIndexadorBiblioteca)

    add_executable(PruebasHistorialMultimedia
        tests/PruebasHistorialMultimedia.cpp
        src/Multimedia/HistorialMultimedia.cpp
        src/Multimedia/HistorialMultimedia.h
        src/Base/Configuracion.cpp
        src/Base/Configuracion.h
    )

    target_include_directories(PruebasHistorialMultimedia PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
    )

    target_link_libraries(PruebasHistorialMultimedia PRIVATE Qt6::Core)
    target_compile_features(PruebasHistorialMultimedia PRIVATE cxx_std_23)

    if(MSVC)
        target_compile_options(PruebasHistorialMultimedia PRIVATE
            /W4
            /permissive-
            /Zc:__cplusplus
            /utf-8
        )
    else()
        target_compile_options(PruebasHistorialMultimedia PRIVATE
            -Wall
            -Wextra
            -Wpedantic
        )
    endif()

    add_test(NAME PruebasHistorialMultimedia COMMAND PruebasHistorialMultimedia)
endif()

if(BUILD_TESTING)
    add_executable(PruebasConfiguracion
        tests/PruebasConfiguracion.cpp
        src/Aplicacion/DialogoConfiguracion.cpp
        src/Aplicacion/DialogoConfiguracion.h
        src/Aplicacion/Tema.cpp
        src/Aplicacion/Tema.h
        src/Aplicacion/IconoSvg.cpp
        src/Aplicacion/IconoSvg.h
        src/Aplicacion/Localizacion.cpp
        src/Aplicacion/Localizacion.h
        res/Recursos.qrc
        src/Anime/ClienteAniList.cpp
        src/Anime/ClienteAniList.h
        src/Base/Configuracion.cpp
        src/Base/Configuracion.h
        src/Multimedia/DeteccionMultimedia.cpp
        src/Multimedia/DeteccionMultimedia.h
        src/Texto/AnalizadorNombres.cpp
        src/Texto/AnalizadorNombres.h
    )

    target_include_directories(PruebasConfiguracion PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
    )

    target_link_libraries(PruebasConfiguracion PRIVATE
        Qt6::Core
        Qt6::Gui
        Qt6::Network
        Qt6::Svg
        Qt6::Widgets
    )

    if(WIN32)
        target_link_libraries(PruebasConfiguracion PRIVATE user32 uiautomationcore ole32 oleaut32)
    endif()

    target_compile_features(PruebasConfiguracion PRIVATE cxx_std_23)

    if(MSVC)
        target_compile_options(PruebasConfiguracion PRIVATE
            /W4
            /permissive-
            /Zc:__cplusplus
            /utf-8
        )
    else()
        target_compile_options(PruebasConfiguracion PRIVATE
            -Wall
            -Wextra
            -Wpedantic
        )
    endif()

    qt_add_translations(PruebasConfiguracion
        TS_FILES translations/vesta_en.ts
        RESOURCE_PREFIX "/i18n"
    )

    add_test(NAME PruebasConfiguracion COMMAND PruebasConfiguracion)
    set_tests_properties(PruebasConfiguracion PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    )
endif()

if(BUILD_TESTING)
    add_executable(PruebasClienteAniList
        tests/PruebasClienteAniList.cpp
        src/Anime/ClienteAniList.cpp
        src/Anime/ClienteAniList.h
        src/Base/Configuracion.cpp
        src/Base/Configuracion.h
    )

    target_include_directories(PruebasClienteAniList PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
    )

    target_link_libraries(PruebasClienteAniList PRIVATE
        Qt6::Core
        Qt6::Network
    )
    target_compile_features(PruebasClienteAniList PRIVATE cxx_std_23)

    if(MSVC)
        target_compile_options(PruebasClienteAniList PRIVATE
            /W4
            /permissive-
            /Zc:__cplusplus
            /utf-8
        )
    else()
        target_compile_options(PruebasClienteAniList PRIVATE
            -Wall
            -Wextra
            -Wpedantic
        )
    endif()

    add_test(NAME PruebasClienteAniList COMMAND PruebasClienteAniList)
endif()

if(BUILD_TESTING)
    add_executable(PruebasListaAnime
        tests/PruebasListaAnime.cpp
        src/Anime/ListaAnime.cpp
        src/Anime/ListaAnime.h
        src/Anime/ExportadorListaAnime.cpp
        src/Anime/ExportadorListaAnime.h
        src/Base/Configuracion.cpp
        src/Base/Configuracion.h
    )

    target_include_directories(PruebasListaAnime PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
    )

    target_link_libraries(PruebasListaAnime PRIVATE Qt6::Core)
    target_compile_features(PruebasListaAnime PRIVATE cxx_std_23)

    if(MSVC)
        target_compile_options(PruebasListaAnime PRIVATE
            /W4
            /permissive-
            /Zc:__cplusplus
            /utf-8
        )
    else()
        target_compile_options(PruebasListaAnime PRIVATE
            -Wall
            -Wextra
            -Wpedantic
        )
    endif()

    add_test(NAME PruebasListaAnime COMMAND PruebasListaAnime)
endif()
