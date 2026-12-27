/* Reentrant versions of write system call. */

#include "reent_config.h"
#include <reent.h>
#include <unistd.h>
#include <_syslist.h>

/* Targets supplying custom versions define REENTRANT_SYSCALLS_PROVIDED.  */

#ifdef _REENT_ONLY
#ifndef REENTRANT_SYSCALLS_PROVIDED
#define REENTRANT_SYSCALLS_PROVIDED
#endif
#endif

#ifndef REENTRANT_SYSCALLS_PROVIDED

/* We use the errno variable used by the system dependent layer.  */
#undef errno
extern int errno;

/* Reentrant write(fd, buf, cnt) using ptr->_errno. */

long
_write_r (struct _reent *ptr, int fd, const void *buf, size_t cnt)
{
  long ret;

  errno = 0;
  if ((ret = _write (fd, buf, cnt)) == -1 && errno != 0)
    ptr->_errno = errno;
  return ret;
}

#endif /* ! defined (REENTRANT_SYSCALLS_PROVIDED) */
