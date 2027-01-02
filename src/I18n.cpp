#include "I18n.hpp"

// libintl.h solo se incluye aquí: en Windows redefine printf y setlocale con macros
#if defined(ENABLE_GETTEXT)
    #include <clocale>
    #include <cstdlib>
    #include <cstring>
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

        // gettext busca las traducciones en el idioma que indique esta variable
        void setLanguageVariable(const char* code)
        {
#ifdef _WIN32
            _putenv_s("LANGUAGE", code);
#else
            setenv("LANGUAGE", code, 1);
#endif
        }

        // Con los idiomas genéricos "C", "C.UTF-8" y "POSIX", gettext no traduce nada
        bool isGenericLocale()
        {
            const char* name = setlocale(LC_MESSAGES, nullptr);
            return name == nullptr || std::strcmp(name, "C") == 0 ||
                   std::strncmp(name, "C.", 2) == 0 || std::strcmp(name, "POSIX") == 0;
        }

        // Si el sistema usa uno genérico, probamos con otro que esté instalado
        void leaveGenericLocale()
        {
            for (const char* name : { "es_ES.UTF-8", "en_US.UTF-8", "en_GB.UTF-8" })
            {
                if (setlocale(LC_MESSAGES, name) != nullptr)
                {
                    if (std::getenv("LANGUAGE") == nullptr)
                    {
                        setLanguageVariable("es"); // El sistema no pide ninguno: el del juego
                    }
                    return;
                }
            }
        }
    }

    void init()
    {
        // Solo el idioma de los mensajes: con LC_ALL cambiaría también la coma decimal
        setlocale(LC_MESSAGES, "");
        if (isGenericLocale())
        {
            leaveGenericLocale();
        }
        bindtextdomain(DOMAIN_NAME, findLocaleDirectory().c_str());
        // Raylib dibuja UTF-8. Sin esto, en Windows las tildes llegarían en la codificación del sistema
        bind_textdomain_codeset(DOMAIN_NAME, "UTF-8");
        textdomain(DOMAIN_NAME);
    }

    void setLanguage(const char* code)
    {
        setLanguageVariable(code);
        textdomain(DOMAIN_NAME); // Avisa a gettext de que olvide los textos que ya había buscado
    }

    bool canChangeLanguage()
    {
        const std::string english = findLocaleDirectory() + "/en/LC_MESSAGES/" + DOMAIN_NAME + ".mo";
        return !isGenericLocale() && FileExists(english.c_str());
    }

    const char* translate(const char* text)
    {
        // Para gettext, la cadena vacía es la cabecera del fichero .po
        return (text[0] == '\0') ? text : gettext(text);
    }
#else
    void init() {}

    void setLanguage(const char*) {}

    bool canChangeLanguage()
    {
        return false;
    }

    const char* translate(const char* text)
    {
        return text;
    }
#endif

    const char* language()
    {
        // Cada fichero de po/ "traduce" este texto por su propio código
        return _("es");
    }
}
