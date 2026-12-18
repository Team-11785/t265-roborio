#!/bin/sh
# /etc/init.d/t265 - starts the T265 -> NetworkTables bridge at boot (linked as /etc/rc5.d/S99t265).
LAUNCHER=/home/lvuser/t265/run-t265.sh

start_bridge() {
  setsid "$LAUNCHER" < /dev/null > /dev/null 2>&1 &
}

stop_bridge() {
  pkill -f '[r]un-t265.sh'
  killall t265-bridge 2>/dev/null
}

case "$1" in
  start) start_bridge ;;
  stop) stop_bridge ;;
  restart) stop_bridge; sleep 1; start_bridge ;;
  *) echo "Usage: $0 {start|stop|restart}"; exit 1 ;;
esac
