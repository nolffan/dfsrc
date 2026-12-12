# IBGL.dll: the NovaWorld game list

This document tells what IBGL.dll does. Use it when you restore the
multiplayer game list (for example, with a replacement NovaWorld server).
The source is in `src/IBGL/`. The addresses are in the retail IBGL.dll
(image base 0x10000000).

## 1. Summary

IBGL.dll is a plug-in for the in-game browser (IBrowse.dll). It shows the
list of game servers and the list of players as HTML pages.

1. IBrowse.dll loads a page. The page has a comment
   `<!--IBDLL:IBGL.DLL ... -->`.
2. IBrowse.dll loads IBGL.dll and calls its one export,
   `ibdll_MsgHandler`.
3. IBGL.dll reads its configuration from the comment.
4. IBGL.dll gets the game list file from the URL in `GAMELISTURL`
   (HTTP/1.0, with its own HTTP client).
5. IBGL.dll sends ICMP echo requests ("ping") to each server.
6. IBGL.dll makes the HTML page and gives it to IBrowse.dll.
7. Links in the page use the scheme `ibcmd://curibdll?...`. When the user
   clicks one, IBrowse.dll sends the URL back to IBGL.dll.

## 2. How the binary was built

The Rich header shows two compilers:

| Part | Compiler | Address range |
|------|----------|---------------|
| IBGL code (C and C++) | cl 13.10.3077 (Visual C++ .NET 2003) | 0x10001000 - 0x1000cb10 |
| NovaLogic "xn" network library (C) | cl 12.00.8799 (Visual C++ 6.0 SP4) | 0x1000cb10 - 0x100117b0 |
| WS2_32 import stubs | link 7.10 | 0x100117b0 - 0x100117ce |
| C run-time (libcmt.lib 7.10) | - | 0x100117ce - end |

The xn library is a static library. The project file is
`src/IBGL/xn/xn.dsp`. The DLL project is `src/IBGL/IBGL.dsp`.

## 3. The export: ibdll_MsgHandler

```c
int ibdll_MsgHandler(IBDLLMSG *msg);   /* cdecl, RVA 0x2050 */
```

The function locks a mutex (`xnmutex`), does the message, and releases
the mutex. It returns 0 if the message is correct. It returns -1 if an
error occurs. The first field of the message is the type:

| Type | Fields after the type | What IBGL.dll does |
|------|-----------------------|--------------------|
| 1 | `int *version` | Writes 0x10000 (version 1.0) to `*version`. |
| 2 | `const char *html`, `unsigned len` | Copies the page that has the `<!--IBDLL:` comment. Reads the configuration from it. Starts to get the game list. |
| 3 | `const char *url`, `unsigned len`, `int a`, `int b` | Does one command (an `ibcmd://` URL, see section 6). |
| 4 | `char *html` (out), `int len` (out) | Updates the download and the ping, makes the page, and writes its address and its length (with the NUL) to the message. |

IBrowse.dll sends type 4 again and again. A page can refresh itself with
`<META http-equiv="refresh" CONTENT=1;URL="...">` while the list loads.

`DllMain` (0x100021d0):

- On `DLL_PROCESS_ATTACH`: calls `xnet_Init`, makes the mutex, and makes
  the IBGl object (0x1000c1a0). The object starts with a small default
  page.
- On `DLL_PROCESS_DETACH`: deletes the object, the mutex, and calls
  `xnet_Shutdown`.

## 4. Configuration

### 4.1 The page comment

IBGL.dll finds `<!--IBDLL:` in the page and reads the text up to `-->`.
The text has words and `KEY=VALUE` pairs. Blocks start and stop with
these words:

| Block | Contents |
|-------|----------|
| `config` ... `endconfig` | `KEY=VALUE` settings (see below) |
| `gamelist` ... `endgamelist` | the template of the game list |
| `gameinfo` ... `endgameinfo` | the template of one game |
| `playerlist` ... `endplayerlist` | the template of the player list |
| `gamelistfield` ... `endgamelistfield` | one column of the game list (`field`, `label`, `width`, `align`, `data`) |
| `playerlistfield` ... `endplayerlistfield` | one column of the player list |
| `subst` ... `endsubst` | a text substitution (`value1`, `value2`) |
| `MSGBLOCK` ... `endmsgblock` | a message page |

Some configuration keys:

- `GAMELISTURL`: the URL of the game list file (`http://host/path?query`
  or `file://name`).
- `SETCOL`, `SECONDSORTCOL`: the sort columns.
- `NUMBERING_ENABLED`, `GAMELIST_NUMBERING_ENABLED`.
- `NAVBAR_*_ENABLED`, `NAVBAR_PAGEWINDOW_SIZE`.
- `INFOBAR_ENABLED`, `NAVBAR_ENABLED`, `PAGEBAR_ENABLED`,
  `GAMELIST_ENABLED`, `PAGEBUILT_ENABLED` and the `*_ORDER` keys: which
  parts of the page show, and in which sequence.
- `SHOWPINGPERCENTDONE`, `CALCULATEPIXPING`, `PIXPINGVALUE1`,
  `PIXPINGVALUE2`, `PIXPINGMAKEGREY`: how the ping column shows.
- `LABEL_*`: the text of each label (for example `LABEL_RELOAD`,
  `LABEL_LOADINGSERVERLIST`, `LABEL_CANTLOAD`).

The template text can contain these markers. IBGL.dll replaces them:
`@GAMELIST@`, `@NAVBAR@`, `@PAGEBAR@`, `@INFOBAR@`, `@PAGEBUILT@`,
`@PLAYERLIST@`, `@PLAYERNAME@`. The messages "Found @NumPlayersFound@ out
of @TotalPlayers@ players ..." use the markers of the search.

IBGL.dll puts its head text at `<!-- INSERTHEADHERE -->` (or before
`</HEAD>`) and its body text at `<!-- INSERTBODYHERE -->`.

### 4.2 ibgl.ini

IBGL.dll reads and writes `ibgl.ini` in the current directory. The first
line is `// NovaLogic IBGL.DLL INI File`. The keys are:

| Key | Use |
|-----|-----|
| `VERSION` | The version of the file. |
| `PINGMODE`, `PINGMODEVERSION` | Ping on or off. |
| `GAMELISTMAX`, `GAMELISTMAXVERSION` | The number of games on one page. |
| `PLAYERLISTMAX`, `PLAYERLISTMAXVERSION` | The number of players on one page. |
| `PINGRESENDTIME` | The time (ms) before a ping is sent again. |
| `PINGNUMRESENDSMAX` | The maximum number of times a ping is sent again. |
| `PINGNUMMSBETWEENSENDS` | The time (ms) between two pings. |
| `PINGSLEEPQUANTUM` | The time (ms) that the ping thread sleeps. |

## 5. The game list file

IBGL.dll gets the file with `xnhttp_GetAsset` and keeps a copy in
`cache\%8.8lx.bin`. The file is a sequence of chunks. Each chunk is:

```
u32 tag      four characters, little-endian
u32 size     the size of the chunk (the next chunk starts at the start
             of this chunk's data + size)
u8  data[]
```

The parser (0x10001960, and a second pass at 0x10001d60) knows these
tags:

| Tag | Data |
|-----|------|
| `GLB ` | A name (NUL-terminated string), `u32 version` (must be 0x10000), then 28 bytes (7 x u32) of list information. |
| `FIEL` | `u32 count` (64 or less), then `count` x { string name, u32 type }: the fields (columns) of a game. |
| `DATA` | `u32 nfields` (64 or less), `u32 nrows`, 4 bytes, `nfields` x u32 field index, then `nrows` x { 12 bytes, `nfields` x string }. |
| `PLYR` | 4 bytes, `u32 count`, then `count` x string: player names. |
| `XXXX` | The end of the file. |

The field names that IBGL.dll uses include `ServerName`, `Players`,
`StatFlag`, `NovaWorldFlag`, `PasswordFlag`, `country` and `ping`.
An error in the file shows "Error occurred while parsing game list file".

## 6. Commands

The links in the page are `ibcmd://curibdll?...`. IBGL.dll reads these
parameters:

| URL | What it does |
|-----|--------------|
| `?cmd=top`, `?cmd=next`, `?cmd=prev`, `?cmd=bottom` | Moves through the pages of the list. |
| `?top=N` | Goes to the page that starts at item N. |
| `?cmd=reload` | Gets the game list again. |
| `?cmd=ping`, `?cmd=cancelping` | Starts or stops the ping. |
| `?cmd=donewithmessage` | Closes a message page. |
| `?SELCOL=N` | Sorts on column N (again: the sort is reversed). |
| `ACTION=findplayerbyname`, `PLAYERNAMEPATTERN=...` | Finds players. |
| `ACTION=findgamebyname`, `GAMENAMEPATTERN=...`, `FINDGAMEMODE=...` | Finds games (`PUBLIC`, `PRIVATE`, `NOVAWORLD`). |
| `MODE=GAMELIST`, `GAMEINFO`, `PLAYERLIST`, `CONFIG` | Shows that page. |

## 7. Network

### 7.1 HTTP (xnhttp)

The xn library has a small HTTP/1.0 client. It uses non-blocking TCP
sockets (`xntcp`) and a worker thread (`xnthread`).

- URL forms: `http://host[/path][?query]`, `file://name`, or a name. A
  name with a dot that resolves to an address is a host. Other names are
  local files.
- The request is:

  ```
  GET /path?query HTTP/1.0\r\n
  Host: host\r\n
  Cookie: name=value;\r\n        (one line for each cookie)
  \r\n
  ```

  A POST sends `name=value&name=value` and `\r\n` after the headers.
- The response parser reads `HTTP/`, `Date:`, `Server:`,
  `MIME-Version:`, `Content-Location:`, `Location:`, `Last-Modified:`,
  `Expires:`, `ETag:`, `Link:`, `Accept-Ranges:`, `Cache-Control:`,
  `Transfer-Encoding:`, `Content-Length:`, `Connection:`, `Keep-Alive:`,
  `Content-Type:` and `Set-Cookie:`.
- The port is 80. The host can be a dotted address or a name
  (`gethostbyname`).

A replacement server must send the game list file (section 5) at the URL
that the page gives in `GAMELISTURL`. The page itself comes from the
NovaWorld site (the game reads `startup.htm` from `novaworld.net`, or
the local `lstartup.htm`).

### 7.2 Ping

IBGL.dll does not use UDP to find the ping time. It sends ICMP echo
requests on a raw socket:

- `WSASocketA(AF_INET, SOCK_RAW, IPPROTO_ICMP, NULL, 0, 0)`, then
  `ioctlsocket(FIONBIO)`.
- The packet: type 8, code 0, checksum, id = `GetCurrentProcessId()`,
  sequence number, `GetTickCount()` at offset 8, and the byte `A` in the
  rest.
- A thread sends the packets with `sendto` and reads the replies with
  `recvfrom`. The ping time is `GetTickCount()` minus the time in the
  reply.

Raw sockets need administrator rights on Windows NT and later, and
CAP_NET_RAW on Linux (Wine, Proton). If `WSASocketA` fails, no server
gets a ping time. A modern build can use `IcmpSendEcho` (iphlpapi.dll)
or a UDP query to the game server.

## 8. Notes for a replacement server

1. Serve the page that has `<!--IBDLL:IBGL.DLL ... -->`, with a `config`
   block that sets `GAMELISTURL`.
2. Serve the game list file in the chunk format of section 5.
3. IBGL.dll sends HTTP/1.0 with a `Host:` header and no
   `User-Agent:` header. It accepts a response without
   `Content-Length:`; it reads until the server closes the connection.
