// Checks that a preloaded library serves aligned_alloc as well as malloc.
// Otherwise the system's aligned_alloc returns memory that the library's free
// did not allocate.
//
//   LD_PRELOAD=./libkingsley.so ./test_aligned_alloc

#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include <dlfcn.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <initializer_list>

static const char *provider(const char *name) {
  Dl_info info;
  void *symbol = dlsym(RTLD_DEFAULT, name);
  return symbol && dladdr(symbol, &info) ? info.dli_fname : "(none)";
}

int main() {
  const char *expected = provider("free");
  if (!strcmp(expected, provider("getenv"))) {
    fprintf(stderr, "no library is preloaded: free comes from %s\n", expected);
    return 1;
  }
  const char *actual = provider("aligned_alloc");
  if (strcmp(actual, expected)) {
    fprintf(stderr, "aligned_alloc comes from %s, not %s\n", actual, expected);
    return 1;
  }

  // Sizes need not be multiples of the alignment.
  for (size_t alignment = sizeof(void *); alignment <= 4096; alignment *= 2) {
    for (size_t size : {(size_t)1, (size_t)100, alignment, 3 * alignment}) {
      void *p = aligned_alloc(alignment, size);
      if (!p || (uintptr_t)p % alignment) {
        fprintf(stderr, "aligned_alloc(%zu, %zu) returned %p\n", alignment, size, p);
        return 1;
      }
      memset(p, 0xa5, size);
    }
  }

  volatile size_t invalid = 48; // not a power of two
  if (aligned_alloc(invalid, 96)) {
    fprintf(stderr, "aligned_alloc accepted an invalid alignment\n");
    return 1;
  }
  puts("aligned_alloc: ok");
}
