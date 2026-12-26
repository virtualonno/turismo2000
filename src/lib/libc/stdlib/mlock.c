/* No-op recursive lock hooks for the malloc pool; override for multi-threaded or reentrant use. */

#include <malloc.h>

void
__malloc_lock (ptr)
     struct _reent *ptr;
{
}

void
__malloc_unlock (ptr)
     struct _reent *ptr;
{
}
