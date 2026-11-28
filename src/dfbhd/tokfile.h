// tokfile.h -- a parsed line of a token (script) file.
// Split out of action.h, which includes it (docs/DFBHD.md, "The shared
// headers": only its owner package changes it).

#ifndef TOKFILE_H
#define TOKFILE_H

// A parsed script line: the keyword and its arguments.
struct TOKENS {
    int count;
    char *token[8];
};

#endif
