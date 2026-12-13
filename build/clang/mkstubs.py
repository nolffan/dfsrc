#!/usr/bin/env python3
"""The stubs of build/mkstubs.py, as assembly for clang.

  build/clang/mkstubs.py <unresolved.txt> <out.s>

lld-link does not accept the COFF object that build/mkstubs.py writes
(it reports a .data section of more than 4 GiB), so the clang build
assembles the same stubs from source: 0x1000 bytes of .bss for each
global, and for each function 16 bytes of int3. Which symbol is data is
build/mkstubs.py's rule (is_data). The number of function stubs is
printed: every function of the game is written, thus it should be 0.
"""
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..'))
from mkstubs import DATA_SIZE, FUNC_SIZE, is_data  # noqa: E402


def main():
    syms = [s.strip() for s in open(sys.argv[1]) if s.strip()]
    data = [s for s in syms if is_data(s)]
    funcs = [s for s in syms if not is_data(s)]
    out = ['# the stubs of the symbols that nothing defines (build/clang/link.sh)']
    if data:
        out.append('.bss')
        for s in data:
            out += ['.p2align 2', f'.globl "{s}"', f'"{s}":', f'.zero {DATA_SIZE:#x}']
    if funcs:
        out.append('.text')
        for s in funcs:
            out += ['.p2align 4', f'.globl "{s}"', f'"{s}":', f'.fill {FUNC_SIZE}, 1, 0xcc']
    open(sys.argv[2], 'w').write('\n'.join(out) + '\n')
    print(f'{sys.argv[2]}: {len(funcs)} function stub(s), {len(data)} data stub(s)')


if __name__ == '__main__':
    main()
