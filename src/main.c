

/*****************************************************************************/
/*                                                                           */
/*  CROBOTS                                                                  */
/*                                                                           */
/*  (C) Copyright Tom Poindexter, 1985, all rights reserved.                 */
/*                                                                           */
/*                                                                           */
/*****************************************************************************/

/* main.c - top level controller */


#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* INIT causes externals in crobots.h to have storage, & init intrinsic table */
#include "crobots.h"
#include "compiler.h"

#ifdef UNIX
#include <signal.h>
void catch_int(int sig);
#endif

/* 2026: functions used only in this file (static: ncurses also has a trace()) */
static void comp(char *f[], int n);
static void play(char *f[], int n);
static void match(int m, long l, char *f[], int n);
static void trace(char *f);
#ifdef LATTICE
int _stack = 6000;  /* Lattice C: give more stack than default of 2048 */
#endif


char *version   = "CROBOTS - version 1.1, December, 1985\n";
char *copyright = "Copyright 1985 by Tom Poindexter, All rights reserved.\n";


int main(int argc, char *argv[])
{
  long limit = CYCLE_LIMIT;
  int matches = 0;
  int comp_only = 0;
  int debug_only = 0;
  int i;
  int num_robots = 0;
  char *files[MAXROBOTS];
  char *prog;
  unsigned seed;
  long cur_time;


  /* print version, copyright notice, GPL notice */

  fprintf(stderr,"\n");
  fputs(version,stderr);
  fputs(copyright,stderr);
  fprintf(stderr,"\n     CROBOTS - fighting robots C compiler and virtual computer\n");
  fprintf(stderr,"       distributed under the GNU GPL, version 2.\n");
  fprintf(stderr,"\n");
  fprintf(stderr,"Press <enter> to continue......");
  getchar();
  fprintf(stderr,"\n");

  /* init robots */
  for (i = 0; i < MAXROBOTS; i++) {
    init_robot(i);
    robots[i].name[0] = '\0';
  }


  /* seed the random number generator */
  cur_time = (long) time(NULL);
  seed = (unsigned) (cur_time & 0x0000ffffL);
  cr_srand(seed);

#ifdef UNIX
  prog = argv[0];
#else
  prog = "crobots";
#endif

  /* parse the command line */
  for (i = 1; --argc; i++) {

    if (argv[i][0] == '-') {

      switch (argv[i][1]) {
       
	/* limit number of cycles in a match */
	case 'l':
	case 'L':
	  limit = atol((argv[i])+2);
	  break;

	/* run multiple matches */
        case 'm':
        case 'M':
	  matches = atoi((argv[i])+2);
	  break;
	   
	/* compile only flag */
        case 'c':
        case 'C':
          comp_only = 1;
	  break;

	/* debug one robot */
        case 'd':
        case 'D':
          debug_only = 1;
	  break;

	default:
	  break;
      }

    } else { 	/* a file name, check for existence */

      if (num_robots < MAXROBOTS) {
	if ((f_in = fopen(argv[i],"r")) != (FILE *) NULL) {
	  fclose(f_in);
	  files[num_robots] = argv[i];
	  num_robots++;
	} else {
	  fprintf(stderr,"%s: robot source file `%s' not found\n",prog,
		  argv[i]);
          printf("Press <enter> to continue......");
          getchar();
          printf("\n");
	}
      } else {
	fprintf(stderr,"%s: extra robot source `%s' ignored\n",prog,argv[i]);
      }
    }
	
  }

  /* make sure there is at least one robot at this point */
  if (num_robots == 0) {
    fprintf(stderr,"%s: no robot source files\n",prog);
    exit(1);
  }

  /* now, figure out what to do */

  /* compile only */
  if (comp_only) {
    comp(files,num_robots);
  }
  else 

    /* debug the first robot listed */
    if (debug_only) {
      trace(files[0]); /* trace only first source */
    }
    else

      /* run a series of matches */
      if (matches != 0) {
	if (num_robots < 2) {	/* if only one robot, make it fight itself */
	  fprintf(stderr,"%s: only one robot?, cloning a second from %s.\n",
		  prog,files[0]);
	  num_robots++;
	  files[1] = files[0];
	}
	match(matches,limit,files,num_robots);
      }

      /* play with full display */
      else {
	if (num_robots < 2) {
	  fprintf(stderr,"%s: only one robot?, cloning a second from %s.\n",
		  prog,files[0]);
	  num_robots++;
	  files[1] = files[0];
	}
	play(files,num_robots);
      }
	
  /* all done */ 
  exit(0);

}


/* comp - only compile the files with full info */

static void comp(char *f[], int n)
{
  int i;

  f_out = stdout;
  r_debug = 1;  /* turns on full compile info */

  for (i = 0; i < n; i++) {
    fprintf(f_out,"Compiling robot source: %s\n\n",f[i]);
    f_in = fopen(f[i],"r");

    /* compile the robot */
    r_flag = 0;
    cur_robot = &robots[i];
    init_comp();	/* initialize the compiler */
    yyparse();		/* start compiling */
    reset_comp();	/* reset compiler and complete robot */
    fclose(f_in);

    /* check r_flag for compile errors */
    if (r_flag) {
      fprintf(stdout,"\n%s could not compile\n\n",f[i]);
    } else {
      fprintf(stdout,"\n%s compiled without errors\n\n",f[i]);
    }
    if (i < n-1) {
      fprintf(stdout,"\n\n\nPress <enter> to continue.\n");
      getchar();
    }
  }
}


/* rounds per battle_step() call in play(); any value gives the same battle */
/* (tests build with other values to prove it)                              */
#ifndef PLAY_STEP
#define PLAY_STEP UPDATE_CYCLES
#endif

/* play - watch the robots compete */

static void play(char *f[], int n)
{
  int num_robots = 0;
  int i;
  char *s;

  f_out = stdout;
  r_debug = 0;  /* turns off full compile info */

  for (i = 0; i < n; i++) {
    fprintf(f_out,"Compiling robot source: %s\n\n",f[i]);
    f_in = fopen(f[i],"r");

    /* compile the robot */
    r_flag = 0;
    cur_robot = &robots[num_robots];

    init_comp();	/* initialize the compiler */
    yyparse();		/* start compiling */
    reset_comp();	/* reset compiler and complete robot */
    fclose(f_in);

    /* check r_flag for compile errors */
    if (r_flag) {
      fprintf(stdout,"\n %s could not compile\n",f[i]);
      free_robot(num_robots);
    } else {
      fprintf(stdout,"\n %s compiled without errors\n",f[i]);
      /* get last part of file name */
#ifdef UNIX
      s = strrchr(f[i],'/');
#else
      if (*f[i]+1 == ':')   	/* drive specified? */
	f[i] = f[i] + 2;	/* yes, skip it */
      s = strrchr(f[i],'\\');
#endif
      if (s == (char *) NULL)
        s = f[i];
      strcpy(robots[num_robots].name,s);
      robot_go(&robots[num_robots]);
      num_robots++;
    }
    fprintf(stdout,"\n\nPress <enter> to continue.\n");
    getchar();
  }

  if (num_robots < 2) {
    fprintf(stdout,"\n\nCannot play without at least 2 good robots.\n\n");
    exit(1);
  }

#ifdef UNIX
  /* catch interrupt */
  if (signal(SIGINT,SIG_IGN) != SIG_IGN)
    signal(SIGINT,catch_int);
#endif

  /* 2026: the battle loop now lives in battle_start/battle_step/battle_winner */
  battle_start(num_robots);
  while (battle_step(PLAY_STEP))
    ;

  i = battle_winner();
  if (i >= 0) {
    fprintf(stdout,"\r\nAnd the winner is: ");
    fprintf(stdout,"(%d) %s\r\n",i+1,robots[i].name);
  } else {
    fprintf(stdout,"\r\nIt's a draw\r\n");
  }

  end_disp();
  exit(0);

}




/* match - run a series of matches */

static void match(int m, long l, char *f[], int n)
{
  int num_robots = 0;
  int robotsleft;
  int m_count;
  int movement;
  int i, j, k;
  int wins[MAXROBOTS];
  int ties[MAXROBOTS];
  long c;
  char *s;

#ifdef UNIX
  f_out = fopen("/dev/null","w");
#else
  f_out = fopen("nul:","w");
#endif
  r_debug = 0;  /* turns off full compile info */

  for (i = 0; i < n; i++) {
    wins[i] = 0;
    ties[i] = 0;
    fprintf(stderr,"Compiling robot source: %s\n",f[i]);
    f_in = fopen(f[i],"r");

    /* compile the robot */
    r_flag = 0;
    cur_robot = &robots[num_robots];

    /* compile the robot */
    init_comp();
    yyparse();
    reset_comp();
    fclose(f_in);

    /* check r_flag for compile errors */
    if (r_flag) {
      fprintf(stderr,"\n %s could not compile\n",f[i]);
      free_robot(num_robots);
    } else {
      fprintf(stderr,"\n %s compiled without errors\n",f[i]);
      /* get last part of file name */
#ifdef UNIX
      s = strrchr(f[i],'/');
#else
      s = strrchr(f[i],'\\');
#endif
      if (s == (char *) NULL)
        s = f[i];
      strcpy(robots[num_robots].name,s);
      num_robots++;
    }
  }

  fclose(f_out);

  if (num_robots < 2) {
    fprintf(stderr,"\n\nCannot play without at least 2 robots.\n\n");
    exit(1);
  }

  fprintf(stderr,"\nMatch play starting.\n\n");
  for (m_count = 1; m_count <= m; m_count++) {

    printf("\nMatch %6d: ",m_count);
    for (i = 0; i < num_robots; i++) {
      init_robot(i);
      robot_go(&robots[i]);
      robots[i].status = ACTIVE;
    }
    rand_pos(num_robots);
    movement = MOTION_CYCLES;
    robotsleft = num_robots;
    c = 0L;
    while (robotsleft > 1 && c < l) {
      robotsleft = 0;
      for (i = 0; i < num_robots; i++) {
	if (robots[i].status == ACTIVE) {
	  robotsleft++;
	  cur_robot = &robots[i];
	  cycle();
	} 
      }
      if (--movement == 0) {
	c += MOTION_CYCLES;
	movement = MOTION_CYCLES;
	move_robots(0);
	move_miss(0);
#ifdef DOS
        kbhit();  /* check keyboard so ctrl-break can work */
#endif
	for (i = 0; i < num_robots; i++) {
	  for (j = 0; j < MIS_ROBOT; j++) {
	    if (missiles[i][j].stat == EXPLODING) {
	      count_miss(i,j);
	    }
	  }
	}
      }
    }

    /* allow any flying missiles to explode */
    while (1) {
      k = 0;
      for (i = 0; i < num_robots; i++) {
	for (j = 0; j < MIS_ROBOT; j++) {
	  if (missiles[i][j].stat == FLYING) {
	    k = 1;
	  }
	}
      }
      if (k) {
	move_robots(0);
	move_miss(0);
      } 
      else  
	break;
    }

    printf(" cycles = %ld:\n  Survivors:\n",c);

    k = 0;
    for (i = 0; i < num_robots; i++) {
      if (robots[i].status == ACTIVE) {
	printf("   (%d)%14s: damage=%% %d  ",i+1,robots[i].name,
		robots[i].damage);
	if (i == 1)
	  printf("\n");
	else
	  printf("\t");
	k++;
      }
    }

    if (k == 0) {
      printf("mutual destruction\n");
    } else {
      printf("\n");
    }

    printf("  Cumulative score:\n");
    for (i = 0; i < n; i++) {
      if (robots[i].status == ACTIVE) {
	if (k == 1)
	  wins[i]++;
	else
	  ties[i]++;
      }
      printf("   (%d)%14s: wins=%d ties=%d  ",i+1,robots[i].name,
	      wins[i],ties[i]);
      if (i == 1)
	printf("\n");
      else
	printf("\t");
    }
    printf("\n");
  }

  fprintf(stderr,"\nMatch play finished.\n\n");
  exit(0);

}


/* trace - compile and run the robot in debug mode */

static void trace(char *f)
{
  int c = 1; 

  r_debug = 1; /* turns on debugging in cpu */
  f_in = fopen(f,"r");
  f_out= stdout;

  /* compile the robot */
  r_flag = 0;
  cur_robot = &robots[0];
  init_comp();
  yyparse();
  reset_comp();

  /* check r_flag for compile errors */
  if (r_flag) {
    fprintf(stderr," %s could not compile\n",f);
    exit(1);
  }
  else
    robot_go(&robots[0]);

  /* randomly place robot */
  robots[0].x = cr_rand() % MAX_X * 100;
  robots[0].y = cr_rand() % MAX_Y * 100;

  /* setup a dummy robot at the center */
  robots[1].x = MAX_X / 2 * 100;
  robots[1].y = MAX_Y / 2 * 100;
  robots[1].status = ACTIVE;

  cur_robot = &robots[0];

  fprintf(stdout,"\n\nReady to debug, use `d' to dump robot info, `q' to quit.\n\n");

  while (c) {  
    cycle();

    /* r_flag set by hitting 'q' in cycle()'s debug mode */
    if (r_flag)
      c = 0;
    move_robots(0);
    move_miss(0);
  }

}




#ifdef UNIX
/* catch_int - catch the interrupt signal and die, cleaning screen */

void catch_int(int sig)
{
  (void) sig;
/* 
  int i;
  for (i = 0; i < MAXROBOTS; i++) {
    cur_robot = &robots[i];
      printf("\nrobot: %d",i);
      printf("\tstatus......%d",cur_robot->status);
      printf("\nx...........%5d",cur_robot->x);
      printf("\ty...........%5d",cur_robot->y);
      printf("\norg_x.......%5d",cur_robot->org_x);
      printf("\torg_y.......%5d",cur_robot->org_y);
      printf("\nrange.......%5d",cur_robot->range);
      printf("\tspeed.......%5d",cur_robot->speed);
      printf("\nd_speed.....%5d",cur_robot->d_speed);
      printf("\theading.....%5d",cur_robot->heading);
      printf("\nd_heading...%5d",cur_robot->d_heading);
      printf("\tdamage......%5d",cur_robot->damage);
      printf("\nmiss[0]stat.%5d",missiles[cur_robot-&robots[0]][0].stat);
      printf("\tmiss[1]stat.%5d",missiles[cur_robot-&robots[0]][1].stat);
      printf("\nmiss[0]head.%5d",missiles[cur_robot-&robots[0]][0].head);
      printf("\tmiss[1]head.%5d",missiles[cur_robot-&robots[0]][1].head);
      printf("\nmiss[0]x....%5d",missiles[cur_robot-&robots[0]][0].cur_x);
      printf("\tmiss[1]y....%5d",missiles[cur_robot-&robots[0]][1].cur_y);
      printf("\nmiss[0]dist.%5d",missiles[cur_robot-&robots[0]][0].curr_dist);
      printf("\tmiss[1]dist.%5d",missiles[cur_robot-&robots[0]][1].curr_dist);
      printf("\n\n");
  }
*/
  if (!r_debug)
    end_disp();
  exit(0);
}
#endif

#ifdef DOS

/* not quite the unix time() function, but gets the job done */

long time(long *x)
{
  struct {
    short ax,bx,cx,dx,si,di;
  } regs;
  int intno = 0x21;	/* dos call */
  long value;

  regs.ax = 0x2c00;   	/* ah = function 2C, get time */

  int86(intno,&regs,&regs);

  value = regs.cx;
  value <<= 16;		/* shift into high part */
  value |= regs.dx;	/* low part */

  return (value);
}

#endif


/* end of main.c */
