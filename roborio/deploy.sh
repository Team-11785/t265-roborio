#!/bin/bash
# Builds t265-bridge for the roboRIO and copies it plus its shared libs to /home/lvuser/t265.
# Usage: ./deploy.sh [rio-ssh-host]   (default: IPv6 link-local over the USB-B cable)
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
RIO_HOST="${1:-admin@fe80::280:2fff:fe27:1f58%usb0}"
RIO_DIR=/home/lvuser/t265
TOOLCHAIN="$HOME/wpilib/2026/roborio/toolchain-config.cmake"
STAGE="$HERE/stage"

build_bridge() {
  cmake -S "$HERE/t265-nt-bridge" -B "$HERE/t265-nt-bridge/build" \
    -DCMAKE_TOOLCHAIN_FILE="$TOOLCHAIN" -DCMAKE_BUILD_TYPE=Release \
    -DRS_ROOT="$HERE/install" -DWPILIB_ROOT="$HERE/wpilib"
  cmake --build "$HERE/t265-nt-bridge/build" -j"$(nproc)"
}

stage_files() {
  rm -rf "$STAGE" && mkdir -p "$STAGE/lib"
  cp "$HERE/t265-nt-bridge/build/t265-bridge" "$HERE/run-t265.sh" "$STAGE/"
  cp -P "$HERE"/install/lib/librealsense2.so* "$STAGE/lib/"
  for lib in ntcore wpinet wpiutil; do
    cp "$HERE/wpilib/$lib-cpp-linuxathena/linux/athena/shared/lib$lib.so" "$STAGE/lib/"
  done
  "$HOME/wpilib/2026/roborio/bin/arm-frc2025-linux-gnueabi-strip" "$STAGE/t265-bridge" "$STAGE"/lib/*.so.*.*.* 2>/dev/null || true
}

ssh_rio() {
  SSH_ASKPASS="$HERE/blank-password.sh" SSH_ASKPASS_REQUIRE=force \
    ssh -o PubkeyAuthentication=no -o StrictHostKeyChecking=accept-new "$RIO_HOST" "$@"
}

copy_to_rio() {
  ssh_rio "pkill -f '[r]un-t265.sh'; killall t265-bridge; mkdir -p $RIO_DIR; true" < /dev/null
  tar -C "$STAGE" -cf - . | ssh_rio "tar -C $RIO_DIR -xf - && chown -R lvuser:ni $RIO_DIR"
}

install_boot_service() {
  ssh_rio "cat > /etc/init.d/t265 && chmod +x /etc/init.d/t265 && ln -sf ../init.d/t265 /etc/rc5.d/S99t265 && /etc/init.d/t265 restart" < "$HERE/t265-init.sh"
}

build_bridge
stage_files
copy_to_rio
install_boot_service
echo "Deployed to $RIO_DIR, running now and on every boot (/etc/init.d/t265 start|stop|restart)"
