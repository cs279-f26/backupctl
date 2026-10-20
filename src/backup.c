#include "backup.h"

#include <dirent.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static const char NAME_CHARS[] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789._-";

static int valid_name(const char *name)
{
    size_t len = strlen(name);

    if (len == 0 || len > MAX_NAME || name[0] == '.' || name[0] == '-')
        return 0;
    return strspn(name, NAME_CHARS) > 0;
}

static int archive_path(const struct config *c, const char *name, char *path, size_t size)
{
    int n = snprintf(path, size, "%s/%s.tar.gz", c->dir, name);
    return n > 0 && (size_t)n < size ? 0 : -1;
}

/* Runs a shell command line, relaying its output; returns its exit status. */
static int shell(const char *cmd, FILE *out)
{
    char buf[256];
    FILE *p = popen(cmd, "r");

    if (p == NULL)
        return -1;
    while (fgets(buf, sizeof buf, p) != NULL)
        fprintf(out, "| %s", buf);
    return pclose(p);
}

static void cmd_list(const struct config *c, FILE *out)
{
    DIR *d = opendir(c->dir);
    struct dirent *e;
    char path[512];
    struct stat st;
    int n = 0;

    if (d == NULL) {
        fputs("ERR cannot open the backup directory\n", out);
        return;
    }
    while ((e = readdir(d)) != NULL) {
        size_t len = strlen(e->d_name);
        if (len < 8 || strcmp(e->d_name + len - 7, ".tar.gz") != 0)
            continue;
        snprintf(path, sizeof path, "%s/%s", c->dir, e->d_name);
        if (stat(path, &st) == 0 && S_ISREG(st.st_mode)) {
            fprintf(out, "OK %s %lld\n", e->d_name, (long long)st.st_size);
            n++;
        }
    }
    closedir(d);
    if (n == 0)
        fputs("OK none\n", out);
}

static void cmd_create(const struct config *c, const char *name, FILE *out)
{
    char path[512], cmd[1200];

    if (archive_path(c, name, path, sizeof path) != 0) {
        fputs("ERR name too long\n", out);
        return;
    }
    if (access(path, F_OK) == 0) {
        fputs("ERR archive exists\n", out);
        return;
    }
    snprintf(cmd, sizeof cmd, "tar -czf '%s' -C '%s' . 2>&1", path, c->src);
    if (shell(cmd, out) == 0)
        fprintf(out, "OK %s.tar.gz\n", name);
    else
        fputs("ERR tar failed\n", out);
}

static void cmd_verify(const struct config *c, const char *name, FILE *out)
{
    char cmd[1200];

    snprintf(cmd, sizeof cmd, "gzip -t %s/%s.tar.gz && tar -tzf %s/%s.tar.gz >/dev/null",
             c->dir, name, c->dir, name);
    if (shell(cmd, out) == 0)
        fprintf(out, "OK %s.tar.gz intact\n", name);
    else
        fprintf(out, "ERR %s.tar.gz damaged or missing\n", name);
}

static void cmd_restore(const struct config *c, const char *name, FILE *out)
{
    char path[512], cmd[1200];

    if (archive_path(c, name, path, sizeof path) != 0 || access(path, R_OK) != 0) {
        fputs("ERR no such archive\n", out);
        return;
    }
    snprintf(cmd, sizeof cmd, "tar -xzf '%s' -C '%s' 2>&1", path, c->src);
    if (shell(cmd, out) == 0)
        fprintf(out, "OK restored %s.tar.gz\n", name);
    else
        fputs("ERR tar failed\n", out);
}

static void cmd_delete(const struct config *c, const char *name, FILE *out)
{
    char path[512];

    if (archive_path(c, name, path, sizeof path) != 0 || unlink(path) != 0)
        fputs("ERR no such archive\n", out);
    else
        fputs("OK\n", out);
}

int backup_command(const struct config *c, const char *line, FILE *out)
{
    char verb[16], name[MAX_LINE];
    int n;

    name[0] = '\0';
    n = sscanf(line, "%15s %255s", verb, name);
    if (n < 1)
        return 1;
    if (strcmp(verb, "QUIT") == 0) {
        fputs("OK bye\n", out);
        return 0;
    }
    if (strcmp(verb, "LIST") == 0) {
        cmd_list(c, out);
        return 1;
    }
    if (n != 2 || !valid_name(name)) {
        fputs(n == 2 ? "ERR invalid archive name\n" : "ERR unknown command or missing name\n", out);
        return 1;
    }
    if (strcmp(verb, "CREATE") == 0)
        cmd_create(c, name, out);
    else if (strcmp(verb, "VERIFY") == 0)
        cmd_verify(c, name, out);
    else if (strcmp(verb, "RESTORE") == 0)
        cmd_restore(c, name, out);
    else if (strcmp(verb, "DELETE") == 0)
        cmd_delete(c, name, out);
    else
        fputs("ERR unknown command\n", out);
    return 1;
}
