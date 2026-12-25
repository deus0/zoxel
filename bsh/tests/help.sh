#!/usr/bin/env bash
# bash bsh/tst.sh help: which command for what, short (every option is in bsh/tst.sh's header)
cat <<'HELP'
bash bsh/tst.sh <name>                    one test: exit 0 passed. One tst.sh at a time on a machine
bash bsh/tst.sh list                      every test's name
bash bsh/tst.sh all --module <module>     one module's tests
bash bsh/tst.sh all                       everything (slow)
bash bsh/tst.sh lint_builds               every build compiles, before a push

I want to..
  rerun without building                  <name> --nobuild
  catch a bug that comes and goes         <name> --repeat 5
  see where it crashes                    <name> --gdb
  see the window                          <name> --visible          (needs a display)
  use the real gpu, no window             <name> --gpu --vulkan     (no display needed, opengl needs one)
  test vulkan in software                 <name> --vulkan
  run the whole app, not the module       <name> --unity
  watch it after, as a video              <name> --record           (out/tests/, the last 10 kept)

Measure speed (never asserted, a few runs each, nothing else running)
  streaming, far 8, drawn in software     perf_stream --release
  streaming, far 24, the real gpu         perf_terrain --release --gpu --stress --near 4 --far 24 --vertical 3 --vulkan --gpu_meshing
  software drawing hides small costs: compare "merges" and "systems" in "an average frame", or use the gpu

When it fails
  build failed                            tst/build.log
  a test's log and shots                  tst/<folder>/<name>/ (a failed run's log kept as <name>_failed_<time>.log)
  No available video device               no display: add --vulkan to --gpu, or leave --gpu out
  vulkan says lavapipe with --gpu         a sandboxed shell hides /dev/dri, run outside it
  another run is going                    wait: until ! pgrep -f "^(timeout [0-9]+ )?bash bsh/[t]st.sh"; do sleep 1; done

More: doc/howto/tests.md, doc/patterns/tests.md
HELP
