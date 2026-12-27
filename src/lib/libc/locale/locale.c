/* C-locale state and reentrant locale wrappers. */

#include <locale.h>
#include <string.h>
#include <limits.h>
#include <reent.h>

/* Maximum bytes in a multibyte character for the active locale. */
#ifdef __CYGWIN__
int __declspec(dllexport) __mb_cur_max = 1;
#else
int __mb_cur_max = 1;
#endif

/* The implementation's fixed C-locale formatting conventions. */
static _CONST struct lconv lconv = 
{
  ".", "", "", "", "", "", "", "", "", "",
  CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX,
  CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX,
};


/* Updates or queries per-reent locale state for the supported C locales. */
char *
_setlocale_r (struct _reent *p, int category, const char *locale)
{
  static char lc_ctype[8] = "C";
  static char last_lc_ctype[8] = "C";

#ifndef MB_CAPABLE
  if (locale)
    { 
      if (strcmp (locale, "C") && strcmp (locale, ""))
        return 0;
      p->_current_category = category;  
      p->_current_locale = locale;
    }
  return "C";
#else
  if (locale)
    {
      if (category != LC_CTYPE) 
        { 
          if (strcmp (locale, "C") && strcmp (locale, ""))
            return 0;
          if (category == LC_ALL)
            {
              strcpy (last_lc_ctype, lc_ctype);
              strcpy (lc_ctype, locale);
              __mb_cur_max = 1;
            }
        }
      else
        { 
          if (strcmp (locale, "C") && strcmp (locale, "") &&
              strcmp (locale, "C") && strcmp (locale, "C-JIS") && 
              strcmp (locale, "C-EUCJP") && strcmp (locale, "C-SJIS"))
            return 0;

          strcpy (last_lc_ctype, lc_ctype);
          strcpy (lc_ctype, locale);

          if (!strcmp (locale, "C-JIS"))
            __mb_cur_max = 8;
          else if (strlen (locale) > 1)
            __mb_cur_max = 2;
          else
            __mb_cur_max = 1; 
        }
      p->_current_category = category;  
      p->_current_locale = locale;

      if (category == LC_CTYPE)
        return last_lc_ctype;
    }
  else
    {
      if (category == LC_CTYPE)
        return lc_ctype;
    }
 
  return "C";
#endif
  
}


/* Returns the shared C-locale formatting record. */
struct lconv *
_localeconv_r (struct _reent *data)
{
  return (struct lconv *) &lconv;
}

#ifndef _REENT_ONLY

/* Non-reentrant wrapper using the process reentrancy object. */
char *
setlocale (int category, const char *locale)
{
  return _setlocale_r (_REENT, category, locale);
}


/* Non-reentrant wrapper for the shared locale-conventions record. */
struct lconv *
localeconv (void)
{
  return _localeconv_r (_REENT);
}

#endif
