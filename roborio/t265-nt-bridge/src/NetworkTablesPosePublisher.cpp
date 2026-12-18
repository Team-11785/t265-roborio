#include "NetworkTablesPosePublisher.h"

#include <array>
#include <numbers>

NetworkTablesPosePublisher::NetworkTablesPosePublisher(nt::NetworkTableInstance instance)
    : m_pose(instance.GetDoubleArrayTopic("/T265/pose").Publish()),
      m_velocity(instance.GetDoubleArrayTopic("/T265/velocity").Publish()),
      m_confidence(instance.GetIntegerTopic("/T265/confidence").Publish()),
      m_reset(instance.GetBooleanTopic("/T265/reset").GetEntry(false)) {
  m_reset.Set(false);
}

void NetworkTablesPosePublisher::Publish(const PoseSample& sample) {
  const double yawDegrees = sample.yawRadians * 180.0 / std::numbers::pi;
  m_pose.Set(std::array{sample.xMeters, sample.yMeters, yawDegrees});
  m_velocity.Set(std::array{sample.vxMetersPerSecond, sample.vyMetersPerSecond});
  m_confidence.Set(sample.trackerConfidence);
}

bool NetworkTablesPosePublisher::ConsumeResetRequest() {
  if (!m_reset.Get()) {
    return false;
  }
  m_reset.Set(false);
  return true;
}
