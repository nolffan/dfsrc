/*
 * gblocks.h -- the blocks of globals.
 *
 * In retail some groups of globals are one object: a function clears the
 * group, or copies into it, from its first address (docs/MODERN.md,
 * ext/tools/structscan.py). Thus each group is one structure here, with
 * each member at its retail offset. The old name of each member is a
 * #define to its field. A field access gives the same instruction as the
 * access to a separate global (only the relocation is different), and the
 * clear or the copy of the block is correct in each build.
 *
 * Each block has its header (blk_*.h; the HUD block: hudblock.h). A file
 * that uses a name of a block must include its header, and must not
 * declare the name again. The file includes the header where it declared
 * the names before: VC6 can make different code when the declarations
 * before a function change (the order of the registers and of the
 * operands), thus the header declares only the block.
 *
 * GBLOCK_AT checks the offset of a field when the file compiles. Only the
 * modern build does the checks: they declare more names.
 */
#ifndef GBLOCKS_H
#define GBLOCKS_H

#include <stddef.h>

#define GBLOCK_CAT2(a, b) a##b
#define GBLOCK_CAT(a, b) GBLOCK_CAT2(a, b)
#define GBLOCK_AT(type, field, off) \
    typedef char GBLOCK_CAT(gblock_check_, __LINE__)[offsetof(type, field) == (off) ? 1 : -1]

#endif /* GBLOCKS_H */
