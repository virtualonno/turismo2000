#define MISSING_SYSCALL_NAMES 1
/* Reentrant versions of sbrk system call.  This implementation just
   calls the stat system call.  */

#include <reent.h>
#include <unistd.h>
#include <_syslist.h>

/* Some targets provides their own versions of these functions.  Those
   targets should define REENTRANT_SYSCALLS_PROVIDED in TARGET_CFLAGS.  */

#ifdef _REENT_ONLY
#ifndef REENTRANT_SYSCALLS_PROVIDED
#define REENTRANT_SYSCALLS_PROVIDED
#endif
#endif

/* Omitted when MALLOC_PROVIDED is defined.  */

#if defined (REENTRANT_SYSCALLS_PROVIDED) || defined (MALLOC_PROVIDED)

int _dummy_sbrk_syscalls = 1;

#else

/* We use the errno variable used by the system dependent layer.  */
#undef errno
int errno;

/* Reentrant sbrk(incr) using ptr->_errno. */

void *
_sbrk_r (ptr, incr)
     struct _reent *ptr;
     size_t incr;
{
  char *ret;
  void *_sbrk(size_t);

  errno = 0;
  if ((ret = (char *)(_sbrk (incr))) == (void *) -1 && errno != 0)
    ptr->_errno = errno;
  return ret;
}

#endif /* ! defined (REENTRANT_SYSCALLS_PROVIDED) */
