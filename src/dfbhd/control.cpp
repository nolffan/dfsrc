// control.cpp -- the control of the vehicles and of the fixed guns: a
// soldier takes the controls, a seat or a gun of a vehicle and leaves it;
// the messages of the client and of the server about it ("UseGun",
// "control", "sit").
// Reconstructed for dfsrc from dfbhd.exe (0x42fef0..0x4318c0; the start of
// the object is not proven, the first functions are the callbacks of the
// command map). The name of the file is ours.

#include "dfint.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "object.h"
#include "vehicle.h"
#include "cmap.h"
#include "game.h"
#include "player.h"
#include "world.h"

// The message of a control (6 bytes): the soldier, the vehicle, the seat
// and the kind (0: the controls, 1: a seat, 2: a gun).
struct CTRLMSG {
    unsigned short obj;                         // +0x00
    unsigned short veh;                         // +0x02
    unsigned char seat;                         // +0x04
    unsigned char kind;                         // +0x05
};

// An array of pointers that grows.
class CPtrArray {
public:
    int grow;                                   // +0x00
    int max;                                    // +0x04
    void **data;                                // +0x08
    int count;                                  // +0x0c

    CPtrArray();                                // 0x431640
    ~CPtrArray();                               // 0x4316c0
    void Init(int g);                           // 0x431680
    int SetSize(int n);                         // 0x4316d0
    void **Add(void *p);                        // 0x4317e0
    int Get(int i, void **out);                 // 0x431850

    void Clear() { memset(this, 0, sizeof(*this)); }
    void **Find(void *p)
    {
        void **q = data;
        int i;

        for (i = count; i > 0; i--, q++) {
            if (*q == p)
                return q;
        }
        return 0;
    }
};

extern "C" {
extern "C++" void SetTeamOrder(OBJECT *obj, int order);                  // 0x406530
void SendMark(int index, int on);                            // 0x423f30
// 0x426220 takes no arguments: the call of CmapSetWay pushes six that it
// does not read (the link folded it with ClientSendDone?).
void ClientSendDone(int a, int b, int c, int d, int e, int f); // 0x426220
void SetTarget(OBJECT *obj);                             // 0x4890c0
int BuildText(char *buf, int size, char *s);                 // 0x4234a0
int BuildObjName(char *buf, int size, short v, OBJECT *obj); // 0x4234f0
void CmapShowWaypoint(VIEWPORT *view, OBJECT *way);          // 0x42aca0
char *MenuText(char *section, char *key);                    // 0x4b4e50
void AskText(char *title, int a, void (*fn)(char *text), int max); // 0x4622b0
void NetSend(int type, int a, int to, void *data, int len);  // 0x4238a0
extern "C++" int AttachObject(OBJECT *obj, OBJECT *veh, char seat); // 0x45c070 (explode.cpp)
extern "C++" int DetachObject(OBJECT *obj, OBJECT *veh);                 // 0x45c0d0
int TakeSeat(OBJECT *obj, OBJECT *veh, unsigned char seat);  // 0x47c8c0 (bms.cpp)
int DropCarried(OBJECT *obj, OBJECT *veh);                 // 0x47ca40
void ServerSend(int type, int a, int b, void *buf, int len); // 0x49fcd0
int EwepEnter(OBJECT *obj, OBJECT *veh, unsigned char seat, int a); // 0x4d43f0
int EwepLeave(OBJECT *obj, OBJECT *veh);                 // 0x4d4480
}

extern VIEWPORT g_Viewport;                                  // 0x9f72c0
extern char g_PlanNamesA[][0x20];                            // 0x624c8c
extern char g_PlanNamesB[][0x20];                            // 0x624d2c
extern int g_PlanA;                                          // 0x7ecae0
extern int g_PlanB;                                          // 0x7ecae4

struct MSGBUF {
    char data[0x400];
    int len;                                    // +0x400
};

extern MSGBUF g_Msg;                                         // 0x71e0b8
extern SCROLLBAR *g_CurScroll;                               // 0x7c73e0
extern OBJECT *g_CmapSel;                                    // 0x7cfd08, the selected waypoint
extern int g_Scroll1, g_Scroll2, g_Scroll3, g_Scroll4, g_Scroll5; // 0x7cfec4..0x7cfed4
extern int g_CmapDone;                                       // 0x7cfed8
extern CMAPLINE g_VonLines[];                                // 0x7d06e0 (cmap.cpp)

// The globals of this file (.bss 0x7e3fa8..0x7ecbf0: after those of
// briefing.cpp, before those of netmsg.cpp). Most of them are the command
// map's (cmap.cpp, neticon.cpp).
// The gap 0x7e4628..0x7e74a8 after g_PlayerLines is not known.
CMAPLINE g_PlayerLines[32];                                  // 0x7e3fa8 (cmap.cpp)
int g_Way1;                                                  // 0x7e74a8
int g_Way2;                                                  // 0x7e74ac
int g_Way3;                                                  // 0x7e74b0
int g_Way4;                                                  // 0x7e74b4
int g_Way5;                                                  // 0x7e74b8
int g_Way6;                                                  // 0x7e74bc
// 0x7ecac8..0x7ecadc: the waypoint settings of the player before a change
// (cmap.cpp's GetWaySettings); between this file's .bss and netmsg.cpp's,
// put here by the address.
int g_OldWay1;                                               // 0x7ecac8
int g_OldWay2;                                               // 0x7ecacc
int g_OldWay3;                                               // 0x7ecad0
int g_OldWay4;                                               // 0x7ecad4
int g_OldWay5;                                               // 0x7ecad8
int g_NumScrollBars;                                         // 0x7e74c0 (cmap.h)
char g_VehicleText[0x100];                                   // 0x7e74c4 (cmap.cpp)
char g_ItemText[0x104];                                      // 0x7e75c4 (cmap.cpp)
BUTTON g_Buttons[CMAP_BUTTONS];                              // 0x7e76c8 (cmap.h)
int g_OldWay6;                                               // 0x7ecadc (cmap.cpp)
int g_PlanA;                                                 // 0x7ecae0
int g_PlanB;                                                 // 0x7ecae4
int g_NumPlayerLines;                                        // 0x7ecae8 (cmap.cpp)
char g_SideText[0x104];                                      // 0x7ecaec (cmap.cpp; the size is not known: to 0x7ecbf0)

extern int g_SendFlags;                                         // 0x9e4798
extern int g_Unknown9d84a8;                                  // 0x9d84a8
struct SVRPLAYER;
extern SVRPLAYER *g_SendPlayer;                              // 0x9e479c (server.cpp)
#define g_SendTo (*(int *)&g_SendPlayer)
extern OBJECT *g_ObjectsB;                                   // 0x715904
extern int g_NumObjectsB;                                    // 0x70dddc
// The next object of g_ObjectsB to tell (0x7c7238; retail knows that it is
// aligned to 4 bytes).
union NEXTLINK {
    unsigned short i;
    int align;
};

#include "blk_client.h"
extern int g_IsHost;                                         // 0x9f2190

extern OBJECT *g_Objects;                                    // 0x715900
#define OBJINDEX(o) (((unsigned int)(o) - (unsigned int)g_Objects) / sizeof(OBJECT))
#define OBJAT(i) (&g_Objects[i])
#ifdef DFSRC_MODERN
// The ids of the control messages come from the network: an object of the
// three lists (256 + 1200 + 1200), or the message is ignored (RETAIL_BUGS.md).
#define OBJCOUNT (256 + 1200 + 1200)
#define CTRLBAD(m) ((m)->obj >= OBJCOUNT || (m)->veh >= OBJCOUNT)
#endif
#define OBJ_CHAR(o, off) (*((char *)(o) + (off)))
#define OBJ_BYTEPTR(o, off) (*(char **)((char *)(o) + (off)))

extern "C" {

// 0x42fef0: the plan of the team (two parts: the button's line has the
// part in its bit 4); the text goes to the server.
void CmapSetPlanPart(int up)
{
    char text[0x100];
    int v;

    if (!up) {
        v = g_CurButton->bar;
        if (v & 0x10)
            g_PlanB = v & 0xf;
        else
            g_PlanA = v & 0xf;
        if (!g_PlanA) {
            if (!g_PlanB)
                strcpy(text, MenuText("Cmap", "CMAP_PLANNONE"));
            else
                sprintf(text, "%s", g_PlanNamesB[g_PlanB]);
        } else if (!g_PlanB)
            sprintf(text, "%s", g_PlanNamesA[g_PlanA]);
        else
            sprintf(text, "%s, %s", g_PlanNamesA[g_PlanA], g_PlanNamesB[g_PlanB]);
        g_Msg.len = BuildText(g_Msg.data, 0x400, text);
        NetSend(0x15, 1, -1, g_Msg.data, g_Msg.len);
    }
}

// 0x430020: the plan of a team mate (the button of the order 0..3).
void CmapSetPlan(int up)
{
    if (!up) {
        if (g_CurButton->bar == 0)
            SetTeamOrder(g_CmapSel, 0);
        if (g_CurButton->bar == 1)
            SetTeamOrder(g_CmapSel, 1);
        if (g_CurButton->bar == 2)
            SetTeamOrder(g_CmapSel, 2);
        if (g_CurButton->bar == 3)
            SetTeamOrder(g_CmapSel, 3);
    }
}

// 0x4300a0: unmutes a player.
void CmapUnmute(int up)
{
    OBJECT *o;

    if (!up) {
        o = g_VonLines[g_CurButton->bar].obj;
        if (o->flags & 1)
            SendMark(OBJ_CHAR(o, 0x124), 2);
    }
}

// 0x4300e0
void CmapSelect(void)
{
    SetTarget(g_CmapSel);
}

// 0x4300f0
void CmapSetDone(void)
{
    g_CmapDone = 1;
}

// 0x430100: sends the selected waypoint to the server and closes its
// page.
void CmapSendWaypoint(void)
{
    OBJECT *sel;
    int i;

    g_Msg.len = BuildObjName(g_Msg.data, 0x400, -1, g_CmapSel);
    NetSend(0x17, 1, -1, g_Msg.data, g_Msg.len);
    g_CmapDone = 0;
    for (i = 0; i < g_NumScrollBars; i++) {
        FreeButton(g_ScrollBars[i].buttons[0]);
        FreeButton(g_ScrollBars[i].buttons[1]);
        FreeButton(g_ScrollBars[i].buttons[2]);
        FreeButton(g_ScrollBars[i].buttons[3]);
        FreeButton(g_ScrollBars[i].buttons[4]);
    }
    sel = g_CmapSel;
    g_NumScrollBars = 0;
    RemoveButtons(2);
    RemoveButtons(3);
    CmapShowWaypoint(&g_Viewport, sel);
}

void CmapRename(char *name);

// Tests that the selected object is a waypoint.
#define SELWAYPOINT() (g_CmapSel && g_CmapSel->def && g_CmapSel->def->kind == 0x17c9)

// 0x430270: deletes the selected waypoint.
void CmapDelete(int up)
{
    if (!up && SELWAYPOINT()) {
        memset(g_CmapSel, 0, sizeof(OBJECT));
        g_CmapSel = 0;
        RemoveButtons(2);
        RemoveButtons(3);
        CmapShowWaypoint(&g_Viewport, 0);
    }
}

// 0x430320: makes the player the owner of the selected waypoint.
void CmapSetOwner(void)
{
    OBJECT *sel;

    if (SELWAYPOINT()) {
        g_CmapSel->unknown134 = (DFINT)g_PlayerState.player;
        sel = g_CmapSel;
        RemoveButtons(2);
        RemoveButtons(3);
        CmapShowWaypoint(&g_Viewport, sel);
    }
}

// 0x4303c0: asks for the new name of the selected waypoint.
void CmapAskRename(int up)
{
    if (!up && SELWAYPOINT())
        AskText(MenuText("Cmap", "CMAP_WPNAME"), 0, CmapRename, 0x10);
}

// 0x430410: mutes a player.
void CmapMute(int up)
{
    OBJECT *o;

    if (!up) {
        o = g_VonLines[g_CurButton->bar].obj;
        if (o->flags & 1)
            SendMark(OBJ_CHAR(o, 0x124), 1);
    }
}

// 0x430450: sets the waypoint.
void CmapSetWay(int up)
{
    if (!up)
        ClientSendDone(g_Way3, g_Way1, g_Way2, g_Way5, g_Way6, g_Way4);
}

// 0x430490: the positions of the scroll bars.
void CmapScroll1(void)
{
    g_Scroll1 = g_CurScroll->pos;
}

// 0x4304a0
void CmapScroll2(void)
{
    g_Scroll2 = g_CurScroll->pos;
}

// 0x4304b0
void CmapScroll3(void)
{
    g_Scroll3 = g_CurScroll->pos;
}

// 0x4304c0
void CmapScroll4(void)
{
    g_Scroll4 = g_CurScroll->pos;
}

// 0x4304d0
void CmapScroll5(void)
{
    g_Scroll5 = g_CurScroll->pos;
}

// 0x4304e0: renames the selected waypoint.
void CmapRename(char *name)
{
    if (name && *name && g_CmapSel && g_CmapSel->def && g_CmapSel->def->kind == 0x17c9)
        strcpy((char *)g_CmapSel + 0xc8, name);
}

void SendControl(OBJECT *obj, OBJECT *veh, int kind);
OBJECT *CarriedObject(OBJECT *obj);                          // 0x47c8b0
extern "C++" int AboveGround(OBJECT *obj);                                // 0x44b900
int FindControl(OBJECT *obj, OBJECT **veh, int *kind, char *seat, int *dist); // 0x430630
void UseControl(OBJECT *obj, OBJECT *veh, int gun, int seat); // 0x430950
void MsgAskControl(int from, void *data);                    // 0x4310e0
void *FindPlayer(OBJECT *obj);                               // 0x4b1650
int BuildShort(char *buf, int size, int what);             // 0x423170

// 0x430540: a soldier uses what is near him: the gun or the seat that he
// is attached to, the vehicle that he carries, or the nearest control.
void UseVehicle(OBJECT *obj)
{
    OBJECT *carried;
    int gun;
    OBJECT *veh;
    int dist;
    int seat;
    int kind;

    if (OBJ_FIELD(obj, int *, 0xdc)) {
        kind = OBJ_FIELD(obj, int *, 0xdc)[0x2c / 4];
        if (kind != 5 && kind != 1 && kind != 0)
            return;
    }
    if (obj->attached) {
        if (g_Unknown9d84a8)
            return;
        if (!obj->attached->def)
            return;
        if (obj->attached->def->flags & 0x20)
            SendControl(obj, obj->attached, 2);
        else
            SendControl(obj, obj->attached, 1);
        return;
    }
    carried = CarriedObject(obj);
    if (carried) {
        if (!AboveGround(carried) && !g_Unknown9d84a8)
            SendControl(obj, carried, 0);
        return;
    }
    if (FindControl(obj, &veh, &gun, (char *)&seat, &dist))
        UseControl(obj, veh, gun, seat);
}

extern "C" int Visible(OBJECT *a, OBJECT *b, VECTOR *p, VECTOR *q, int h); // 0x4c3e30 (scan.cpp)

// 0x430630: the nearest point of a vehicle in 5 m of obj that obj can see
// ("sit": a seat, "control": the controls, "UseGun": a gun): the vehicle,
// the kind, the seat (the number of the point from 1) and the distance.
int FindControl(OBJECT *obj, OBJECT **veh, int *kind, char *seat, int *dist)
{
    OBJECT **list;
    int n;
    char s;
    OBJECT *best;
    int bestdist;
    OBJECT *o;
    OBJECT *c;
    MODEL *model;
    USERPOINT *pt;
    int i;
    int k;
    int d;
    int bestkind;
    MATRIX m;
    VECTOR v;

    list = (OBJECT **)OBJ_FIELD(obj, int, 0x21c);
    n = OBJ_FIELD(obj, int, 0x220);
    s = 0;
    best = 0;
    if (!n)
        return 0;
    bestdist = 0x80000;
    for (i = 0; i < n; i++) {
        o = list[i];
        if (!o->def || o->unknown134 || !o->model || !o->model->numpoints)
            continue;
        if (o->flags & 4)
            continue;
        UpdateObjMatrix(o);
        model = o->model;
        pt = model->points;
        for (int j = 0; j < model->numpoints; j++, pt++) {
            k = 0xff;
            if (!_stricmp(pt->name, "sit"))
                k = 0;
            if (!_stricmp(pt->name, "control"))
                k = 1;
            if (!_stricmp(pt->name, "UseGun"))
                k = 2;
            if (k >= 0 && k <= 2) {
                PartPointMatrix(&m, OBJMATRIX(o), o, (PARTPOINT *)pt, (GMODELINST *)model);
                v.x = m.m[3] - obj->pos.x;
                v.y = m.m[7] - obj->pos.y;
                v.z = m.m[11] - obj->pos.z;
                d = VecLength(v.x, v.y, v.z);
            }
            if (k != 0xff && d <= 0x50000) {
                v.x = m.m[3];
                v.y = m.m[7];
                v.z = m.m[11];
                c = o->carrier;
                if (!c)
                    c = obj;
                v.z += 0x3000;
                if (Visible(o, c, &obj->pos, &v, 0)) {
                    v.z -= 0x3000;
                    if (!best) {
                        best = o;
                        s = (char)(pt - model->points) + 1;
                        bestdist = d;
                        bestkind = k;
                    } else if (d < bestdist) {
                        best = o;
                        s = (char)(pt - model->points) + 1;
                        bestdist = d;
                        bestkind = k;
                    }
                }
            }
        }
    }
    *veh = best;
    *seat = s;
    *dist = bestdist;
    *kind = bestkind;
    return best != 0;
}

// The answer of the server to a request for a control (the body of
// MsgAskControl; UseControl has it three times).
__forceinline void AnswerControl(int from, void *data)
{
    OBJECT *obj, *veh;
    int ok;
    CTRLMSG *m;

    m = (CTRLMSG *)data;
#ifdef DFSRC_MODERN
    if (CTRLBAD(m))
        return;
#endif
    obj = OBJAT(m->obj);
    veh = OBJAT(m->veh);
    switch (m->kind) {
    case 2:
        ok = EwepEnter(obj, veh, m->seat, 0);
        break;
    case 1:
        ok = AttachObject(obj, veh, m->seat);
        break;
    case 0:
        ok = TakeSeat(obj, veh, m->seat);
        break;
    default:
        goto refuse;
    }
    if (ok) {
        g_SendFlags = 0xc;
        ServerSend(0x47, 1, -1, data, sizeof(*m));
    } else {
refuse:
        obj = OBJAT(m->obj);
        veh = OBJAT(m->veh);
        if (g_PlayerState.player == obj)
            OBJ_BYTEPTR(obj, 0xdc)[0x59] = 0x40;
        EwepLeave(obj, veh);
        g_SendFlags = 4;
        // retail bug: the answer is the address of the pointer, not the message
#ifdef DFSRC_MODERN
        ServerSend(0x48, 1, -1, m, sizeof(*m));
#else
        ServerSend(0x48, 1, -1, &m, sizeof(*m));
#endif
    }
}

#pragma auto_inline(off)

// 0x430950: a soldier takes a control of a vehicle (0: the controls, 1: a
// seat, 2: a gun).
// near (1159 / 1155 bytes, 403 instructions each): retail has the body of
// MsgAskControl in each case and one message local for the three cases
// (the equal blocks of the cases are merged). Two differences are left.
// 1: the pointer to the message (its address is sent, the retail bug of
// MsgAskControl) is in the slot of seat (0x14(%ebp)) in retail and in the
// slot of obj (0x8(%ebp)) in ours. With m.seat = seat as the first
// statement the slot is retail's, but the load of seat is then too early.
// 2: retail keeps the NetSend(0x26) block of case 1 and jumps to it from
// case 2; ours keeps that of case 2. Tried: the orders of the three field
// statements, an inline function that fills the message, seat or m.seat
// in TakeSeat, &data in place of &m, no `from` parameter.
void UseControl(OBJECT *obj, OBJECT *veh, int kind, int seat)
{
    CTRLMSG m;

    switch (kind) {
    case 2:
        if (obj == g_PlayerState.player && (g_PlayerState.flag20 || g_PlayerState.flag40)) {
            g_Msg.len = BuildShort(g_Msg.data, 0x400, 0xad);
            NetSend(0x1d, 1, -1, g_Msg.data, g_Msg.len);
        }
        m.obj = OBJINDEX(obj);
        m.veh = OBJINDEX(veh);
        m.seat = seat;
        m.kind = 2;
        if (g_IsHost) {
            FindPlayer(obj);
            AnswerControl(0, &m);
        } else {
            NetSend(0x26, 1, -1, &m, sizeof(m));
        }
        break;
    case 1:
        m.obj = OBJINDEX(obj);
        m.veh = OBJINDEX(veh);
        m.seat = seat;
        m.kind = 1;
        if (g_IsHost) {
            FindPlayer(obj);
            AnswerControl(0, &m);
        } else {
            NetSend(0x26, 1, -1, &m, sizeof(m));
        }
        break;
    case 0:
        m.obj = OBJINDEX(obj);
        m.veh = OBJINDEX(veh);
        m.seat = seat;
        m.kind = 0;
        if (g_IsHost) {
            FindPlayer(obj);
            AnswerControl(0, &m);
        } else {
            NetSend(0x26, 1, -1, &m, sizeof(m));
            if (g_IsHost)
                TakeSeat(obj, veh, m.seat);
        }
        break;
    }
}

#pragma auto_inline(on)

// 0x430de0: the player asks the server for a control of a vehicle.
void SendControl(OBJECT *obj, OBJECT *veh, int kind)
{
    CTRLMSG m;

    if (veh && obj == g_PlayerState.player) {
        switch (kind) {
        case 2:
            m.obj = OBJINDEX(obj);
            m.veh = OBJINDEX(veh);
            m.kind = 2;
            NetSend(0x27, 1, -1, &m, sizeof(m));
            break;
        case 1:
            m.obj = OBJINDEX(obj);
            m.veh = OBJINDEX(veh);
            m.kind = 1;
            NetSend(0x27, 1, -1, &m, sizeof(m));
            break;
        case 0:
            m.obj = OBJINDEX(obj);
            m.veh = OBJINDEX(veh);
            m.kind = 0;
            NetSend(0x27, 1, -1, &m, sizeof(m));
            break;
        }
    }
}

// 0x430ee0: a soldier leaves a control; the server tells the clients.
void LeaveControl(OBJECT *obj, OBJECT *veh, int kind)
{
    CTRLMSG m;

    switch (kind) {
    case 2:
        m.obj = OBJINDEX(obj);
        m.veh = OBJINDEX(veh);
        m.kind = 2;
        if (g_PlayerState.player == obj)
            OBJ_BYTEPTR(obj, 0xdc)[0x59] = 0x40;
        EwepLeave(obj, veh);
        if (g_IsHost) {
            g_SendFlags = 0xc;
            ServerSend(0x48, 1, -1, &m, sizeof(m));
        }
        break;
    case 1:
        m.obj = OBJINDEX(obj);
        m.veh = OBJINDEX(veh);
        m.kind = 1;
        DetachObject(obj, veh);
        if (g_IsHost) {
            g_SendFlags = 0xc;
            ServerSend(0x48, 1, -1, &m, sizeof(m));
        }
        break;
    case 0:
        m.obj = OBJINDEX(obj);
        m.veh = OBJINDEX(veh);
        m.kind = 0;
        DropCarried(obj, veh);
        if (g_IsHost) {
            g_SendFlags = 0xc;
            ServerSend(0x48, 1, -1, &m, sizeof(m));
        }
        break;
    }
}

// 0x431040: the message of the server: a soldier takes a control.
void MsgTakeControl(int from, CTRLMSG *m)
{
    OBJECT *obj, *veh;

#ifdef DFSRC_MODERN
    if (CTRLBAD(m))
        return;
#endif
    obj = OBJAT(m->obj);
    veh = OBJAT(m->veh);
    switch (m->kind) {
    case 2:
        if (g_PlayerState.player == obj)
            OBJ_BYTEPTR(obj, 0xdc)[0x59] = 0x40;
        EwepEnter(obj, veh, m->seat, 1);
        break;
    case 1:
        AttachObject(obj, veh, m->seat);
        break;
    case 0:
        TakeSeat(obj, veh, m->seat);
        break;
    }
}

// 0x4310e0: the message of a client: a soldier asks for a control. The
// server answers with the control or with its end.
void MsgAskControl(int from, void *data)
{
    AnswerControl(from, data);
}

// 0x4311f0: the message of the server: a soldier leaves a control.
void MsgLeaveControl(int from, CTRLMSG *m)
{
    OBJECT *obj, *veh;

#ifdef DFSRC_MODERN
    if (CTRLBAD(m))
        return;
#endif
    obj = OBJAT(m->obj);
    veh = OBJAT(m->veh);
    switch (m->kind) {
    case 2:
        if (g_PlayerState.player == obj)
            OBJ_BYTEPTR(obj, 0xdc)[0x59] = 0x40;
        EwepLeave(obj, veh);
        break;
    case 1:
        DetachObject(obj, veh);
        break;
    case 0:
        DropCarried(obj, veh);
        break;
    }
}

// 0x431280: the message of a client: a soldier leaves a control.
void MsgAskLeave(int from, CTRLMSG *m)
{
    OBJECT *obj, *veh;
    int ok;

#ifdef DFSRC_MODERN
    if (CTRLBAD(m))
        return;
#endif
    obj = OBJAT(m->obj);
    veh = OBJAT(m->veh);
    switch (m->kind) {
    case 2:
        ok = EwepLeave(obj, veh);
        break;
    case 1:
        ok = DetachObject(obj, veh);
        break;
    case 0:
        ok = DropCarried(obj, veh);
        break;
    default:
        return;
    }
    if (ok) {
        g_SendFlags = 0xc;
        ServerSend(0x48, 1, -1, m, sizeof(*m));
    }
}

// The message of the links of an object: the object, the object that it
// is attached to (+0x130), the object that carries it (+0x13c) and the
// object at +0x134 (the indexes + 1; 0: none).
struct LINKMSG {
    unsigned short obj;                         // +0x00
    unsigned short attach;                      // +0x02
    unsigned short carrier;                     // +0x04
    unsigned short link;                        // +0x06
};

// 0x431310: the message of the server: the links of an object. The client
// asks for the objects that it does not know, and for the next linked
// object of g_ObjectsB.
// near: retail keeps 0xffff in %ebx for the three masks of g_NextLink.i
// and for its last store; ours uses immediates and keeps 0x60 in %bl in
// the loop. All other instructions are retail's. The identifier is the
// upper half of a 4-byte union: this gives the 16-bit stores in the upper
// half of the slot of m. The loop start calculates p before i.
// Tried for the 0xffff register: unsigned short, a short pair (a new
// slot), explicit masks of an int, a 16-bit bit-field (worse), the last
// store written in the two branches.
void MsgObjLinks(int from, LINKMSG *m)
{
    OBJECT *obj, *carrier, *attach, *link, *p;
    union { int all; struct { short lo; short hi; } w; } u;
    int i;

#ifdef DFSRC_MODERN
    if (m->obj >= OBJCOUNT || m->carrier > OBJCOUNT || m->attach > OBJCOUNT
        || m->link > OBJCOUNT)
        return;
#endif
    obj = OBJAT(m->obj);
    carrier = m->carrier ? OBJAT(m->carrier - 1) : 0;
    attach = m->attach ? OBJAT(m->attach - 1) : 0;
    link = m->link ? OBJAT(m->link - 1) : 0;
    if (obj->unknown134 && (OBJECT *)obj->unknown134 != link) {
        u.w.hi = OBJINDEX(obj->unknown134);
        NetSend(0x2a, 1, -1, &u.w.hi, 2);
    }
    if (obj->attached && obj->attached != attach) {
        u.w.hi = OBJINDEX(obj->attached);
        NetSend(0x2a, 1, -1, &u.w.hi, 2);
    }
    obj->attached = attach;
    obj->unknown134 = (DFINT)link;
    obj->carrier = carrier;
    if (attach && (OBJECT *)attach->unknown134 != obj) {
        u.w.hi = OBJINDEX(attach);
        NetSend(0x2a, 1, -1, &u.w.hi, 2);
    }
    if (obj->unknown134 && ((OBJECT *)obj->unknown134)->attached != obj) {
        u.w.hi = OBJINDEX(obj->unknown134);
        NetSend(0x2a, 1, -1, &u.w.hi, 2);
    }
    if (g_NextLink.i < g_NumObjectsB) {
        g_NextLink.i++;
        for (p = &g_ObjectsB[g_NextLink.i], i = g_NextLink.i; i <= g_NumObjectsB; i++, p++) {
            if (p->def && (p->def->flags & 0x60)) {
                u.w.hi = OBJINDEX(p);
                NetSend(0x2a, 1, -1, &u.w.hi, 2);
                if (p->unknown134) {
                    u.w.hi = OBJINDEX(p->unknown134);
                    NetSend(0x2a, 1, -1, &u.w.hi, 2);
                }
                g_NextLink.i = i;
                break;
            }
        }
        if (g_NextLink.i == i)
            return;
    }
    g_NextLink.i = 0xffff;
}

// 0x431580: the server tells a client the links of an object.
void SendObjLinks(int to, unsigned short *id)
{
    LINKMSG m;
    OBJECT *obj;

    memset(&m, 0, sizeof(m));
#ifdef DFSRC_MODERN
    if (*id >= OBJCOUNT)    // the id comes from a client
        return;
#endif
    obj = OBJAT(*id);
    m.obj = *id;
    if (obj->attached)
        m.attach = OBJINDEX(obj->attached) + 1;
    if (obj->unknown134)
        m.link = OBJINDEX(obj->unknown134) + 1;
    if (obj->carrier)
        m.carrier = OBJINDEX(obj->carrier) + 1;
    g_SendFlags = 1;
    g_SendTo = to;
    ServerSend(0x52, 1, -1, &m, sizeof(m));
}

}

// 0x431640
CPtrArray::CPtrArray()
{
    Clear();
    Init(0x40);
}

// 0x431680: empties the array and sets the step of its growth.
void CPtrArray::Init(int g)
{
    SetSize(0);
    if (g < 1)
        g = 1;
    Clear();
    grow = g;
    max = 0;
    data = 0;
    count = 0;
}

// 0x4316c0
CPtrArray::~CPtrArray()
{
    SetSize(0);
}

// 0x4316d0: changes the room of the array to n pointers.
int CPtrArray::SetSize(int n)
{
    void **p;

    if (n < 0)
        return -1;
    if (max != n) {
        if (n == 0) {
            if (data)
                free(data);
            data = 0;
            count = 0;
            max = 0;
            return 0;
        }
        p = (void **)malloc(n * sizeof(void *));
        if (!p)
            return -1;
        if (data) {
            if (n <= max) {
                if (n > 0)
                    memcpy(p, data, n * sizeof(void *));
            } else {
                memcpy(p, data, max * sizeof(void *));
                memset(p + max, 0, (n - max) * sizeof(void *));
            }
            free(data);
        } else
            memset(p, 0, n * sizeof(void *));
        data = p;
        max = n;
        if (count > n)
            count = n;
    }
    return 0;
}

// 0x4317e0: adds a pointer (once). Returns its place.
void **CPtrArray::Add(void *x)
{
    void **q;

    if ((q = Find(x)) != 0)
        return q;
    if (count == max && SetSize(max + grow) < 0)
        return 0;
    if (!data)
        return 0;
    q = &data[count++];
    *q = x;
    return q;
}

// 0x431850
int CPtrArray::Get(int i, void **out)
{
    void **q;

    if (out)
        *out = 0;
    if (!count)
        return -2;
    if (i < 0)
        return -2;
    if (i >= count)
        return -2;
    q = &data[i];
    if (!q)
        return -2;
    if (out)
        *out = *q;
    return 0;
}
