// pdef.h -- the particle definition files: a text file of groups
// ("[name] { ... }"), each group a list of sections ("name = values;"),
// each section a list of values ("a, b, c" and a text in quotes).
// The parser is in tiles.cpp (0x543de0..0x5449ff); the particle system
// (particle.cpp) reads the files with PDEFFILE. Owner: package P11.

#ifndef PDEF_H
#define PDEF_H

#include <ctype.h>
#include <string.h>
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
    // inline in std::_Construct (0x549120)
    PDEFVALUE(const PDEFVALUE &v) { text = v.text; i = v.i; unknown14 = v.unknown14; f = v.f; }
};

// A section of a group (0x20 bytes): "name = value, value, ... \"text\"".
struct PDEFSECTION {
    std::string name;                           // +0x00
    std::vector<PDEFVALUE> values;              // +0x10

    PDEFSECTION() {}                                             // 0x547910
    PDEFSECTION(std::string n, std::istream &in);                // 0x544090
    // inline in std::_Construct (0x549520)
    PDEFSECTION(const PDEFSECTION &s) { name = s.name; values = s.values; }
};

typedef std::map<std::string, PDEFSECTION> PDEFSECTIONS;

// A group of the file (0x30 bytes): "[name] { section; section; ... }".
struct PDEFGROUP {
    std::string name;                           // +0x00
    PDEFSECTIONS sections;                      // +0x10
    std::vector<PDEFGROUP> groups;              // +0x20

    PDEFGROUP(std::string n, std::istream &in);                  // 0x5445b0
    // inline in std::_Construct (0x5492a0); the groups are not copied
    PDEFGROUP(const PDEFGROUP &g) { name = g.name; sections = g.sections; }

    // The section of a key, or 0.
    PDEFSECTION *Find(const std::string &key)                    // 0x558530
    {
        PDEFSECTIONS::iterator i = sections.find(key);
        if (i != sections.end())
            return &(*i).second;
        return 0;
    }
    // The first value of a key as a float.
    int GetFloat(const std::string &key, float *f)               // 0x558590
    {
        PDEFSECTIONS::iterator i = sections.find(key);
        if (i != sections.end()) {
            float t = (*i).second.values[0].f;
            *f = t;
            return 1;
        }
        return 0;
    }
    // The first three values of a key as floats.
    // The const_iterator (as in GetColor and GetText) costs the inliner
    // more: _Tree::find is not inlined here, as in retail.
    int GetVector(const std::string &key, float *v)              // 0x558600
    {
        PDEFSECTIONS::const_iterator i = sections.find(key);
        if (i != sections.end()) {
            float x = i->second.values[0].f;
            v[0] = x;
            float y = i->second.values[1].f;
            v[1] = y;
            float z = i->second.values[2].f;
            v[2] = z;
            return 1;
        }
        return 0;
    }
    // The first three values of a key as the bytes of a colour (r, g, b).
    int GetColor(const std::string &key, unsigned long *c)       // 0x558650
    {
        PDEFSECTIONS::const_iterator i = sections.find(key);
        if (i != sections.end()) {
            *c = ((i->second.values[0].i & 0xff) << 16)
               | ((i->second.values[1].i & 0xff) << 8)
               | (i->second.values[2].i & 0xff);
            return 1;
        }
        return 0;
    }
    // The first value of a key as an integer.
    int GetInt(const std::string &key, int *n)                   // 0x5586a0
    {
        PDEFSECTIONS::iterator i = sections.find(key);
        if (i != sections.end()) {
            *n = (*i).second.values[0].i;
            return 1;
        }
        return 0;
    }
    // The first value of a key as a text.
    int GetText(const std::string &key, char *s)                 // 0x558710
    {
        PDEFSECTIONS::const_iterator i = sections.find(key);
        if (i != sections.end()) {
            strcpy(s, (*i).second.values[0].text.c_str());
            return 1;
        }
        return 0;
    }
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
        if (!isalnum(c) && c != '-' && c != '+')
            s.read(&c, 1);
        else
            break;
    } while (!s.eof());
}

#endif
