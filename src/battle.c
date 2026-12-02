/*****************************************************************************/
/*                                                                           */
/*  CROBOTS                                                                  */
/*                                                                           */
/*  (C) Copyright Tom Poindexter, 1985, all rights reserved.                 */
/*                                                                           */
/*                                                                           */
/*****************************************************************************/

/* battle.c - the battle itself, shared by the terminal program (main.c) and */
/* the web page (web_main.c).  2026: moved here unchanged from main.c, so    */
/* that the web build can use it without main.c's command line program.     */

#include <stdio.h>
#include <stdlib.h>

/* INIT causes externals in crobots.h to have storage, & init intrinsic table */
#define INIT 1
#include "crobots.h"

/* files declared in compiler.h */
FILE *f_in;
FILE *f_out;


/* 2026: the battle loop of play(), split into start / step / winner so   */
/* that a caller such as the web page can run a battle a few cycles at a  */
/* time.  Running it in any size of steps gives exactly the same battle.  */

static int  b_num_robots;	/* robots in this battle */
static int  b_robotsleft;	/* robots alive at the start of the last round */
static int  b_movement;		/* rounds until the next motion update */
static int  b_display;		/* rounds until the next display update */
static long b_cycles;		/* cycle count shown on the display */


/* battle_start - place the robots, draw the field, reset the counters */

void battle_start(int num_robots)
{
  show_actions = 1;
  b_num_robots = num_robots;
  rand_pos(num_robots);

  init_disp();
  update_disp();
  b_movement = MOTION_CYCLES;
  b_display = UPDATE_CYCLES;
  b_robotsleft = num_robots;
  b_cycles = 0L;
}


/* missiles_flying - is any missile still in the air? */

static int missiles_flying(void)
{
  int i, j;

  for (i = 0; i < b_num_robots; i++)
    for (j = 0; j < MIS_ROBOT; j++)
      if (missiles[i][j].stat == FLYING)
        return (1);
  return (0);
}


/* battle_step - run up to n rounds; in each round every live robot runs  */
/*   one instruction.  Once one robot (or none) is left, flying missiles  */
/*   are allowed to land; each such motion update counts MOTION_CYCLES    */
/*   rounds.  Returns 1 while the battle goes on, 0 when it is over.      */

int battle_step(long n)
{
  int i;

  while (n > 0) {
    if (b_robotsleft > 1) {
      /* multi-tasker; give each robot one cycle per loop */
      b_robotsleft = 0;
      for (i = 0; i < b_num_robots; i++) {
        if (robots[i].status == ACTIVE) {
          b_robotsleft++;
          cur_robot = &robots[i];
          cycle();
        }
      }

      /* is it time to update motion? */
      if (--b_movement <= 0) {
        b_movement = MOTION_CYCLES;
        move_robots(1);
        move_miss(1);
      }
      /* is it time to update display */
      if (--b_display <= 0) {
        b_display = UPDATE_CYCLES;
        b_cycles += UPDATE_CYCLES;
        show_cycle(b_cycles);
        update_disp();
      }
      n--;
    } else if (missiles_flying()) {
      /* allow any flying missiles to explode */
      move_robots(1);
      move_miss(1);
      update_disp();
      n -= MOTION_CYCLES;
    } else
      return (0);
  }
  return (b_robotsleft > 1 || missiles_flying());
}


/* battle_winner - number of the surviving robot (0..3), or -1 for a draw */

int battle_winner(void)
{
  int i;

  for (i = 0; i < MAXROBOTS; i++)
    if (robots[i].status == ACTIVE)
      return (i);
  return (-1);
}


/* rand_pos - randomize the starting robot postions */
/*           dependent on MAXROBOTS <= 4 */
/*            put robots in separate quadrant */

void rand_pos(int n)
{
  int i, k;
  int quad[4];

  for (i = 0; i < 4; i++) {
    quad[i] = 0;
  }

  /* get a new quadrant */
  for (i = 0; i < n; i++) {
    k = cr_rand() % 4;
    if (quad[k] == 0) 
      quad[k] = 1;
    else {
      while (quad[k] != 0) {
	if (++k == 4)
	  k = 0;
      }
      quad[k] = 1;
    }
    robots[i].org_x = robots[i].x = 
       (cr_rand() % (MAX_X * CLICK / 2)) + ((MAX_X * CLICK / 2) * (k%2));
    robots[i].org_y = robots[i].y = 
       (cr_rand() % (MAX_Y * CLICK / 2)) + ((MAX_Y * CLICK / 2) * (k<2));
  }
}



/* init a robot */
void init_robot(int i)
{
  register int j;

  robots[i].status = DEAD;
  robots[i].x = 0;
  robots[i].y = 0;
  robots[i].org_x = 0;
  robots[i].org_y = 0;
  robots[i].range = 0;
  robots[i].last_x = -1;
  robots[i].last_y = -1;
  robots[i].speed = 0;
  robots[i].last_speed = -1;
  robots[i].accel = 0;
  robots[i].d_speed = 0;
  robots[i].heading = 0;
  robots[i].last_heading = -1;
  robots[i].d_heading = 0;
  robots[i].damage = 0;
  robots[i].last_damage = -1;
  robots[i].scan = 0;
  robots[i].last_scan = -1;
  robots[i].reload = 0;
  for (j = 0; j < MIS_ROBOT; j++) {
    missiles[i][j].stat = AVAIL;
    missiles[i][j].last_xx = -1;
    missiles[i][j].last_yy = -1;
  }
}



/* free_robot - frees any allocated storage in a robot */

void free_robot(int i)
{
  struct func *temp;

  if (robots[i].funcs != (char *) 0)
    free(robots[i].funcs);
  robots[i].funcs = (char *) 0;	/* 2026: safe to free again */

  if (robots[i].code != (struct instr *) 0)
    free(robots[i].code);
  robots[i].code = (struct instr *) 0;	/* 2026: safe to free again */

  if (robots[i].external != (long *) 0)
    free(robots[i].external);
  robots[i].external = (long *) 0;	/* 2026: safe to free again */

  if (robots[i].stackbase != (long *) 0)
    free(robots[i].stackbase);
  robots[i].stackbase = (long *) 0;	/* 2026: safe to free again */

  while (robots[i].code_list != (struct func *) 0) {
    temp = robots[i].code_list;
    robots[i].code_list = temp->nextfunc;
    free(temp);
  }

}


/* end of battle.c */
