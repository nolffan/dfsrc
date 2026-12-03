// ptrlist.h -- a doubly linked list of pointers (tiles.cpp; the particle
// system uses it too). Owner: package P11.

#ifndef PTRLIST_H
#define PTRLIST_H

class PtrList;

// A node of the list (0x14 bytes). The head and the tail are nodes of the
// list itself whose flag is 1.
struct PtrNode {
    int sentinel;                               // +0x00, 1: the head or the tail
    void *data;                                 // +0x04
    PtrNode *next;                              // +0x08
    PtrNode *prev;                              // +0x0c
    PtrList *list;                              // +0x10
};

// The list (0x30 bytes).
class PtrList {
public:
    PtrNode head;                               // +0x00
    PtrNode tail;                               // +0x14
    PtrNode *cur;                               // +0x28
    int count;                                  // +0x2c

    PtrList();                                                   // 0x543bf0
    ~PtrList() { RemoveAll(); }
    void RemoveAll();                                            // 0x543c20
    PtrNode *Insert(void *data, PtrNode *before);                // 0x543c80
    PtrNode *AddTail(void *data);                                // 0x543cf0
    void *Remove(PtrNode *node);                                 // 0x543d10
    int Count();                                                 // 0x543d60
    PtrNode *GetNode(int i);                                     // 0x543d70
    PtrNode *Find(void *data);                                   // 0x543da0

    // The iteration: the inline functions (the copies that are not
    // inlined are in particle.cpp's part of the image). cur is the node of
    // the last element given.
    PtrNode *Head()                                              // 0x551c00
    {
        int pad0 = count * 2;                   // a dead local: retail does not inline it in ~_ParticleManager

        return head.next ? (head.next->sentinel ? 0 : head.next) : 0;
    }
    PtrNode *NextNode()                                          // 0x551c20
    {
        // PtrNode::next is at the place of head.next.
        PtrNode *n = ((PtrList *)cur)->Head();

        if (n)
            cur = n;
        return n;
    }
    void *GetNext()                                              // 0x551c40
    {
        PtrNode *n = cur;

        n = n->next ? (n->next->sentinel ? 0 : n->next) : 0;
        if (n) {
            cur = n;
            return n->data;
        }
        return 0;
    }
    PtrNode *First(int reset)                                    // 0x551fd0
    {
        if (reset)
            cur = head.next;
        return Head();
    }
    void *GetFirst(int reset)                                    // 0x552000
    {
        PtrNode *n;

        if (reset)
            cur = head.next;
        n = Head();
        if (!n)
            return 0;
        return n->data;
    }
};

#endif
