#include <cstdio>
#include <exception>
#include <string_view>

#include <networktables/NetworkTableInstance.h>
#include <wpi/timestamp.h>

#include "NetworkTablesPosePublisher.h"
#include "PoseOrigin.h"
#include "T265PoseSource.h"

namespace {

constexpr unsigned int kFrameTimeoutMs = 1000;

/** Without the HAL, wpiutil's Rio clock would read the FPGA and abort; NT4 time-syncs with the server anyway. */
void UseOsClockInsteadOfFpga() {
  wpi::impl::SetupNowDefaultOnRio();
}

nt::NetworkTableInstance ConnectToRobotServer(std::string_view server) {
  UseOsClockInsteadOfFpga();
  auto instance = nt::NetworkTableInstance::GetDefault();
  instance.StartClient4("t265-bridge");
  instance.SetServer(server);
  return instance;
}

void RunBridge(std::string_view server) {
  NetworkTablesPosePublisher publisher(ConnectToRobotServer(server));
  T265PoseSource camera;
  PoseOrigin origin;
  bool originCaptured = false;
  std::puts("t265-bridge: streaming pose to NetworkTables /T265");
  std::fflush(stdout);
  while (true) {
    auto sample = camera.WaitForSample(kFrameTimeoutMs);
    if (!sample) {
      continue;
    }
    if (!originCaptured || publisher.ConsumeResetRequest()) {
      originCaptured = true;
      origin.ResetTo(*sample);
    }
    publisher.Publish(origin.Relative(*sample));
  }
}

}  // namespace

int main(int argc, char** argv) {
  const std::string_view server = argc > 1 ? argv[1] : "localhost";
  try {
    RunBridge(server);
  } catch (const std::exception& error) {
    std::fprintf(stderr, "t265-bridge: %s\n", error.what());
    return 1;
  }
}
