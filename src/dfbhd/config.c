/* config.c -- the configuration files: a text file of labels ("[NAME")
 * with keys ("KEY=value, value, ..."), or the same data compiled into a
 * coded binary file ("CBIN"). The parser makes tables of the labels, the
 * keys and the values; the readers find a value by its label, its key and
 * its index.
 * Reconstructed for dfsrc from dfbhd.exe (0x565200..0x567550); a C object
 * of NovaLogic's C library.
 */

#include "dfint.h"
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include "nlib.h"

CFGFILE g_Config;                       /* at 0xf65600, the default file */
int g_CfgSorted;                        /* at 0xf6566c, the labels are sorted */

/* near (287/287 bytes): retail reads the character again for isdigit (in
 * the two arms of the macro), before the push of _DIGIT. The volatile
 * read gives the loads, but after the push (one instruction order). The
 * order of the cases is retail's. */
/* 0x565200: 0 if s is not a number, 1 if it is an integer, 2 if it is a
 * real number. */
int cfg_IsNumber(char *s)
{
    int dot = 0;
    int sign = 0;

    if (!s)
        return 0;
    while (*s && !isdigit(*(volatile char *)s)) {
        switch (*s) {
        case '.':
            if (dot)
                return 0;
            dot = 1;
            break;
        case '+':
        case '-':
            if (sign)
                return 0;
            sign = 1;
            break;
        case ' ':
            if (dot)
                return 0;
            break;
        default:
            return 0;
        }
        s++;
    }
    if (!*s)
        return 0;
    while (*s) {
        if (!isdigit(*s))
            break;
        s++;
        if (*s == '.') {
            if (dot)
                return 0;
            dot = 1;
            s++;
        } else if (*s == '-' || *s == '+')
            return 0;
    }
    if (*s)
        return 0;
    return dot ? 2 : 1;
}

/* The loop is `for (more = A && B; more; more = A && B)` with a flag: then
 * VC6 pushes esi and edi at the entry, as retail does. `if (A && B) do { }
 * while (A && B);` gives the same code, but pushes them after the first
 * tests (as text.c txt_Keys). The trim starts at the end 0 of the name, as
 * cfg_TrimRight. */
/* 0x565320: adds the size of the key names of a label to keyStrSize. */
void cfg_CountKeys(CFGFILE *f, CFGLABEL *l)
{
    char name[256];
    char key[256];
    char label[256];
    char value[256];
    char *p;

    int more;

    f->line = l->line;
    f->cur = l->text;
    for (more = f->line < f->lines && !sscanf(f->cur, "[%s", label); more;
         more = ++f->line < f->lines && !sscanf(f->cur, "[%s", label)) {
        if (sscanf(f->cur, "%[^;\n\r=]=%[^\n\r;]", key, value) == 2) {
            p = key;
            while (*p == ' ' && *p)
                p++;
            strcpy(name, p);
            p = name + strlen(name);
            while (p > name) {
                if (*p == ' ')
                    *p = 0;
                else if (*p)
                    break;
                p--;
            }
            f->keyStrSize += strlen(name) + 1;
        }
        f->cur += strlen(f->cur) + 1;
    }
}

/* The loop has the form of cfg_CountKeys. */
/* 0x565470: fills the keys of a label. */
void cfg_ReadKeys(CFGFILE *f, CFGLABEL *l)
{
    char name[256];
    char key[256];
    char label[256];
    char value[256];
    char *p;
    CFGKEY *k;
    int more;

    k = l->keys;
    f->line = l->line;
    f->cur = l->text;
    for (more = f->line < f->lines && !sscanf(f->cur, "[%s", label); more;
         more = ++f->line < f->lines && !sscanf(f->cur, "[%s", label)) {
        if (sscanf(f->cur, "%[^;\n\r=]=%[^\n\r;]", key, value) == 2) {
            k->line = f->line;
            k->text = f->cur;
            p = key;
            while (*p == ' ' && *p)
                p++;
            strcpy(name, p);
            p = name + strlen(name);
            while (p > name) {
                if (*p == ' ')
                    *p = 0;
                else if (*p)
                    break;
                p--;
            }
            k->name = f->keyStrCur;
            f->keyStrCur += strlen(name) + 1;
            strcpy(k->name, name);
            k++;
        }
        f->cur += strlen(f->cur) + 1;
    }
}

/* 0x565600: the order of two labels by their names (qsort). */
int cfg_CompareLabels(const void *a, const void *b)
{
    return strcmp(((CFGLABEL *)a)->name, ((CFGLABEL *)b)->name);
}

/* 0x565640: makes the table of the labels. */
void cfg_ReadLabels(CFGFILE *f)
{
    char name[256];
    char tmp[256];
    int n;
    int len;
    CFGLABEL *l;

    n = 0;
    for (f->cur = f->data, f->line = 0; f->line < f->lines; f->line++) {
        if (sscanf(f->cur, "[%[A-Z_0123456789]", tmp))
            n++;
        f->cur += strlen(f->cur) + 1;
    }
    f->numLabels = n;
    if (!n)
        return;
    f->labels = fmem_SysAlloc(n * sizeof(CFGLABEL), "config labels");
    memset(f->labels, 0, f->numLabels * sizeof(CFGLABEL));
    l = f->labels;
    for (f->cur = f->data, f->line = 0; f->line < f->lines; f->line++) {
        if (sscanf(f->cur, "[%[A-Z_0123456789]", name)) {
            len = strlen(name) + 1;
            l->name = f->labelStrCur;
            f->labelStrCur += len;
            strcpy(l->name, name);
            _strlwr(l->name);
            l->line = f->line + 1;
            l->text = f->cur + strlen(f->cur) + 1;
            l++;
        }
        f->cur += strlen(f->cur) + 1;
    }
    if (g_CfgSorted)
        qsort(f->labels, f->numLabels, sizeof(CFGLABEL), cfg_CompareLabels);
}

/* near: the induction pointer of the labels and the stack slots of the counters. */
/* 0x5657f0: counts the values of the keys and the size of their strings. */
void cfg_CountValues(CFGFILE *f)
{
    char buf[256];
    char value[256];
    char key[256];
    int i, j, n, c, idx;
    CFGLABEL *l;
    CFGKEY *k;

    l = f->labels;
    for (i = f->numLabels; i; l++, i--) {
        j = l->count;
        if (!j)
            continue;
        for (k = l->keys; j; k++, j--) {
            if (!k)
                break;
            {
                char sep[3] = ", ";

                f->line = k->line;
                n = 0;
                f->cur = k->text;
                if (sscanf(f->cur, "%[^;\n\r=]=%[^\n\r;]", key, value) == 2) {
                    if (strtok(value, sep)) {
                        do
                            n++;
                        while (strtok(0, sep));
                    }
                }
            }
            k->count = n;
            if (!n)
                continue;
            f->numValues += n;
            for (idx = 1, c = n; c; c--, idx++) {
                if (idx == 1)
                    CfgGetFirst(k->name, buf, sizeof(buf), 0, CFG_STRING, 1, f);
                else
                    CfgGetNext(k->name, buf, sizeof(buf), 0, CFG_STRING, idx, f);
                if (!cfg_IsNumber(buf))
                    f->valueStrSize += strlen(buf) + 1;
            }
        }
    }
}

/* 0x565960: fills the values of the keys. */
void cfg_ReadValues(CFGFILE *f)
{
    char buf[256];
    int i, j, n, idx, t, len;
    CFGLABEL *l;
    CFGKEY *k;
    CFGVALUE *v;

    l = f->labels;
    for (i = f->numLabels; i; l++, i--) {
        CfgFindSection(l->name, f);
        j = l->count;
        if (!j)
            continue;
        for (k = l->keys; j; k++, j--) {
            if (!k)
                break;
            n = k->count;
            if (!n)
                continue;
            v = f->valueCur;
            k->values = v;
            f->valueCur += n;
            for (idx = 1; n; v++, idx++, n--) {
                if (!v)
                    break;
                v->index = idx;
                v->key = k->name;
                v->label = l->name;
                if (idx == 1)
                    CfgGetFirst(v->key, buf, sizeof(buf), 0, CFG_STRING, 1, f);
                else
                    CfgGetNext(v->key, buf, sizeof(buf), 0, CFG_STRING, idx, f);
                t = cfg_IsNumber(buf);
                if (t) {
                    if (t == 2) {
                        v->v.f = (float)atof(buf);
                        v->type = CFG_FLOAT;
                    } else {
                        v->v.i = atoi(buf);
                        v->type = CFG_INT;
                    }
                } else {
                    len = strlen(buf);
                    v->v.s = f->valueStrCur;
                    f->valueStrCur += len + 1;
                    strcpy(v->v.s, buf);
                    v->type = CFG_STRING;
                }
            }
        }
    }
}

/* The number of the keys of a label. */
static __inline int cfg_LabelKeys(CFGFILE *f, CFGLABEL *l)
{
    char label[256];
    char key[256];
    char value[256];
    int n = 0;

    f->line = l->line;
    f->cur = l->text;
    if (f->line >= f->lines)
        return 0;
    if (!sscanf(f->cur, "[%s", label)) do {
        if (sscanf(f->cur, "%[^;\n\r=]=%[^\n\r;]", key, value) == 2)
            n++;
        f->cur += strlen(f->cur) + 1;
    } while (++f->line < f->lines && !sscanf(f->cur, "[%s", label));
    return n;
}

/* 0x565b20: parses a text file: counts and makes the tables of the labels,
 * the keys and the values. */
int cfg_ParseText(CFGFILE *f)
{
    char *p;
    int i, n;
    CFGLABEL *l;

    if (!f)
        return 0;
    p = f->data;
    f->parsed = 0;
    for (i = f->size; i > 0; i--, p++) {
        if (*p == '\r' && p[1] == '\n') {
            *p = '\n';
            p[1] = 0;
            f->lines++;
        }
        if (*p == '\t')
            *p = ' ';
    }
    f->cur = f->data;
    n = 0;
    f->numKeys = 0;
    f->numValues = 0;
    f->keyStrSize = 0;
    f->labelStrSize = 0;
    f->valueStrSize = 0;
    f->keys = 0;
    f->values = 0;
    f->labelStrs = 0;
    f->keyStrs = 0;
    f->valueStrs = 0;
    {
        char label[256];
        char tmp[256];

        for (f->line = 0; f->line < f->lines; f->line++) {
            if (sscanf(f->cur, "[%[A-Z_0123456789]", tmp))
                n++;
            f->cur += strlen(f->cur) + 1;
        }
        f->numLabels = n;
        if (!n)
            f->labelStrSize = 0;
        else {
            for (f->line = 0, f->cur = f->data; f->line < f->lines; f->line++) {
                if (sscanf(f->cur, "[%[A-Z_0123456789]", label))
                    f->labelStrSize += strlen(label) + 1;
                f->cur += strlen(f->cur) + 1;
            }
        }
    }
    f->labelStrs = f->labelStrCur = fmem_SysAlloc(f->labelStrSize, "label strings");
    memset(f->labelStrs, 0, f->labelStrSize);
    cfg_ReadLabels(f);

    l = f->labels;
    for (i = f->numLabels; i; i--, l++) {
        n = cfg_LabelKeys(f, l);
        l->count = n;
        if (n) {
            f->numKeys += n + 1;
            cfg_CountKeys(f, l);
        }
    }

    f->keys = f->keyCur = fmem_SysAlloc(f->numKeys * sizeof(CFGKEY), "element structs");
    memset(f->keys, 0, f->numKeys * sizeof(CFGKEY));
    f->keyStrs = f->keyStrCur = fmem_SysAlloc(f->keyStrSize, "element strings");
    memset(f->keyStrs, 0, f->keyStrSize);
    l = f->labels;
    for (i = f->numLabels; i; i--, l++) {
        n = l->count;
        if (n) {
            l->keys = f->keyCur;
            f->keyCur += n + 1;
            cfg_ReadKeys(f, l);
        }
    }
    cfg_CountValues(f);

    f->values = f->valueCur = fmem_SysAlloc(f->numValues * sizeof(CFGVALUE), "data structs");
    memset(f->values, 0, f->numValues * sizeof(CFGVALUE));
    f->valueStrs = f->valueStrCur = fmem_SysAlloc(f->valueStrSize, "data strings");
    /* retail bug: it clears numValues bytes of the valueStrSize bytes */
#ifdef DFSRC_MODERN
    memset(f->valueStrs, 0, f->valueStrSize);
#else
    memset(f->valueStrs, 0, f->numValues);
#endif
    cfg_ReadValues(f);
    f->parsed = 1;
    return 1;
}

/* Decodes a block of a "CBIN" file: each byte is XORed with the low byte
 * of the key, and the key turns left 7 bits before each byte. */
static __inline void cfg_Decode(char *p, int len, DWORD *key)
{
    if (p && len) {
#ifdef DFSRC_NOASM
        {
            DWORD k = *key;
            int i;

            for (i = 0; i < len; i++) {
                k = dfsrc_rol(k, 7);
                p[i] ^= (char)k;
            }
            *key = k;
        }
#else
        __asm {
            push esi
            xor eax, eax
            mov ecx, len
            mov esi, p
            mov eax, key
            mov ebx, [eax]
        next:
            rol ebx, 7
            xor [esi], bl
            inc esi
            dec ecx
            jne next
            mov [eax], ebx
            pop esi
        }
#endif
    }
}

/* near: registers and stack slots (a frame pointer for the __asm decoder). */
/* 0x565e80: makes the tables of a "CBIN" file. */
int cfg_ParseBinary(CFGFILE *f)
{
    CBINHEADER *h;
    unsigned int *p;
    char *s;
    char **table;
    unsigned int i, j, k, n, m, size;
    CBINREC *r, *rr;
    CFGLABEL *l;
    CFGKEY *key, *kk;
    CFGVALUE *v, *vv;

    if (!f)
        return 0;
    h = (CBINHEADER *)f->data;
    f->numKeys = 0;
    f->numValues = 0;
    f->keyStrSize = 0;
    f->labelStrSize = 0;
    f->valueStrSize = 0;
    f->keys = 0;
    f->values = 0;
    f->labelStrs = 0;
    f->keyStrs = 0;
    f->valueStrs = 0;
    f->parsed = 1;
    p = (unsigned int *)(h + 1);
    cfg_Decode((char *)p, h->strOfs + h->strSize - sizeof(CBINHEADER), &h->key);

    s = (char *)h + h->strOfs;
    n = h->numStrs;
    table = fmem_SysAlloc(n * sizeof(char *), "string table");
    for (i = 0; i < n; i++) {
        if (i)
            s += strlen(s) + 1;
        table[i] = s;
    }

    n = *p;
    f->numLabels = n;
    f->labels = fmem_SysAlloc(n * sizeof(CFGLABEL), "config labels");
    memset(f->labels, 0, n * sizeof(CFGLABEL));
    r = (CBINREC *)(p + 1);
    l = f->labels;
    for (i = 0; i < n; i++, l++, r++) {
        l->count = r->count;
        if (r->value) {
            l->name = table[r->value - 1];
            _strlwr(l->name);
        }
    }

    r = (CBINREC *)(p + 1) + n;
    l = f->labels;
    n = f->numLabels;
    size = 0;
    for (i = 0; i < n; i++, l++)
        if (l->count)
            size += (l->count + 1) * sizeof(CFGKEY);
    f->keys = fmem_SysAlloc(size, "config elements");
    memset(f->keys, 0, size);
    key = f->keys;
    l = f->labels;
    for (i = 0; i < n; i++, l++) {
        if (l->count) {
            m = l->count + 1;
            l->keys = key;
            kk = key;
            rr = r;
            for (j = 0; j < m; j++, kk++, rr++) {
                kk->count = rr->count;
                if (rr->value)
                    kk->name = table[rr->value - 1];
            }
            r += m;
            key += m;
        }
    }

    l = f->labels;
    n = f->numLabels;
    size = 0;
    for (i = 0; i < n; i++, l++) {
        if (l->count) {
            m = l->count + 1;
            kk = l->keys;
            for (j = 0; j < m; j++, kk++)
                size += kk->count * sizeof(CFGVALUE);
        }
    }
    f->values = fmem_SysAlloc(size, "config elements");
    memset(f->values, 0, size);
    v = f->values;
    l = f->labels;
    for (i = 0; i < n; i++, l++) {
        if (l->count) {
            m = l->count + 1;
            kk = l->keys;
            for (j = 0; j < m; j++, kk++) {
                k = kk->count;
                kk->values = v;
                vv = v;
                rr = r;
                for (size = 0; size < k; size++, vv++, rr++) {
                    vv->key = kk->name;
                    vv->label = l->name;
                    vv->type = rr->count;
                    vv->v.i = rr->value;
                    if ((vv->type & CFG_STRING) && vv->v.i)
                        vv->v.s = table[vv->v.i - 1];
                }
                r += k;
                v += k;
            }
        }
    }
    if (table)
        fmem_SysFree(table);
    if (g_CfgSorted)
        qsort(f->labels, f->numLabels, sizeof(CFGLABEL), cfg_CompareLabels);
    return 1;
}

/* 0x566200: loads a configuration file and makes its tables. */
int CfgOpen(char *name, CFGFILE *f)
{
    if (!file_ExistsEx(name))
        return 0;
    f->size = file_RawLoaderEx(name, 0);
    if (f->size == -1) {
        f->size = 0;
        return 0;
    }
    f->data = fmem_TempAlloc(f->size + 2);
    memset(f->data, 0, f->size + 2);
    f->data[f->size] = '\n';
    fmem_SetName(f->data, name);
    if (!f->data) {
        f->size = 0;
        return 0;
    }
    if (!file_RawLoaderEx(name, f->data)) {
        f->size = 0;
        return 0;
    }
    f->line = 0;
    f->lines = 1;
    f->cur = f->data;
    f->last = f->data;
    if (*(DWORD *)f->data == 0x4e494243) {
        f->binary = 1;
        return cfg_ParseBinary(f);
    }
    f->binary = 0;
    return cfg_ParseText(f);
}

/* 0x5662e0 */
int cfg_Open(char *name)
{
    return CfgOpen(name, &g_Config);
}

/* 0x566300: frees the tables and the file. */
int CfgClose(CFGFILE *f)
{
    if (!f)
        return 0;
    if (f->data) {
        if (f->keys)
            fmem_SysFree(f->keys);
        if (f->values)
            fmem_SysFree(f->values);
        if (f->labelStrs)
            fmem_SysFree(f->labelStrs);
        fmem_SysFree(f->keyStrs);
        if (f->valueStrs)
            fmem_SysFree(f->valueStrs);
        fmem_SysFree(f->labels);
        fmem_TempFree(f->data);
        f->data = 0;
        f->size = 0;
        f->cur = 0;
        f->last = 0;
        memset(f, 0, sizeof(CFGFILE));
    }
    return 1;
}

/* 0x5663b0 */
int cfg_Close(void)
{
    return CfgClose(&g_Config);
}

/* 0x5663c0: the order of a name and a label (bsearch). */
int cfg_CompareName(const void *name, const void *l)
{
    return _stricmp((char *)name, ((CFGLABEL *)l)->name);
}

/* The label of a name in the labels that are not sorted. first and l are
 * the same array: the first loop does nothing (as retail). */
static __inline CFGLABEL *cfg_Search(char *name, CFGLABEL *first, CFGLABEL *l, unsigned int n)
{
    unsigned int i = 0;
    CFGLABEL *p;

    if (!first)
        return 0;
    while (first != l) {
        i++;
        if (i >= n)
            return 0;
    }
    for (p = l; i < n; i++, p++)
        if (!_stricmp(name, p->name))
            return p;
    return 0;
}

/* near (273 of 272 bytes): only two registers are exchanged. Retail has f
 * in ebp and the pointer p of the search loop in ebx (first difference:
 * retail 0x5663e7 `push %ebp; mov 0x90(%esp),%ebp`, ours `mov
 * 0x8c(%esp),%ebx` before the push). Wave 5 found the shape: the search
 * is an inline function that gets f->labels two times (first and l); VC6
 * joins the two loads late, thus the dead loop `cmp %eax,%eax` stays.
 * The copy and the lower-case conversion are one statement (retail keeps
 * the address of buf in edx), and the function has one `return 0`.
 * Tried for the registers: p declared before i, p set in the
 * declaration, p set from first, the operands of the comparison in the
 * other order, the parameters of the inline function in the other order,
 * no p (l or first counted up: other code), an index in place of p
 * (larger frame), f as the parameter of the inline function, the body as
 * an inline function with the parameters in the two orders, `goto out`
 * for `if (f)`, a second result local (ebx is then pushed late). */
/* 0x5663e0: finds a label. A parsed file makes it the current label (1);
 * otherwise the current line is the line after it. */
DFINT CfgFindSection(char *name, CFGFILE *f)
{
    char buf[128];
    CFGLABEL *l;

    if (f) {
        _strlwr(strcpy(buf, name));
        if (g_CfgSorted)
            l = bsearch(buf, f->labels, f->numLabels, sizeof(CFGLABEL), cfg_CompareName);
        else
            l = cfg_Search(buf, f->labels, f->labels, f->numLabels);
        if (l) {
            if (f->parsed) {
                l->key = l->keys;
                l->next = 0;
                f->label = l;
                return 1;
            }
            f->line = l->line;
            f->cur = l->text;
            return (DFINT)f->cur;
        }
        f->label = 0;
    }
    return 0;
}

/* 0x5664f0 */
DFINT cfg_FindSection(char *name)
{
    return CfgFindSection(name, &g_Config);
}

/* Copies at most size - 1 characters of s to d. */
static __inline void cfg_Copy(char *d, char *s, int size)
{
    int i;

    for (i = 0; *s && i < size - 1; i++)
        *d++ = *s++;
    *d = 0;
}

/* Removes the spaces at the end of s. */
static __inline void cfg_TrimRight(char *s)
{
    char *p;

    for (p = s + strlen(s); p > s; p--) {
        if (*p == ' ')
            *p = 0;
        else if (*p)
            break;
    }
}

/* 0x566510: reads the next line of a key of the current label of a parsed
 * file: its values as text ("a, b, c") and the first one as a number. */
int cfg_ReadParsed(char *key, char *buf, int size, int *num, CFGFILE *f)
{
    char text[256];
    char tmp[256];
    CFGLABEL *l;
    CFGKEY *k;
    CFGVALUE *v;
    unsigned int i, n;

    if (num)
        *num = 0;
    l = f->label;
    if (!l)
        goto none;
    k = l->next;
    if (!k) {
        k = l->key;
        if (!k)
            goto none;
    }
    if (!k->name)
        goto none;
    while (_stricmp(k->name, key)) {
        l->key = k;
        if (!k->values) {
            l->key = k;
            l->next = 0;
            goto none;
        }
        k = l->next = k + 1;
        if (!k->name)
            goto none;
    }
    n = k->count;
    v = k->values;
    if (num && v) {
        switch (v->type) {
        case CFG_INT:
            *num = v->v.i;
            break;
        case CFG_FLOAT:
            *num = (int)v->v.f;
            break;
        default:
            *num = 0;
        }
    }
    if (buf) {
        memset(text, 0, sizeof(text));
        for (i = 0; i < n; v++, i++) {
            if (i)
                strcat(text, ", ");
            switch (v->type) {
            case CFG_INT:
                sprintf(tmp, "%d", v->v.i);
                break;
            case CFG_FLOAT:
                sprintf(tmp, "%f", v->v.f);
                break;
            default:
                sprintf(tmp, "%s", v->v.s);
            }
            strcat(text, tmp);
        }
        cfg_Copy(buf, text, size);
        cfg_TrimRight(buf);
    }
    l->next = k + 1;
    return 1;
none:
    return 0;
}

/* Copies the current line of a text file to buf and goes to the next
 * line. */
static __inline char *cfg_NextLine(CFGFILE *f, char *buf, int size)
{
    char *s;

    if (f->line >= f->lines)
        return 0;
    s = f->cur;
    cfg_Copy(buf, s, size);
    f->last = s;
    f->cur = s + strlen(buf) + 1;
    f->line++;
    return buf;
}

/* 0x566750: reads the next line of a key of the current label: its text
 * after the "=" and its value as an integer. */
int CfgReadKey(char *key, char *buf, int size, int *num, CFGFILE *f)
{
    char name[256];
    char line[256];
    char value[256];
    char *p;

    if (f->parsed)
        return cfg_ReadParsed(key, buf, size, num, f);
    if (num)
        *num = 0;
    for (;;) {
        if (!cfg_NextLine(f, line, sizeof(line)))
            return 0;
        if (sscanf(line, "[%s", name))
            return 0;
        if (!sscanf(line, "%[^\n\r=]=%[^\n\r;]", name, value))
            continue;
        while (name[strlen(name) - 1] == ' ' && strlen(name))
            name[strlen(name) - 1] = 0;
        if (!_stricmp(name, key))
            break;
    }
    p = value;
    while (*p == ' ' && *p)
        p++;
    if (buf) {
        cfg_Copy(buf, p, size);
        cfg_TrimRight(buf);
    }
    if (num)
        *num = atoi(p);
    return 1;
}

/* 0x566990 */
int cfg_ReadKey(char *label, char *key, char *buf, int size, int *num)
{
    if (!CfgFindSection(label, &g_Config))
        return 0;
    return CfgReadKey(key, buf, size, num, &g_Config);
}

/* 0x5669d0: reads the value index (from 1) of the current key of a parsed
 * file: as text, and as a number (a float if type is CFG_FLOAT). */
int cfg_GetParsed(char *key, char *buf, int size, void *num, int type, int index, CFGFILE *f)
{
    char tmp[256];
    CFGLABEL *l;
    CFGKEY *k;
    CFGVALUE *v;
    int i;

    i = index - 1;
    if (num)
        *(int *)num = 0;
    if (i < 0)
        goto none;
    l = f->label;
    if (!l)
        goto none;
    k = l->key;
    if (!k)
        goto none;
    if (!k->name)
        goto none;
    if (_stricmp(k->name, key))
        goto none;
    v = &k->values[i];
    if (index > k->count) {
        l->next = k + 1;
        return 0;
    }
    if (buf)
        memset(tmp, 0, sizeof(tmp));
    if (v) {
        switch (v->type) {
        case CFG_INT:
            if (num) {
                if (type == CFG_FLOAT)
                    *(float *)num = (float)v->v.i;
                else
                    *(int *)num = v->v.i;
            }
            if (buf) {
                sprintf(tmp, "%d", v->v.i);
                cfg_Copy(buf, tmp, size);
                cfg_TrimRight(buf);
            }
            break;
        case CFG_FLOAT:
            if (num) {
                if (type == CFG_FLOAT)
                    *(float *)num = v->v.f;
                else
                    *(int *)num = (int)v->v.f;
            }
            if (buf) {
                sprintf(tmp, "%f", v->v.f);
                cfg_Copy(buf, tmp, size);
                cfg_TrimRight(buf);
            }
            break;
        default:
            if (buf)
                cfg_Copy(buf, v->v.s, size);
        }
        l->next = k + 1;
        return 1;
    }
    if (buf)
        memset(buf, 0, size);
none:
    return 0;
}

/* Copies the line read last to buf. */
static __inline char *cfg_LastLine(CFGFILE *f, char *buf, int size)
{
    if (!f->last)
        return 0;
    cfg_Copy(buf, f->last, size);
    return buf;
}

/* 0x566c50: reads the value index (from 1) of the key of the line read
 * last: as text, and as a number (a float if type is CFG_FLOAT). */
int CfgGetNext(char *key, char *buf, int size, void *num, int type, int index, CFGFILE *f)
{
    char sep[3] = ", ";
    char name[256];
    char line[256];
    char value[256];
    char *p;
    int i;

    if (f->parsed)
        return cfg_GetParsed(key, buf, size, num, type, index, f);
    if (num)
        *(int *)num = 0;
    if (!cfg_LastLine(f, line, sizeof(line)))
        goto none;
    if (sscanf(line, "[%s", name))
        goto none;
    if (!sscanf(line, "%[^\n\r=]=%[^\n\r;]", name, value))
        goto none;
    while (name[strlen(name) - 1] == ' ' && strlen(name))
        name[strlen(name) - 1] = 0;
    if (_stricmp(name, key))
        goto none;
    p = strtok(value, sep);
    index--;
    for (i = 0; i < index; i++)
        p = strtok(0, sep);
    if (p) {
        if (buf) {
            cfg_Copy(buf, p, size);
            cfg_TrimRight(buf);
        }
        if (num) {
            if (type == CFG_FLOAT)
                *(float *)num = (float)atof(p);
            else
                *(int *)num = atoi(p);
        }
        return 1;
    }
none:
    return 0;
}

/* 0x566ed0 */
int cfg_GetNext(char *key, char *buf, int size, void *num, int type, int index)
{
    return CfgGetNext(key, buf, size, num, type, index, &g_Config);
}

/* near: registers (edi for the limit of the copy). Retail takes edi (l)
 * for size - 1 in the default case and loads l again from its spill slot
 * after the copy; ours takes ebx (v, dead there). Tried: s = v->v.s in a
 * block, a break after the default case, `if (!buf) break;`, a local
 * copy of size, a dead use of v or of l after the switch. */
/* 0x566f00: finds the next line of a key of the current label of a parsed
 * file and reads its value index (from 1), as cfg_GetParsed. */
int cfg_FirstParsed(char *key, char *buf, int size, void *num, int type, int index, CFGFILE *f)
{
    char tmp[256];
    CFGLABEL *l;
    CFGKEY *k;
    CFGVALUE *v;
    int i;

    i = index - 1;
    if (num)
        *(int *)num = 0;
    if (i < 0)
        goto none;
    l = f->label;
    if (!l)
        goto none;
    k = l->next;
    if (!k) {
        k = l->key;
        if (!k)
            goto none;
    }
    if (!k->name)
        goto none;
    while (_stricmp(k->name, key)) {
        l->key = k;
        if (!k->values)
            goto none;
        k = l->next = k + 1;
        if (!k->name)
            goto none;
    }
    v = &k->values[i];
    if (index > k->count) {
        l->key = k;
        l->next = k + 1;
        return 0;
    }
    if (buf)
        memset(tmp, 0, sizeof(tmp));
    if (v) {
        switch (v->type) {
        case CFG_INT:
            if (num) {
                if (type == CFG_FLOAT)
                    *(float *)num = (float)v->v.i;
                else
                    *(int *)num = v->v.i;
            }
            if (buf) {
                sprintf(tmp, "%d", v->v.i);
                cfg_Copy(buf, tmp, size);
                cfg_TrimRight(buf);
            }
            break;
        case CFG_FLOAT:
            if (num) {
                if (type == CFG_FLOAT)
                    *(float *)num = v->v.f;
                else
                    *(int *)num = (int)v->v.f;
            }
            if (buf) {
                sprintf(tmp, "%f", v->v.f);
                cfg_Copy(buf, tmp, size);
                cfg_TrimRight(buf);
            }
            break;
        default:
            if (buf)
                cfg_Copy(buf, v->v.s, size);
        }
        l->key = k;
        l->next = k + 1;
        return 1;
    }
    if (buf)
        memset(buf, 0, size);
none:
    return 0;
}

/* As cfg_NextLine. */
static __inline char *cfg_NextLine2(CFGFILE *f, char *buf, int size)
{
    char *s;

    if (f->line >= f->lines)
        return 0;
    s = f->cur;
    cfg_Copy(buf, s, size);
    f->last = s;
    f->cur = s + strlen(buf) + 1;
    f->line++;
    return buf;
}

/* 0x5671f0: finds the next line of a key of the current label and reads
 * its value index (from 1): as text, and as a number (a float if type is
 * CFG_FLOAT). */
int CfgGetFirst(char *key, char *buf, int size, void *num, int type, int index, CFGFILE *f)
{
    char sep[3] = ", ";
    char name[256];
    char line[256];
    char value[256];
    char *p;
    int i;

    if (f->parsed)
        return cfg_FirstParsed(key, buf, size, num, type, index, f);
    if (num)
        *(int *)num = 0;
    for (;;) {
        if (!cfg_NextLine2(f, line, sizeof(line)))
            goto none;
        if (sscanf(line, "[%s", name))
            goto none;
        if (!sscanf(line, "%[^\n\r=]=%[^\n\r;]", name, value))
            continue;
        p = name + strlen(name) - 1;
        while (*p == ' ' && p > name) {
            *p = 0;
            p--;
        }
#ifdef DFSRC_MODERN
        /* retail compares the first character with ==: the search is
         * case-insensitive only after it (RETAIL_BUGS.md) */
        if (!_stricmp(name, key))
#else
        if (name[0] == key[0] && !_stricmp(name, key))
#endif
            break;
    }
    p = strtok(value, sep);
    index--;
    for (i = 0; i < index; i++)
        p = strtok(0, sep);
    if (!p) {
none:
        return 0;
    }
    if (buf) {
        cfg_Copy(buf, p, size);
        cfg_TrimRight(buf);
    }
    if (num) {
        if (type == CFG_FLOAT)
            *(float *)num = (float)atof(p);
        else
            *(int *)num = atoi(p);
    }
    return 1;
}

/* 0x567480 */
int cfg_GetFirst(char *key, char *buf, int size, void *num, int type, int index)
{
    return CfgGetFirst(key, buf, size, num, type, index, &g_Config);
}

/* 0x5674b0: reads the value index (from 1) of a key of a label. */
int CfgGetValue(char *label, char *key, char *buf, int size, void *num, int type, int index, CFGFILE *f)
{
    if (!CfgFindSection(label, f))
        return 0;
    return CfgGetFirst(key, buf, size, num, type, index, f);
}

/* 0x567500 */
int cfg_GetValue(char *label, char *key, char *buf, int size, void *num, int type, int index)
{
    if (!CfgFindSection(label, &g_Config))
        return 0;
    return CfgGetFirst(key, buf, size, num, type, index, &g_Config);
}
