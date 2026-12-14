/* tests/win32/test_win32.c -- checks of the Linux Win32 layer
 * (src/platform/linux/): what Windows does, for each function that the
 * game calls and that can be tested without a window.
 *
 *   tests/win32/run.sh
 */
#include <windows.h>
#include <io.h>
#include <mmsystem.h>
#include <shlwapi.h>
#include <winsock.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

char *w32_path(const char *in, char *out, size_t size);

static int g_Fail, g_Count;
#define CHECK(x) do { g_Count++; if (!(x)) { g_Fail++; printf("FAIL line %d: %s\n", __LINE__, #x); } } while (0)

static void write_file(const char *path, const char *text)
{
    FILE *f = fopen(path, "wb");
    fputs(text, f);
    fclose(f);
}

/* --- paths ------------------------------------------------------------- */
static void test_paths(void)
{
    char out[512];
    FILE *f;
    char buf[64] = {0};

    mkdir("Data", 0755);
    mkdir("Data/Sub", 0755);
    write_file("Data/Sub/Resource.PFF", "pff");
    CHECK(!strcmp(w32_path("data\\SUB\\resource.pff", out, sizeof(out)), "Data/Sub/Resource.PFF"));
    CHECK(!strcmp(w32_path("C:Data\\Sub\\Resource.PFF", out, sizeof(out)), "Data/Sub/Resource.PFF"));
    CHECK(!strcmp(w32_path(".\\DATA\\sub\\", out, sizeof(out)), "./Data/Sub/"));
    /* a new file keeps its name, in the directory found in its case */
    CHECK(!strcmp(w32_path("data\\NewFile.txt", out, sizeof(out)), "Data/NewFile.txt"));
    /* fopen of the C library, through the linker's --wrap */
    f = fopen("DATA\\SUB\\RESOURCE.PFF", "rb");
    CHECK(f != NULL);
    if (f) {
        fread(buf, 1, sizeof(buf) - 1, f);
        fclose(f);
    }
    CHECK(!strcmp(buf, "pff"));
}

/* --- CreateFile and its friends ---------------------------------------- */
static void test_files(void)
{
    HANDLE h;
    DWORD n = 0, high = 1;
    char buf[32] = {0};

    h = CreateFileA("data\\test.bin", GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    CHECK(h != INVALID_HANDLE_VALUE);
    CHECK(WriteFile(h, "hello world", 11, &n, NULL) && n == 11);
    CHECK(CloseHandle(h));
    /* CREATE_NEW of a file that exists fails */
    h = CreateFileA("DATA\\TEST.BIN", GENERIC_WRITE, 0, NULL, CREATE_NEW, 0, NULL);
    CHECK(h == INVALID_HANDLE_VALUE && GetLastError() == ERROR_FILE_EXISTS);
    h = CreateFileA("Data\\missing.bin", GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, NULL);
    CHECK(h == INVALID_HANDLE_VALUE && GetLastError() == ERROR_FILE_NOT_FOUND);

    h = CreateFileA("data\\TEST.bin", GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    CHECK(h != INVALID_HANDLE_VALUE);
    CHECK(GetFileSize(h, &high) == 11 && high == 0);
    CHECK(SetFilePointer(h, 6, NULL, FILE_BEGIN) == 6);
    CHECK(ReadFile(h, buf, sizeof(buf), &n, NULL) && n == 5 && !memcmp(buf, "world", 5));
    CHECK(ReadFile(h, buf, sizeof(buf), &n, NULL) && n == 0);       /* the end: TRUE, 0 bytes */
    CHECK(SetFilePointer(h, -5, NULL, FILE_END) == 6);
    CHECK(SetFilePointer(h, -1, NULL, FILE_CURRENT) == 5);
    CHECK(CloseHandle(h));

    /* a mapping of the file */
    h = CreateFileA("data\\test.bin", GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, NULL);
    {
        HANDLE m = CreateFileMappingA(h, NULL, PAGE_READONLY, 0, 0, NULL);
        char *p = m ? (char *)MapViewOfFile(m, FILE_MAP_READ, 0, 0, 0) : NULL;
        CHECK(p && !memcmp(p, "hello world", 11));
        CHECK(p && UnmapViewOfFile(p));
        CHECK(m && CloseHandle(m));
    }
    CloseHandle(h);
    CHECK(DeleteFileA("DATA\\test.BIN"));
    CHECK(!DeleteFileA("DATA\\test.BIN") && GetLastError() == ERROR_FILE_NOT_FOUND);
    CHECK(!CloseHandle(INVALID_HANDLE_VALUE));
}

static void test_lfiles(void)
{
    HFILE f;
    char buf[16] = {0};
    OFSTRUCT of;

    f = _lcreat("data\\l.bin", 0);
    CHECK(f != HFILE_ERROR);
    CHECK(_lwrite(f, "abcdef", 6) == 6);
    CHECK(_lclose(f) == 0);
    f = _lopen("DATA\\L.BIN", OF_READ);
    CHECK(f != HFILE_ERROR);
    CHECK(_llseek(f, 2, 0) == 2);
    CHECK(_lread(f, buf, 3) == 3 && !memcmp(buf, "cde", 3));
    CHECK(_llseek(f, 0, 2) == 6);
    CHECK(_hread(f, buf, 4) == 0);
    _lclose(f);
    CHECK(_lopen("data\\nothere.bin", OF_READ) == HFILE_ERROR);
    CHECK(OpenFile("data\\l.bin", &of, OF_EXIST) != HFILE_ERROR);
    CHECK(OpenFile("data\\nothere.bin", &of, OF_EXIST) == HFILE_ERROR);
    DeleteFileA("data\\l.bin");
}

static void test_find(void)
{
    WIN32_FIND_DATA fd;
    HANDLE h;
    int n = 0, sawdir = 0;
    struct _finddata_t cfd;
    intptr_t ch;

    mkdir("Data/Ptl", 0755);
    write_file("Data/Ptl/Smoke.PTL", "1");
    write_file("Data/Ptl/fire.ptl", "22");
    write_file("Data/Ptl/readme.txt", "333");
    h = FindFirstFileA("data\\ptl\\*.ptl", &fd);
    CHECK(h != INVALID_HANDLE_VALUE);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            n++;
            CHECK(!strcasecmp(fd.cFileName, "smoke.ptl") || !strcasecmp(fd.cFileName, "fire.ptl"));
        } while (FindNextFileA(h, &fd));
        CHECK(GetLastError() == ERROR_NO_MORE_FILES);
        CHECK(FindClose(h));
    }
    CHECK(n == 2);
    n = 0;
    h = FindFirstFileA("Data\\*.*", &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            n++;
            if (!strcmp(fd.cFileName, "Ptl"))
                sawdir = (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
        } while (FindNextFileA(h, &fd));
        FindClose(h);
    }
    CHECK(n >= 4 && sawdir);        /* ".", "..", Sub, Ptl (and others) */
    CHECK(FindFirstFileA("data\\ptl\\*.xyz", &fd) == INVALID_HANDLE_VALUE);
    CHECK(FindFirstFileA("data\\ptl\\fire.ptl", &fd) != INVALID_HANDLE_VALUE && fd.nFileSizeLow == 2);
    /* _findfirst */
    ch = _findfirst("DATA\\PTL\\*.txt", &cfd);
    CHECK(ch != -1 && !strcmp(cfd.name, "readme.txt") && cfd.size == 3);
    CHECK(_findnext(ch, &cfd) == -1);
    CHECK(_findclose(ch) == 0);
}

/* --- .ini files -------------------------------------------------------- */
static void test_profile(void)
{
    char buf[256];
    DWORD n;
    const char *ini = "data\\Test.INI";

    write_file("Data/test.ini", "; a comment\r\n[Video]\r\nWidth = 1024\r\nName=\"Quoted\"\r\n\r\n[Sound]\r\nOn=1\r\n");
    n = GetPrivateProfileStringA("video", "WIDTH", "x", buf, sizeof(buf), ini);
    CHECK(n == 4 && !strcmp(buf, "1024"));
    GetPrivateProfileStringA("Video", "Name", "", buf, sizeof(buf), ini);
    CHECK(!strcmp(buf, "Quoted"));
    GetPrivateProfileStringA("Video", "Depth", "32", buf, sizeof(buf), ini);
    CHECK(!strcmp(buf, "32"));
    GetPrivateProfileStringA("Nothere", "On", "def", buf, sizeof(buf), ini);
    CHECK(!strcmp(buf, "def"));
    /* the sections, then the keys of one: names ended by 0, then another 0 */
    n = GetPrivateProfileStringA(NULL, NULL, "", buf, sizeof(buf), ini);
    CHECK(!strcmp(buf, "Video") && !strcmp(buf + 6, "Sound") && buf[12] == 0 && n == 12);
    n = GetPrivateProfileStringA("Video", NULL, "", buf, sizeof(buf), ini);
    CHECK(!strcmp(buf, "Width") && !strcmp(buf + 6, "Name"));

    CHECK(WritePrivateProfileStringA("VIDEO", "width", "800", ini));
    CHECK(WritePrivateProfileStringA("Video", "Depth", "16", ini));
    CHECK(WritePrivateProfileStringA("Network", "Port", "3568", ini));
    GetPrivateProfileStringA("Video", "Width", "", buf, sizeof(buf), ini);
    CHECK(!strcmp(buf, "800"));
    GetPrivateProfileStringA("Video", "Depth", "", buf, sizeof(buf), ini);
    CHECK(!strcmp(buf, "16"));
    GetPrivateProfileStringA("Sound", "On", "", buf, sizeof(buf), ini);
    CHECK(!strcmp(buf, "1"));
    GetPrivateProfileStringA("Network", "Port", "", buf, sizeof(buf), ini);
    CHECK(!strcmp(buf, "3568"));
    /* a null value deletes the key; a null key the section */
    CHECK(WritePrivateProfileStringA("Video", "Name", NULL, ini));
    GetPrivateProfileStringA("Video", "Name", "gone", buf, sizeof(buf), ini);
    CHECK(!strcmp(buf, "gone"));
    CHECK(WritePrivateProfileStringA("Sound", NULL, NULL, ini));
    GetPrivateProfileStringA("Sound", "On", "gone", buf, sizeof(buf), ini);
    CHECK(!strcmp(buf, "gone"));
    GetPrivateProfileStringA("Video", "Width", "", buf, sizeof(buf), ini);
    CHECK(!strcmp(buf, "800"));
    /* a file that does not exist: the default; writing makes it */
    GetPrivateProfileStringA("A", "B", "dflt", buf, sizeof(buf), "data\\none.ini");
    CHECK(!strcmp(buf, "dflt"));
    CHECK(WritePrivateProfileStringA("A", "B", "c", "data\\new.ini"));
    GetPrivateProfileStringA("a", "b", "", buf, sizeof(buf), "data\\NEW.ini");
    CHECK(!strcmp(buf, "c"));
}

/* --- time, threads, synchronisation, memory ---------------------------- */
static volatile LONG g_Counter;
static CRITICAL_SECTION g_Cs;
static HANDLE g_Mutex;

static DWORD WINAPI worker(void *arg)
{
    int i;
    for (i = 0; i < 10000; i++) {
        EnterCriticalSection(&g_Cs);
        EnterCriticalSection(&g_Cs);    /* recursive, as Windows' */
        g_Counter++;
        LeaveCriticalSection(&g_Cs);
        LeaveCriticalSection(&g_Cs);
    }
    return (DWORD)(uintptr_t)arg;
}

static DWORD WINAPI hold_mutex(void *arg)
{
    (void)arg;
    WaitForSingleObject(g_Mutex, INFINITE);
    Sleep(150);
    ReleaseMutex(g_Mutex);
    return 0;
}

static volatile LONG g_Ticks;
static void CALLBACK tick(UINT id, UINT msg, DWORD_PTR user, DWORD_PTR a, DWORD_PTR b)
{
    (void)id; (void)msg; (void)a; (void)b;
    CHECK(user == 1234);
    InterlockedIncrement((LONG *)&g_Ticks);
}

static void test_system(void)
{
    DWORD t0, t1;
    LARGE_INTEGER f, c0, c1;
    HANDLE th[4];
    int i;
    char *mem;
    volatile LONG v = 5;
    UINT ev;

    t0 = GetTickCount();
    Sleep(50);
    t1 = GetTickCount();
    CHECK(t1 - t0 >= 49 && t1 - t0 < 500);
    CHECK(QueryPerformanceFrequency(&f) && f.QuadPart == 1000000);
    QueryPerformanceCounter(&c0);
    Sleep(10);
    QueryPerformanceCounter(&c1);
    CHECK(c1.QuadPart - c0.QuadPart >= 9000);
    CHECK(timeGetTime() - GetTickCount() < 2);

    InitializeCriticalSection(&g_Cs);
    for (i = 0; i < 4; i++)
        th[i] = CreateThread(NULL, 0, worker, (void *)(uintptr_t)i, 0, NULL);
    for (i = 0; i < 4; i++) {
        CHECK(WaitForSingleObject(th[i], 5000) == WAIT_OBJECT_0);
        CloseHandle(th[i]);
    }
    CHECK(g_Counter == 40000);
    DeleteCriticalSection(&g_Cs);

    g_Mutex = CreateMutexA(NULL, FALSE, "test");
    th[0] = CreateThread(NULL, 0, hold_mutex, NULL, 0, NULL);
    Sleep(30);
    CHECK(WaitForSingleObject(g_Mutex, 20) == WAIT_TIMEOUT);
    CHECK(WaitForSingleObject(g_Mutex, 2000) == WAIT_OBJECT_0);
    ReleaseMutex(g_Mutex);
    WaitForSingleObject(th[0], INFINITE);
    CloseHandle(th[0]);
    CloseHandle(g_Mutex);

    CHECK(InterlockedIncrement(&v) == 6 && InterlockedDecrement(&v) == 5);
    CHECK(InterlockedExchange(&v, 9) == 5 && v == 9);

    /* reserve, then commit part */
    mem = (char *)VirtualAlloc(NULL, 1 << 20, MEM_RESERVE, PAGE_NOACCESS);
    CHECK(mem != NULL);
    CHECK(VirtualAlloc(mem, 8192, MEM_COMMIT, PAGE_READWRITE) == mem);
    mem[0] = 1;
    mem[8191] = 2;
    CHECK(mem[0] + mem[8191] == 3);
    CHECK(VirtualFree(mem, 0, MEM_RELEASE));
    mem = (char *)VirtualAlloc(NULL, 100, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    CHECK(mem && mem[50] == 0);
    VirtualFree(mem, 0, MEM_RELEASE);

    /* a periodic timer at 10 ms for 205 ms: about 20 calls */
    g_Ticks = 0;
    ev = timeSetEvent(10, 0, tick, 1234, TIME_PERIODIC);
    CHECK(ev != 0);
    Sleep(205);
    CHECK(timeKillEvent(ev) == TIMERR_NOERROR);
    CHECK(g_Ticks >= 15 && g_Ticks <= 22);
    t0 = (DWORD)g_Ticks;
    Sleep(30);
    CHECK((DWORD)g_Ticks == t0);    /* killed: no more calls */
    ev = timeSetEvent(5, 0, tick, 1234, TIME_ONESHOT);
    Sleep(50);
    timeKillEvent(ev);
    CHECK((DWORD)g_Ticks == t0 + 1);

    {
        MEMORYSTATUS ms;
        SYSTEM_INFO si;
        OSVERSIONINFO vi;
        SYSTEMTIME st;
        GlobalMemoryStatus(&ms);
        CHECK(ms.dwTotalPhys > 0 && ms.dwAvailPhys <= ms.dwTotalPhys);
        GetSystemInfo(&si);
        CHECK(si.dwNumberOfProcessors >= 1 && si.dwPageSize >= 4096);
        vi.dwOSVersionInfoSize = sizeof(vi);
        CHECK(GetVersionExA(&vi) && vi.dwPlatformId == VER_PLATFORM_WIN32_NT);
        GetLocalTime(&st);
        CHECK(st.wYear >= 2024 && st.wMonth >= 1 && st.wMonth <= 12);
    }
    CHECK(MulDiv(5, 3, 2) == 8 && MulDiv(-5, 3, 2) == -8 && MulDiv(7, 1, 0) == -1);
    CHECK(MulDiv(0x10000, 0x10000, 0x10000) == 0x10000);
}

/* --- modules ----------------------------------------------------------- */
static void test_modules(void)
{
    char buf[128];
    HMODULE m;
    GetModuleFileNameA(NULL, buf, sizeof(buf));
    CHECK(!strcmp(buf, ".\\dfbhd.exe"));
    CHECK(strrchr(buf, '\\') != NULL);
    m = LoadLibraryA("libm.so.6");
    CHECK(m == NULL);   /* not a DLL's name: our search does not take it */
    m = LoadLibraryA("C:\\WINDOWS\\NoSuch.DLL");
    CHECK(m == NULL && GetLastError() == ERROR_MOD_NOT_FOUND);
}

/* --- the C library ----------------------------------------------------- */
static void test_crt(void)
{
    char s[64], d[8], dir[256], name[256], ext[256], path[512];
    strcpy(s, "MiXeD 1");
    CHECK(!strcmp(_strupr(s), "MIXED 1") && !strcmp(_strlwr(s), "mixed 1"));
    CHECK(!strcmp(_itoa(-42, s, 10), "-42") && !strcmp(_itoa(255, s, 16), "ff"));
    CHECK(!strcmp(_itoa(-1, s, 16), "ffffffff") && !strcmp(_itoa(5, s, 2), "101"));
    CHECK(_stricmp("Hello", "hELLO") == 0 && _strnicmp("abcX", "ABCy", 3) == 0);
    _splitpath("C:\\Games\\DFBHD\\Resource.Pff", d, dir, name, ext);
    CHECK(!strcmp(d, "C:") && !strcmp(dir, "\\Games\\DFBHD\\") && !strcmp(name, "Resource") && !strcmp(ext, ".Pff"));
    _splitpath("noext", NULL, dir, name, ext);
    CHECK(!strcmp(dir, "") && !strcmp(name, "noext") && !strcmp(ext, ""));
    _splitpath("a.b\\c", NULL, dir, name, ext);
    CHECK(!strcmp(dir, "a.b\\") && !strcmp(name, "c") && !strcmp(ext, ""));
    _makepath(path, "C:", "\\Games\\DFBHD", "Resource", "pff");
    CHECK(!strcmp(path, "C:\\Games\\DFBHD\\Resource.pff"));
    /* the path is one of the parts, as file.c's NOPATH */
    strcpy(path, "level");
    _makepath(path, NULL, NULL, path, ".bms");
    CHECK(!strcmp(path, "level.bms"));
    CHECK(_isctype('7', _DIGIT) && !_isctype('a', _DIGIT) && _isctype('a', _LOWER | _HEX));
    CHECK((_pctype['Q'] & _UPPER) && (_pctype[' '] & (_SPACE | _BLANK)) == (_SPACE | _BLANK));
    {
        FILE *f = fopen("data\\w.bin", "w+b");
        CHECK(_putw(0x12345678, f) == 0x12345678);
        rewind(f);
        CHECK(_getw(f) == 0x12345678);
        CHECK(_getw(f) == EOF);
        fclose(f);
    }
}

/* --- Winsock and shlwapi ----------------------------------------------- */
static void test_net(void)
{
    WSADATA wd;
    SOCKET s;
    struct sockaddr_in sa;
    unsigned long on = 1;
    int len = sizeof(sa);

    CHECK(WSAStartup(0x0101, &wd) == 0 && wd.wVersion == 0x0101);
    s = socket(AF_INET, SOCK_STREAM, 0);
    CHECK(s != INVALID_SOCKET);
    memset(&sa, 0, sizeof(sa));
    sa.sin_family = AF_INET;
    sa.sin_addr.s_addr = inet_addr("127.0.0.1");
    sa.sin_port = htons(1);         /* nothing listens there */
    CHECK(connect(s, (struct sockaddr *)&sa, sizeof(sa)) == SOCKET_ERROR);
    CHECK(WSAGetLastError() == WSAECONNREFUSED);
    closesocket(s);
    s = socket(AF_INET, SOCK_DGRAM, 0);
    CHECK(ioctlsocket(s, FIONBIO, &on) == 0);
    sa.sin_port = 0;
    CHECK(bind(s, (struct sockaddr *)&sa, sizeof(sa)) == 0);
    CHECK(getsockname(s, (struct sockaddr *)&sa, (socklen_t *)&len) == 0 && sa.sin_port != 0);
    {
        char buf[16];
        CHECK(recvfrom(s, buf, sizeof(buf), 0, (struct sockaddr *)&sa, (socklen_t *)&len) == SOCKET_ERROR);
        CHECK(WSAGetLastError() == WSAEWOULDBLOCK);
    }
    CHECK(ioctlsocket(s, FIONREAD, &on) == 0 && on == 0);
    closesocket(s);
    CHECK(WSACleanup() == 0);
    CHECK(inet_addr("not an address") == INADDR_NONE);
}

static void test_shlwapi(void)
{
    char p[MAX_PATH];
    strcpy(p, "C:\\Games\\DFBHD\\dfbhd.exe");
    PathStripPathA(p);
    CHECK(!strcmp(p, "dfbhd.exe"));
    PathRemoveExtensionA(p);
    CHECK(!strcmp(p, "dfbhd"));
    CHECK(PathAddExtensionA(p, ".map") && !strcmp(p, "dfbhd.map"));
    CHECK(PathAddExtensionA(p, ".bak") && !strcmp(p, "dfbhd.map"));
    strcpy(p, "dir.d\\name");
    PathRemoveExtensionA(p);
    CHECK(!strcmp(p, "dir.d\\name"));
}

int main(int argc, char **argv)
{
    char dir[] = "/tmp/dfsrc-win32-XXXXXX";
    (void)argc; (void)argv;
    if (!mkdtemp(dir) || chdir(dir) != 0) {
        perror("tmp");
        return 2;
    }
    test_paths();
    test_files();
    test_lfiles();
    test_find();
    test_profile();
    test_system();
    test_modules();
    test_crt();
    test_net();
    test_shlwapi();
    /* the DLL that tells the game DirectX 8.1 is there (gdevice.cpp) */
    {
        HMODULE dx = LoadLibraryA("dpnhpast.dll");
        CHECK(dx != NULL);
        CHECK(FreeLibrary(dx));
        CHECK(LoadLibraryA("nothere.dll") == NULL);
    }
    printf("%d checks, %d failed\n", g_Count, g_Fail);
    {
        char cmd[64];
        snprintf(cmd, sizeof(cmd), "rm -rf %s", dir);
        if (system(cmd) != 0)
            return 2;
    }
    return g_Fail != 0;
}
