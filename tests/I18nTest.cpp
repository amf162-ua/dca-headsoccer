#include "I18n.hpp"
#include <cassert>
#include <clocale>
#include <cstdlib>
#include <cstring>
#include <iostream>

void setVariable(const char* name, const char* value)
{
#ifdef _WIN32
    _putenv_s(name, value);
#else
    setenv(name, value, 1);
#endif
}

// gettext no traduce si el sistema está en el idioma "C" (ni en "C.UTF-8"): busca uno que esté instalado
bool useInstalledLocale()
{
#ifdef _WIN32
    setVariable("LC_ALL", "en_US");
    return true;
#else
    for (const char* name : { "en_US.UTF-8", "es_ES.UTF-8", "en_GB.UTF-8" })
    {
        if (std::setlocale(LC_ALL, name) != nullptr)
        {
            std::setlocale(LC_ALL, "C");
            setVariable("LC_ALL", name);
            return true;
        }
    }
    return false;
#endif
}

bool is(const char* text, const char* expected)
{
    const char* translated = _(text);
    if (std::strcmp(translated, expected) != 0)
    {
        std::cerr << "\"" << text << "\" -> \"" << translated << "\", se esperaba \"" << expected << "\"\n";
        return false;
    }
    return true;
}

int main()
{
    if (!useInstalledLocale())
    {
        std::cout << "No hay ningún idioma instalado: prueba omitida." << std::endl;
        return 77;
    }

    setVariable("LANGUAGE", "en");
    I18n::init();
    assert(is("JUGAR", "PLAY"));
    assert(is("CANCHA CLÁSICA", "CLASSIC PITCH")); // Los textos de las tablas también se traducen
    assert(is("texto sin traducir", "texto sin traducir"));
    assert(is("", ""));                           // Y no la cabecera del .po

    // Cambio de idioma con el juego abierto, en los dos sentidos
    assert(I18n::canChangeLanguage());
    assert(std::strcmp(I18n::language(), "en") == 0);
    I18n::setLanguage("es");
    assert(std::strcmp(I18n::language(), "es") == 0);
    assert(is("JUGAR", "JUGAR"));
    I18n::setLanguage("en");
    assert(std::strcmp(I18n::language(), "en") == 0);
    assert(is("JUGAR", "PLAY"));

#ifndef _WIN32
    // Aunque el sistema esté en el idioma genérico, se usa otro que esté instalado
    setVariable("LC_ALL", "C");
    I18n::init();
    assert(is("JUGAR", "PLAY"));
#endif

    std::cout << "Pruebas de traducciones superadas." << std::endl;
    return 0;
}
