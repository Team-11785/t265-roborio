#pragma once

#include <networktables/BooleanTopic.h>
#include <networktables/DoubleArrayTopic.h>
#include <networktables/IntegerTopic.h>
#include <networktables/NetworkTableInstance.h>

#include "PoseSample.h"

/**
 * Publishes pose to NetworkTables under /T265 and exposes the /T265/reset request flag.
 * pose = [x m, y m, yaw deg], velocity = [vx m/s, vy m/s], confidence = 0 failed .. 3 high.
 */
class NetworkTablesPosePublisher {
 public:
  explicit NetworkTablesPosePublisher(nt::NetworkTableInstance instance);
  void Publish(const PoseSample& sample);
  bool ConsumeResetRequest();

 private:
  nt::DoubleArrayPublisher m_pose;
  nt::DoubleArrayPublisher m_velocity;
  nt::IntegerPublisher m_confidence;
  nt::BooleanEntry m_reset;
};
