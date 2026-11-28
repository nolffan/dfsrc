/* gateapi.h -- the in-game browser interface of dfbhd.exe ("GATEAPI",
   0x5b8cd0..0x5baaf0, one C object). Reconstructed for dfsrc. */

#ifndef GATEAPI_H
#define GATEAPI_H

#ifdef __cplusplus
extern "C" {
#endif

int gate_ReadLine(char *s, char **next, char *line, int size);  /* 0x5b8cd0 */
int gate_Tokenize(char *s, char *buf, char **argv);             /* 0x5b8d60 */
int gate_StrEqual(const char *a, const char *b);                /* 0x5b8e40 */
int gate_CharConst(char *s, int *value, int *len);              /* 0x5b8ea0 */

#ifdef __cplusplus
}
#endif

#endif
