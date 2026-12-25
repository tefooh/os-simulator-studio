#!/bin/sh
set -eu

simulator=$1
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

valid() {
    "$simulator" "$1" "$2" > "$tmp/stdout" 2> "$tmp/stderr"
    test ! -s "$tmp/stderr"
    grep -Fq -- "$3" "$tmp/stdout"
    printf 'PASS CLI %s\n' "$2"
}

invalid() {
    status=0
    "$simulator" "$1" "$2" > "$tmp/stdout" 2> "$tmp/stderr" || status=$?
    test "$status" -eq 1
    grep -Fq -- "$3" "$tmp/stderr"
    printf 'PASS CLI %s\n' "$2"
}

valid schedule inputs/sched_gaps.txt '[0,2) Idle'
valid paging inputs/paging_demo.txt 'address=513 page=2 offset=1'
valid deadlock inputs/deadlock_tail.txt 'Blocked behind a cycle: P3'
invalid schedule inputs/invalid/sched_empty.txt 'process list is empty'
invalid paging inputs/invalid/paging_bad_bits.txt 'index bits total 7, expected 8'
invalid deadlock inputs/invalid/deadlock_double_owner.txt 'duplicate resource allocation'
invalid paging inputs/invalid/paging_bad_token.txt ':5: invalid or out-of-range integer'
invalid schedule inputs/absent.txt 'cannot open'
printf '8/8 CLI checks passed.\n'
