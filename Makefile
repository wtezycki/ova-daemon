CFLAGS ?= -O2 -g -Wall
PW := examples/official/pipewire
MAN := examples/official/manpages
PW_CFLAGS = $(shell pkg-config --cflags libpipewire-0.3)
PW_LIBS = $(shell pkg-config --libs libpipewire-0.3) -lm

PW_BINS := $(addprefix build/,tutorial1 tutorial2 tutorial3 audio-capture)
ifeq ($(shell pkg-config --atleast-version=0.3.49 libpipewire-0.3 && echo yes),yes)
PW_BINS += build/tutorial4
endif
MAN_BINS := $(addprefix build/,pshm_ucase_bounce pshm_ucase_send seccomp)

DAEMON_CFLAGS = -std=gnu11 -Wextra -D_GNU_SOURCE
DAEMON_SRCS := src/log.c src/ring.c src/shm.c src/rt.c src/seccomp.c src/capture.c
PEEK_SRCS := src/log.c src/ring.c src/shm.c src/wav.c

all: daemon peek pipewire manpages
daemon: build/ova-daemon
peek: build/ova-peek
pipewire: $(PW_BINS)
manpages: $(MAN_BINS)

build/ova-daemon: src/main.c $(DAEMON_SRCS) $(wildcard src/*.h) | build
	$(CC) $(CFLAGS) $(DAEMON_CFLAGS) $(PW_CFLAGS) src/main.c $(DAEMON_SRCS) -o $@ $(PW_LIBS)

build/ova-peek: src/peek.c $(PEEK_SRCS) $(wildcard src/*.h) | build
	$(CC) $(CFLAGS) $(DAEMON_CFLAGS) src/peek.c $(PEEK_SRCS) -o $@ -lm

build/%: $(PW)/%.c | build
	$(CC) $(CFLAGS) $(PW_CFLAGS) $< -o $@ $(PW_LIBS)

build/%: $(MAN)/%.c | build
	$(CC) $(CFLAGS) $< -o $@

build:
	mkdir -p build

clean:
	rm -rf build

.PHONY: all daemon peek pipewire manpages clean
