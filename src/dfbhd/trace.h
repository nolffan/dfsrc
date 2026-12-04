/* trace.h: the trace of a debug build.
 *
 * Several functions of the retail game are compiled as if the source had
 * a trace call that only a debug build makes: a dead branch that names a
 * value keeps it in the source size (VC6's inline budget counts the
 * source) and keeps a pointer or value alive where retail has it. The
 * permuter farm finds these (ext/tools/guides/22_permuter.md). The
 * function is declared in the block, so that the macro adds no name to
 * the file (the code of some functions changes with the number of names:
 * docs/DFBHD.md, DrawTeamLine).
 */
#ifndef TRACE_H
#define TRACE_H

#define DEBUGTRACE(p) { extern void DebugTrace(const void *); int debugtrace = 0; if (debugtrace) DebugTrace(p); }

#endif
