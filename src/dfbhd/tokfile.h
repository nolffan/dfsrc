// tokfile.h -- the token (script) files: a parsed line of a file, the
// parsers of the files (tokfile.cpp).
// Split out of action.h, which includes it (docs/DFBHD.md, "The shared
// headers": only its owner package changes it).

#ifndef TOKFILE_H
#define TOKFILE_H

// A parsed script line: the keyword and its arguments (0x7c bytes; the
// tokenizer gives at most 30 tokens).
struct TOKENS {
    int count;
    char *token[30];
};

// The function that a parser calls for each line (tokens 0 at the end
// of the file); not 0 stops the parse.
typedef int (*PARSEFN)(TOKENS *tokens, int line);

#endif
