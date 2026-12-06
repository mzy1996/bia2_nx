/* bia2_libc.c -- bionic answers the runtime's generic tables do not cover.
 *
 * libbia2.so imports four symbols no other port needed:
 *   __assert           bionic's assertion body (the runtime has __assert2)
 *   __dso_handle       the C++ atexit anchor (a data object)
 *   bzero              newlib has it; listed as PASSTHROUGH in imports.cfg
 *   getprotobyname     the network name lookup; the port has no network
 * MIT.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "util.h"

void b___assert(const char *file, int line, const char *expr) {
  debugPrintf("[assert] %s:%d: %s\n", file ? file : "?", line, expr ? expr : "?");
  abort();
}

void b_bzero(void *s, size_t n) { memset(s, 0, n); }

void *b_getprotobyname(const char *name) {
  (void)name;
  return NULL;
}

/* __dso_handle is only compared and passed to __cxa_atexit; any address
 * works. */
void *b___dso_handle = &b___dso_handle;
