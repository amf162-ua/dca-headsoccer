#include "I18n.hpp"

// libintl.h solo se incluye aquí: en Windows redefine printf y setlocale con macros
#if defined(ENABLE_GETTEXT)
    #include <clocale>
    #include <string>
    #include <libintl.h>

    extern "C" {
        #include <raylib.h>
    }

    #ifndef GAME_INSTALL_LOCALE_DIR
        #define GAME_INSTALL_LOCALE_DIR ""
    #endif
#endif

namespace I18n
{
#if defined(ENABLE_GETTEXT)
    namespace
    {
        const char* const DOMAIN_NAME = "head-soccer-clash";

        // Junto al ejecutable (Windows y carpeta de compilación) o en la ruta de instalación (Linux)
        std::string findLocaleDirectory()
        {
            const std::string local = std::string(GetApplicationDirectory()) + "locale";
            return DirectoryExists(local.c_str()) ? local : GAME_INSTALL_LOCALE_DIR;
        }
    }

    void init()
    {
        // Solo el idioma de los mensajes: con LC_ALL cambiaría también la coma decimal
        setlocale(LC_MESSAGES, "");
        bindtextdomain(DOMAIN_NAME, findLocaleDirectory().c_str());
        // Raylib dibuja UTF-8. Sin esto, en Windows las tildes llegarían en la codificación del sistema
        bind_textdomain_codeset(DOMAIN_NAME, "UTF-8");
        textdomain(DOMAIN_NAME);
    }

    const char* translate(const char* text)
    {
        // Para gettext, la cadena vacía es la cabecera del fichero .po
        return (text[0] == '\0') ? text : gettext(text);
    }
#else
    void init() {}

    const char* translate(const char* text)
    {
        return text;
    }
#endif
}
