

/*****************************************************************************/
/*                                                                           */
/*  CROBOTS                                                                  */
/*                                                                           */
/*  (C) Copyright Tom Poindexter, 1985, all rights reserved.                 */
/*                                                                           */
/*                                                                           */
/*****************************************************************************/

/* common defines */

#include <stdint.h>

/* 2026: robot values are 32-bit, as C long was in 1985: results wrap around */
/* into -2147483648 .. 2147483647 on every platform (64-bit Linux, 32-bit    */
/* WebAssembly).  Stack slots stay long: they also hold return pointers.     */
static inline long robot_wrap(long long v)
{
  uint32_t u = (uint32_t) v;		/* modulo 2^32, well defined */
  return (u <= INT32_MAX) ? (long) u : (long) ((long long) u - 4294967296LL);
}

/* note-the INIT flag (or lack of it) causes extern for all but one module */

#define ILEN      8		/* length of identifiers, also in lexanal.l */
#define MAXROBOTS 4		/* maximum number of robots */
#define CODESPACE 1000		/* maximum number of machine instructions */
#define DATASPACE 500		/* maximum number of data stack entries */
#define UPDATE_CYCLES 30  	/* number of cycles before screen update */
#define MOTION_CYCLES 15 	/* number of cycles before motion update */
#define CYCLE_LIMIT 500000L	/* limit of background cycles */
#define ROBOT_SPEED 7		/* multiplicative speed factor */
#define TURN_SPEED 50		/* maximum speed for direction change */
#define ACCEL  10		/* acceleration factor per motion cycle */

#define ACTIVE    1		/* robot active & running */
#define DEAD      0		/* dead robot */

struct robot {			/* robot context */
  int status;			/* status of robot, active or dead */
  char name[14];		/* name of robot */
  int x;			/* current x location * 100 */
  int y;			/* current y location * 100 */
  int org_x;			/* orgin x location * 100 */
  int org_y;			/* orgin y location * 100 */
  int range;			/* distance traveled on this heading * 100 */
  int last_x;			/* last plotted physical x */
  int last_y;			/* last plotted physical y */
  int speed;			/* current speed, 0 - 100 */
  int last_speed;		/* last speed, 0 - 100 */
  int accel;			/* linear acceleration / de-acceleration lag */
  int d_speed;			/* desired speed */
  int heading;			/* current heading, 0 - 359 */
  int last_heading;		/* last heading, 0 - 359 */
  int d_heading;		/* desired heading, 0 - 359 */
  int damage;			/* damage sustained, percent */
  int last_damage;		/* last damage */
  int scan;			/* current scan direction */
  int last_scan;		/* last scan direction */
  int reload;			/* number of cycles between reloading */
  int ext_count;		/* size of external pool needed */
  long *external;		/* external variable pool */
  long *local;			/* current local variables on stack */
  long *stackbase;		/* base of local & expression stack */
  long *stackend;		/* end of stack */
  long *stackptr;		/* current stack pointer, grows up */
  long *retptr;			/* return frame pointers, grow down */
  char *funcs;			/* table of function names by offset */
  struct func *code_list;	/* list of function headers */
  struct instr *code;		/* machine instructions, actually instr */
  struct instr *ip; 		/* instruction pointer */
};

struct func {			/* function header */
  struct func *nextfunc;	/* next function header in chain */
  char func_name[ILEN];		/* function name */
  struct instr *first;		/* first instruction pointer */
  int var_count;		/* number of pool variables needed */
  int par_count;		/* number of parameters expected */
};

struct instr {			/* robot machine instruction */
  char ins_type;		/* instruction type */
  union {
    long k;			/* constant value */
    short int var1;		/* variable offset, function offset, operator */
    struct instr *br;		/* false branch */
    struct {
      short int var2;		/* assignment variable offset */
      short int a_op;		/* assignment operator */
    } a;
  } u;
};


/* missile constants */
#define MIS_SPEED 500		/* how far in one motion cycle (in clicks) */
#define MIS_RANGE 700 		/* maximum missile range (see MAX_X, MAX_Y */
#define MIS_ROBOT 2		/* number of active missiles per robot */
#define AVAIL  0		/* missile available for use */
#define FLYING 1		/* missile in air */
#define EXPLODING 2		/* missile exploding on ground */
#define RELOAD 15		/* motion cycles before reload */
#define EXP_COUNT 5 		/* motion cycles for exploding missile */

struct missile {			/* active missiles */
  int stat;			/* missile status */
  int beg_x;			/* beginning x * 100 */
  int beg_y;			/* beginning y * 100 */
  int cur_x;			/* current x * 100 */
  int cur_y;			/* current y * 100 */
  int last_xx;			/* last plotted x */
  int last_yy;			/* last plotted y */
  int head;			/* heading, 0 - 359 */
  int count;			/* cycle count for exploding missiles */
  int rang;			/* range of missile */
  int curr_dist;		/* current distance from orgin * 100 */
};

#ifndef INIT
extern
#endif
struct missile missiles[MAXROBOTS][MIS_ROBOT];

#ifndef INIT
extern
#endif
struct robot *cur_robot,	/* current robot */
             robots[MAXROBOTS];	/* all robots */

#ifndef INIT
extern
#endif
int show_actions,
    r_debug,			/* debug switch */
    r_flag;			/* global flag for push/pop errors */

/* instruction types */
#define NOP    0		/* end of code marker */
#define FETCH  1		/* push(varpool(offset)) */
#define STORE  2		/* push(pop op pop) --> varpool(offset) */
#define CONST  3		/* push(constant) */
#define BINOP  4		/* pop -->y, pop -->x, push(x op y) */
#define FCALL  5		/* pop --> parmn..parm1, save ip, call */
#define RETSUB 6		/* push(returnval), restore ip */
#define BRANCH 7		/* if (pop == 0) branch --> ip*/
#define CHOP   8		/* pop --> bit bucket */
#define FRAME  9		/* frame stack pointer for call */

/* external variable flag (or'ed in or and'ed out) , also in grammar.y */
#define EXTERNAL 0x8000
/* 2026: strip the flag with "& (EXTERNAL - 1)", not "& ~EXTERNAL": with 32-bit  */
/* int, ~EXTERNAL is 0xffff7fff and keeps the sign bits of the short offset.   */

/* size of battlefield, see MIS_RANGE also. note - x and y coordinates */
/* of robots and missiles are measured in CLICKS * MAX_? */
#define CLICK 10		/* 10 clicks per meter */
#define MAX_X 1000		/* 1000 meters x axis */
#define MAX_Y 1000		/* 1000 meters y axis */

/* damage factors, percent */
#define DIRECT_HIT 10
#define NEAR_HIT   5
#define FAR_HIT    3
#define COLLISION  2
/* distance of damage factors */
#define DIRECT_RANGE 5
#define NEAR_RANGE   20
#define FAR_RANGE    40
  
/* declare the intrinsic functions, all must push a long value on the stack */
/* 2026: they return nothing (the result is pushed), so declared void */
void c_scan(void);    /* scan(degree,res);  >0 = robot distance, 0 = nothing */
void c_cannon(void);  /* cannon(degree,dist); fire cannon */
void c_drive(void);   /* drive(degree,speed); speed 0-100 in % */
void c_damage(void);  /* damage(); = current damage in % */
void c_speed(void);   /* speed(); = current speed */ 
void c_loc_x(void);   /* loc_x(); = current x location */
void c_loc_y(void);   /* loc_y(); = current y location */
void c_rand(void);    /* rand(limit); = 0 -- limit (2**15)-1 */
void c_sin(void);     /* sin(degree); = sin * 100000 */
void c_cos(void);     /* cos(degree); = cos * 100000 */
void c_tan(void);     /* tan(degree); = tan * 100000 */
void c_atan(void);    /* atan(ratio); = degree */
void c_sqrt(void);    /* sqrt(x); = square root */

/* declare instrinsic function table */
#ifndef INIT
extern
#endif
struct intrin {
  char *n;
  void (*f)(void);
} intrinsics[20]

#ifdef INIT
 = {
  {"*dummy*",	0},
  {"scan",	c_scan},
  {"cannon",	c_cannon},
  {"drive",	c_drive},
  {"damage",	c_damage},
  {"speed",	c_speed},
  {"loc_x",	c_loc_x},
  {"loc_y",	c_loc_y},
  {"rand",	c_rand},
  {"sin",	c_sin},
  {"cos",	c_cos},
  {"tan",	c_tan},
  {"atan",	c_atan},
  {"sqrt",	c_sqrt},
  {"",		0} 
 }
#endif
;

/* 2026: prototypes of functions shared between modules (K&R C had none) */

/* battle.c: the battle, run in steps (2026) */
void rand_pos(int n);
void init_robot(int i);
void free_robot(int i);
void battle_start(int num_robots);
int  battle_step(long n);
int  battle_winner(void);

/* crrand.c: portable random numbers, 0..32767 on every system (2026) */
void cr_srand(unsigned seed);
int  cr_rand(void);

/* cpu.c */
long push(long long k);
long pop(void);
void cycle(void);
void binaryop(int op);
void robot_go(struct robot *r);
void dumpvar(long *pool, int size);

/* compiler.c (used by cpu.c for debug output) */
void decinstr(struct instr *code);

/* motion.c */
long lsin(int deg);
long lcos(int deg);
void move_robots(int displ);
void move_miss(int displ);

/* display.c */
void update_disp(void);
void count_miss(int i, int j);

/* display layer: screen.c (terminal); the DOS screena.c / screend.c and the */
/* web screen_web.c implement the same eight functions                       */
void init_disp(void);
void end_disp(void);
void draw_field(void);
void plot_robot(int n);
void plot_miss(int r, int n);
void plot_exp(int r, int n);
void robot_stat(int n);
void show_cycle(long l);
void show_scan(int n, int degree, int resolution, int range);
void show_fire(int n, int degree, int range, int launched);

/* end of crobots.h header */
