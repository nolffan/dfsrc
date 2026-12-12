/* ibgldll.cpp -- IBGL.dll: the state machine, the commands and the
 * object that the DLL keeps (0x1000a0d0-0x1000c250) */
#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "ibgl.h"

/* 0x1000a0d0: copies the ping results to the rows of the list */
void IBGl::CopyPings()
{
    GL *list = gl;
    IBGlPingEntry *p;
    IBGlGameEntry *g;
    IBGlPlayerEntry *e;
    GLROW *row;
    int n;

    for (p = ping->head; p != NULL; p = p->next) {
        for (n = list->nrows, row = list->rows; n > 0; n--, row++) {
            if (p->addr == row->addr) {
                if (p->status == 0) {
                    row->ping = 0;
                    row->pingMs = p->ms;
                } else if (p->status > 0)
                    row->ping = 1;
                else
                    row->ping = p->status == -4 ? -1 : -2;
            }
        }
    }
    for (g = gameHead; g != NULL; g = g->next)
        g->Update();
    for (e = playerHead; e != NULL; e = e->next)
        e->Update();
}

/* 0x1000a180 */
void IBGlDll_Destroy(IBGlDll **dll)
{
    if (*dll != NULL) {
        ibgl_Destroy(&(*dll)->gl);
        free(*dll);
        *dll = NULL;
    }
}

/* 0x1000a1b0: adds a game to the end of the found games */
IBGlGameEntry *ibgl_AddGame(IBGl *gl, GLROW *row)
{
    IBGlGameEntry *e;
    char **v;
    char *s;
    int n;

    if (gl == NULL)
        return NULL;
    if (row == NULL)
        return NULL;
    if (g_xnet == NULL)
        return NULL;
    e = (IBGlGameEntry *)xnmem_Allocate(g_xnet->pool,
            sizeof(IBGlGameEntry) + gl->gameFields.count * (sizeof(char *) + 0x200),
            XNMEM_ZERO, "IBGlGameEntry");
    if (e == NULL)
        return NULL;
    v = e->values = (char **)(e + 1);
    s = (char *)(v + gl->gameFields.count);
    for (n = gl->gameFields.count; n > 0; n--) {
        *v++ = s;
        s += 0x200;
    }
    e->row = row;
    e->gl = gl;
    e->prev = gl->gameTail;
    e->next = NULL;
    if (e->prev != NULL)
        e->prev->next = e;
    else
        gl->gameHead = e;
    if (e->next != NULL)
        e->next->prev = e;
    else
        gl->gameTail = e;
    gl->gameCount++;
    e->Update();
    ibgl_NumberGames(gl);
    return e;
}

/* 0x1000a290: adds a player to the end of the found players */
IBGlPlayerEntry *ibgl_AddPlayer(IBGl *gl, GLPLAYER *player)
{
    IBGlPlayerEntry *e;
    IBGlGameEntry *g;
    char **v;
    char *s;
    int n;

    if (gl == NULL)
        return NULL;
    if (player == NULL)
        return NULL;
    if (g_xnet == NULL)
        return NULL;
    e = (IBGlPlayerEntry *)xnmem_Allocate(g_xnet->pool,
            sizeof(IBGlPlayerEntry) + gl->playerFields.count * (sizeof(char *) + 0x200),
            XNMEM_ZERO, "IBGlPlayerEntry");
    if (e == NULL)
        return NULL;
    v = e->values = (char **)(e + 1);
    s = (char *)(v + gl->playerFields.count);
    for (n = gl->playerFields.count; n > 0; n--) {
        *v++ = s;
        s += 0x200;
    }
    e->player = player;
    g = ibgl_FindGame(gl, player->game);
    if (g != NULL) {
        e->game = g;
        e->row = g->row;
    } else {
        e->game = NULL;
        e->row = NULL;
    }
    e->gl = gl;
    e->prev = gl->playerTail;
    e->next = NULL;
    if (e->prev != NULL)
        e->prev->next = e;
    else
        gl->playerHead = e;
    if (e->next != NULL)
        e->next->prev = e;
    else
        gl->playerTail = e;
    gl->playerCount++;
    e->Update();
    ibgl_NumberPlayers(gl);
    return e;
}

/* 0x1000a3a0: makes the list of the found games again */
int IBGl::FilterGames()
{
    GL *list;
    int idx;
    char pat[0x200];
    GLROW *row;
    int n;

    ibgl_RemoveGames(this);
    list = gl;
    if (list == NULL)
        return 0;
    if (games.pattern[0] == 0 || GL_FindField(list, "ServerName", &idx) == NULL) {
        row = list->rows;
        for (n = list->nrows; n > 0; n--) {
            if (ibgl_AddGame(this, row) == NULL)
                return -1;
            row++;
        }
    } else {
        strcpy(pat, games.pattern);
        strcat(pat, "*");
        row = list->rows;
        for (n = list->nrows; n > 0; n--, row++) {
            if (filter == 0)
                ;
            else if (filter == 1) {
                if (!(row->flags & 2))
                    continue;
            } else if (filter == 2) {
                if ((row->flags & 7) != 0)
                    continue;
            } else if (filter == 3) {
                if ((row->flags & 7) != 1)
                    continue;
            } else
                continue;
            if (ibgl_Match(row->values[idx], pat) && ibgl_AddGame(this, row) == NULL)
                return -1;
        }
    }
    return 0;
}

/* 0x1000a4f0: makes the list of the found players again */
int IBGl::FilterPlayers()
{
    GL *list;
    char pat[0x200];
    GLPLAYER *pl;
    IBGlGameEntry *g;
    int n;

    ibgl_RemovePlayers(this);
    list = gl;
    if (list == NULL)
        return 0;
    if (players.pattern[0] == 0) {
        pl = list->players;
        for (n = list->nplayers; n > 0; n--, pl++) {
            for (g = gameHead; g != NULL; g = g->next) {
                if (g->row != NULL && g->row->id == pl->game) {
                    if (ibgl_AddPlayer(this, pl) == NULL)
                        return -1;
                    break;
                }
            }
        }
    } else {
        strcpy(pat, players.pattern);
        strcat(pat, "*");
        pl = list->players;
        for (n = list->nplayers; n > 0; n--, pl++) {
            if (!ibgl_Match(pl->name, pat))
                continue;
            for (g = gameHead; g != NULL; g = g->next) {
                if (g->row != NULL && g->row->id == pl->game) {
                    if (ibgl_AddPlayer(this, pl) == NULL)
                        return -1;
                    break;
                }
            }
        }
    }
    return 0;
}

/* 0x1000a640: reads a game list file (still encrypted) */
int IBGl::SetList(const void *data, int size)
{
    char *p;

    if (data == NULL)
        return -1;
    if (size < 1)
        return -1;
    if (listData != NULL) {
        xnmem_Free(listData);
        listData = NULL;
    }
    listData = NULL;
    ibgl_RemoveGames(this);
    ibgl_RemovePlayers(this);
    p = (char *)xnmem_Allocate(g_xnet->pool, size, 0, "IBGl gamelist data");
    if (p == NULL)
        return -1;
    listSize = size;
    listData = p;
    memcpy(p, data, size);
    GL_Decrypt(listData, listSize, "NOVAWORLD");
    gl = GL_Parse(listData, listSize);
    GL_Encrypt(listData, listSize, "NOVAWORLD");
    if (gl == NULL) {
        xnmem_Free(listData);
        listData = NULL;
        return -1;
    }
    games.sortCol = games.setCol;
    games.sortDir = 0;
    players.sortCol = players.setCol;
    players.sortDir = 0;
    FilterGames();
    FilterPlayers();
    SortGames(games.sortCol, games.sortCol2, games.sortDir);
    games.start = 0;
    SortPlayers(players.sortCol, players.sortCol2, players.sortDir);
    players.start = 0;
    return 0;
}

/* 0x1000a7c0: the state machine: 0 get the list, 1 wait for it, 2 ping,
 * 3 show the list, -1 error */
void IBGl::Update()
{
    if (state != -1) {
        if (state == 0) {
            if (listUrl[0] != 0 && gl == NULL) {
                if (xnhttp_Get(http, listUrl, 1) < 0) {
                    sprintf(error, "xnhttp_GetAsset(\"%s\") failed.", listUrl);
                    errorCode = -2;
                    stateTime = GetTickCount();
                    state = -1;
                } else {
                    IBGlPing_Destroy(&ping);
                    stateTime = GetTickCount();
                    state = 1;
                }
            }
        } else if (state == 1)
            ;
        else if (state == 2) {
            if (gl == NULL) {
                stateTime = GetTickCount();
                state = 3;
                view = 0;
                prevView = 0;
            }
            if (ping == NULL && StartPing() < 0) {
                stateTime = GetTickCount();
                state = 3;
                view = 0;
                prevView = 0;
            }
            if (ping != NULL) {
                ping->Update();
                if (ping->busy != 0 && !pingDone)
                    goto done;
                CopyPings();
                SortGames(games.sortCol, games.sortCol2, games.sortDir);
                SortPlayers(players.sortCol, players.sortCol2, players.sortDir);
                IBGlPing_Destroy(&ping);
            }
            stateTime = GetTickCount();
            state = 3;
            view = 0;
            prevView = 0;
        } else if (state == 3) {
            if (ping != NULL) {
                ping->Update();
                CopyPings();
                if (ping->busy == 0 || pingDone)
                    IBGlPing_Destroy(&ping);
            }
        }
    }
done:
    xnhttp_Poll(http);
}

/* 0x1000a9e0: the page from IBrowse with the <!--IBDLL: --> comment */
int IBGlDll::SetPage(const char *html, int len)
{
    BUF *b;

    if (html == NULL)
        return -1;
    if (len < 1)
        return -1;
    b = &gl->tmpl;
    BUF_Truncate(b, 0);
    if (len > 0)
        BUF_Write(b, html, len);
    if (gl->MakeTemplate() < 0)
        return -1;
    gl->ParseTemplate();
    gl->Update();
    return 0;
}

/* after the list is read: the ping mode tells what is next */
__forceinline void IBGl::BeginPing()
{
    stateTime = GetTickCount();
    if (ini.pingMode == 1) {
        pingDone = 0;
        state = 2;
        return;
    }
    state = 3;
    if (ini.pingMode == 2) {
        view = 0;
        prevView = 0;
        StartPing();
    } else {
        view = 0;
        prevView = 0;
    }
}

/* removes the characters that can break the page */
#define IBGL_CLEAN(s) \
    ibgl_ReplaceNoCase(s, "@", ""); \
    ibgl_ReplaceNoCase(s, "<", ""); \
    ibgl_ReplaceNoCase(s, ">", ""); \
    ibgl_ReplaceNoCase(s, "&", "")

/* 0x1000aa50: a click on an ibcmd: link (url is the query) and the data
 * of a form (post) */
int IBGlDll::Command(const char *url, unsigned int len, const char *post, int postLen)
{
    char value[0x200];
    char name[0x200];
    char gamePat[0x200];
    char playerPat[0x200];
    char action[0x200];
    char text[0x8000];
    const char *end;
    IBGlView *v;
    IBGlGameEntry *e;
    IBGlMsgData *m;
    char *s;
    int n, tmp;
    char c;

    action[0] = 0;
    if (url != NULL && len != 0) {
        end = url + strlen(url);
        for (;;) {
            if (url >= end)
                break;
            c = *url;
            if (c == ' ' || c == '\t' || c == '\r' || c == '\n')
                break;
            for (n = 0; c != '&' && c != '=' && url < end; c = *++url)
                if (n < 0x1ff)
                    name[n++] = c;
            name[n] = 0;
            if (*url == '=') {
                url++;
                if (url >= end)
                    break;
                n = 0;
                do {
                    if (*url == '&') {
                        url++;
                        break;
                    }
                    if (n < 0x1ff)
                        value[n++] = *url;
                    url++;
                } while (url < end);
                value[n] = 0;
            } else
                value[0] = 0;
            if (xnstr_SameNoCase(name, "ACTION")) {
                xnstr_Copy(action, value, sizeof(action));
                continue;
            }
            if (xnstr_SameNoCase(name, "SELCOL")) {
                if (gl->view == 0)
                    v = &gl->games;
                else if (gl->view == 2)
                    v = &gl->players;
                else
                    v = NULL;
                if (v != NULL) {
                    n = atol(value);
                    if (v->sortCol == n)
                        v->sortDir = v->sortDir == 0;
                    else
                        v->sortCol = n;
                }
                if (gl->view == 0)
                    gl->SortGames(gl->games.sortCol, gl->games.sortCol2, gl->games.sortDir);
                else if (gl->view == 2)
                    gl->SortPlayers(gl->players.sortCol, gl->players.sortCol2,
                                    gl->players.sortDir);
                continue;
            }
            if (xnstr_SameNoCase(name, "MSG")) {
                BUF_Truncate(&gl->msg, 0);
                for (m = (IBGlMsgData *)gl->msgBlocks.First(); m != NULL;
                     m = (IBGlMsgData *)m->link.Next()) {
                    if (m->type == -1 && xnstr_SameNoCase(m->name, value)) {
                        strcpy(text, m->text);
                        BUF_WriteLine(&gl->msg, text);
                    }
                }
                continue;
            }
            if (xnstr_SameNoCase(name, "CMD")) {
                if (xnstr_SameNoCase(value, "DONEWITHMESSAGE"))
                    BUF_Truncate(&gl->msg, 0);
                else if (xnstr_SameNoCase(value, "CANCELPING")) {
                    if (gl->state == 2)
                        gl->pingDone = 1;
                } else if (xnstr_SameNoCase(value, "TOP")) {
                    if (gl->view == 0) {
                        if (gl->gl != NULL && gl->gameCount > 0)
                            gl->games.start = 0;
                    } else if (gl->view == 1) {
                        e = ibgl_GetGame(gl, 0);
                        if (e != NULL && e->row != NULL)
                            gl->selGame = e->row->id;
                    } else if (gl->view == 2) {
                        if (gl->gl != NULL && gl->gl->nplayers > 0)
                            gl->players.start = 0;
                    }
                } else if (xnstr_SameNoCase(value, "BOTTOM")) {
                    if (gl->view == 0) {
                        if (gl->gl != NULL && gl->gameCount > 0)
                            gl->games.start = gl->gameCount / gl->games.perPage
                                              * gl->games.perPage;
                    } else if (gl->view == 1) {
                        e = ibgl_GetGame(gl, gl->gameCount / gl->games.perPage
                                             * gl->games.perPage);
                        if (e != NULL && e->row != NULL)
                            gl->selGame = e->row->id;
                    } else if (gl->view == 2) {
                        if (gl->gl != NULL && (n = gl->gl->nplayers) > 0)
                            gl->players.start = n / gl->players.perPage
                                                * gl->players.perPage;
                    }
                } else if (xnstr_SameNoCase(value, "LAST")) {
                    if (gl->view == 0) {
                        if (gl->gl != NULL && gl->gameCount > 0)
                            gl->games.start = gl->gameCount - 1;
                    } else if (gl->view == 1) {
                        if (gl->gl != NULL && gl->gameCount > 0) {
                            e = ibgl_GetGame(gl, gl->gameCount - 1);
                            if (e != NULL && e->row != NULL)
                                gl->selGame = e->row->id;
                        }
                    } else if (gl->view == 2) {
                        if (gl->gl != NULL && (n = gl->gl->nplayers) > 0)
                            gl->players.start = n - 1;
                    }
                } else if (xnstr_SameNoCase(value, "PREV")) {
                    if (gl->view == 0) {
                        if (gl->gl != NULL && gl->gameCount > 0) {
                            gl->games.start -= gl->games.perPage;
                            if (gl->games.start < 0)
                                gl->games.start = 0;
                        }
                    } else if (gl->view == 1) {
                        e = ibgl_FindGame(gl, gl->selGame);
                        if (e != NULL) {
                            n = e->index - 1;
                            if (n < 0)
                                n = 0;
                            e = ibgl_GetGame(gl, n);
                            if (e != NULL && e->row != NULL)
                                gl->selGame = e->row->id;
                        }
                    } else if (gl->view == 2) {
                        if (gl->gl != NULL && gl->gl->nplayers > 0) {
                            gl->players.start -= gl->players.perPage;
                            if (gl->players.start < 0)
                                gl->players.start = 0;
                        }
                    }
                } else if (xnstr_SameNoCase(value, "NEXT")) {
                    if (gl->view == 0) {
                        if (gl->gl != NULL && gl->gameCount > 0) {
                            n = gl->games.perPage;
                            gl->games.start += n;
                            n = gl->gameCount / n * n;
                            if (gl->games.start > n)
                                gl->games.start = n;
                        }
                    } else if (gl->view == 1) {
                        e = ibgl_FindGame(gl, gl->selGame);
                        if (e != NULL) {
                            n = e->index + 1;
                            if (n > gl->gameCount - 1)
                                n = gl->gameCount - 1;
                            e = ibgl_GetGame(gl, n);
                            if (e != NULL && e->row != NULL)
                                gl->selGame = e->row->id;
                        }
                    } else if (gl->view == 2) {
                        if (gl->gl != NULL && (n = gl->gl->nplayers) > 0) {
                            tmp = gl->players.perPage;
                            gl->players.start += tmp;
                            tmp = n / tmp * tmp;
                            if (gl->players.start > tmp)
                                gl->players.start = tmp;
                        }
                    }
                } else if (xnstr_SameNoCase(value, "UP")) {
                    if (gl->view == 0) {
                        if (gl->gl != NULL && gl->gameCount > 0) {
                            gl->games.start--;
                            if (gl->games.start < 0)
                                gl->games.start = 0;
                        }
                    } else if (gl->view == 1) {
                        e = ibgl_FindGame(gl, gl->selGame);
                        if (e != NULL) {
                            n = e->index - 1;
                            if (n < 0)
                                n = 0;
                            e = ibgl_GetGame(gl, n);
                            if (e != NULL && e->row != NULL)
                                gl->selGame = e->row->id;
                        }
                    } else if (gl->view == 2) {
                        if (gl->gl != NULL && gl->gl->nplayers > 0) {
                            gl->players.start--;
                            if (gl->players.start < 0)
                                gl->players.start = 0;
                        }
                    }
                } else if (xnstr_SameNoCase(value, "DOWN")) {
                    if (gl->view == 0) {
                        if (gl->gl != NULL && gl->gameCount > 0) {
                            gl->games.start++;
                            if (gl->games.start > gl->gameCount - 1)
                                gl->games.start = gl->gameCount - 1;
                        }
                    } else if (gl->view == 1) {
                        e = ibgl_FindGame(gl, gl->selGame);
                        if (e != NULL) {
                            n = e->index + 1;
                            if (n > gl->gameCount - 1)
                                n = gl->gameCount - 1;
                            e = ibgl_GetGame(gl, n);
                            if (e != NULL && e->row != NULL)
                                gl->selGame = e->row->id;
                        }
                    } else if (gl->view == 2) {
                        if (gl->gl != NULL && gl->gl->nplayers > 0) {
                            gl->players.start++;
                            if (gl->players.start > gl->gl->nplayers - 1)
                                gl->players.start = gl->gl->nplayers - 1;
                        }
                    }
                } else if (xnstr_SameNoCase(value, "RELOAD")) {
                    if (gl->state == -1 || gl->state == 0 || gl->state == 3) {
                        if (gl->listData != NULL) {
                            xnmem_Free(gl->listData);
                            gl->listData = NULL;
                        }
                        gl->listSize = 0;
                        if (gl->gl != NULL) {
                            GL_Free(gl->gl);
                            gl->gl = NULL;
                        }
                        IBGlPing_Destroy(&gl->ping);
                        gl->stateTime = GetTickCount();
                        gl->state = 0;
                    }
                } else if (xnstr_SameNoCase(value, "PING")) {
                    if (gl->state == 3) {
                        IBGlPing_Destroy(&gl->ping);
                        gl->BeginPing();
                    }
                }
                continue;
            }
            if (xnstr_SameNoCase(name, "TOP")) {
                if (gl->view == 0) {
                    if (gl->gl != NULL && gl->gameCount > 0) {
                        gl->games.start = atol(value);
                        if (gl->games.start < 0)
                            gl->games.start = 0;
                        else if (gl->games.start >= gl->gameCount)
                            gl->games.start = gl->gameCount - 1;
                    }
                } else if (gl->view == 1)
                    ;
                else if (gl->view == 2) {
                    if (gl->gl != NULL && gl->gl->nplayers > 0) {
                        gl->players.start = atol(value);
                        if (gl->players.start < 0)
                            gl->players.start = 0;
                        else if (gl->players.start >= gl->gl->nplayers)
                            gl->players.start = gl->gl->nplayers - 1;
                    }
                }
            } else if (xnstr_SameNoCase(name, "GAMELISTTOP")) {
                if (gl->gl != NULL && gl->gameCount > 0) {
                    gl->games.start = atol(value);
                    if (gl->games.start < 0)
                        gl->games.start = 0;
                    else if (gl->games.start >= gl->gameCount)
                        gl->games.start = gl->gameCount - 1;
                }
            } else if (xnstr_SameNoCase(name, "PLAYERLISTTOP")) {
                if (gl->gl != NULL && gl->gl->nplayers > 0) {
                    gl->players.start = atol(value);
                    if (gl->players.start < 0)
                        gl->players.start = 0;
                    else if (gl->players.start >= gl->gl->nplayers)
                        gl->players.start = gl->gl->nplayers - 1;
                }
            } else if (xnstr_SameNoCase(name, "PINGMODE")) {
                n = atol(value);
                if (n < 0 || n > 2)
                    n = 1;
                gl->ini.pingMode = n;
                gl->ini.Save();
            } else if (xnstr_SameNoCase(name, "MAX")) {
                if (gl->view == 0) {
                    gl->games.perPage = atol(value);
                    if (gl->games.perPage < 1)
                        gl->games.perPage = 1;
                    else if (gl->games.perPage > 99)
                        gl->games.perPage = 100;
                    gl->ini.gameListMax = gl->games.perPage;
                    gl->ini.Save();
                } else if (gl->view == 1)
                    ;
                else if (gl->view == 2) {
                    gl->players.perPage = atol(value);
                    if (gl->players.perPage < 1)
                        gl->players.perPage = 1;
                    else if (gl->players.perPage > 99)
                        gl->players.perPage = 100;
                    gl->ini.playerListMax = gl->players.perPage;
                    gl->ini.Save();
                }
            } else if (xnstr_SameNoCase(name, "GAMELISTMAX")) {
                gl->games.perPage = atol(value);
                if (gl->games.perPage < 1)
                    gl->games.perPage = 1;
                else if (gl->games.perPage > 99)
                    gl->games.perPage = 100;
                gl->ini.gameListMax = gl->games.perPage;
                gl->ini.Save();
            } else if (xnstr_SameNoCase(name, "PLAYERLISTMAX")) {
                gl->players.perPage = atol(value);
                if (gl->players.perPage < 1)
                    gl->players.perPage = 1;
                else if (gl->players.perPage > 99)
                    gl->players.perPage = 100;
                gl->ini.playerListMax = gl->players.perPage;
                gl->ini.Save();
            } else if (xnstr_SameNoCase(name, "MODE")) {
                if (xnstr_SameNoCase(value, "PREV")) {
                    n = gl->view;
                    gl->view = gl->prevView;
                    gl->prevView = n;
                } else if (xnstr_SameNoCase(value, "GAMELIST")) {
                    gl->prevView = gl->view;
                    gl->view = 0;
                } else if (xnstr_SameNoCase(value, "GAMEINFO")) {
                    gl->prevView = gl->view;
                    gl->view = 1;
                } else if (xnstr_SameNoCase(value, "PLAYERLIST")) {
                    gl->prevView = gl->view;
                    gl->view = 2;
                } else if (xnstr_SameNoCase(value, "CONFIG")) {
                    gl->prevView = gl->view;
                    gl->view = 3;
                }
            } else if (xnstr_SameNoCase(name, "FINDGAMEMODE")) {
                if (xnstr_SameNoCase(value, "ALL"))
                    gl->filter = 0;
                else if (xnstr_SameNoCase(value, "NOVAWORLD"))
                    gl->filter = 1;
                else if (xnstr_SameNoCase(value, "PUBLIC"))
                    gl->filter = 2;
                else if (xnstr_SameNoCase(value, "PRIVATE"))
                    gl->filter = 3;
            } else if (xnstr_SameNoCase(name, "RID"))
                gl->selGame = atol(value);
            else if (xnstr_SameNoCase(name, "GAMENAMEPATTERN")) {
                strcpy(gamePat, value);
                IBGL_CLEAN(gamePat);
                while (xnstr_EndsWithNoCase(gamePat, "*") &&
                       (s = xnstr_FindLastNoCase(gamePat, "*")) != NULL)
                    *s = 0;
                if (!xnstr_SameNoCase(gl->games.pattern, gamePat)) {
                    xnstr_Copy(gl->games.pattern, gamePat, 0x200);
                    goto refilter;
                }
            } else if (xnstr_SameNoCase(name, "PLAYERNAMEPATTERN")) {
                strcpy(playerPat, value);
                IBGL_CLEAN(playerPat);
                while (xnstr_EndsWithNoCase(playerPat, "*") &&
                       (s = xnstr_FindLastNoCase(playerPat, "*")) != NULL)
                    *s = 0;
                if (!xnstr_SameNoCase(gl->players.pattern, playerPat)) {
                    xnstr_Copy(gl->players.pattern, playerPat, 0x200);
refilter:
                    gl->FilterGames();
                    gl->SortGames(gl->games.sortCol, gl->games.sortCol2, gl->games.sortDir);
                    gl->games.start = 0;
                    gl->FilterPlayers();
                    gl->SortPlayers(gl->players.sortCol, gl->players.sortCol2,
                                    gl->players.sortDir);
                    gl->players.start = 0;
                }
            }
        }
    }
    if (post != NULL && postLen != 0 && action[0] != 0) {
        if (xnstr_SameNoCase(action, "findgamebyname")) {
            if (ibgl_GetArg(post, postLen, "gamenamepattern", value, sizeof(value)) < 0)
                goto done;
            xnstr_Copy(gl->games.pattern, value, 0x200);
            IBGL_CLEAN(gl->games.pattern);
        } else {
            if (!xnstr_SameNoCase(action, "findplayerbyname") ||
                ibgl_GetArg(post, postLen, "playernamepattern", value, sizeof(value)) < 0)
                goto done;
            xnstr_Copy(gl->players.pattern, value, 0x200);
            IBGL_CLEAN(gl->players.pattern);
        }
        gl->FilterGames();
        gl->SortGames(gl->games.sortCol, gl->games.sortCol2, gl->games.sortDir);
        gl->games.start = 0;
        gl->FilterPlayers();
        gl->SortPlayers(gl->players.sortCol, gl->players.sortCol2, gl->players.sortDir);
        gl->players.start = 0;
        BUF_Truncate(&gl->msg, 0);
    }
done:
    gl->Update();
    return 0;
}

#undef IBGL_CLEAN

/* 0x1000be80: the page for IBrowse; it stays valid until the next call */
int IBGlDll::GetPage(char **html, int *len)
{
    if (html == NULL)
        return -1;
    if (len == NULL)
        return -1;
    gl->Update();
    if (gl->BuildPage() < 0)
        return -1;
    *html = gl->page.data;
    *len = strlen(gl->page.data) + 1;
    return 0;
}

/* 0x1000bee0: the events of the http get of the game list */
void ibgl_HttpCallback(XNHTTP *h, int event, const void *data, int len)
{
    IBGl *gl = (IBGl *)h->opt1;

    switch (event) {
    case 2:
        break;
    case 3:
        break;
    case 4:
        break;
    case 5:
        if (gl->SetList(data, len) >= 0)
            gl->BeginPing();
        else {
            sprintf(gl->error, "Error occurred while parsing game list file \"%s\".",
                    gl->listUrl);
            gl->errorCode = -4;
            gl->stateTime = GetTickCount();
            gl->state = -1;
        }
        break;
    case 6:
        break;
    case 7:
        sprintf(gl->error, "XNHTTP_MSG_CANTLOAD (%s)", gl->listUrl);
        gl->errorCode = -3;
        gl->stateTime = GetTickCount();
        gl->state = -1;
        break;
    case 8:
        break;
    }
}

/* 0x1000c000 */
IBGl *ibgl_Create(void)
{
    IBGl *p;
    XNHTTPOPT opts[128];
    IBGl *gl;

    if (g_xnet == NULL)
        return NULL;
    xnet_Idle();
    gl = (IBGl *)xnmem_Allocate(g_xnet->pool, sizeof(IBGl), XNMEM_ZERO, "IBGl");
    p = gl;
    if (gl == NULL)
        return NULL;
    gl->http = NULL;
    BUF_Init(&gl->tmpl, 0x2000, "TEMPLATE1");
    BUF_Init(&gl->tmpl2, 0x2000, "TEMPLATE2");
    BUF_Init(&gl->msg, 0x2000, "MESSAGE");
    BUF_Init(&gl->page, 0x2000, "PAGE");
    gl->listData = NULL;
    gl->listSize = 0;
    gl->gl = NULL;
    gl->ping = NULL;
    gl->pingDone = 0;
    gl->stateTime = GetTickCount();
    gl->state = 0;
    gl->view = 0;
    gl->prevView = 0;
    gl->filter = 0;
    gl->selGame = 0;
    gl->unk6C04 = 0;
    gl->showPingPercent = 1;
    gl->showCancelPing = 1;
    gl->calcPixPing = 1;
    gl->pixPingValue1 = 200;
    gl->pixPingValue2 = 400;
    gl->msgBlocks.Init(gl);
    gl->ini.Init();
    opts[0].type = 1;
    opts[0].value = (int)gl;
    opts[1].type = 2;
    opts[1].value = (int)ibgl_HttpCallback;
    opts[2].type = 0;
    gl->http = xnhttp_Create(opts);
    if (gl->http == NULL) {
        ibgl_Destroy(&p);
        return NULL;
    }
    gl->Reset();
    return gl;
}

/* 0x1000c1a0 */
IBGlDll *IBGlDll_Create(void)
{
    IBGlDll *dll;

    dll = (IBGlDll *)malloc(sizeof(IBGlDll));
    if (dll == NULL)
        return NULL;
    dll->gl = NULL;
    dll->gl = ibgl_Create();
    if (dll->gl != NULL) {
        BUF_Truncate(&dll->gl->tmpl, 0);
        BUF_Write(&dll->gl->tmpl,
                  "<HTML><HEAD><TITLE></TITLE></HEAD><BODY TEXT=\"#FFFFFF\" "
                  "BGCOLOR=\"#000000\" LINK=\"#EA8D35\" VLINK=\"#EA8D35\" "
                  "ALINK=\"#D50B08\"><!--IBDLL:IBGL.DLL --><br></BODY></HTML>", 0xa0);
        if (dll->gl->MakeTemplate() >= 0) {
            dll->gl->ParseTemplate();
            dll->gl->Update();
            if (dll->Command("", 0, NULL, 0) < 0) {
                IBGlDll_Destroy(&dll);
                return NULL;
            }
            return dll;
        }
    }
    ibgl_Destroy(&dll->gl);
    free(dll);
    return NULL;
}
