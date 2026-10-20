#include <stdio.h>
#include <string.h>

#include "backup.h"

int main(int argc, char **argv)
{
    struct config c = {"backups", "projects"};
    char line[MAX_LINE + 32];

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--dir") == 0 && i + 1 < argc)
            c.dir = argv[++i];
        else if (strcmp(argv[i], "--src") == 0 && i + 1 < argc)
            c.src = argv[++i];
        else {
            fputs("usage: backupctl [--dir <backups>] [--src <directory>]\n", stderr);
            return 2;
        }
    }
    setvbuf(stdout, NULL, _IOLBF, 0);
    puts("backupctl ready");
    while (fgets(line, sizeof line, stdin) != NULL) {
        line[strcspn(line, "\r\n")] = '\0';
        if (!backup_command(&c, line, stdout))
            break;
    }
    return 0;
}
