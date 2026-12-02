/*****************************************************************************/
/*                                                                           */
/*  CROBOTS - random numbers (2026)                                          */
/*                                                                           */
/*  The game used the C library's rand().  Its algorithm differs between    */
/*  systems (glibc on Linux, musl in the WebAssembly build), so the same    */
/*  seed placed the robots differently, and on Linux it returned numbers up */
/*  to 2147483647 while crobots.doc promises rand(limit) "up to 32767".     */
/*  This is the portable generator given as an example in the C standard:   */
/*  identical on every system, 0..32767 like the 1985 compilers.            */
/*                                                                           */
/*****************************************************************************/

#include <stdint.h>
#include "crobots.h"

static uint32_t next = 1;

void cr_srand(unsigned seed)
{
  next = seed;
}

int cr_rand(void)	/* 0 .. 32767 */
{
  next = next * 1103515245u + 12345u;	/* uint32_t: wraps, well defined */
  return (int) ((next / 65536u) % 32768u);
}
