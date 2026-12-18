#!/bin/sh
# Keeps t265-bridge running on the roboRIO, restarting it if the camera drops out. Log: /var/local/natinst/log/t265.log
# The RIO enforces strict memory commit (vm.overcommit_memory=2), so shrink what the bridge reserves but never touches:
#   ulimit -s 1024        -> 1 MB thread stacks instead of 8 MB
#   UV_THREADPOOL_SIZE=1  -> one libuv worker (NT only uses it for DNS) instead of four 8 MB-stack workers
#   MALLOC_ARENA_MAX=1    -> no per-thread malloc arenas
cd "$(dirname "$0")"
ulimit -s 1024
export UV_THREADPOOL_SIZE=1 MALLOC_ARENA_MAX=1
while true; do
  ./t265-bridge localhost
  echo "t265-bridge exited ($?), restarting in 2s"
  sleep 2
done >> /var/local/natinst/log/t265.log 2>&1
