// links.cpp -- a class of two lists that grow: entries of three ints
// (found by their first two) and entries of five ints.
// Reconstructed for dfsrc from dfbhd.exe (0x4c54c0..0x4c5e90). The name
// of the file is ours; its boundary with scan.cpp is not proven.

#include <stdlib.h>
#include <string.h>
#include "game.h"

// 0x4c54c0: the constructor.
CLINKS::CLINKS()
{
    memset(this, 0, sizeof(*this));
    Reset();
}

// 0x4c5520: frees the two lists.
void CLINKS::Free(void)
{
    Resize(0);
    Resize2(0);
}

// 0x4c5540: the destructor.
CLINKS::~CLINKS()
{
    Reset();
}

// 0x4c5590: gives the first list room for n entries; -1 when there is no
// memory.
int CLINKS::Resize(int n)
{
    LINK *p;
    LINK *old;

    if (n < 0)
        return -1;
    if (max == n)
        return 0;
    if (!n) {
        if (links)
            free(links);
        links = 0;
        max = 0;
        return 0;
    }
    p = (LINK *)malloc(n * sizeof(LINK));
    if (!p)
        return -1;
    old = links;
    if (old) {
        if (n <= max) {
            if (n > 0)
                memcpy(p, old, n * sizeof(LINK));
        } else {
            memcpy(p, old, max * sizeof(LINK));
            memset(p + max, 0, (n - max) * sizeof(LINK));
        }
        free(links);
    } else
        memset(p, 0, n * sizeof(LINK));
    links = p;
    max = n;
    if (count > n)
        count = n;
    return 0;
}

// 0x4c56d0: the entry of a and b (a new one with the value c).
LINK *CLINKS::Add(int a, int b, int c)
{
    LINK *link;

    link = Find(a, b);
    if (link)
        return link;
    if (count == max && Resize(max + grow) < 0)
        return 0;
    link = &links[count++];
    memset(link, 0, sizeof(LINK));
    link->a = a;
    link->b = b;
    link->value = c;
    return link;
}

// 0x4c5750: gives the second list room for n entries; -1 when there is
// no memory.
int CLINKS::Resize2(int n)
{
    LINK2 *p;
    LINK2 *old;

    if (n < 0)
        return -1;
    if (max2 == n)
        return 0;
    if (!n) {
        if (links2)
            free(links2);
        links2 = 0;
        max2 = 0;
        return 0;
    }
    p = (LINK2 *)malloc(n * sizeof(LINK2));
    if (!p)
        return -1;
    old = links2;
    if (old) {
        if (n <= max2) {
            if (n > 0)
                memcpy(p, old, n * sizeof(LINK2));
        } else {
            memcpy(p, old, max2 * sizeof(LINK2));
            memset(p + max2, 0, (n - max2) * sizeof(LINK2));
        }
        free(links2);
    } else
        memset(p, 0, n * sizeof(LINK2));
    links2 = p;
    max2 = n;
    if (count2 > n)
        count2 = n;
    return 0;
}
