// Checks that C++17's aligned operator new returns memory that is aligned and
// large enough.
//
//   LD_PRELOAD=./libkingsley.so ./test_aligned_new

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <new>

template <size_t Alignment, size_t Size, class... NoThrow>
static bool check(NoThrow... nothrow) {
  // Objects that are too small overlap their neighbors.
  const int count = 32;
  unsigned char *objects[count];
  for (int i = 0; i < count; i++) {
    void *p = nullptr;
    try {
      p = i % 2 ? operator new(Size, std::align_val_t(Alignment), nothrow...)
                : operator new[](Size, std::align_val_t(Alignment), nothrow...);
    } catch (const std::bad_alloc &) {
    }
    if (!p || (uintptr_t)p % Alignment) {
      fprintf(stderr, "new of size %zu, alignment %zu returned %p\n", Size, Alignment, p);
      return false;
    }
    objects[i] = (unsigned char *)p;
    memset(p, i, Size);
  }
  for (int i = 0; i < count; i++)
    for (size_t j = 0; j < Size; j++)
      if (objects[i][j] != i) {
        fprintf(stderr, "objects of size %zu, alignment %zu overlap\n", Size, Alignment);
        return false;
      }
  return true;
}

template <class... NoThrow> static bool checkAll(NoThrow... nothrow) {
  return check<64, 64>(nothrow...) && check<256, 1024>(nothrow...) &&
         check<256, 768>(nothrow...) && check<4096, 8>(nothrow...) &&
         check<4096, 40960>(nothrow...);
}

int main() {
  if (!checkAll() || !checkAll(std::nothrow))
    return 1;
  puts("aligned new: ok");
}
