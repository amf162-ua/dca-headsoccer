# ==========================================
# TRADUCCIONES (gettext)
# ==========================================
# Compila po/*.po a ficheros .mo junto al ejecutable (bin/locale/<idioma>/LC_MESSAGES)
# y los instala. En Linux, libintl viene con la biblioteca de C. En Windows hace falta
# la de GNU: en MSYS2 está en el paquete mingw-w64-ucrt-x86_64-gettext-runtime.
set(GETTEXT_DOMAIN "head-soccer-clash")

if(EMSCRIPTEN)
    set(ENABLE_GETTEXT_DEFAULT OFF)
else()
    set(ENABLE_GETTEXT_DEFAULT ON)
endif()
option(ENABLE_GETTEXT "Traducir el juego con gettext" ${ENABLE_GETTEXT_DEFAULT})

# Da a un objetivo todo lo necesario para usar libintl. Sin gettext no hace nada.
function(target_use_gettext target)
    if(NOT ENABLE_GETTEXT)
        return()
    endif()
    target_compile_definitions(${target} PRIVATE
        ENABLE_GETTEXT
        GAME_INSTALL_LOCALE_DIR="${CMAKE_INSTALL_FULL_LOCALEDIR}"
    )
    target_include_directories(${target} PRIVATE ${Intl_INCLUDE_DIRS})
    target_link_libraries(${target} PUBLIC ${GETTEXT_LIBRARIES})
    add_dependencies(${target} translations)
endfunction()

if(NOT ENABLE_GETTEXT)
    return()
endif()

if(MINGW)
    # El ejecutable se enlaza de forma estática: preferimos libintl.a a la DLL
    set(CMAKE_FIND_LIBRARY_SUFFIXES .a)
endif()
find_package(Intl)
find_program(MSGFMT_EXECUTABLE msgfmt)

if(NOT Intl_FOUND OR NOT MSGFMT_EXECUTABLE)
    message(WARNING "No se ha encontrado gettext (libintl y msgfmt): el juego saldrá solo en español.")
    set(ENABLE_GETTEXT OFF)
    return()
endif()

set(GETTEXT_LIBRARIES ${Intl_LIBRARIES})
if(MINGW)
    # libintl.a necesita iconv para convertir codificaciones
    find_library(ICONV_LIBRARY iconv)
    if(ICONV_LIBRARY)
        list(APPEND GETTEXT_LIBRARIES ${ICONV_LIBRARY})
    endif()
endif()

set(MO_FILES "")
file(GLOB PO_FILES CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/po/*.po")
foreach(po_file ${PO_FILES})
    get_filename_component(language ${po_file} NAME_WE)
    set(mo_dir "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/locale/${language}/LC_MESSAGES")
    set(mo_file "${mo_dir}/${GETTEXT_DOMAIN}.mo")
    add_custom_command(
        OUTPUT ${mo_file}
        COMMAND ${CMAKE_COMMAND} -E make_directory ${mo_dir}
        COMMAND ${MSGFMT_EXECUTABLE} --check -o ${mo_file} ${po_file}
        DEPENDS ${po_file}
        VERBATIM
    )
    list(APPEND MO_FILES ${mo_file})
endforeach()
add_custom_target(translations ALL DEPENDS ${MO_FILES})
