# T265 on the roboRIO

This runs an Intel RealSense T265 tracking camera directly on the roboRIO and publishes its pose to NetworkTables. You don't need a coprocessor.

`t265-bridge` is a small C++ program. It reads the camera's pose through librealsense 2.53.1, the last release that supports the T265, and publishes it under `/T265`. An init script starts it when the RIO boots and restarts it if the camera drops out.

## NetworkTables

| Topic | Type | Meaning |
|---|---|---|
| `/T265/pose` | `double[3]` | `[x m, y m, yaw deg]`, zeroed where the camera was at startup |
| `/T265/velocity` | `double[2]` | `[vx, vy]` m/s |
| `/T265/confidence` | `int` | 0 = lost … 3 = high |
| `/T265/reset` | `boolean` | set `true` to re-zero |

The heading is correct for any mounting angle: level, lenses up, lenses down or tilted.

```java
var nt = NetworkTableInstance.getDefault();
var pose = nt.getDoubleArrayTopic("/T265/pose").subscribe(new double[3]);
var confidence = nt.getIntegerTopic("/T265/confidence").subscribe(0);
var reset = nt.getBooleanTopic("/T265/reset").publish();

double[] p = pose.get();
Pose2d t265Pose = new Pose2d(p[0], p[1], Rotation2d.fromDegrees(p[2]));
```

## Layout

| Path | What it is |
|---|---|
| `roborio/t265-nt-bridge/` | the bridge source (C++20, CMake) |
| `roborio/deploy.sh` | builds the bridge, copies it with its libraries to `/home/lvuser/t265`, and installs the boot service |
| `roborio/run-t265.sh` | runs on the RIO and keeps the bridge running, with settings that fit the RIO's strict memory limit |
| `roborio/t265-init.sh` | installed as `/etc/init.d/t265` (`start`, `stop`, `restart`) |
| `patches/librealsense-2.53.1-roborio.patch` | lets librealsense build for the RIO without internet access |
| `firmware-mirror/` | T265 firmware 0.2.0.951 (SHA-1 `c3940ccb…`), served to the librealsense build as a local file mirror |
| `t265_demo.py` | laptop demo: fisheye views, pose and a top-down trajectory |

Intel's firmware server is offline. The firmware was extracted from the `pyrealsense2` 2.53.1 wheel, and its SHA-1 matches what librealsense expects.

## Building from scratch

This needs the WPILib 2026 install in `~/wpilib/2026`, which provides the roboRIO toolchain and the ntcore, wpinet and wpiutil artifacts.

### 1. libusb (static, for the RIO)

```bash
mkdir -p roborio/src && cd roborio/src
curl -sSL -o libusb.tar.bz2 https://github.com/libusb/libusb/releases/download/v1.0.26/libusb-1.0.26.tar.bz2
tar xjf libusb.tar.bz2 && cd libusb-1.0.26
PATH=$HOME/wpilib/2026/roborio/bin:$PATH ./configure --host=arm-frc2025-linux-gnueabi \
  --prefix=$HOME/t265/roborio/deps --disable-udev --enable-static --disable-shared --with-pic CFLAGS="-O2 -fPIC"
make -j"$(nproc)" && make install
```

### 2. WPILib NetworkTables libraries

```bash
M=~/wpilib/2026/maven/edu/wpi/first; W=~/t265/roborio/wpilib; mkdir -p $W
for l in ntcore/ntcore-cpp wpinet/wpinet-cpp wpiutil/wpiutil-cpp; do
  for z in $M/$l/2026.2.1/*-{headers,linuxathena}.zip; do
    unzip -qo $z -d $W/$(basename $z .zip | sed 's/-2026.2.1//')
  done
done
```

### 3. librealsense 2.53.1 (patched, cross-compiled)

```bash
cd ~/t265
curl -sSL https://github.com/IntelRealSense/librealsense/archive/refs/tags/v2.53.1.tar.gz | tar xz
cd librealsense-2.53.1 && patch -p1 < ../patches/librealsense-2.53.1-roborio.patch
mkdir build-roborio && cd build-roborio && D=$HOME/t265/roborio/deps
cmake .. -DCMAKE_TOOLCHAIN_FILE=$HOME/wpilib/2026/roborio/toolchain-config.cmake -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX=$HOME/t265/roborio/install \
  -DFORCE_RSUSB_BACKEND=ON -DBUILD_WITH_TM2=ON -DBUILD_EXAMPLES=OFF -DBUILD_GRAPHICAL_EXAMPLES=OFF \
  -DBUILD_GLSL_EXTENSIONS=OFF -DBUILD_TOOLS=OFF -DBUILD_PYTHON_BINDINGS=OFF -DBUILD_UNIT_TESTS=OFF -DCHECK_FOR_UPDATES=OFF \
  -DREALSENSE_T265_FIRMWARE_ONLY=ON -DREALSENSE_FIRMWARE_URL=file://$HOME/t265/firmware-mirror \
  -DLIBUSB_LIB=$D/lib/libusb-1.0.a -DLIBUSB_INC=$D/include/libusb-1.0 \
  -DCMAKE_CXX_FLAGS="-include cstdint -Wno-error" -DCMAKE_C_FLAGS="-Wno-error"
make -j"$(nproc)" && make install
```

### 4. Deploy

Connect to the RIO, then:

```bash
~/t265/roborio/deploy.sh                 # default: the RIO's IPv6 link-local address over USB
~/t265/roborio/deploy.sh admin@10.TE.AM.2  # or any SSH host
```

## On the RIO

- Log: `/var/local/natinst/log/t265.log`
- Service: `/etc/init.d/t265 start|stop|restart`
- Memory: the RIO was at about 193 of its 215 MB limit with the bridge running, which leaves the robot program roughly 22 MB.

## Laptop demo

```bash
python3 -m venv .venv && .venv/bin/pip install -r requirements.txt
./run_demo.sh      # q = quit, r = re-zero, f = toggle fisheye
```
