#ifndef BACKUPCTL_BACKUP_H
#define BACKUPCTL_BACKUP_H

#include <stdio.h>

#define MAX_NAME 64
#define MAX_LINE 256

struct config {
    const char *dir;   /* where archives live */
    const char *src;   /* what is archived, and where it is restored */
};

/* Executes one command line; returns 0 when the session should end. */
int backup_command(const struct config *c, const char *line, FILE *out);

#endif
