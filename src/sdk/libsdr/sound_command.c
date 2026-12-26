#include "cd_stream.h"

/* callCdStream keeps the function too: the module only announces the event. */
void setCdStreamCallback(void (*function)(void))
{
    callCdStream(CD_STREAM_SET_CALLBACK, (unsigned int)function, 0, 0);
}
