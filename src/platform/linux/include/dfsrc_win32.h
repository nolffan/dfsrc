/* dfsrc_win32.h -- Linux: the part of Win32 that the game uses and DXVK
 * Native's windows_base.h does not declare (docs/PORTING.md).
 *
 * The types and constants have their Win32 values. The functions are
 * declared here and implemented on SDL2 and POSIX in src/platform/linux/
 * (not written yet: see docs/PORTING.md for the order). Nothing here is
 * used by the Windows builds.
 *
 * DXVK Native defines __stdcall and WINAPI as nothing: on Linux every
 * function, COM methods included, has the C calling convention.
 */
#ifndef DFSRC_WIN32_H
#define DFSRC_WIN32_H

#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <strings.h>
#include "dfsrc_crt.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ---------------------------------------------------------------- types */
typedef LONG_PTR LPARAM;
typedef UINT_PTR WPARAM;
typedef LONG_PTR LRESULT;
typedef int HFILE;
typedef WORD ATOM;
typedef DWORD *PDWORD; /* (LPDWORD: windows_base.h) */
typedef BYTE *LPBYTE, *PBYTE;
typedef WORD *LPWORD;
typedef BOOL *LPBOOL;
typedef int *LPINT;
typedef char *LPTSTR;
typedef const char *LPCTSTR;
typedef void *HGDIOBJ, *HICON, *HCURSOR, *HBRUSH, *HMENU, *HFONT, *HBITMAP, *HGLOBAL, *HRSRC;
typedef void *LPSECURITY_ATTRIBUTES;
typedef ULONG_PTR DWORD_PTR;
typedef GUID *LPGUID;
typedef UINT *PUINT, *LPUINT;
/* Windows' tags of its structures, the ones DXVK names otherwise */
#define tagRECT RECT
#define tagPOINT POINT
#define tagSIZE SIZE

typedef LRESULT (*WNDPROC)(HWND, UINT, WPARAM, LPARAM);
typedef INT_PTR (*DLGPROC)(HWND, UINT, WPARAM, LPARAM);
typedef void (*TIMERPROC)(HWND, UINT, UINT_PTR, DWORD);
typedef DWORD (*LPTHREAD_START_ROUTINE)(void *);
typedef INT_PTR (*FARPROC)(void);

typedef struct tagMSG {
    HWND hwnd;
    UINT message;
    WPARAM wParam;
    LPARAM lParam;
    DWORD time;
    POINT pt;
} MSG, *LPMSG;

typedef struct tagWNDCLASSA {
    UINT style;
    WNDPROC lpfnWndProc;
    int cbClsExtra;
    int cbWndExtra;
    HINSTANCE hInstance;
    HICON hIcon;
    HCURSOR hCursor;
    HBRUSH hbrBackground;
    LPCSTR lpszMenuName;
    LPCSTR lpszClassName;
} WNDCLASS, WNDCLASSA, *LPWNDCLASS;

typedef struct tagWINDOWPLACEMENT {
    UINT length;
    UINT flags;
    UINT showCmd;
    POINT ptMinPosition;
    POINT ptMaxPosition;
    RECT rcNormalPosition;
} WINDOWPLACEMENT;

typedef struct _FILETIME {
    DWORD dwLowDateTime;
    DWORD dwHighDateTime;
} FILETIME;

typedef struct _SYSTEMTIME {
    WORD wYear, wMonth, wDayOfWeek, wDay, wHour, wMinute, wSecond, wMilliseconds;
} SYSTEMTIME;

typedef struct _WIN32_FIND_DATAA {
    DWORD dwFileAttributes;
    FILETIME ftCreationTime;
    FILETIME ftLastAccessTime;
    FILETIME ftLastWriteTime;
    DWORD nFileSizeHigh;
    DWORD nFileSizeLow;
    DWORD dwReserved0;
    DWORD dwReserved1;
    CHAR cFileName[MAX_PATH];
    CHAR cAlternateFileName[14];
} WIN32_FIND_DATA, WIN32_FIND_DATAA, *LPWIN32_FIND_DATA;

#define OFS_MAXPATHNAME 128
typedef struct _OFSTRUCT {
    BYTE cBytes;
    BYTE fFixedDisk;
    WORD nErrCode;
    WORD Reserved1;
    WORD Reserved2;
    CHAR szPathName[OFS_MAXPATHNAME];
} OFSTRUCT;

typedef struct _MEMORYSTATUS {
    DWORD dwLength;
    DWORD dwMemoryLoad;
    SIZE_T dwTotalPhys;
    SIZE_T dwAvailPhys;
    SIZE_T dwTotalPageFile;
    SIZE_T dwAvailPageFile;
    SIZE_T dwTotalVirtual;
    SIZE_T dwAvailVirtual;
} MEMORYSTATUS;

typedef struct _SYSTEM_INFO {
    WORD wProcessorArchitecture;
    WORD wReserved;
    DWORD dwPageSize;
    void *lpMinimumApplicationAddress;
    void *lpMaximumApplicationAddress;
    DWORD_PTR dwActiveProcessorMask;
    DWORD dwNumberOfProcessors;
    DWORD dwProcessorType;
    DWORD dwAllocationGranularity;
    WORD wProcessorLevel;
    WORD wProcessorRevision;
} SYSTEM_INFO;

typedef struct _OSVERSIONINFOA {
    DWORD dwOSVersionInfoSize;
    DWORD dwMajorVersion;
    DWORD dwMinorVersion;
    DWORD dwBuildNumber;
    DWORD dwPlatformId;
    CHAR szCSDVersion[128];
} OSVERSIONINFO, OSVERSIONINFOA;

typedef struct _STARTUPINFOA {
    DWORD cb;
    LPSTR lpReserved, lpDesktop, lpTitle;
    DWORD dwX, dwY, dwXSize, dwYSize, dwXCountChars, dwYCountChars, dwFillAttribute, dwFlags;
    WORD wShowWindow, cbReserved2;
    LPBYTE lpReserved2;
    HANDLE hStdInput, hStdOutput, hStdError;
} STARTUPINFO, STARTUPINFOA;

typedef struct _PROCESS_INFORMATION {
    HANDLE hProcess, hThread;
    DWORD dwProcessId, dwThreadId;
} PROCESS_INFORMATION;

typedef struct tagRGBQUAD {
    BYTE rgbBlue, rgbGreen, rgbRed, rgbReserved;
} RGBQUAD;

typedef struct tagBITMAPINFOHEADER {
    DWORD biSize;
    LONG biWidth, biHeight;
    WORD biPlanes, biBitCount;
    DWORD biCompression, biSizeImage;
    LONG biXPelsPerMeter, biYPelsPerMeter;
    DWORD biClrUsed, biClrImportant;
} BITMAPINFOHEADER;

typedef struct tagBITMAPINFO {
    BITMAPINFOHEADER bmiHeader;
    RGBQUAD bmiColors[1];
} BITMAPINFO;

typedef struct _EXCEPTION_RECORD {
    DWORD ExceptionCode;
    DWORD ExceptionFlags;
    struct _EXCEPTION_RECORD *ExceptionRecord;
    void *ExceptionAddress;
    DWORD NumberParameters;
    ULONG_PTR ExceptionInformation[15];
} EXCEPTION_RECORD;

typedef struct _CONTEXT_ {
    DWORD ContextFlags;
    DWORD Dr0, Dr1, Dr2, Dr3, Dr6, Dr7;
    BYTE FloatSave[112];
    DWORD SegGs, SegFs, SegEs, SegDs;
    DWORD Edi, Esi, Ebx, Edx, Ecx, Eax;
    DWORD Ebp, Eip, SegCs, EFlags, Esp, SegSs;
    BYTE ExtendedRegisters[512];
} CONTEXT;

typedef struct _EXCEPTION_POINTERS {
    EXCEPTION_RECORD *ExceptionRecord;
    CONTEXT *ContextRecord;
} EXCEPTION_POINTERS;

typedef struct _CRITICAL_SECTION_ {
    void *impl;     /* a pthread mutex, made by InitializeCriticalSection */
    char pad[20];
} CRITICAL_SECTION, *LPCRITICAL_SECTION;

typedef struct timecaps_tag {
    UINT wPeriodMin, wPeriodMax;
} TIMECAPS;

/* ------------------------------------------------------------ constants */
#define HFILE_ERROR ((HFILE)-1)
#define OF_READ 0x0000
#define OF_WRITE 0x0001
#define OF_READWRITE 0x0002
#define OF_SHARE_EXCLUSIVE 0x0010
#define OF_SHARE_DENY_NONE 0x0040
#define OF_CREATE 0x1000
#define OF_EXIST 0x4000

#define GENERIC_READ 0x80000000
#define GENERIC_WRITE 0x40000000
#define FILE_SHARE_READ 0x1
#define FILE_SHARE_WRITE 0x2
#define CREATE_NEW 1
#define CREATE_ALWAYS 2
#define OPEN_EXISTING 3
#define OPEN_ALWAYS 4
#define TRUNCATE_EXISTING 5
#define FILE_ATTRIBUTE_READONLY 0x01
#define FILE_ATTRIBUTE_HIDDEN 0x02
#define FILE_ATTRIBUTE_DIRECTORY 0x10
#define FILE_ATTRIBUTE_NORMAL 0x80
#define FILE_ATTRIBUTE_TEMPORARY 0x100
#define FILE_FLAG_SEQUENTIAL_SCAN 0x08000000
#define FILE_BEGIN 0
#define FILE_CURRENT 1
#define FILE_END 2
#define INVALID_FILE_SIZE ((DWORD)0xFFFFFFFF)
#define PAGE_NOACCESS 0x01
#define PAGE_READONLY 0x02
#define PAGE_READWRITE 0x04
#define PAGE_EXECUTE_READWRITE 0x40
#define FILE_MAP_WRITE 0x2
#define FILE_MAP_READ 0x4
#define MEM_COMMIT 0x1000
#define MEM_RESERVE 0x2000
#define MEM_DECOMMIT 0x4000
#define MEM_RELEASE 0x8000
#define ERROR_SUCCESS 0
#define ERROR_FILE_NOT_FOUND 2
#define ERROR_PATH_NOT_FOUND 3
#define ERROR_TOO_MANY_OPEN_FILES 4
#define ERROR_ACCESS_DENIED 5
#define ERROR_INVALID_HANDLE 6
#define ERROR_NOT_ENOUGH_MEMORY 8
#define ERROR_NO_MORE_FILES 18
#define ERROR_WRITE_PROTECT 19
#define ERROR_SHARING_VIOLATION 32
#define ERROR_HANDLE_EOF 38
#define ERROR_NOT_SUPPORTED 50
#define ERROR_FILE_EXISTS 80
#define ERROR_INVALID_PARAMETER 87
#define ERROR_DISK_FULL 112
#define ERROR_INSUFFICIENT_BUFFER 122
#define ERROR_MOD_NOT_FOUND 126
#define ERROR_PROC_NOT_FOUND 127
#define ERROR_DIR_NOT_EMPTY 145
#define ERROR_ALREADY_EXISTS 183
#define INVALID_SET_FILE_POINTER ((DWORD)-1)
#define STILL_ACTIVE 259
#define STD_INPUT_HANDLE ((DWORD)-10)
#define STD_OUTPUT_HANDLE ((DWORD)-11)
#define STD_ERROR_HANDLE ((DWORD)-12)
#define STARTF_USESHOWWINDOW 0x1
#define STARTF_USESTDHANDLES 0x100
#define NORMAL_PRIORITY_CLASS 0x20
#define HIGH_PRIORITY_CLASS 0x80
#define REALTIME_PRIORITY_CLASS 0x100
#define THREAD_PRIORITY_NORMAL 0
#define THREAD_PRIORITY_HIGHEST 2
#define THREAD_PRIORITY_TIME_CRITICAL 15
#define CREATE_SEPARATE_WOW_VDM 0x800
#define FORMAT_MESSAGE_IGNORE_INSERTS 0x200
#define FORMAT_MESSAGE_FROM_SYSTEM 0x1000
#define LANG_NEUTRAL 0x00
#define SUBLANG_DEFAULT 0x01
#define MAKELANGID(p, s) ((((WORD)(s)) << 10) | (WORD)(p))
#define VER_PLATFORM_WIN32_WINDOWS 1
#define VER_PLATFORM_WIN32_NT 2
#define TIME_ONESHOT 0
#define TIME_PERIODIC 1
#define TIMERR_NOERROR 0

#define EXCEPTION_EXECUTE_HANDLER 1
#define EXCEPTION_CONTINUE_SEARCH 0
#define EXCEPTION_CONTINUE_EXECUTION (-1)
#define EXCEPTION_ACCESS_VIOLATION 0xC0000005
#define EXCEPTION_DATATYPE_MISALIGNMENT 0x80000002
#define EXCEPTION_BREAKPOINT 0x80000003
#define EXCEPTION_SINGLE_STEP 0x80000004
#define EXCEPTION_ARRAY_BOUNDS_EXCEEDED 0xC000008C
#define EXCEPTION_FLT_DENORMAL_OPERAND 0xC000008D
#define EXCEPTION_FLT_DIVIDE_BY_ZERO 0xC000008E
#define EXCEPTION_FLT_INEXACT_RESULT 0xC000008F
#define EXCEPTION_FLT_INVALID_OPERATION 0xC0000090
#define EXCEPTION_FLT_OVERFLOW 0xC0000091
#define EXCEPTION_FLT_STACK_CHECK 0xC0000092
#define EXCEPTION_FLT_UNDERFLOW 0xC0000093
#define EXCEPTION_INT_DIVIDE_BY_ZERO 0xC0000094
#define EXCEPTION_INT_OVERFLOW 0xC0000095
#define EXCEPTION_PRIV_INSTRUCTION 0xC0000096
#define EXCEPTION_IN_PAGE_ERROR 0xC0000006
#define EXCEPTION_ILLEGAL_INSTRUCTION 0xC000001D
#define EXCEPTION_NONCONTINUABLE_EXCEPTION 0xC0000025
#define EXCEPTION_STACK_OVERFLOW 0xC00000FD
#define EXCEPTION_INVALID_DISPOSITION 0xC0000026

/* windows and messages */
#define CW_USEDEFAULT ((int)0x80000000)
#define WS_OVERLAPPED 0x00000000L
#define WS_POPUP 0x80000000L
#define WS_CHILD 0x40000000L
#define WS_MINIMIZE 0x20000000L
#define WS_VISIBLE 0x10000000L
#define WS_CLIPSIBLINGS 0x04000000L
#define WS_CLIPCHILDREN 0x02000000L
#define WS_MAXIMIZE 0x01000000L
#define WS_CAPTION 0x00C00000L
#define WS_BORDER 0x00800000L
#define WS_DLGFRAME 0x00400000L
#define WS_SYSMENU 0x00080000L
#define WS_THICKFRAME 0x00040000L
#define WS_MINIMIZEBOX 0x00020000L
#define WS_MAXIMIZEBOX 0x00010000L
#define WS_OVERLAPPEDWINDOW (WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX)
#define WS_EX_TOPMOST 0x00000008L
#define WS_EX_APPWINDOW 0x00040000L
#define GWL_WNDPROC (-4)
#define GWL_STYLE (-16)
#define GWL_EXSTYLE (-20)
#define GWL_USERDATA (-21)
#define SW_HIDE 0
#define SW_SHOWNORMAL 1
#define SW_SHOWMINIMIZED 2
#define SW_MAXIMIZE 3
#define SW_SHOW 5
#define SW_MINIMIZE 6
#define SW_SHOWMINNOACTIVE 7
#define SW_RESTORE 9
#define SWP_NOSIZE 0x0001
#define SWP_NOMOVE 0x0002
#define SWP_NOZORDER 0x0004
#define SWP_NOACTIVATE 0x0010
#define SWP_FRAMECHANGED 0x0020
#define SWP_SHOWWINDOW 0x0040
#define HWND_TOP ((HWND)0)
#define HWND_TOPMOST ((HWND)-1)
#define HWND_NOTOPMOST ((HWND)-2)
#define SM_CXSCREEN 0
#define SM_CYSCREEN 1
#define SPI_GETWORKAREA 0x0030
#define PM_NOREMOVE 0
#define PM_REMOVE 1
#define MB_OK 0x0
#define MB_OKCANCEL 0x1
#define MB_YESNO 0x4
#define MB_ICONERROR 0x10
#define MB_ICONEXCLAMATION 0x30
#define MB_ICONWARNING 0x30
#define MB_ICONINFORMATION 0x40
#define IDOK 1
#define IDCANCEL 2
#define IDYES 6
#define IDNO 7
#define IDI_APPLICATION ((LPCSTR)32512)
#define IDC_ARROW ((LPCSTR)32512)

#define WM_NULL 0x0000
#define WM_CREATE 0x0001
#define WM_DESTROY 0x0002
#define WM_MOVE 0x0003
#define WM_SIZE 0x0005
#define WM_ACTIVATE 0x0006
#define WM_SETFOCUS 0x0007
#define WM_KILLFOCUS 0x0008
#define WM_PAINT 0x000F
#define WM_CLOSE 0x0010
#define WM_QUIT 0x0012
#define WM_ERASEBKGND 0x0014
#define WM_ACTIVATEAPP 0x001C
#define WM_SETCURSOR 0x0020
#define WM_NCLBUTTONDOWN 0x00A1
#define WM_NCLBUTTONUP 0x00A2
#define WM_NCRBUTTONDOWN 0x00A4
#define WM_NCRBUTTONUP 0x00A5
#define WM_NCMBUTTONDOWN 0x00A7
#define WM_NCMBUTTONUP 0x00A8
#define WM_INPUT 0x00FF
#define WM_KEYDOWN 0x0100
#define WM_KEYUP 0x0101
#define WM_CHAR 0x0102
#define WM_SYSKEYDOWN 0x0104
#define WM_SYSKEYUP 0x0105
#define WM_SYSCHAR 0x0106
#define WM_INITDIALOG 0x0110
#define WM_COMMAND 0x0111
#define WM_SYSCOMMAND 0x0112
#define WM_TIMER 0x0113
#define WM_MOUSEFIRST 0x0200
#define WM_MOUSEMOVE 0x0200
#define WM_LBUTTONDOWN 0x0201
#define WM_LBUTTONUP 0x0202
#define WM_RBUTTONDOWN 0x0204
#define WM_RBUTTONUP 0x0205
#define WM_MBUTTONDOWN 0x0207
#define WM_MBUTTONUP 0x0208
#define WM_MOUSEWHEEL 0x020A
#define WM_USER 0x0400
#define SC_MINIMIZE 0xF020
#define SC_MAXIMIZE 0xF030
#define SC_CLOSE 0xF060
#define SC_SCREENSAVE 0xF140
#define SC_MONITORPOWER 0xF170
#define SC_KEYMENU 0xF100
#define SC_RESTORE 0xF120
#define SC_TASKLIST 0xF130
#define SC_NEXTWINDOW 0xF040
#define SC_PREVWINDOW 0xF050
#define WM_SETFONT 0x0030
#define WM_CAPTURECHANGED 0x0215
#define MK_LBUTTON 0x0001
#define MK_RBUTTON 0x0002
#define MK_MBUTTON 0x0010
#define LB_SETCURSEL 0x0186
#define LB_SETTOPINDEX 0x0197

#define VK_LBUTTON 0x01
#define VK_RBUTTON 0x02
#define VK_BACK 0x08
#define VK_TAB 0x09
#define VK_RETURN 0x0D
#define VK_SHIFT 0x10
#define VK_CONTROL 0x11
#define VK_MENU 0x12
#define VK_PAUSE 0x13
#define VK_CAPITAL 0x14
#define VK_ESCAPE 0x1B
#define VK_SPACE 0x20
#define VK_PRIOR 0x21
#define VK_NEXT 0x22
#define VK_END 0x23
#define VK_HOME 0x24
#define VK_LEFT 0x25
#define VK_UP 0x26
#define VK_RIGHT 0x27
#define VK_DOWN 0x28
#define VK_INSERT 0x2D
#define VK_DELETE 0x2E
#define VK_NUMLOCK 0x90
#define VK_SCROLL 0x91

/* GDI */
#define BLACK_BRUSH 4
#define BITSPIXEL 12
#define ANSI_CHARSET 0
#define DEFAULT_CHARSET 1
#define CLIP_DEFAULT_PRECIS 0
#define FW_NORMAL 400
#define FW_BOLD 700
#define VARIABLE_PITCH 2
#define OUT_TT_PRECIS 4
#define ANTIALIASED_QUALITY 4
#define TA_LEFT 0
#define TA_TOP 0
#define ETO_OPAQUE 0x0002
#define MM_TEXT 1
#define LOGPIXELSY 90
#define DIB_RGB_COLORS 0
#define BI_RGB 0

#define LOWORD(l) ((WORD)((DWORD_PTR)(l) & 0xffff))
#define HIWORD(l) ((WORD)(((DWORD_PTR)(l) >> 16) & 0xffff))
#define LOBYTE(w) ((BYTE)((DWORD_PTR)(w) & 0xff))
#define HIBYTE(w) ((BYTE)(((DWORD_PTR)(w) >> 8) & 0xff))
#define MAKELONG(a, b) ((LONG)(((WORD)(a)) | ((DWORD)((WORD)(b))) << 16))
#define MAKELPARAM(l, h) ((LPARAM)(DWORD)MAKELONG(l, h))
#define MAKEWPARAM(l, h) ((WPARAM)(DWORD)MAKELONG(l, h))
#define MAKEWORD(a, b) ((WORD)(((BYTE)(a)) | ((WORD)((BYTE)(b))) << 8))
#ifndef CALLBACK
#define CALLBACK
#endif
#ifndef APIENTRY
#define APIENTRY
#endif
#ifndef FAR
#define FAR
#define NEAR
#endif
#ifndef __cdecl
#define __cdecl
#endif

/* -------------------------------------------------------------- kernel32 */
DWORD GetTickCount(void);
void Sleep(DWORD ms);
DWORD GetLastError(void);
void SetLastError(DWORD e);
BOOL CloseHandle(HANDLE h);
HANDLE CreateFileA(LPCSTR name, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES sa,
                   DWORD disposition, DWORD flags, HANDLE templ);
BOOL ReadFile(HANDLE h, void *buf, DWORD n, LPDWORD read, void *overlapped);
BOOL WriteFile(HANDLE h, const void *buf, DWORD n, LPDWORD written, void *overlapped);
DWORD SetFilePointer(HANDLE h, LONG dist, LONG *high, DWORD method);
DWORD GetFileSize(HANDLE h, LPDWORD high);
BOOL SetEndOfFile(HANDLE h);
BOOL FlushFileBuffers(HANDLE h);
BOOL DeleteFileA(LPCSTR name);
HANDLE FindFirstFileA(LPCSTR pattern, WIN32_FIND_DATA *fd);
BOOL FindNextFileA(HANDLE h, WIN32_FIND_DATA *fd);
BOOL FindClose(HANDLE h);
HANDLE CreateFileMappingA(HANDLE h, LPSECURITY_ATTRIBUTES sa, DWORD protect, DWORD high, DWORD low, LPCSTR name);
void *MapViewOfFile(HANDLE m, DWORD access, DWORD high, DWORD low, SIZE_T n);
BOOL UnmapViewOfFile(const void *p);
HFILE OpenFile(LPCSTR name, OFSTRUCT *of, UINT style);
HFILE _lopen(LPCSTR name, int mode);
HFILE _lcreat(LPCSTR name, int attr);
HFILE _lclose(HFILE f);
LONG _llseek(HFILE f, LONG off, int origin);
UINT _lread(HFILE f, void *buf, UINT n);
UINT _lwrite(HFILE f, const char *buf, UINT n);
long _hread(HFILE f, void *buf, long n);
long _hwrite(HFILE f, const char *buf, long n);
DWORD GetModuleFileNameA(HMODULE m, LPSTR name, DWORD size);
HMODULE GetModuleHandleA(LPCSTR name);
HANDLE GetStdHandle(DWORD which);
LPSTR GetCommandLineA(void);
HMODULE LoadLibraryA(LPCSTR name);
FARPROC GetProcAddress(HMODULE m, LPCSTR name);
BOOL FreeLibrary(HMODULE m);
void GlobalMemoryStatus(MEMORYSTATUS *ms);
void GetSystemInfo(SYSTEM_INFO *si);
BOOL GetVersionExA(OSVERSIONINFO *vi);
DWORD GetVersion(void);
void GetLocalTime(SYSTEMTIME *st);
void GetSystemTime(SYSTEMTIME *st);
BOOL QueryPerformanceCounter(LARGE_INTEGER *c);
BOOL QueryPerformanceFrequency(LARGE_INTEGER *f);
void *VirtualAlloc(void *p, SIZE_T n, DWORD type, DWORD protect);
BOOL VirtualFree(void *p, SIZE_T n, DWORD type);
BOOL IsBadReadPtr(const void *p, UINT_PTR n);
BOOL IsBadWritePtr(void *p, UINT_PTR n);
BOOL IsBadCodePtr(FARPROC p);
HANDLE CreateThread(LPSECURITY_ATTRIBUTES sa, SIZE_T stack, LPTHREAD_START_ROUTINE fn, void *arg,
                    DWORD flags, LPDWORD id);
void ExitThread(DWORD code);
HANDLE GetCurrentThread(void);
DWORD GetCurrentThreadId(void);
HANDLE GetCurrentProcess(void);
BOOL SetThreadPriority(HANDLE t, int prio);
int GetThreadPriority(HANDLE t);
BOOL SetPriorityClass(HANDLE p, DWORD cls);
DWORD GetPriorityClass(HANDLE p);
DWORD ResumeThread(HANDLE t);
BOOL TerminateProcess(HANDLE p, UINT code);
void ExitProcess(UINT code);
BOOL GetExitCodeProcess(HANDLE p, LPDWORD code);
BOOL CreateProcessA(LPCSTR app, LPSTR cmd, LPSECURITY_ATTRIBUTES pa, LPSECURITY_ATTRIBUTES ta,
                    BOOL inherit, DWORD flags, void *env, LPCSTR dir, STARTUPINFO *si,
                    PROCESS_INFORMATION *pi);
HANDLE CreateMutexA(LPSECURITY_ATTRIBUTES sa, BOOL owner, LPCSTR name);
BOOL ReleaseMutex(HANDLE m);
DWORD WaitForSingleObject(HANDLE h, DWORD ms);
void InitializeCriticalSection(CRITICAL_SECTION *cs);
void DeleteCriticalSection(CRITICAL_SECTION *cs);
void EnterCriticalSection(CRITICAL_SECTION *cs);
void LeaveCriticalSection(CRITICAL_SECTION *cs);
LONG InterlockedIncrement(LONG volatile *p);
LONG InterlockedDecrement(LONG volatile *p);
LONG InterlockedExchange(LONG volatile *p, LONG v);
DWORD GetPrivateProfileStringA(LPCSTR sec, LPCSTR key, LPCSTR def, LPSTR out, DWORD size, LPCSTR file);
BOOL WritePrivateProfileStringA(LPCSTR sec, LPCSTR key, LPCSTR val, LPCSTR file);
DWORD GetEnvironmentVariableA(LPCSTR name, LPSTR buf, DWORD size);
void OutputDebugStringA(LPCSTR s);
DWORD FormatMessageA(DWORD flags, LPCVOID src, DWORD id, DWORD lang, LPSTR buf, DWORD size, va_list *args);
BOOL GetVolumeInformationA(LPCSTR root, LPSTR name, DWORD namesize, LPDWORD serial, LPDWORD maxlen,
                           LPDWORD flags, LPSTR fs, DWORD fssize);
int MulDiv(int a, int b, int c);
typedef LONG (*LPTOP_LEVEL_EXCEPTION_FILTER)(EXCEPTION_POINTERS *);
LPTOP_LEVEL_EXCEPTION_FILTER SetUnhandledExceptionFilter(LPTOP_LEVEL_EXCEPTION_FILTER f);

#define CreateFile CreateFileA
#define DeleteFile DeleteFileA
#define FindFirstFile FindFirstFileA
#define FindNextFile FindNextFileA
#define CreateFileMapping CreateFileMappingA
#define GetModuleFileName GetModuleFileNameA
#define GetModuleHandle GetModuleHandleA
#define GetCommandLine GetCommandLineA
#define LoadLibrary LoadLibraryA
#define GetVersionEx GetVersionExA
#define CreateProcess CreateProcessA
#define CreateMutex CreateMutexA
#define GetPrivateProfileString GetPrivateProfileStringA
#define WritePrivateProfileString WritePrivateProfileStringA
#define GetEnvironmentVariable GetEnvironmentVariableA
#define OutputDebugString OutputDebugStringA
#define FormatMessage FormatMessageA
#define GetVolumeInformation GetVolumeInformationA

/* ---------------------------------------------------------------- user32 */
ATOM RegisterClassA(const WNDCLASS *wc);
HWND CreateWindowExA(DWORD exstyle, LPCSTR cls, LPCSTR title, DWORD style, int x, int y, int w,
                     int h, HWND parent, HMENU menu, HINSTANCE inst, void *param);
BOOL DestroyWindow(HWND w);
BOOL ShowWindow(HWND w, int cmd);
BOOL UpdateWindow(HWND w);
BOOL IsWindow(HWND w);
LRESULT DefWindowProcA(HWND w, UINT msg, WPARAM wp, LPARAM lp);
BOOL PeekMessageA(MSG *m, HWND w, UINT min, UINT max, UINT remove);
BOOL GetMessageA(MSG *m, HWND w, UINT min, UINT max);
BOOL TranslateMessage(const MSG *m);
LRESULT DispatchMessageA(const MSG *m);
BOOL PostMessageA(HWND w, UINT msg, WPARAM wp, LPARAM lp);
LRESULT SendMessageA(HWND w, UINT msg, WPARAM wp, LPARAM lp);
void PostQuitMessage(int code);
int MessageBoxA(HWND w, LPCSTR text, LPCSTR caption, UINT type);
BOOL MessageBeep(UINT type);
LONG GetWindowLongA(HWND w, int index);
LONG SetWindowLongA(HWND w, int index, LONG v);
BOOL SetWindowPos(HWND w, HWND after, int x, int y, int cx, int cy, UINT flags);
BOOL MoveWindow(HWND w, int x, int y, int cx, int cy, BOOL repaint);
BOOL GetWindowRect(HWND w, RECT *r);
BOOL GetClientRect(HWND w, RECT *r);
BOOL ClientToScreen(HWND w, POINT *p);
BOOL GetWindowPlacement(HWND w, WINDOWPLACEMENT *wp);
BOOL SetWindowTextA(HWND w, LPCSTR text);
BOOL SetForegroundWindow(HWND w);
HWND GetDesktopWindow(void);
HWND GetParent(HWND w);
BOOL AdjustWindowRect(RECT *r, DWORD style, BOOL menu);
BOOL AdjustWindowRectEx(RECT *r, DWORD style, BOOL menu, DWORD exstyle);
int GetSystemMetrics(int index);
BOOL SystemParametersInfoA(UINT action, UINT param, void *pv, UINT winini);
HDC GetDC(HWND w);
int ReleaseDC(HWND w, HDC dc);
HCURSOR LoadCursorA(HINSTANCE inst, LPCSTR name);
HICON LoadIconA(HINSTANCE inst, LPCSTR name);
int ShowCursor(BOOL show);
BOOL SetCursorPos(int x, int y);
BOOL ClipCursor(const RECT *r);
HWND SetCapture(HWND w);
BOOL GetKeyboardState(BYTE *keys);
UINT MapVirtualKeyA(UINT code, UINT type);
/* SendInput: keyboard.c declares its own (VC6 has none) */
BOOL SetRect(RECT *r, int l, int t, int rr, int b);
BOOL PtInRect(const RECT *r, POINT p);
INT_PTR DialogBoxParamA(HINSTANCE inst, LPCSTR tmpl, HWND parent, DLGPROC proc, LPARAM lp);
BOOL EndDialog(HWND d, INT_PTR result);
HWND GetDlgItem(HWND d, int id);
BOOL SetDlgItemTextA(HWND d, int id, LPCSTR text);
LRESULT SendDlgItemMessageA(HWND d, int id, UINT msg, WPARAM wp, LPARAM lp);
BOOL CheckRadioButton(HWND d, int first, int last, int check);

#define RegisterClass RegisterClassA
#define CreateWindowEx CreateWindowExA
#define DefWindowProc DefWindowProcA
#define PeekMessage PeekMessageA
#define GetMessage GetMessageA
#define DispatchMessage DispatchMessageA
#define PostMessage PostMessageA
#define SendMessage SendMessageA
#define MessageBox MessageBoxA
#define GetWindowLong GetWindowLongA
#define SetWindowLong SetWindowLongA
#define SetWindowText SetWindowTextA
#define SystemParametersInfo SystemParametersInfoA
#define LoadCursor LoadCursorA
#define LoadIcon LoadIconA
#define MapVirtualKey MapVirtualKeyA
/* (the game's dialog procedures return BOOL, VC6's DLGPROC: on 64 bits
 * DLGPROC returns an INT_PTR, so the procedure is cast) */
#define DialogBoxParam(inst, tmpl, parent, proc, lp) DialogBoxParamA(inst, tmpl, parent, (DLGPROC)(proc), lp)
#define SetDlgItemText SetDlgItemTextA
#define SendDlgItemMessage SendDlgItemMessageA
#define MAKEINTRESOURCE(i) ((LPSTR)(ULONG_PTR)(WORD)(i))

/* ------------------------------------------------------------------ gdi32 */
HDC CreateCompatibleDC(HDC dc);
BOOL DeleteDC(HDC dc);
HGDIOBJ SelectObject(HDC dc, HGDIOBJ o);
BOOL DeleteObject(HGDIOBJ o);
HGDIOBJ GetStockObject(int i);
HBITMAP CreateDIBSection(HDC dc, const BITMAPINFO *bi, UINT usage, void **bits, HANDLE sec, DWORD off);
HFONT CreateFontA(int h, int w, int esc, int orient, int weight, DWORD italic, DWORD underline,
                  DWORD strike, DWORD charset, DWORD outprec, DWORD clipprec, DWORD quality,
                  DWORD pitch, LPCSTR face);
BOOL ExtTextOutA(HDC dc, int x, int y, UINT opts, const RECT *r, LPCSTR s, UINT n, const INT *dx);
BOOL GetTextExtentPoint32A(HDC dc, LPCSTR s, int n, SIZE *size);
int GetDeviceCaps(HDC dc, int index);
COLORREF SetBkColor(HDC dc, COLORREF c);
COLORREF SetTextColor(HDC dc, COLORREF c);
UINT SetTextAlign(HDC dc, UINT align);
int SetMapMode(HDC dc, int mode);
#define CreateFont CreateFontA
#define ExtTextOut ExtTextOutA
#define GetTextExtentPoint32 GetTextExtentPoint32A

/* --------------------------------------------------------------- advapi32 */
#define HKEY_CLASSES_ROOT ((HKEY)(ULONG_PTR)0x80000000)
#define HKEY_CURRENT_USER ((HKEY)(ULONG_PTR)0x80000001)
#define HKEY_LOCAL_MACHINE ((HKEY)(ULONG_PTR)0x80000002)
LONG RegOpenKeyA(HKEY k, LPCSTR sub, HKEY *out);
LONG RegQueryValueExA(HKEY k, LPCSTR name, LPDWORD res, LPDWORD type, LPBYTE data, LPDWORD size);
LONG RegCloseKey(HKEY k);
#define RegOpenKey RegOpenKeyA
#define RegQueryValueEx RegQueryValueExA

/* ------------------------------------------------------------------ ole32 */
#define CLSCTX_INPROC_SERVER 0x1
HRESULT CoInitialize(void *reserved);
HRESULT CoCreateInstance(REFCLSID clsid, void *outer, DWORD ctx, REFIID iid, void **out);

/* ---------------------------------------------------------------- shlwapi */
BOOL PathAddExtensionA(LPSTR path, LPCSTR ext);
void PathRemoveExtensionA(LPSTR path);
void PathStripPathA(LPSTR path);
#define PathAddExtension PathAddExtensionA
#define PathRemoveExtension PathRemoveExtensionA
#define PathStripPath PathStripPathA

#ifdef __cplusplus
}
#endif

#endif /* DFSRC_WIN32_H */
