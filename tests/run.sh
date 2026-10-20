#!/bin/sh
# Usage: tests/run.sh ./backupctl   (needs tar and gzip)
set -u
bin=$(cd "$(dirname "${1:-./backupctl}")" && pwd)/$(basename "${1:-./backupctl}")
fail=0
work=$(mktemp -d)
mkdir -p "$work/backups" "$work/projects"
echo hello > "$work/projects/a.txt"
cd "$work"
check() {  # check <name> <input lines> <expected substring>
    out=$(printf "$2" | "$bin")
    case $out in
        *"$3"*) echo "PASS $1" ;;
        *) echo "FAIL $1: expected '$3' in: $out"; fail=1 ;;
    esac
}
check empty    'LIST\n'                      'OK none'
check create   'CREATE nightly\n'            'OK nightly.tar.gz'
check list     'LIST\n'                      'OK nightly.tar.gz'
check exists   'CREATE nightly\n'            'ERR archive exists'
check verify   'VERIFY nightly\n'            'intact'
rm projects/a.txt
check restore  'RESTORE nightly\n'           'OK restored'
[ -f projects/a.txt ] && echo "PASS restored-file" || { echo "FAIL restored-file"; fail=1; }
check missing  'VERIFY nope\n'               'damaged or missing'
check dot      'CREATE .hidden\n'            'ERR invalid archive name'
check dash     'CREATE -x\n'                 'ERR invalid archive name'
check delete   'DELETE nightly\nLIST\n'      'OK none'
check quit     'QUIT\n'                      'OK bye'
cd / && rm -rf "$work"
exit $fail
