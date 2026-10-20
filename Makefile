CC      ?= cc
CFLAGS  ?= -O2 -g -Wall -Wextra
LDFLAGS ?=

all: backupctl

backupctl: src/main.c src/backup.c src/backup.h
	$(CC) $(CFLAGS) -o $@ src/main.c src/backup.c $(LDFLAGS)

test: backupctl
	sh tests/run.sh ./backupctl

clean:
	rm -f backupctl

.PHONY: all test clean
