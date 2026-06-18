# Project DMK Makefile

CC      := gcc
CFLAGS  := -Wall -Wextra -O2 -std=c11
LDFLAGS :=

TARGETS := brain ear mouth ui

all: $(TARGETS)

brain: m_brain.c
	$(CC) $(CFLAGS) -o brain m_brain.c $(LDFLAGS)

ear: f_ear.c
	$(CC) $(CFLAGS) -o ear f_ear.c $(LDFLAGS)

mouth: f_mouth.c
	$(CC) $(CFLAGS) -o mouth f_mouth.c $(LDFLAGS)

ui: f_ui.c
	$(CC) $(CFLAGS) -o ui f_ui.c $(LDFLAGS)

clean:
	rm -f $(TARGETS) *.o *_to_* *.flag *_status.txt

.PHONY: all clean
