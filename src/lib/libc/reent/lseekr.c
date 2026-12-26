#define MISSING_SYSCALL_NAMES 1
/* Reentrant versions of lseek system call. */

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

/* Reentrant lseek(fd, pos, whence) using ptr->_errno. */

off_t
_lseek_r (ptr, fd, pos, whence)
     struct _reent *ptr;
     int fd;
     off_t pos;
     int whence;
{
  off_t ret;

  errno = 0;
  if ((ret = _lseek (fd, pos, whence)) == (off_t) -1 && errno != 0)
    ptr->_errno = errno;
  return ret;
}

#endif /* ! defined (REENTRANT_SYSCALLS_PROVIDED) */
