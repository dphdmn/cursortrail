#ifndef CURSOR_RESTORE_H
#define CURSOR_RESTORE_H

#ifdef _WIN32

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>

namespace CursorRestore
{
// Reloads the cursor scheme from HKCU\Control Panel\Cursors. This is the exact
// inverse of SetSystemCursor: it restores a custom scheme when values are set,
// and the real Windows default scheme when they are empty. Loading guessed
// *_m.cur files here produced an old monochrome "default" cursor on Windows 10/11.
inline void RestoreSystemCursors()
{
    SystemParametersInfoW(SPI_SETCURSORS, 0, nullptr, SPIF_SENDCHANGE);
}
}

#endif // _WIN32

#endif // CURSOR_RESTORE_H
