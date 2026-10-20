# backupctl

A restricted backup console for the lab file server. Operators reach it
through an SSH forced command, so it is the only thing they can run: it lists,
creates, verifies, and restores tar archives of the shared project directory,
and nothing else.

```
$ ./backupctl --dir /srv/backups --src /srv/projects
backupctl ready
CREATE nightly
OK nightly.tar.gz
LIST
OK nightly.tar.gz 18342
VERIFY nightly
OK nightly.tar.gz intact
```

## Commands

| Command | Effect |
|---|---|
| `LIST` | the archives in the backup directory, with sizes |
| `CREATE <name>` | archives the source directory as `<name>.tar.gz` |
| `VERIFY <name>` | checks that `<name>.tar.gz` is a readable archive |
| `RESTORE <name>` | extracts `<name>.tar.gz` into the source directory |
| `DELETE <name>` | removes `<name>.tar.gz` |
| `QUIT` | ends the session |

Archive names are 1 to 64 characters from `A-Z a-z 0-9 . _ -`, and must not
start with `.` or `-`. Defaults: `--dir backups`, `--src projects`.

## Building

`make` builds `./backupctl`; `make test` runs the tests (they need `tar` and
`gzip`).
