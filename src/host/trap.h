#ifndef SKIES_TRAP_H
#define SKIES_TRAP_H

/* Stops the game at code the port does not have yet: a function that is still
 * assembly, a missing SDK call, or an adapter not written yet. Generated stubs
 * (tools/port/linkgen.py) call it with their own name. */
#if defined(_MSC_VER) && !defined(__clang__)
__declspec(noreturn)
#else
__attribute__((noreturn))
#endif
void skies_trap(const char *name);

#endif
