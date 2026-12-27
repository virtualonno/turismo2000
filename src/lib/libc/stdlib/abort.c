/* Abnormal process termination: repeatedly raise SIGABRT and call _exit(1). */

/* Hide <stdlib.h>'s noreturn attribute on _exit so ee-gcc keeps the while(1) back-edge. */
#define _exit _newlib_noreturn_exit
#include <stdlib.h>
#include <signal.h>
#undef _exit

extern int raise (int);
extern void _exit (int);

void
abort (void)
{
  while (1)
    {
      raise (SIGABRT);
      _exit (1);
    }
}
