/* mission.c: the mission of the editor: the text file (load and save),
   the terrain of the map, the items and the selection.
   The file starts before 0x437ef0 (in the range of e08) and can go on
   after 0x43de8d. This file holds the functions of 0x437ef0..0x43de8d. */
#include <string.h>
#include "mission.h"

/* 0x43d240 */
void MedClearSelection(MEDMAP *m)
{
    int i;

    m->nsel = 0;
    for (i = 0; i < m->nitems; i++)
        m->items[i].flags &= ~2;
}

/* 0x43d280 */
int MedSelectItem(MEDMAP *m, int item)
{
    int i;

    for (i = 0; i < m->nsel; i++)
        if (m->sel[i] == item)
            return 0;
    if (item < m->nitems) {
        m->sel[m->nsel] = item;
        m->nsel++;
        return 1;
    }
    return 0;
}

/* 0x43d2e0 */
int MedDeselectItem(MEDMAP *m, int item)
{
    int i, j;

    for (i = 0; i < m->nsel; i++) {
        if (m->sel[i] == item) {
            for (j = i; j < m->nsel; j++)
                m->sel[j] = m->sel[j + 1];
            m->nsel--;
            return 1;
        }
    }
    return 0;
}

/* 0x43d350 */
int MedToggleSelect(MEDMAP *m, int item)
{
    int i, j;

    for (i = 0; i < m->nsel; i++) {
        if (m->sel[i] == item) {
            for (j = i; j < m->nsel; j++)
                m->sel[j] = m->sel[j + 1];
            m->nsel--;
            return -1;
        }
    }
    m->sel[m->nsel] = item;
    m->nsel++;
    return 1;
}

void med_425680(int a, int b);          /* 0x425680 (e07) */

/* 0x43d3d0 */
void MedDeleteSelected(MEDMAP *m)
{
    int i, j, k, idx;

    med_425ae0()->dirty[g_849833c] = 1;
    for (i = 0; i < m->nsel; i++) {
        idx = m->sel[i];
        if (m->items[idx].cls == 0x65 && m->items[idx].type_id >= 3) {
            med_425680(med_425ae0()->f_76cb78[g_849833c], m->items[idx].f_108);
            for (j = 0; j < m->nitems; j++) {
                if (m->items[j].cls == 0x65 && m->items[j].type_id >= 3
                    && m->items[j].f_108 >= m->items[idx].f_108)
                    m->items[j].f_108--;
            }
        }
        for (j = idx; j < m->nitems - 1; j++)
            m->items[j] = m->items[j + 1];
        m->nitems--;
        for (k = i + 1; k < m->nsel; k++)
            if (m->sel[k] > idx)
                m->sel[k]--;
    }
    MedClearSelection(m);
}

/* 0x43d560 */
void MedShowAll(MEDMAP *m)
{
    int i;

    med_425ae0()->dirty[g_849833c] = 1;
    for (i = 0; i < m->nitems; i++)
        m->items[i].hidden = 0;
}

/* 0x43d5b0 */
void MedHideSelected(MEDMAP *m)
{
    int i;

    med_425ae0()->dirty[g_849833c] = 1;
    for (i = 0; i < m->nsel; i++)
        m->items[m->sel[i]].hidden = 1;
}

/* 0x43d610 */
void MedHideUnselected(MEDMAP *m)
{
    int i;

    med_425ae0()->dirty[g_849833c] = 1;
    for (i = 0; i < m->nitems; i++)
        m->items[i].hidden = 1;
    for (i = 0; i < m->nsel; i++)
        m->items[m->sel[i]].hidden = 0;
}

int med_423a70(int type);               /* 0x423a70 (e04): the definition of a type id */

/* 0x43d690 */
void MedBuildWaypointLists(MEDMAP *m)
{
    int i, j, k, n, wp, def;

    for (i = 0; i < 0x80; i++)
        m->wplist[i].n = 0;
    def = med_423a70(0x1775);
    if (def == 0)
        return;
    for (i = 0; i < m->nitems; i++) {
        if (m->items[i].def == def) {
            wp = m->items[i].waypoint_id;
            if (wp > 0 && wp <= 0x80) {
                m->wplist[wp].ids[m->wplist[wp].n] = i;
                m->wplist[wp].n++;
            } else {
                m->items[i].waypoint_id = 0;
            }
        }
    }
    for (i = 1; i < 0x80; i++) {
        n = m->wplist[i].n;
        for (j = 0; j < n - 1; j++) {
            for (k = j + 1; k < n; k++) {
                if (m->items[m->wplist[i].ids[j]].wpnumber
                    > m->items[m->wplist[i].ids[k]].wpnumber) {
                    m->wplist[i].ids[j] ^= m->wplist[i].ids[k];
                    m->wplist[i].ids[k] ^= m->wplist[i].ids[j];
                    m->wplist[i].ids[j] ^= m->wplist[i].ids[k];
                }
            }
        }
    }
}

/* 0x43d810 */
void MedCountGroups(MEDMAP *m)
{
    int i;

    for (i = 0; i < 0x40; i++)
        m->groups[i].nitems = 0;
    for (i = 0; i < m->nitems; i++)
        if (m->items[i].group_id)
            m->groups[m->items[i].group_id].nitems++;
}

/* 0x43d870 */
void MedBuildAreas(MEDMAP *m)
{
    int i, def;

    for (i = 0; i < 100; i++)
        m->areas[i].id = 0;
    def = med_423a70(0x177d);
    if (def == 0)
        return;
    for (i = 0; i < m->nitems; i++) {
        if (m->items[i].def == def && m->items[i].wpnumber > 0
            && m->items[i].wpnumber < 100) {
            if (m->areas[m->items[i].wpnumber].id == 0) {
                m->areas[m->items[i].wpnumber].id = m->items[i].wpnumber;
                m->areas[m->items[i].wpnumber].x0 = m->items[i].pos[0];
                m->areas[m->items[i].wpnumber].x1 = m->items[i].pos[0];
                m->areas[m->items[i].wpnumber].y0 = m->items[i].pos[1];
                m->areas[m->items[i].wpnumber].y1 = m->items[i].pos[1];
                m->areas[m->items[i].wpnumber].z0 = m->items[i].pos[2];
                m->areas[m->items[i].wpnumber].z1 = m->items[i].pos[2];
                m->areas[m->items[i].wpnumber].first = i;
            } else {
                if (m->items[i].pos[0] < m->areas[m->items[i].wpnumber].x0) {
                    m->areas[m->items[i].wpnumber].x0 = m->items[i].pos[0];
                    m->areas[m->items[i].wpnumber].first = i;
                }
                if (m->items[i].pos[0] > m->areas[m->items[i].wpnumber].x1)
                    m->areas[m->items[i].wpnumber].x1 = m->items[i].pos[0];
                if (m->items[i].pos[1] < m->areas[m->items[i].wpnumber].y0)
                    m->areas[m->items[i].wpnumber].y0 = m->items[i].pos[1];
                if (m->items[i].pos[1] > m->areas[m->items[i].wpnumber].y1)
                    m->areas[m->items[i].wpnumber].y1 = m->items[i].pos[1];
                if (m->items[i].pos[2] < m->areas[m->items[i].wpnumber].z0)
                    m->areas[m->items[i].wpnumber].z0 = m->items[i].pos[2];
                if (m->items[i].pos[2] > m->areas[m->items[i].wpnumber].z1)
                    m->areas[m->items[i].wpnumber].z1 = m->items[i].pos[2];
            }
        }
    }
}
