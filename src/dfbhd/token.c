/* token.c -- the token parser of the menu resource files: blocks
 * "TYPE NAME { KEY = VALUE; ... }", quoted strings, // comments.
 * Reconstructed for dfsrc from dfbhd.exe (0x577fe0..0x578440); a C object
 * of NovaLogic's C library.
 */

#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "nlib.h"

/* 0x577fe0: parses the text (it writes zeros into it) and gives each
 * block to the function; 0 on an error or when the function says 0.
 * near: retail keeps tok and the quote flag on the stack and p in esi,
 * the state in ebp. */
int token_Parse(char *data, int size, int (*block)(MNUBLOCK *b))
{
    char *tok;
    int line;
    int n;
    int quote;
    MNUBLOCK b;
    MNUPAIR pairs[256];
    char *p;
    int state;
    char c;
    char *key;

    Print("Starting MN2 Parse\n");
    memset(pairs, 0, sizeof(pairs));
    b.type = 0;
    b.name = 0;
    b.pair = 0;
    state = 0;
    b.count = 0;
    line = 1;
    tok = 0;
    n = 0;
    quote = 0;
    for (p = data; p < data + size; ) {
        if (*p == '\n')
            line++;
        if (!_strnicmp(p, "//", 2)) {
            while (p < data + size) {
                if (*p == '\n') {
                    if (p < data + size)
                        p++;
                    break;
                }
                p++;
            }
            line++;
            continue;
        }
        if (*p == '"') {
            if (state == 0 || state == 2 || state == 3) {
                Print("Illegal quote at line %d\n", line);
                return 0;
            }
            if (quote) {
                quote = 0;
                *p = 0;
            } else {
                tok = p + 1;
                quote = 1;
            }
        }
        if (quote) {
            if (*p == '\n') {
                Print("Unexpected new line in quoted string at line %d\n", line);
                return 0;
            }
        }
        key = tok;
        if (!quote && (isspace(*p) || *p == '=' || *p == ';' || *p == '{' || *p == '}')) {
            if (tok || (*p == '\n' && state == 4) || *p == '=' || *p == ';' || *p == '{' ||
                *p == '}') {
                c = *p;
                *p = 0;
                switch (state) {
                case 0:
                    b.type = tok;
                    b.name = 0;
                    b.pair = 0;
                    state = 1;
                    b.count = 0;
                    if (c != '{') {
                        tok = 0;
                        break;
                    }
                case 1:
                    if (c == '{' && !tok)
                        state = 3;
                    else {
                        state = 2;
                        b.name = tok;
                    }
                    if (isspace(c)) {
                        tok = 0;
                        break;
                    }
                case 2:
                    if (c != '{') {
                        Print("Expected '{' got '%c' at line %d\n", c, line);
                        return 0;
                    }
                    state = 3;
                    tok = 0;
                    break;
                case 3:
                    if (c == '}') {
                        b.pair = pairs;
                        b.count = n;
                        if (!block(&b)) {
                            Print("Client halted parsing at line %d\n", line);
                            return 0;
                        }
                        state = 0;
                        memset(pairs, 0, sizeof(pairs));
                        b.type = 0;
                        b.name = 0;
                        n = 0;
                        b.pair = 0;
                        b.count = 0;
                        tok = 0;
                    } else {
                        if (!isalnum(*tok)) {
                            Print("Illegal character '%c' at line %d\n", *tok, line);
                            return 0;
                        }
                        state = 4;
                        tok = 0;
                        pairs[n].key = key;
                    }
                    break;
                case 4:
                    if (c == ';' || c == '\n') {
                        state = 3;
                        pairs[n].value = tok;
                        n++;
                        tok = 0;
                        break;
                    }
                    if (!isspace(c)) {
                        Print("Expected ';' got '%c' at line %d\n", c, line);
                        return 0;
                    }
                    break;
                default:
                    tok = 0;
                    break;
                }
            }
        } else if (!tok)
            tok = p;
        p++;
    }
    if (state)
        Print("Unexpected end of file at line %d\n", line);
    Print("Ending MN2 Parse\n");
    return 1;
}
