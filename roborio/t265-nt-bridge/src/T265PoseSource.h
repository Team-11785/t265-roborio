#pragma once

#include <optional>

#include <librealsense2/rs.hpp>

#include "MountIndependentHeading.h"
#include "PoseSample.h"

/** Streams 6-DoF pose from a T265 (any mounting angle) and converts it to the robot frame. */
class T265PoseSource {
 public:
  T265PoseSource();
  ~T265PoseSource();
  std::optional<PoseSample> WaitForSample(unsigned int timeoutMs);

 private:
  rs2::pipeline m_pipeline;
  MountIndependentHeading m_heading;
};
