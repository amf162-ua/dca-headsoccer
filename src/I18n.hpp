#pragma once

#if defined(ENABLE_GETTEXT)
    #include <libintl.h>
    #define _(text) gettext(text)
#else
    #define _(text) (text)
#endif