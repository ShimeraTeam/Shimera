#!/bin/bash
# run-tests.sh [unit|integration|functional|benchmark|all]
#
#   unit          unit tests only
#   integration   integration tests, every host
#   functional    functional tests, every host
#   benchmark     benchmarks, every host (needs a real GPU)
#   all           everything but the benchmarks (default)
#
# Hosts excluded with `xmake f --sfml=n --raylib=n --sdl=n` are skipped, and so is a
# level that has no test file yet.

run_test() {
  name=$1
  cmd=$2
  pattern=$3

  errorfile=$(mktemp)
  eval "$cmd" >"$errorfile" 2>&1
  if [ $? -eq 0 ]; then
    echo -e "$name -> \033[32mOK\033[0m"
    [ -n "$pattern" ] && grep "$pattern" "$errorfile"
    rm -f "$errorfile"
    return 0
  else
    echo -e "$name -> \033[31mFAILED\033[0m"
    cat "$errorfile"
    rm -f "$errorfile"
    return 1
  fi
}

# has_target <target>: false when its host is excluded or its level has no test yet.
has_target() {
  xmake show -t "$1" >/dev/null 2>&1
}

# run_level <title> <targets...>: builds then runs every target of a level that exists.
run_level() {
  echo "=====$1 Tests====="
  shift
  for target in "$@"; do
    has_target "$target" || continue
    run_test "Build $target" "xmake build $target" || { status=1; continue; }
    xmake run "$target" || status=1
  done
}

HOSTS="glfw sfml raylib sdl"
level=${1:-all}

case $level in
  unit|integration|functional|benchmark|all) ;;
  *) echo "usage: $0 [unit|integration|functional|benchmark|all]" >&2; exit 2 ;;
esac

status=0

# No -c here: it would reset the options, such as a host excluded with --sdl=n.
run_test "Configure and Build" "xmake f -y && xmake require -y && xmake" || exit 1

for host in $HOSTS; do
  has_target "shimera-$host" || continue
  run_test "Build Shimera $host" "xmake build shimera-$host" || status=1
done
run_test "Build Glsl Shaders" "xmake build shaders" || exit 1

if [ "$level" = "unit" ] || [ "$level" = "all" ]; then
  run_level "Unit" unit-tests
fi
for tests in integration functional; do
  if [ "$level" = "$tests" ] || [ "$level" = "all" ]; then
    run_level "${tests^}" $(for host in $HOSTS; do echo "$host-$tests-tests"; done)
  fi
done
if [ "$level" = "benchmark" ]; then
  run_level "Benchmark" $(for host in $HOSTS; do echo "$host-benchmarks"; done)
fi

exit $status
