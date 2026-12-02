/*****************************************************************************/
/*                                                                           */
/*  CROBOTS - web display layer (2026)                                       */
/*                                                                           */
/*  The same eight display functions as screen.c, but instead of drawing    */
/*  with curses each update is handed to the web page's JavaScript, which   */
/*  draws it on a canvas.  Only for the WebAssembly build (emcc).           */
/*                                                                           */
/*  JavaScript functions the page must define (architecture doc, part 4):   */
/*    crDrawRobot(n, x, y, damage, heading, speed, scan)                     */
/*    crDrawMissile(r, n, x, y)                                              */
/*    crExplosion(r, n, x, y)                                                */
/*    crCycle(c)                                                             */
/*  x and y are in meters, 0..999; robot n is 0..3, missile n is 0..1.      */
/*  A robot with damage 100 is dead (the engine sets 100 on every death).   */
/*                                                                           */
/*  Order of calls: each display update calls crCycle (if the battle is     */
/*  still on) and then reports every live robot and every missile.  While   */
/*  the last missiles land after the battle, there is no crCycle.  Robots   */
/*  are also reported when they are hit.  A missile that is not reported    */
/*  in an update has landed and its explosion is over.                      */
/*                                                                           */
/*****************************************************************************/

#include <emscripten.h>
#include "crobots.h"

EM_JS(void, js_robot, (int n, int x, int y, int damage, int heading,
                       int speed, int scan), {
  crDrawRobot(n, x, y, damage, heading, speed, scan);
});

EM_JS(void, js_missile, (int r, int n, int x, int y), {
  crDrawMissile(r, n, x, y);
});

EM_JS(void, js_explosion, (int r, int n, int x, int y), {
  crExplosion(r, n, x, y);
});

EM_JS(void, js_scan, (int n, int degree, int resolution, int range), {
  crScan(n, degree, resolution, range);
});

EM_JS(void, js_fire, (int n, int degree, int range, int launched), {
  crFire(n, degree, range, launched);
});

EM_JS(void, js_cycle, (int c), {
  crCycle(c);
});


/* the page draws its own field and keeps its own state */

void init_disp(void)
{
}

void end_disp(void)
{
}

void draw_field(void)
{
}


/* plot_robot is always followed by robot_stat, which reports everything */

void plot_robot(int n)
{
  (void) n;
}

void robot_stat(int n)
{
  js_robot(n, robots[n].x / CLICK, robots[n].y / CLICK, robots[n].damage,
           robots[n].heading, robots[n].speed, robots[n].scan);
}

void show_scan(int n, int degree, int resolution, int range)
{
  robot_stat(n);
  js_scan(n, degree, resolution, range);
}

void show_fire(int n, int degree, int range, int launched)
{
  if (launched)
    robot_stat(n);
  js_fire(n, degree, range, launched);
}

void plot_miss(int r, int n)
{
  js_missile(r, n, missiles[r][n].cur_x / CLICK, missiles[r][n].cur_y / CLICK);
}

void plot_exp(int r, int n)
{
  js_explosion(r, n, missiles[r][n].cur_x / CLICK, missiles[r][n].cur_y / CLICK);
}

void show_cycle(long l)
{
  js_cycle((int) l);
}
