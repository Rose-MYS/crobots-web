# Makefile for modern Linux (GNU make + gcc + bison + flex)
# Added 2026 for the CROBOTS web port. The original 1985 makefile.unx is kept unchanged.
#
#   make            build ./crobots
#   make test       build and run the regression test (needs faketime)
#   make crobots-log  text-only build: the display layer writes each frame
#                   as text (../tests/screen_log.c), for byte-exact tests
#   make web        WebAssembly build for the web page (needs emcc, python3):
#                   ../web/crobots.js (engine, wasm inside), ../web/robots.js
#                   (the sample robots), ../web/crobots-doc.txt (the manual)
#   make web-test   run the WebAssembly engine in node and compare its battle,
#                   frame by frame, with the Linux build (needs node)
#   make clean      remove build output
#
# Notes
# - The code was modernized to ANSI C (prototypes, no implicit int) and builds
#   warning-free with -Wall -Wextra under C17 and C23.
# - grammar.c / lexanal.c / tokens.h are regenerated with bison and flex into build/.
#   The shipped copies came from 1985 yacc/lex (tokens numbered from 257; bison
#   numbers from 258), so they must not be mixed with the regenerated ones.
# - All sources are copied into build/ before compiling, because #include "tokens.h"
#   looks next to the .c file first and would otherwise pick up the old src/tokens.h.

CC      ?= gcc
CFLAGS  ?= -O2 -Wall -Wextra -DUNIX
LIBS     = -lm -lncurses
YACC     = bison -y -Wno-yacc
LEX      = flex
B        = build

HDRS = $(B)/crobots.h $(B)/compiler.h $(B)/tokens.h
OBJS = $(addprefix $(B)/,main.o battle.o grammar.o lexanal.o compiler.o cpu.o intrins.o \
                         display.o screen.o motion.o crrand.o)

all: crobots

crobots: $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $@ $(LIBS)

$(B):
	mkdir -p $(B)

$(B)/grammar.c $(B)/tokens.h &: grammar.y | $(B)
	$(YACC) -d -o $(B)/grammar.c grammar.y
	cp $(B)/grammar.h $(B)/tokens.h

$(B)/lexanal.c: lexanal.l | $(B)
	$(LEX) -o $@ lexanal.l

$(B)/%.c: %.c | $(B)
	cp $< $@

$(B)/%.h: %.h | $(B)
	cp $< $@

$(B)/%.o: $(B)/%.c $(HDRS)
	$(CC) $(CFLAGS) -c $< -o $@

LOG_OBJS = $(filter-out $(B)/screen.o,$(OBJS)) $(B)/screen_log.o

crobots-log: $(LOG_OBJS)
	$(CC) $(CFLAGS) $(LOG_OBJS) -o $@ -lm

$(B)/screen_log.c: ../tests/screen_log.c | $(B)
	cp $< $@

# --- WebAssembly build (2026) --------------------------------------------
# Same engine sources, compiled with emcc; web_main.c replaces main.c and
# screen_web.c replaces screen.c.  The page needs no server: the wasm is
# inside crobots.js (SINGLE_FILE), so index.html also works from disk.

EMCC     = emcc
EMFLAGS  = -O2 -Wall -Wextra
W        = $(B)/web
WEBDIR   = ../web
WEB_CORE = $(addprefix $(W)/,battle.o grammar.o lexanal.o compiler.o cpu.o intrins.o \
                             display.o motion.o crrand.o web_main.o)
WEB_LINK = -sALLOW_MEMORY_GROWTH=1 -sSTACK_SIZE=1048576 \
           -sEXPORTED_FUNCTIONS=_cr_load,_cr_start,_cr_step,_cr_winner,_malloc,_free \
           -sEXPORTED_RUNTIME_METHODS=stringToNewUTF8 \
           -sMODULARIZE=1 -sEXPORT_NAME=createCrobots
ROBOTS   = rabbit.r sniper.r rook.r counter.r

$(W):
	mkdir -p $(W)

$(W)/%.o: $(B)/%.c $(HDRS) | $(W)
	$(EMCC) $(EMFLAGS) -c $< -o $@

$(W)/screen_log.o: $(B)/screen_log.c $(HDRS) | $(W)
	$(EMCC) $(EMFLAGS) -c $< -o $@

web: $(WEBDIR)/crobots.js $(WEBDIR)/robots.js $(WEBDIR)/crobots-doc.txt

$(WEBDIR)/crobots.js: $(WEB_CORE) $(W)/screen_web.o
	$(EMCC) $(EMFLAGS) $^ -o $@ $(WEB_LINK) -sSINGLE_FILE=1 -sENVIRONMENT=web

$(WEBDIR)/robots.js: $(ROBOTS) $(WEBDIR)/make-robots.py
	python3 $(WEBDIR)/make-robots.py $(ROBOTS) > $@

$(WEBDIR)/crobots-doc.txt: crobots.doc
	cp $< $@

# node build with the text display layer, so its frames can be compared
$(W)/crobots-node.js: $(WEB_CORE) $(W)/screen_log.o
	$(EMCC) $(EMFLAGS) $^ -o $@ $(WEB_LINK) -sENVIRONMENT=node

web-test: $(W)/crobots-node.js crobots-log
	bash ../tests/web-test.sh

# keep the copied / generated sources in build/
.SECONDARY:

test: crobots
	bash ../tests/regress.sh

clean:
	rm -rf $(B) crobots crobots-log
	rm -f $(WEBDIR)/crobots.js $(WEBDIR)/robots.js $(WEBDIR)/crobots-doc.txt

.PHONY: all test clean web web-test
