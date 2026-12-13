/* main.c -- Linux: main, which starts the game's WinMain (sysmgr.c) as
 * Windows does, in the game's directory.
 *
 * The game's directory (its data, its settings) is the working directory
 * of the game, as on Windows: $DFBHD_DIR when it is set, else the
 * directory of the program. */
#include "win32_internal.h"

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow);
void w32_set_command_line(int argc, char **argv);      /* kernel32_sys.c */

int main(int argc, char **argv)
{
    const char *dir = getenv("DFBHD_DIR");
    char exe[PATH_MAX];
    char *cmd;

    if (!dir) {
        ssize_t n = readlink("/proc/self/exe", exe, sizeof(exe) - 1);
        if (n > 0) {
            char *slash;
            exe[n] = 0;
            slash = strrchr(exe, '/');
            if (slash) {
                *slash = 0;
                dir = exe;
            }
        }
    }
    if (dir && chdir(dir) != 0) {
        fprintf(stderr, "dfbhd: cannot open the game's directory %s\n", dir);
        return 1;
    }
    w32_seh_install();      /* (seh.c: a crash gives a report and a backtrace) */
    w32_set_command_line(argc, argv);
    /* WinMain gets the command line without the program's name */
    cmd = GetCommandLineA();
    cmd += strcspn(cmd, " ");
    while (*cmd == ' ')
        cmd++;
    return WinMain(GetModuleHandleA(NULL), NULL, cmd, SW_SHOWNORMAL);
}
