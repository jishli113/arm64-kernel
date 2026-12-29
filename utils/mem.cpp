extern "C" void *memset(void *dest, int ch, unsigned long count)
    __attribute__((optimize("-fno-tree-loop-distribute-patterns")));

extern "C" void *memset(void *dest, int ch, unsigned long count) {
  unsigned char *p = static_cast<unsigned char *>(dest);
  for (unsigned long i = 0; i < count; i++)
    p[i] = static_cast<unsigned char>(ch);
  return dest;
}

extern "C" void *memcpy(void *dest, const void *src, unsigned long count)
    __attribute__((optimize("-fno-tree-loop-distribute-patterns")));

extern "C" void *memcpy(void *dest, const void *src, unsigned long count) {
  unsigned long *d = static_cast<unsigned long *>(dest);
  const unsigned long *s = static_cast<const unsigned long *>(src);
  unsigned long n = count / sizeof(unsigned long);
  while (n--)
    *d++ = *s++;
  // handle remaining bytes
  unsigned char *db = reinterpret_cast<unsigned char *>(d);
  const unsigned char *sb = reinterpret_cast<const unsigned char *>(s);
  for (unsigned long i = 0; i < count % sizeof(unsigned long); i++)
    *db++ = *sb++;
  return dest;
}