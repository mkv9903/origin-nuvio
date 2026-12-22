#include "platform/mem.h"
#include <stdio.h>
#include <stdlib.h>

/* plenty, unless SB_MEMFREE=100 asks to act like a TV short of memory */
int plat_mem_free_mb(void) {
  const char *e = getenv("SB_MEMFREE");
  return e ? atoi(e) : 4096;
}

void plat_mem_self(int *rssMb, int *swapMb) {
  long rssPages = 0;
  FILE *f = fopen("/proc/self/statm", "r");
  if (f) {
    long totalPages = 0;
    if (fscanf(f, "%ld %ld", &totalPages, &rssPages) != 2) rssPages = 0;
    fclose(f);
  }
  *rssMb = rssPages > 0 ? (int)((rssPages * 4) / 1024) : -1;
  *swapMb = -1;
}
