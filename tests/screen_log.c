/*****************************************************************************/
/*                                                                           */
/*  CROBOTS - text log display layer (2026, for testing)                     */
/*                                                                           */
/*  Implements the same eight display functions as screen.c, but writes     */
/*  each call as one line of plain text instead of drawing with curses.     */
/*  The output depends only on the game state, never on terminal timing,    */
/*  so two builds can be compared byte for byte.  Build: make crobots-log   */
/*                                                                           */
/*****************************************************************************/

#include <stdio.h>
#include "crobots.h"

void init_disp(void)
{
  printf("INIT\n");
  draw_field();
}

void end_disp(void)
{
  printf("END\n");
}

void draw_field(void)
{
  printf("FIELD\n");
}

void plot_robot(int n)
{
  printf("R %d x=%d y=%d\n", n, robots[n].x, robots[n].y);
}

void plot_miss(int r, int n)
{
  printf("M %d.%d x=%d y=%d\n", r, n, missiles[r][n].cur_x, missiles[r][n].cur_y);
}

void plot_exp(int r, int n)
{
  printf("E %d.%d x=%d y=%d count=%d\n", r, n,
         missiles[r][n].cur_x, missiles[r][n].cur_y, missiles[r][n].count);
}

void robot_stat(int n)
{
  printf("S %d status=%d damage=%d speed=%d heading=%d scan=%d\n", n,
         robots[n].status, robots[n].damage, robots[n].speed,
         robots[n].heading, robots[n].scan);
}

void show_scan(int n, int degree, int resolution, int range)
{
  printf("SCAN %d deg=%d res=%d range=%d\n", n, degree, resolution, range);
}

void show_fire(int n, int degree, int range, int launched)
{
  printf("FIRE %d deg=%d range=%d launched=%d\n", n, degree, range, launched);
}

void show_cycle(long l)
{
  printf("C %ld\n", l);
}
