// pdef.h -- the particle definition files: a text file of groups
// ("[name] { ... }"), each group a list of sections ("name = values;"),
// each section a list of values ("a, b, c" and a text in quotes).
// The parser is in tiles.cpp (0x543de0..0x5449ff); the particle system
// (particle.cpp) reads the files with PDEFFILE. Owner: package P11.

#ifndef PDEF_H
#define PDEF_H

#include <ctype.h>
#include <string>
#include <vector>
#include <map>
#include <strstream>

// A value of a section (0x1c bytes): its text, and the text read as an
// integer and as a float.
struct PDEFVALUE {
    std::string text;                           // +0x00
    int i;                                      // +0x10
    int unknown14;                              // +0x14
    float f;                                    // +0x18

    PDEFVALUE(std::string s);                                   // 0x543fc0
};

// A section of a group (0x20 bytes): "name = value, value, ... \"text\"".
struct PDEFSECTION {
    std::string name;                           // +0x00
    std::vector<PDEFVALUE> values;              // +0x10

    PDEFSECTION() {}                                             // 0x547910
    PDEFSECTION(std::string n, std::istream &in);                // 0x544090
};

typedef std::map<std::string, PDEFSECTION> PDEFSECTIONS;

// A group of the file (0x30 bytes): "[name] { section; section; ... }".
struct PDEFGROUP {
    std::string name;                           // +0x00
    PDEFSECTIONS sections;                      // +0x10
    std::vector<PDEFGROUP> groups;              // +0x20

    PDEFGROUP(std::string n, std::istream &in);                  // 0x5445b0
};

// A whole file (0x10 bytes).
struct PDEFFILE {
    std::vector<PDEFGROUP> groups;              // +0x00

    PDEFFILE(std::istream &in);                                  // 0x544be0
};

std::string TrimString(const std::string &s);                    // 0x543de0

// Skips the characters before the next value (a letter, a digit or a
// sign).
inline void SkipToValue(std::istream &s)
{
    char c;
    do {
        c = s.peek();
        if (isalnum(c) || c == '-' || c == '+')
            break;
        s.read(&c, 1);
    } while (!s.eof());
}

#endif
