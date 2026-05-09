#include <am.h>
#include <klib.h>
#include <klib-macros.h>

#if !defined(__ISA_NATIVE__) || defined(__NATIVE_USE_KLIB__)
static unsigned long int next = 1;

int rand(void) {
  // RAND_MAX assumed to be 32767
  next = next * 1103515245 + 12345;
  return (unsigned int)(next/65536) % 32768;
}

void srand(unsigned int seed) {
  next = seed;
}

int abs(int x) {
  return (x < 0 ? -x : x);
}

int atoi(const char* nptr) {
  int x = 0;
  int sign = 1; 

  while (*nptr == ' ' || *nptr == '\t' || *nptr == '\n' || *nptr == '\r') { 
    nptr++; 
  }


  if (*nptr == '-') {
    sign = -1;
    nptr++;
  } else if (*nptr == '+') {
    sign = 1;
    nptr++;
  }


  while (*nptr >= '0' && *nptr <= '9') {
    x = x * 10 + (*nptr - '0');
    nptr++;
  }

  return x * sign;
}

void *malloc(size_t size) {
  // On native, malloc() will be called during initializaion of C runtime.
  // Therefore do not call panic() here, else it will yield a dead recursion:
  //   panic() -> putchar() -> (glibc) -> malloc() -> panic()
  if (size == 0) {
    return NULL;
  }

  // A very simple bump allocator: only allocates, never frees.
  // Ensure the returned pointer is suitably aligned.
  const uintptr_t align = 16;
  static uintptr_t addr = 0;
  if (addr == 0) {
    addr = (uintptr_t)heap.start;
  }
  if (addr == 0 || heap.start == NULL || heap.end == NULL) {
    return NULL;
  }

  uintptr_t aligned = (addr + align - 1) & ~(align - 1);
  uintptr_t next_addr = aligned + size;

  if (next_addr > (uintptr_t)heap.end) {
#if !(defined(__ISA_NATIVE__) && defined(__NATIVE_USE_KLIB__))
    panic("Out of heap memory");
#endif
    return NULL;
  }

  addr = next_addr;
  return (void *)aligned;
}

void free(void *ptr) {
}

#endif
