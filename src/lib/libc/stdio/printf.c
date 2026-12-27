/*
 * Reentrant and default-context printf wrappers dispatching to vfprintf.
 */

#include <_ansi.h>
#include <stdio.h>
#include <stdarg.h>
#include "local.h"

/* Format and write arguments to ptr's stdout stream. */

int
_printf_r (struct _reent *ptr, const char *fmt, ...)
{
  int ret;
  va_list ap;

  va_start (ap, fmt);
  ret = _vfprintf_r (ptr, _stdout_r (ptr), fmt, ap);
  va_end (ap);
  return ret;
}

#ifndef _REENT_ONLY

/* Format and write arguments to the current reentrant context's stdout stream. */

int
printf (const char *format, ...)
{
  int ret;
  va_list ap;

  va_start (ap, format);
  _stdout_r (_REENT)->_data = _REENT;
  ret = vfprintf (_stdout_r (_REENT), format, ap);
  va_end (ap);
  return ret;
}

#endif /* ! _REENT_ONLY */
