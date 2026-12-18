#pragma once

#include <optional>

#include <librealsense2/h/rs_types.h>

#include "Vector3.h"

/**
 * Robot heading (CCW-positive, radians) about the gravity axis, valid for any camera mounting:
 * level, lenses-up, or tilted. On the first sample it locks onto whichever camera body axis
 * (right or back) is closest to horizontal, so the reading never hits a gimbal-lock singularity.
 */
class MountIndependentHeading {
 public:
  double HeadingRadians(const rs2_quaternion& orientation);

 private:
  struct ReferenceAxis {
    Vector3 bodyAxis;
    double robotForwardOffsetRadians;
  };

  static ReferenceAxis MostHorizontalAxis(const rs2_quaternion& orientation);

  std::optional<ReferenceAxis> m_reference;
};
