/* Simple signal/raise implementation and reentrant variants for embedded targets. */

/*
 * signal.c
 * Original Author:	G. Haley
 *
 * signal associates the function pointed to by func with the signal sig. When
 * a signal occurs, the value of func determines the action taken as follows:
 * if func is SIG_DFL, the default handling for that signal will occur; if func
 * is SIG_IGN, the signal will be ignored; otherwise, the default handling for
 * the signal is restored (SIG_DFL), and the function func is called with sig
 * as its argument. Returns the value of func for the previous call to signal
 * for the signal sig, or SIG_ERR if the request fails.
 */

/* _init_signal initializes the signal handlers for each signal; called by crt0 at startup. */

#ifdef SIGNAL_PROVIDED

int _dummy_simulated_signal;

#else

#include <errno.h>
#include <signal.h>
#include <stddef.h>
#include <stdlib.h>
#include <reent.h>
#include <_syslist.h>

/* Lazily allocate the reentrant signal table and initialize every slot to
   the default action.  A null table therefore means that no signal state has
   been allocated for this reentrancy context yet. */
int
_init_signal_r (struct _reent *ptr)
{
  int i;

  if (ptr->_sig_func == NULL)
    {
      ptr->_sig_func = (_sig_func_ptr *)_malloc_r (ptr, sizeof (_sig_func_ptr) * NSIG);
      if (ptr->_sig_func == NULL)
	return -1;

      for (i = 0; i < NSIG; i++)
	ptr->_sig_func[i] = SIG_DFL;
    }

  return 0;
}

/* Install one handler in the reentrant table, returning the handler that
   was replaced.  Invalid signal numbers are reported through the context's
   errno without allocating a table. */
_sig_func_ptr
_signal_r (struct _reent *ptr, int sig, _sig_func_ptr func)
{
  _sig_func_ptr old_func;

  if (sig < 0 || sig >= NSIG)
    {
      ptr->_errno = EINVAL;
      return SIG_ERR;
    }

  if (ptr->_sig_func == NULL && _init_signal_r (ptr) != 0)
    return SIG_ERR;
  
  old_func = ptr->_sig_func[sig];
  ptr->_sig_func[sig] = func;

  return old_func;
}

/* Raise a signal in a reentrant context.  The default action is delegated
   to _kill_r for the current process, ignored signals do nothing, and a user
   handler is reset to SIG_DFL before it is called. */
int 
_raise_r (ptr, sig)
     struct _reent *ptr;
     int sig;
{
  _sig_func_ptr func;
  int result = 0;

  if (sig < 0 || sig >= NSIG)
    {
      ptr->_errno = EINVAL;
      return -1;
    }

  if (ptr->_sig_func == NULL && _init_signal_r (ptr) != 0)
    return -1;
  
  switch ((_POINTER_INT) ptr->_sig_func[sig])
    {
    case SIG_DFL:
      return _kill_r (ptr, _getpid_r (ptr), sig);

    case SIG_IGN:
      break;

    case SIG_ERR:
      ptr->_errno = EINVAL;
      result = 1;
      break;

    default:
      func = ptr->_sig_func[sig];
      ptr->_sig_func[sig] = SIG_DFL;
      func (sig);
      break;
    }

  return result;
}

/* Dispatch a signal from the low-level trampoline.  Return codes identify
   the default, error, and ignored actions; a user handler is one-shot and is
   reset to SIG_DFL before invocation. */
int
__sigtramp_r (ptr, sig)
     struct _reent *ptr;
     int sig;
{
  _sig_func_ptr func;

  if (sig < 0 || sig >= NSIG)
    {
      return -1;
    }

  if (ptr->_sig_func == NULL && _init_signal_r (ptr) != 0)
    return -1;
  
  switch ((_POINTER_INT) ptr->_sig_func[sig])
    {
    case SIG_DFL:
      return 1;

    case SIG_ERR:
      return 2;

    case SIG_IGN:
      return 3;

    default:
      func = ptr->_sig_func[sig];
      ptr->_sig_func[sig] = SIG_DFL;
      func (sig);
      return 0;
    }
}

#ifndef _REENT_ONLY

/* Non-reentrant raise wrapper using the process-wide reentrancy context. */
int 
raise (sig)
     int sig;
{
  return _raise_r (_REENT, sig);
}

/* Non-reentrant signal wrapper using the process-wide reentrancy context. */
_sig_func_ptr
signal (int sig, _sig_func_ptr func)
{
  return _signal_r (_REENT, sig, func);
}

/* Initialize the process-wide signal table. */
int 
_init_signal ()
{
  return _init_signal_r (_REENT);
}

/* Dispatch a signal through the process-wide trampoline context. */
int
__sigtramp (int sig)
{
  return __sigtramp_r (_REENT, sig);
}

#endif

#endif /* !SIGNAL_PROVIDED */
