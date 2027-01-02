#pragma once

/*
    Traducciones con gettext. Los textos del código están en español y las
    traducciones, en po/ (se actualizan con scripts/update-po.sh).
      _("texto")   lo traduce en ese momento.
      N_("texto")  solo lo marca para traducir, para las tablas constantes: al dibujarlo se usa _(variable).
*/
namespace I18n
{
    // Elige el idioma del sistema. Llamar una vez al arrancar, antes de mostrar textos.
    // Para forzar otro idioma se puede usar la variable de entorno LANGUAGE (por ejemplo, LANGUAGE=en).
    void init();

    // Idioma en el que se ven los textos: "es" o "en"
    const char* language();

    // Cambia el idioma con el juego abierto. Recibe el código de un fichero de po/ ("es", "en").
    void setLanguage(const char* code);

    // false si no hay traducciones: versión web, o un Linux sin ningún idioma instalado
    bool canChangeLanguage();

    // Devuelve el mismo texto si no hay traducción o si el juego se ha compilado sin gettext
    const char* translate(const char* text);
}

#define _(text) I18n::translate(text)
#define N_(text) text
