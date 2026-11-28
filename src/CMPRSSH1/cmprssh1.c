/*
 * CMPRSSH1.DLL -- NovaLogic's static Huffman coder (the retail DLL's export
 * table names it Cmprssh0.dll). Reconstructed for dfsrc.
 *
 * The coder is the one of Mark Nelson's "The Data Compression Book"
 * (huffman.c): a tree of 513 nodes built from a fixed table of symbol
 * counts, the codes read off the tree, and bit I/O on a memory buffer.
 * Here the counts are not stored with the data: every buffer uses the one
 * table below (an image of the counts of NovaLogic's data), and symbol 256
 * ends the stream.
 *
 *   init_compression()                    builds the tree and the codes
 *   compress_buffer(src, len, dst)        codes len bytes; returns the
 *                                         number of bits written
 *   expand_buffer(src, dst)               decodes up to the end symbol;
 *                                         returns the number of bytes
 *
 * Visual C++ 6.0 (cl 12.00.8168), /O2, the static C runtime.
 *
 * Every function is byte-identical, and the linked DLL is the retail file
 * but for the link time and two KERNEL32 imports (HeapCreate and
 * GetCommandLineA) in each other's IAT slots, as in nolfsrc's ltmsg.dll:
 * no linker, import library or link order that we hold reproduces their
 * order. The functions are not static, and root_node, nodes and codes are
 * not static either: VC6 emits a static function after its first caller,
 * and the linker puts uninitialised globals (communal variables) after the
 * runtime's .bss, both as the retail DLL has them.
 */
#include <windows.h>
#include <string.h>

#define END_OF_STREAM   256

typedef struct tree_node {
    unsigned int count;
    int child_0;
    int child_1;
} NODE;

typedef struct code {
    unsigned int code;
    int code_bits;
} CODE;

/* the counts of the symbols 0..255 */
static unsigned int counts[256] = {
    1265045,  908517,   91083,   55920,   41964,   80242,   57537,   36159,
      44595,  142909,   47568,   33269,   63036,   33340,  107046,  306272,
     112599,   61403,   35713,   38476,   35292,   48422,   42557,   50429,
      15573,   34591,   26867,   16645,   64290,   16564,   12893,   20397,
      86867,   22590,   17101,   12266,   43580,   22917,   21000,   22848,
      15589,   22195,   30178,   68019,   35499,   14511,   17361,   23825,
      36260,   22086,   24841,   18684,   22742,   22407,   33869,   17421,
      21821,   12867,   16852,   11463,   12703,   29786,   22038,   17587,
      77895,   31855,   39247,   29075,   53747,   77299,   47726,   27668,
      15693,   13833,   19661,   20539,   17803,   16587,   13472,   20788,
      22790,   24919,   16419,   13666,   14167,   18352,   16593,   17550,
      14687,   24802,   16593,   15236,   32031,   14706,   19597,   18234,
      14734,   32988,   14177,   12706,   14819,   13588,   20346,   15730,
      13552,   16313,   10297,   60139,   16607,   11178,   14476,   13371,
      14098,   10914,   17194,   10405,    9593,   11197,   10554,    9341,
       8646,    8839,   18369,   12311,    9502,   10791,   17482,    7280,
      56120,    9069,   10978,   15113,    8310,    8889,   10237,    9193,
      12965,    8033,    8690,   14212,    7671,    7857,   10973,    8605,
      10777,    9849,    9936,   10202,    7444,   11446,    8441,   10641,
       9107,   13442,   13365,   17461,   13183,    8521,    9291,    8952,
       8270,   16569,   12141,    8882,    7326,   10799,   18281,    8981,
      10996,    8707,   11413,    8568,   11352,    9358,   12815,   10360,
      11994,   10288,    8991,    6782,    8217,    9577,   13495,   16765,
       8639,    9322,   13930,   10131,   11750,   11704,   15786,   12110,
      59823,    7484,   10004,    7251,    8314,   11605,   12029,   10529,
       9793,    8731,    9269,   10013,   25337,   17531,   12856,    8567,
      10659,    7279,    9984,   13859,   11119,   12748,   10386,    8520,
      16249,   14095,   13781,    9988,    9323,    8969,   11465,   12319,
       9558,   12027,   10461,   14636,   11801,    9721,   10424,   17351,
      29282,   11108,   20534,   10007,   10709,   11794,    9829,   18348,
      14515,   13592,   18315,   15579,   12763,   25146,   21097,   28066,
      20069,   21867,   27405,   29620,   23601,   28038,   24374,   85977
};

/* The bit I/O state. VC6 places a file's static variables in an order that
 * their names alone decide (not the order of declaration). These names put
 * them as the retail DLL has them. */
static unsigned char output_bit_pos;    /* the next bit to write in *output_ptr, 7..0 */
static unsigned char *input_ptr;
static int input_bit_pos;               /* the next bit to read in *input_ptr, 0..7 */
static unsigned char *output_ptr;
int root_node;
NODE nodes[514];
CODE codes[257];

int build_tree(NODE *nodes)
{
    int next_free;
    int i;
    int min_1;
    int min_2;

    nodes[513].count = 0x7fffffff;
    for (next_free = END_OF_STREAM + 1; ; next_free++) {
        min_1 = 513;
        min_2 = 513;
        for (i = 0; i < next_free; i++)
            if (nodes[i].count != 0) {
                if (nodes[i].count < nodes[min_1].count) {
                    min_2 = min_1;
                    min_1 = i;
                } else if (nodes[i].count < nodes[min_2].count)
                    min_2 = i;
            }
        if (min_1 == 513 || min_2 == 513)
            break;
        nodes[next_free].count = nodes[min_1].count + nodes[min_2].count;
        nodes[min_1].count = 0;
        nodes[min_2].count = 0;
        nodes[next_free].child_0 = min_1;
        nodes[next_free].child_1 = min_2;
    }
    next_free--;
    return next_free;
}

void convert_tree_to_code(NODE *nodes, CODE *codes,
                          unsigned int code_so_far, int bits, int node)
{
    if (node <= END_OF_STREAM) {
        codes[node].code = code_so_far;
        codes[node].code_bits = bits;
        return;
    }
    code_so_far <<= 1;
    bits++;
    convert_tree_to_code(nodes, codes, code_so_far, bits, nodes[node].child_0);
    convert_tree_to_code(nodes, codes, code_so_far | 1, bits, nodes[node].child_1);
}

void init_compression(void)
{
    int i;

    memset(nodes, 0, sizeof(nodes));
    memset(codes, 0, sizeof(codes));
    for (i = 0; i < 256; i++)
        nodes[i].count = counts[i];
    nodes[END_OF_STREAM].count = 1;
    root_node = build_tree(nodes);
    convert_tree_to_code(nodes, codes, 0, 0, root_node);
}

/* Writes the low `bits` bits of `code` (at most 8), the high bit first.
 * With bits 0, starts to write at `buffer`. */
void put_bits(unsigned char *buffer, unsigned char code, unsigned char bits)
{
    unsigned char mask;
    unsigned char shift;

    if (bits != 0) {
        mask = code & ((1 << bits) - 1);
        if (bits > output_bit_pos + 1) {
            shift = bits - output_bit_pos - 1;
            *output_ptr |= mask >> shift;
            mask &= (1 << (bits - output_bit_pos - 1)) - 1;
            bits -= output_bit_pos + 1;
            output_bit_pos = 7;
            output_ptr++;
            *output_ptr = 0;
            *output_ptr |= mask << (output_bit_pos - bits + 1);
            output_bit_pos -= bits;
        } else {
            *output_ptr |= mask << (output_bit_pos - bits + 1);
            output_bit_pos -= bits;
            if (output_bit_pos > 7) {
                output_bit_pos = 7;
                output_ptr++;
                *output_ptr = 0;
            }
        }
    } else {
        output_bit_pos = 7;
        output_ptr = buffer;
        *output_ptr = 0;
    }
}

int compress_buffer(unsigned char *src, int length, unsigned char *dst)
{
    int total;
    unsigned int code;
    unsigned char bits;

    put_bits(dst, 0, 0);
    total = 0;
    for (; length > 0; length--) {
        code = codes[*src].code;
        bits = (unsigned char)codes[*src].code_bits;
        src++;
        total += bits;
        if (bits <= 8)
            put_bits(dst, (unsigned char)code, bits);
        else {
            put_bits(dst, (unsigned char)(code >> 8), (unsigned char)(bits - 8));
            put_bits(dst, (unsigned char)code, 8);
        }
    }
    total += codes[END_OF_STREAM].code_bits;
    if (codes[END_OF_STREAM].code_bits <= 8)
        put_bits(dst, (unsigned char)codes[END_OF_STREAM].code,
                 (unsigned char)codes[END_OF_STREAM].code_bits);
    else {
        put_bits(dst, (unsigned char)(codes[END_OF_STREAM].code >> 8),
                 (unsigned char)(codes[END_OF_STREAM].code_bits - 8));
        put_bits(dst, (unsigned char)codes[END_OF_STREAM].code, 8);
    }
    return total;
}

/* Reads one bit: 0x80 if it is set, or 0. With a buffer, starts to read
 * there (and returns 0). */
int get_bit(unsigned char *buffer)
{
    int bit = 0;

    if (buffer == NULL) {
        bit = (*input_ptr << input_bit_pos) & 0x80;
        input_bit_pos++;
        if (input_bit_pos >= 8) {
            input_ptr++;
            input_bit_pos = 0;
        }
    } else {
        input_ptr = buffer;
        input_bit_pos = 0;
    }
    return bit;
}

int expand_buffer(unsigned char *src, unsigned char *dst)
{
    int count = 0;
    int node;

    get_bit(src);
    for (;;) {
        node = root_node;
        do {
            if (get_bit(NULL))
                node = nodes[node].child_1;
            else
                node = nodes[node].child_0;
        } while (node > END_OF_STREAM);
        if (node == END_OF_STREAM)
            break;
        *dst++ = (unsigned char)node;
        count++;
    }
    return count;
}
