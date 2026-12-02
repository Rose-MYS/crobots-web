/*****************************************************************************/
/*                                                                           */
/*  CROBOTS - web entry points (2026)                                        */
/*                                                                           */
/*  What the web page calls (architecture doc, part 4).  Takes the place   */
/*  of main.c's command line program in the WebAssembly build; the battle  */
/*  itself is the same code (battle.c) the terminal program uses.          */
/*                                                                           */
/*    cr_load(slot, name, source)  compile a robot into slot 0..3;           */
/*                                 0 = compiled, non-zero = errors.          */
/*                                 Loading slot 0 starts a new line-up:     */
/*                                 slots 1..3 are emptied.  Compiler        */
/*                                 messages go to stdout (the page shows    */
/*                                 them).                                   */
/*    cr_start()                   start a battle with the robots loaded    */
/*                                 in slots 0, 1, ... (stops at the first   */
/*                                 empty slot).  Can be called again for    */
/*                                 a new battle without recompiling.       */
/*    cr_step(cycles)              run the battle for up to that many       */
/*                                 cycles: 1 = still going, 0 = over        */
/*                                 (including the last missiles landing).   */
/*    cr_winner()                  after the battle: winner 0..3, -1 draw.  */
/*                                                                           */
/*****************************************************************************/

#include <stdio.h>
#include <string.h>
#include <time.h>
#include <emscripten.h>
#include "crobots.h"
#include "compiler.h"

static int loaded[MAXROBOTS];	/* slot holds a robot that compiled */
static int num_robots;		/* robots in the current battle */
static int seeded;


EMSCRIPTEN_KEEPALIVE
int cr_load(int slot, const char *name, const char *source)
{
  static const char empty[] = "\n";
  int i, first, last;

  if (slot < 0 || slot >= MAXROBOTS)
    return (-1);

  num_robots = 0;	/* loading ends any battle in progress */

  /* slot 0 starts a new line-up */
  first = slot;
  last = (slot == 0) ? MAXROBOTS - 1 : slot;
  for (i = first; i <= last; i++) {
    free_robot(i);
    init_robot(i);
    robots[i].name[0] = '\0';
    loaded[i] = 0;
  }

  if (source == NULL || source[0] == '\0')	/* fmemopen needs a size > 0 */
    source = empty;
  f_in = fmemopen((void *) source, strlen(source), "r");
  if (f_in == NULL)
    return (-1);
  f_out = stdout;
  r_debug = 0;		/* no full compile listing, as in play() */

  printf("Compiling robot source: %s\n\n", name);
  r_flag = 0;
  cur_robot = &robots[slot];
  init_comp();
  yyparse();
  reset_comp();
  fclose(f_in);

  if (r_flag) {
    printf("\n %s could not compile\n", name);
    free_robot(slot);
    init_robot(slot);
    fflush(stdout);
    return (1);
  }

  printf("\n %s compiled without errors\n", name);
  fflush(stdout);
  strncpy(robots[slot].name, name, sizeof(robots[slot].name) - 1);
  robots[slot].name[sizeof(robots[slot].name) - 1] = '\0';
  loaded[slot] = 1;
  return (0);
}


EMSCRIPTEN_KEEPALIVE
void cr_start(void)
{
  int i;

  if (!seeded) {	/* as main.c: seed from the clock, once */
    cr_srand((unsigned) ((long) time(NULL) & 0x0000ffffL));
    seeded = 1;
  }

  /* fresh state for every robot that takes part, as match() does */
  num_robots = 0;
  while (num_robots < MAXROBOTS && loaded[num_robots])
    num_robots++;
  for (i = 0; i < MAXROBOTS; i++) {
    init_robot(i);
    if (i < num_robots) {
      robot_go(&robots[i]);
      robots[i].status = ACTIVE;
    }
  }

  battle_start(num_robots);
}


EMSCRIPTEN_KEEPALIVE
int cr_step(int cycles)
{
  if (num_robots == 0)
    return (0);
  return (battle_step((long) cycles));
}


EMSCRIPTEN_KEEPALIVE
int cr_winner(void)
{
  return (battle_winner());
}
