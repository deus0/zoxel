#!/usr/bin/env bash
# Checks bsh/devops/header.c on a probe module: what its _.h keeps, leaves out, and that another unit links with it.
set -euo pipefail
cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.."
root=$PWD
source bsh/devops/host.sh
HOST_CC=$(host_cc)
export HOST_CC
fixture=$(mktemp -d)
trap 'rm -rf -- "$fixture"' EXIT
"$HOST_CC" -std=gnu99 -O2 bsh/devops/header.c -o "$fixture/header"
mkdir -p "$fixture/probe/sub"
cat > "$fixture/outside.c" <<'C'
int probe_outside = 1;
C
cat > "$fixture/probe/sub/a.c" <<'C'
#pragma once
#include "../../outside.c"
int probe_sub(void) { return 2; }
C
cat > "$fixture/probe/_.c" <<'C'
#include "sub/a.c"
#include "sub/a.c"
#define probe_twice(x) ((x) * 2) // a macro
#define probe_global(name) int name = 5; int name##_get(void) { return name; }
typedef struct { int count; } ProbeRecord;
/* globals */
int probe_total = 3, probe_other = 4;
__thread int probe_state = 1;
static int probe_hidden = 4;
static const int probe_limit = 8;
const ProbeRecord probe_zero = (ProbeRecord) { 0 };
const char* probe_names[] = { "a;", "b}" };
probe_global(probe_picked);
static int probe_private(int x) { return x; }
static int probe_helper(int x) { return x + 1; }
static inline int probe_inline(int x) { return probe_helper(probe_twice(x)); }
int probe_shared(const ProbeRecord* record) {
    return probe_private(record->count) + probe_hidden;
}
#ifdef probe_flag
int probe_flagged(void) { return 1; }
#endif
#ifdef probe_flag
#define probe_cont(x) (x) \

#else
#define probe_cont(x) (x)  
#endif
#ifdef probe_flag
#define probe_lock(x) ((x) + 100)
#else
#define probe_lock(x) ((x) + 1)
#endif
#define probe_locked_fn(name) static inline int name(void) { return probe_lock(0); }
probe_locked_fn(probe_locked);
C
cat > "$fixture/caller.c" <<'C'
#include <stdio.h>
#include "probe/_.h"
int main(void) {
    ProbeRecord record = { 3 };
    int sum = probe_sub() + probe_total + probe_other + probe_state + probe_limit + probe_zero.count + probe_picked +
        probe_inline(1) + probe_picked_get() + probe_shared(&record) + (probe_names[1][0] == 'b') + probe_cont(0) + probe_locked();
    printf("%i\n", sum);
    return 0;
}
C
"$fixture/header" "$fixture/probe"
h="$fixture/probe/_.h"
fail() { echo "!! test_headers: $1"; cat "$h"; exit 1; }
grep -q '^#define probe_twice(x) ((x) \* 2)' "$h" || fail "macro not kept"
grep -q '^int probe_sub(void);' "$h" || fail "an included file's function isn't a prototype"
grep -q '^extern int probe_total, probe_other;$' "$h" || fail "globals aren't externs"
grep -q '^extern __thread int probe_state;' "$h" || fail "thread global isn't an extern"
grep -q '^static inline int probe_inline' "$h" || fail "static inline not kept"
grep -qF 'extern const char* probe_names[2];' "$h" || fail "an array's size from its initializer isn't kept"
grep -qF 'return probe_lock(0);' "$h" || fail "a macro with a variant per #if branch was expanded"
grep -q '^extern int probe_picked;' "$h" && grep -q '^int probe_picked_get(void);' "$h" || fail "macro call not expanded to declarations"
grep -q '^static inline int probe_helper' "$h" || fail "a static the header calls isn't kept inline"
grep -q '^#ifdef probe_flag' "$h" && grep -q '^int probe_flagged(void);' "$h" || fail "#ifdef not kept"
[[ $(grep -c '^int probe_sub(void);' "$h") == 1 ]] || fail "a file included twice"
! grep -q 'probe_private\|probe_hidden\|probe_outside\|#include' "$h" || fail "a static or outside file leaked"
"$HOST_CC" -std=gnu99 -Werror -Wall -Wno-unused-const-variable -c "$fixture/probe/_.c" -o "$fixture/probe.o"
"$HOST_CC" -std=gnu99 -Werror -Wall -Wno-unused-function -I"$fixture" -c "$fixture/caller.c" -o "$fixture/caller.o"
"$HOST_CC" "$fixture/probe.o" "$fixture/caller.o" -o "$fixture/run"
[[ $("$fixture/run") == 40 ]] || fail "linked values wrong: $("$fixture/run")"
touch -d '2000-01-01' "$h"
"$fixture/header" "$fixture/probe"
[[ $(stat -c %Y "$h") == $(date -d '2000-01-01' +%s) ]] || fail "an unchanged header was rewritten"
echo "+ test_headers passed"
