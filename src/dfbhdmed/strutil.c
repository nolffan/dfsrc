/*
 * strutil.c: string functions of the editor (the case, a pattern match,
 * the directory of a path). dfbhdmed.exe 0x421ce0..0x421e6c.
 *
 * 0x421c80 (before these) is probably the first function of this file: the
 * scorer pairs it with gate_StrEqual (gateapi.c), thus this range does not
 * write it.
 */
#include <ctype.h>
#include <string.h>

// 0x421ce0
void StrLower(char *s)
{
	if (!s)
		return;
	for (; *s; s++) {
		if (isupper(*s))
			*s += 'a' - 'A';
	}
}

// 0x421d30: 1 if the string matches the pattern. '*': any characters;
// '?': one character; '#': a digit; '@': a letter; '+': one character or
// more. The other characters match without case.
int StrMatch(char *s, char *pat)
{
	int c;

	for (;;) {
		if (!s && !pat)
			return 1;
		if (!*pat && !*s)
			return 1;
		if (!*pat)
			return 0;
		if (*pat == '*') {
			pat++;
			if (!*s)
				continue;
			do {
				if (StrMatch(s, pat))
					return 1;
				s++;
			} while (*s);
			continue;
		}
		if (!*s)
			return 0;
		if (*pat == '?') {
			pat++;
			s++;
			continue;
		}
		if (*pat == '#') {
			if (*s < '0' || *s > '9')
				return 0;
			pat++;
			s++;
			continue;
		}
		if (*pat == '@') {
			if (*s < 'A')
				return 0;
			if (*s <= 'Z') {
				pat++;
				s++;
				continue;
			}
			if (*s < 'a' || *s > 'z')
				return 0;
			pat++;
			s++;
			continue;
		}
		if (*pat == '+') {
			pat++;
			s++;
			if (!*s)
				continue;
			do {
				if (StrMatch(s, pat))
					return 1;
				s++;
			} while (*s);
			continue;
		}
		c = tolower(*s);
		if (tolower(*pat) == c) {
			pat++;
			s++;
			continue;
		}
		return 0;
	}
}

// 0x421e30: the path without its file name and the last '\'.
void StripFileName(char *path)
{
	int n;

	if (!path)
		return;
	n = strlen(path);
	if (n <= 0)
		return;
	while (n > 0 && path[n - 1] != '\\') {
		path[n - 1] = 0;
		n--;
	}
	if (n > 0 && path[n - 1] == '\\')
		path[n - 1] = 0;
}
