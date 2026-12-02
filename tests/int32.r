/* int32.r - checks that robot values behave as 32-bit longs (as in 1985).   */
/* Not a fighting robot: run it with "crobots -d tests/int32.r".  After each */
/* case, "t = r == 0" makes the debug trace print r as the x of the compare. */
/* Expected values of r, in order:                                          */
/*   1  2147483647 + 1       -> -2147483648                                 */
/*   2  -2147483648 - 1      ->  2147483647                                 */
/*   3  65536 * 65536        ->  0                                          */
/*   4  -2147483648 / -1     -> -2147483648                                 */
/*   5  7 % 0                ->  0   (crashed the 1985 code)                */
/*   6  1 << 31              -> -2147483648                                 */
/*   7  1 << 32              ->  0                                          */
/*   8  -8 >> 40             -> -1                                          */
/*   9  4294967297           ->  1   (constant wraps)                       */
/*  10  -(-2147483648)       -> -2147483648                                 */
/*  11  100000 * 100000      ->  1410065408                                 */

main()
{
  int r, t, m, z;

  z = 0;
  m = 2147483647;
  r = m + 1;              t = r == 0;
  r = (m + 1) - 1;        t = r == 0;
  r = 65536 * 65536;      t = r == 0;
  r = (m + 1) / -1;       t = r == 0;
  r = 7 % z;              t = r == 0;
  r = 1 << 31;            t = r == 0;
  r = 1 << 32;            t = r == 0;
  r = -8 >> 40;           t = r == 0;
  r = 4294967297;         t = r == 0;
  r = -(m + 1);           t = r == 0;
  r = 100000 * 100000;    t = r == 0;

  while (1)
    ;
}
