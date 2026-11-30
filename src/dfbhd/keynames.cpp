// keynames.cpp -- the names of the keys and of the mouse buttons, and the
// text of the keys of a command of the keyboard (for the help menu).
// Reconstructed for dfsrc from dfbhd.exe (0x45c2b0..0x45dcc0).

#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include "pilot.h"

// 0x45c2b0: the text of the keys of a command: "Ctrl-Alt-Shift-key",
// "key2-key", " or " and the mouse button, " *" for a command that
// repeats. The four name buffers are one array: buf[2] and buf[3] (the
// key) are above buf[0] and buf[1] on the stack.
void KeyCmdName(KEYCMD *cmd, char *out)
{
    char buf[4][0x20];

    KeyName(buf[2], buf[3], cmd->key);
    if (cmd->key && cmd->key3) {
        *out = 0;
        KeyName(buf[0], buf[1], cmd->key3);
        sprintf(out, "%s-", MenuText2Default("Keys", buf[0], buf[1]));
        strcat(out, MenuText2Default("Keys", buf[2], buf[3]));
    }
    if (cmd->key && !cmd->key3) {
        *out = 0;
        if (cmd->flags & 0x100)
            strcat(out, MenuText2Default("Keys", "Ctrl-", "XXCtrl - "));
        if (cmd->flags & 0x80)
            strcat(out, MenuText2Default("Keys", "Alt-", "XXAlt - "));
        if (cmd->key3 == 0x10)
            strcat(out, MenuText2Default("Keys", "Shift-", "XXShift - "));
        strcat(out, MenuText2Default("Keys", buf[2], buf[3]));
    }
    if (cmd->key2) {
        if (cmd->key3) {
            KeyName(buf[1], buf[0], cmd->key3);
            sprintf(out, "%s-", MenuText2Default("Keys", buf[1], buf[0]));
        }
        if (cmd->key2) {
            if (cmd->key)
                strcat(out, MenuText2Default("Keys", "OR", " XXor "));
            switch (cmd->key2) {
            case 2:
                strcat(out, MenuText2Default("Keys", "RBUTTON", "XXmouse 2"));
                break;
            case 1:
                strcat(out, MenuText2Default("Keys", "LBUTTON", "XXmouse 1"));
                break;
            case 0x10:
                strcat(out, MenuText2Default("Keys", "MBUTTON", "XXmouse 3"));
                break;
            case 0x800:
                strcat(out, MenuText2Default("Keys", "MWHLDN", "XXMouse Whl Dn"));
                break;
            case 0x400:
                strcat(out, MenuText2Default("Keys", "MWHLUP", "XXMouse Whl Up"));
                break;
            }
        }
    }
    if (cmd->flags & 0x200)
        strcat(out, " *");
}

// 0x45c5f0: the name of a key (the key of its text in the "Keys" section)
// and its English text.
void KeyName(char *name, char *def, int key)
{
    switch (key) {
    case 0x01:
        strcpy(name, "LBUTTON");
        strcpy(def, "XXMouse 1");
        break;
    case 0x02:
        strcpy(name, "RBUTTON");
        strcpy(def, "XXMouse 2");
        break;
    case 0x03:
        strcpy(name, "CANCEL");
        strcpy(def, "XXCancel");
        break;
    case 0x04:
        strcpy(name, "MBUTTON");
        strcpy(def, "XXMouse 3");
        break;
    case 0x08:
        strcpy(name, "BACK");
        strcpy(def, "XXBackspace");
        break;
    case 0x09:
        strcpy(name, "TAB");
        strcpy(def, "XXTab");
        break;
    case 0x0c:
        strcpy(name, "CLEAR");
        strcpy(def, "XXClear");
        break;
    case 0x0d:
        strcpy(name, "RETURN");
        strcpy(def, "XXEnter");
        break;
    case 0x10:
        strcpy(name, "SHIFT");
        strcpy(def, "XXShift");
        break;
    case 0x11:
        strcpy(name, "CONTROL");
        strcpy(def, "XXCtrl");
        break;
    case 0x12:
        strcpy(name, "MENU");
        strcpy(def, "XXAlt");
        break;
    case 0x13:
        strcpy(name, "PAUSE");
        strcpy(def, "XXPause");
        break;
    case 0x14:
        strcpy(name, "CAPITAL");
        strcpy(def, "XXCaps Lock");
        break;
    case 0x15:
        strcpy(name, "HANGUL");
        strcpy(def, "XXHangul");
        break;
    case 0x17:
        strcpy(name, "JUNJA");
        strcpy(def, "XXJunja");
        break;
    case 0x18:
        strcpy(name, "FINAL");
        strcpy(def, "XXFinal");
        break;
    case 0x19:
        strcpy(name, "HANJA");
        strcpy(def, "XXHanja");
        break;
    case 0x1b:
        strcpy(name, "ESCAPE");
        strcpy(def, "XXEsc");
        break;
    case 0x1c:
        strcpy(name, "CONVERT");
        strcpy(def, "XXConvert");
        break;
    case 0x1d:
        strcpy(name, "NONCONVERT");
        strcpy(def, "XXNon Convert");
        break;
    case 0x1e:
        strcpy(name, "ACCEPT");
        strcpy(def, "XXAccept");
        break;
    case 0x1f:
        strcpy(name, "MODECHANGE");
        strcpy(def, "XXModechange");
        break;
    case 0x20:
        strcpy(name, "SPACE");
        strcpy(def, "XXSpace");
        break;
    case 0x21:
        strcpy(name, "PRIOR");
        strcpy(def, "XXPage Up");
        break;
    case 0x22:
        strcpy(name, "NEXT");
        strcpy(def, "XXPage Down");
        break;
    case 0x23:
        strcpy(name, "END");
        strcpy(def, "XXEnd");
        break;
    case 0x24:
        strcpy(name, "HOME");
        strcpy(def, "XXHome");
        break;
    case 0x25:
        strcpy(name, "LEFT");
        strcpy(def, "XXLeft");
        break;
    case 0x26:
        strcpy(name, "UP");
        strcpy(def, "XXUp");
        break;
    case 0x27:
        strcpy(name, "RIGHT");
        strcpy(def, "XXRight");
        break;
    case 0x28:
        strcpy(name, "DOWN");
        strcpy(def, "XXDown");
        break;
    case 0x29:
        strcpy(name, "SELECT");
        strcpy(def, "XXSelect");
        break;
    case 0x2a:
        strcpy(name, "PRINT");
        strcpy(def, "XXPrint Screen");
        break;
    case 0x2b:
        strcpy(name, "EXECUTE");
        strcpy(def, "XXExecute");
        break;
    case 0x2c:
        strcpy(name, "SNAPSHOT");
        strcpy(def, "XXSnapshot");
        break;
    case 0x2d:
        strcpy(name, "INSERT");
        strcpy(def, "XXInsert");
        break;
    case 0x2e:
        strcpy(name, "DELETE");
        strcpy(def, "XXDelete");
        break;
    case 0x2f:
        strcpy(name, "HELP");
        strcpy(def, "XXHelp");
        break;
    case 0x5b:
        strcpy(name, "LWIN");
        strcpy(def, "XXLwin");
        break;
    case 0x5c:
        strcpy(name, "RWIN");
        strcpy(def, "XXRwin");
        break;
    case 0x5d:
        strcpy(name, "APPS");
        strcpy(def, "XXApps");
        break;
    case 0x60:
        strcpy(name, "NUMPAD0");
        strcpy(def, "XXNumpad 0");
        break;
    case 0x61:
        strcpy(name, "NUMPAD1");
        strcpy(def, "XXNumpad 1");
        break;
    case 0x62:
        strcpy(name, "NUMPAD2");
        strcpy(def, "XXNumpad 2");
        break;
    case 0x63:
        strcpy(name, "NUMPAD3");
        strcpy(def, "XXNumpad 3");
        break;
    case 0x64:
        strcpy(name, "NUMPAD4");
        strcpy(def, "XXNumpad 4");
        break;
    case 0x65:
        strcpy(name, "NUMPAD5");
        strcpy(def, "XXNumpad 5");
        break;
    case 0x66:
        strcpy(name, "NUMPAD6");
        strcpy(def, "XXNumpad 6");
        break;
    case 0x67:
        strcpy(name, "NUMPAD7");
        strcpy(def, "XXNumpad 7");
        break;
    case 0x68:
        strcpy(name, "NUMPAD8");
        strcpy(def, "XXNumpad 8");
        break;
    case 0x69:
        strcpy(name, "NUMPAD9");
        strcpy(def, "XXNumpad 9");
        break;
    case 0x6a:
        strcpy(name, "MULTIPLY");
        strcpy(def, "XXNumpad *");
        break;
    case 0x6b:
        strcpy(name, "ADD");
        strcpy(def, "XXNumpad +");
        break;
    case 0x6c:
        strcpy(name, "SEPARATOR");
        strcpy(def, "XXSeparator");
        break;
    case 0x6d:
        strcpy(name, "SUBTRACT");
        strcpy(def, "XXNumpad -");
        break;
    case 0x6e:
        strcpy(name, "DECIMAL");
        strcpy(def, "XXNumpad .");
        break;
    case 0x6f:
        strcpy(name, "DIVIDE");
        strcpy(def, "XXNumpad /");
        break;
    case 0x70:
        strcpy(name, "F1");
        strcpy(def, "XXF1");
        break;
    case 0x71:
        strcpy(name, "F2");
        strcpy(def, "XXF2");
        break;
    case 0x72:
        strcpy(name, "F3");
        strcpy(def, "XXF3");
        break;
    case 0x73:
        strcpy(name, "F4");
        strcpy(def, "XXF4");
        break;
    case 0x74:
        strcpy(name, "F5");
        strcpy(def, "XXF5");
        break;
    case 0x75:
        strcpy(name, "F6");
        strcpy(def, "XXF6");
        break;
    case 0x76:
        strcpy(name, "F7");
        strcpy(def, "XXF7");
        break;
    case 0x77:
        strcpy(name, "F8");
        strcpy(def, "XXF8");
        break;
    case 0x78:
        strcpy(name, "F9");
        strcpy(def, "XXF9");
        break;
    case 0x79:
        strcpy(name, "F10");
        strcpy(def, "XXF10");
        break;
    case 0x7a:
        strcpy(name, "F11");
        strcpy(def, "XXF11");
        break;
    case 0x7b:
        strcpy(name, "F12");
        strcpy(def, "XXF12");
        break;
    case 0x7c:
        strcpy(name, "F13");
        strcpy(def, "XXF13");
        break;
    case 0x7d:
        strcpy(name, "F14");
        strcpy(def, "XXF14");
        break;
    case 0x7e:
        strcpy(name, "F15");
        strcpy(def, "XXF15");
        break;
    case 0x7f:
        strcpy(name, "F16");
        strcpy(def, "XXF16");
        break;
    case 0x80:
        strcpy(name, "F17");
        strcpy(def, "XXF17");
        break;
    case 0x81:
        strcpy(name, "F18");
        strcpy(def, "XXF18");
        break;
    case 0x82:
        strcpy(name, "F19");
        strcpy(def, "XXF19");
        break;
    case 0x83:
        strcpy(name, "F20");
        strcpy(def, "XXF20");
        break;
    case 0x84:
        strcpy(name, "F21");
        strcpy(def, "XXF21");
        break;
    case 0x85:
        strcpy(name, "F22");
        strcpy(def, "XXF22");
        break;
    case 0x86:
        strcpy(name, "F23");
        strcpy(def, "XXF23");
        break;
    case 0x87:
        strcpy(name, "F24");
        strcpy(def, "XXF24");
        break;
    case 0x90:
        strcpy(name, "NUMLOCK");
        strcpy(def, "XXNumlock");
        break;
    case 0x91:
        strcpy(name, "SCROLL");
        strcpy(def, "XXScroll Lock");
        break;
    case 0xa0:
        strcpy(name, "LSHIFT");
        strcpy(def, "XXLeft Shift");
        break;
    case 0xa1:
        strcpy(name, "RSHIFT");
        strcpy(def, "XXRight Shift");
        break;
    case 0xa2:
        strcpy(name, "LCONTROL");
        strcpy(def, "XXLeft Ctrl");
        break;
    case 0xa3:
        strcpy(name, "RCONTROL");
        strcpy(def, "XXRight Ctrl");
        break;
    case 0xa4:
        strcpy(name, "LMENU");
        strcpy(def, "XXLeft Alt");
        break;
    case 0xa5:
        strcpy(name, "RMENU");
        strcpy(def, "XXRight Alt");
        break;
    case 0xf6:
        strcpy(name, "ATTN");
        strcpy(def, "XXAttn");
        break;
    case 0xf7:
        strcpy(name, "CRSEL");
        strcpy(def, "XXCRSEL");
        break;
    case 0xf8:
        strcpy(name, "EXSEL");
        strcpy(def, "XXEXSEL");
        break;
    case 0xf9:
        strcpy(name, "EREOF");
        strcpy(def, "XXEREOF");
        break;
    case 0xfa:
        strcpy(name, "PLAY");
        strcpy(def, "XXPLAY");
        break;
    case 0xfb:
        strcpy(name, "ZOOM");
        strcpy(def, "XXZOOM");
        break;
    case 0xfc:
        strcpy(name, "NONAME");
        strcpy(def, "XXNONAME");
        break;
    case 0xfd:
        strcpy(name, "PA1");
        strcpy(def, "XXPA1");
        break;
    case 0xfe:
        strcpy(name, "OEM_CLEAR");
        strcpy(def, "XXOEM_CLEAR");
        break;
    case 0xba:
        strcpy(name, ";");
        strcpy(def, "XX;");
        break;
    case 0xbb:
        strcpy(name, "=");
        strcpy(def, "XX=");
        break;
    case 0xbd:
        strcpy(name, "-");
        strcpy(def, "XX-");
        break;
    case 0xbc:
        strcpy(name, ",");
        strcpy(def, "XX,");
        break;
    case 0xbe:
        strcpy(name, ".");
        strcpy(def, "XX.");
        break;
    case 0xbf:
        strcpy(name, "/");
        strcpy(def, "XX/");
        break;
    case 0xc0:
        strcpy(name, "`");
        strcpy(def, "XX`");
        break;
    case 0xdc:
        strcpy(name, "\\");
        strcpy(def, "XX\\");
        break;
    case 0xde:
        strcpy(name, "'");
        strcpy(def, "XX'");
        break;
    default:
        if (isprint(key & 0xff) || key == 0xdb || key == 0xdd) {
            if (key == 0xdb) {
                sprintf(name, "[", key);
                sprintf(def, "[", key);
            } else if (key == 0xdd) {
                sprintf(name, "]", key);
                sprintf(def, "]", key);
            } else {
                sprintf(name, "%c", key);
                sprintf(def, "%c", key);
            }
        } else {
            sprintf(name, "%s %d", MenuText2Default("Keys", "KEY", "KEY"), key);
            sprintf(def, "%s %d", MenuText2Default("Keys", "KEY", "KEY"), key);
        }
        break;
    }
}
