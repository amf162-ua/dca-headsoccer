cmake_minimum_required(VERSION 3.16)
project(HeadSoccerClash VERSION 1.0.0 LANGUAGES CXX C)
if(WIN32)
    enable_language(RC)
endif()
include(GNUInstallDirs)

# Usar el estándar C++17 de forma estricta
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Directorio de salida para los binarios compilados
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# ==========================================
# DEPENDENCIAS EXTERNAS (Raylib y EnTT desde GitHub)
# ==========================================
include(cmake/Dependencies.cmake)
include(cmake/Gettext.cmake)

# ==========================================
# DETECCIÓN DE CÓDIGO Y CABECERAS
# ==========================================
file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS "src/*.cpp")

# ==========================================
# CREACIÓN DEL EJECUTABLE Y ENLAZADO
# ==========================================
add_executable(head-soccer-clash ${SOURCES})

if(WIN32)
    # Icono del .exe y aplicación de ventana, sin la consola negra detrás
    target_sources(head-soccer-clash PRIVATE packaging/head-soccer-clash.rc)
    set_target_properties(head-soccer-clash PROPERTIES WIN32_EXECUTABLE ON)
    if(MSVC)
        target_link_options(head-soccer-clash PRIVATE /ENTRY:mainCRTStartup)
    endif()
endif()

if(MSVC)
    target_compile_options(head-soccer-clash PRIVATE /W4 /utf-8)
else()
    target_compile_options(head-soccer-clash PRIVATE -Wall -Wextra -Wno-unused-parameter)
endif()

target_include_directories(head-soccer-clash PRIVATE
    "${PROJECT_SOURCE_DIR}/src"
    "${PROJECT_SOURCE_DIR}/src/engine"
    "${PROJECT_SOURCE_DIR}/src/engine/debug"
    "${PROJECT_SOURCE_DIR}/src/engine/physics"
)

target_compile_definitions(head-soccer-clash PRIVATE
    GAME_INSTALL_DATA_DIR="${CMAKE_INSTALL_FULL_DATADIR}/head-soccer-clash"
)

add_custom_command(TARGET head-soccer-clash POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${PROJECT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:head-soccer-clash>/assets"
)

# Enlazado unificado: Raylib aporta sus cabeceras y librerías del sistema
target_link_libraries(head-soccer-clash PRIVATE raylib EnTT::EnTT)
target_use_gettext(head-soccer-clash)

if(EMSCRIPTEN)
    set_target_properties(head-soccer-clash PROPERTIES SUFFIX ".html")
    target_link_options(head-soccer-clash PRIVATE
        -sUSE_GLFW=3
        -sASYNCIFY
        -sALLOW_MEMORY_GROWTH=1
        "--preload-file=${PROJECT_SOURCE_DIR}/assets@/assets"
        "--shell-file=${raylib_SOURCE_DIR}/src/minshell.html"
    )
elseif(MINGW)
    target_link_options(head-soccer-clash PRIVATE -static)
endif()

# ==========================================
# REGLAS DE INSTALACIÓN (paquetes y make install)
# ==========================================
if(WIN32)
    # En Windows va todo en la misma carpeta: el juego busca assets/ y locale/ junto al .exe
    set(GAME_BIN_DIR ".")
    set(GAME_ASSETS_DIR "assets")
    set(GAME_LOCALE_DIR "locale")
else()
    set(GAME_BIN_DIR "${CMAKE_INSTALL_BINDIR}")
    set(GAME_ASSETS_DIR "${CMAKE_INSTALL_DATADIR}/head-soccer-clash/assets")
    set(GAME_LOCALE_DIR "${CMAKE_INSTALL_LOCALEDIR}")
endif()

install(TARGETS head-soccer-clash RUNTIME DESTINATION "${GAME_BIN_DIR}")
install(DIRECTORY assets/ DESTINATION "${GAME_ASSETS_DIR}")
if(ENABLE_GETTEXT)
    install(DIRECTORY "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/locale/"
        DESTINATION "${GAME_LOCALE_DIR}"
    )
endif()

if(UNIX AND NOT EMSCRIPTEN)
    install(FILES
        packaging/head-soccer-clash.desktop
        DESTINATION "${CMAKE_INSTALL_DATADIR}/applications"
    )
    install(FILES
        packaging/head-soccer-clash.svg
        DESTINATION "${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps"
    )
endif()

# ==========================================
# PRUEBAS AUTOMÁTICAS (CTest)
# ==========================================
option(ENABLE_TESTS "Compilar pruebas automáticas" ON)

if(ENABLE_TESTS AND NOT EMSCRIPTEN)
    enable_testing()

    # Código del juego sin main.cpp: se compila una sola vez y lo comparten todos los tests
    set(TEST_SOURCES ${SOURCES})
    list(FILTER TEST_SOURCES EXCLUDE REGEX ".*main\\.cpp$")
    add_library(game_core STATIC ${TEST_SOURCES})
    target_include_directories(game_core PUBLIC
        "${PROJECT_SOURCE_DIR}/src"
        "${PROJECT_SOURCE_DIR}/src/engine"
        "${PROJECT_SOURCE_DIR}/src/engine/debug"
        "${PROJECT_SOURCE_DIR}/src/engine/physics"
    )
    target_link_libraries(game_core PUBLIC raylib EnTT::EnTT)
    target_use_gettext(game_core)
    if(MSVC)
        target_compile_options(game_core PUBLIC /utf-8)
    elseif(MINGW)
        target_link_options(game_core PUBLIC -static) # Los tests tampoco necesitan DLLs
    endif()

    # Para añadir un test: add_game_test(<nombre en CTest> <fichero de tests/ sin .cpp>)
    function(add_game_test test_name test_file)
        add_executable(${test_file} tests/${test_file}.cpp)
        target_link_libraries(${test_file} PRIVATE game_core)
        # Los tests usan assert(): en Release hay que quitar NDEBUG o no comprobarían nada
        target_compile_options(${test_file} PRIVATE $<IF:$<CXX_COMPILER_ID:MSVC>,/UNDEBUG,-UNDEBUG>)
        # Se ejecutan en bin/<Config>, donde POST_BUILD ya copió assets/
        add_test(NAME ${test_name} COMMAND ${test_file}
                 WORKING_DIRECTORY $<TARGET_FILE_DIR:head-soccer-clash>)
    endfunction()

    add_game_test(MatchRulesTest       MatchRulesTest)
    add_game_test(PowerUpTest          PowerUpTest)
    add_game_test(MultiBallTest        MultiBallTest)
    add_game_test(SuperKickTest        test_super_kick)
    add_game_test(FreezePowerUpTest    test_freeze_powerup)
    add_game_test(LunarCrowdTest       test_lunar_crowd)
    add_game_test(ResourcesManagerTest ResourcesManagerTest)
    add_game_test(SoundManagerTest     SoundManagerTest)
    add_game_test(ScreenTest           ScreenTest)
    add_game_test(CollisionTest        CollisionTest)
    add_game_test(GiantHeadTest        test_giant_head)
    add_game_test(MatchSystemsTest     MatchSystemsTest)
    add_game_test(QuakeTest            QuakeTest)
    add_game_test(AnimationTest        AnimationTest)
    if(ENABLE_GETTEXT)
        add_game_test(I18nTest         I18nTest)
        set_tests_properties(I18nTest PROPERTIES SKIP_RETURN_CODE 77) # Sin ningún idioma instalado en el sistema
    endif()
endif()

# ==========================================
# EMPAQUETADO CON CPack (DEB en Linux, instalador .exe y .zip en Windows)
# ==========================================
set(CPACK_PACKAGE_NAME "head-soccer-clash")
set(CPACK_PACKAGE_VENDOR "DCA Team")
set(CPACK_PACKAGE_VERSION_MAJOR ${PROJECT_VERSION_MAJOR})
set(CPACK_PACKAGE_VERSION_MINOR ${PROJECT_VERSION_MINOR})
set(CPACK_PACKAGE_VERSION_PATCH ${PROJECT_VERSION_PATCH})
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Head Soccer Clash - Juego arcade de futbol 1 vs 1")
set(CPACK_PACKAGE_CONTACT "amf162@alu.ua.es")

if(UNIX AND NOT APPLE AND NOT EMSCRIPTEN)
    set(CPACK_GENERATOR "DEB")
    set(CPACK_DEBIAN_PACKAGE_MAINTAINER "DCA Team <amf162@alu.ua.es>")
    set(CPACK_DEBIAN_PACKAGE_SECTION "games")
    set(CPACK_DEBIAN_PACKAGE_PRIORITY "optional")
    set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
    set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
    set(CPACK_PACKAGING_INSTALL_PREFIX "/usr")
elseif(WIN32)
    set(CPACK_GENERATOR "NSIS;ZIP")
    set(CPACK_PACKAGE_FILE_NAME "head-soccer-clash-${PROJECT_VERSION}-win64")
    set(CPACK_PACKAGE_INSTALL_DIRECTORY "Head Soccer Clash")

    # NSIS pide la licencia con extensión .txt
    configure_file(LICENSE "${CMAKE_BINARY_DIR}/LICENSE.txt" COPYONLY)
    set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_BINARY_DIR}/LICENSE.txt")

    set(CPACK_NSIS_DISPLAY_NAME "Head Soccer Clash")
    set(CPACK_NSIS_PACKAGE_NAME "Head Soccer Clash")
    set(CPACK_NSIS_MUI_ICON "${PROJECT_SOURCE_DIR}/packaging/head-soccer-clash.ico")
    set(CPACK_NSIS_MUI_UNIICON "${PROJECT_SOURCE_DIR}/packaging/head-soccer-clash.ico")
    set(CPACK_NSIS_INSTALLED_ICON_NAME "head-soccer-clash.exe")
    set(CPACK_NSIS_ENABLE_UNINSTALL_BEFORE_INSTALL ON)

    # Accesos directos del menú Inicio y del escritorio
    set(CPACK_NSIS_EXECUTABLES_DIRECTORY ".")
    set(CPACK_PACKAGE_EXECUTABLES "head-soccer-clash;Head Soccer Clash")
    set(CPACK_CREATE_DESKTOP_LINKS "head-soccer-clash")
endif()

include(CPack)
