/* xnlog.c -- NovaLogic's xn library: a log file */
#include <stddef.h>
#include "xn.h"

/* 0x100112e0: adds one line to the log file, when the log is on */
void xnlog_Write(XNLOG *log, const char *text)
{
    if (log == NULL || !(log->flags & XNLOG_ON))
        return;
    xnmutex_Lock(log->mutex);
    if (text != NULL)
        xnfile_AppendLine(log->file, text);
    else
        xnfile_AppendLine(log->file, g_xnEmpty);
    xnmutex_Unlock(log->mutex);
}
