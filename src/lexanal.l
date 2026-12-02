%array
%option never-interactive
%x LINE_COMMENT
D			[0-9]
L			[a-zA-Z_]

%{

/*****************************************************************************/
/*                                                                           */
/*  CROBOTS                                                                  */
/*                                                                           */
/*  (C) Copyright Tom Poindexter, 1985, all rights reserved.                 */
/*                                                                           */
/*                                                                           */
/*****************************************************************************/

/* lexical analyzer for crobots */

#include <stdlib.h>
#include "tokens.h"
#include "crobots.h"
#include "compiler.h"

/* redefine i/o */
/* 2026: flex reads its input through YY_INPUT (not the input() macro as      */
/* 1985 lex did), and comment() must use flex's own input()/unput() so it     */
/* sees the characters flex has already buffered.  Route YY_INPUT to f_in.   */
#define YY_INPUT(buf,result,max_size) \
	{ int c_ = lexgetc(); result = (c_ == 0) ? YY_NULL : (buf[0] = c_, 1); }
#undef 	output
#define output(c)	lexputc(c)
#undef ECHO
#define ECHO fprintf(f_out,"%s",yytext)

/* 2026: prototypes of the lexer's own routines */
void comment(void);
void count(void);
int  lexgetc(void);
void lexungetc(int c);
void lexputc(int c);

%}

%%
"/*"			{ comment(); }
"//"                    { count(); BEGIN(LINE_COMMENT); }
<LINE_COMMENT>[^\n]{1,256} { count(); }
<LINE_COMMENT>\n       { count(); BEGIN(INITIAL); }

"auto"			{ count(); return(AUTO); }
"break"			{ count(); return(BREAK); }
"else"			{ count(); return(ELSE); }
"extern"		{ count(); return(EXTERN); }
"for"			{ count(); return(FOR); }
"if"			{ count(); return(IF); }
"int"			{ count(); return(INT); }
"bool"                  { count(); return(INT); }
"true"                  { count(); kk = 1; return(CONSTANT); }
"false"                 { count(); kk = 0; return(CONSTANT); }
"long"			{ count(); return(LONG); }
"register"		{ count(); return(REGISTER); }
"return"		{ count(); return(RETURN); }
"while"			{ count(); return(WHILE); }

{L}({L}|{D})*		{ count(); 
				strncpy(last_ident,yytext,ILEN-1);
				last_ident[ILEN-1] = '\0';
				return(IDENTIFIER); }

{D}+     		{ count(); 
				kk = robot_wrap(strtoll(yytext,NULL,10));  /* 2026: 32-bit */
				return(CONSTANT); }

">>="			{ count(); return(RIGHT_ASSIGN); }
"<<="			{ count(); return(LEFT_ASSIGN); }
"+="			{ count(); return(ADD_ASSIGN); }
"-="			{ count(); return(SUB_ASSIGN); }
"*="			{ count(); return(MUL_ASSIGN); }
"/="			{ count(); return(DIV_ASSIGN); }
"%="			{ count(); return(MOD_ASSIGN); }
"&="			{ count(); return(AND_ASSIGN); }
"^="			{ count(); return(XOR_ASSIGN); }
"|="			{ count(); return(OR_ASSIGN); }
">>"			{ count(); return(RIGHT_OP); }
"<<"			{ count(); return(LEFT_OP); }
"++"			{ count(); return(INC_OP); }
"--"			{ count(); return(DEC_OP); }
"&&"			{ count(); return(AND_OP); }
"||"			{ count(); return(OR_OP); }
"<="			{ count(); return(LE_OP); }
">="			{ count(); return(GE_OP); }
"=="			{ count(); return(EQ_OP); }
"!="			{ count(); return(NE_OP); }
";"			{ count(); return(';'); }
"{"			{ count(); return('{'); }
"}"			{ count(); return('}'); }
","			{ count(); return(','); }
"="			{ count(); return('='); }
"("			{ count(); return('('); }
")"			{ count(); return(')'); }
"."			{ count(); return('.'); }
"&"			{ count(); return('&'); }
"!"			{ count(); return('!'); }
"~"			{ count(); return('~'); }
"-"			{ count(); return('-'); }
"+"			{ count(); return('+'); }
"*"			{ count(); return('*'); }
"/"			{ count(); return('/'); }
"%"			{ count(); return('%'); }
"<"			{ count(); return('<'); }
">"			{ count(); return('>'); }
"^"			{ count(); return('^'); }
"|"			{ count(); return('|'); }

[ \t\v\n\f]		{ count(); }
.			{ /* ignore bad characters */ }

%%

/* 2026: drop anything flex still has buffered from the previous file, e.g. */
/* when a compile stopped at a syntax error before reaching the end        */
void lex_reset(void)
{
	BEGIN(INITIAL);
	YY_FLUSH_BUFFER;
}

int yywrap(void)
{
	return(1);
}

void comment(void)
{
	char c, c1;

	output('/');
	output('*');

loop:
	while ((c = input()) != '*' && c != 0)
		output(c);

	if ((c1 = input()) != '/' && c != 0)
	{
		unput(c1);
		goto loop;
	}

	if (c != 0) {
		output('*');
		output(c1);
	}
}


void count(void)
{
	int i;

	for (i = 0; yytext[i] != '\0'; i++)
		if (yytext[i] == '\n')
			column = 0;
		else if (yytext[i] == '\t')
			column += 8 - (column % 8);
		else
			column++;

	ECHO;
}


/* the i/o routines depend on f_in and f_out to be opened elsewhere */

int lexgetc(void)
{
  int c;
  c = fgetc(f_in);
  return ((c == EOF) ? 0 : c);
}

void lexungetc(int c)
{
  ungetc(c,f_in);
}

void lexputc(int c)
{
  fputc(c,f_out);
}

/* these two dummy routines for lex's debug options */
void allprint(void) {}

void sprint(void) {} 

