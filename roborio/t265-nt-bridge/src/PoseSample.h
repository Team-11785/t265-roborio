#pragma once

/** One T265 reading expressed in the WPILib robot frame: X forward, Y left, Z up, yaw CCW-positive. */
struct PoseSample {
  double xMeters = 0.0;
  double yMeters = 0.0;
  double zMeters = 0.0;
  double yawRadians = 0.0;
  double vxMetersPerSecond = 0.0;
  double vyMetersPerSecond = 0.0;
  int trackerConfidence = 0;
  double timestampSeconds = 0.0;
};
