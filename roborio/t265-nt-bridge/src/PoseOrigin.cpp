#include "PoseOrigin.h"

#include <cmath>
#include <numbers>

namespace {

double WrapRadians(double angle) {
  return std::remainder(angle, 2.0 * std::numbers::pi);
}

}  // namespace

void PoseOrigin::ResetTo(const PoseSample& sample) {
  m_origin = sample;
}

PoseSample PoseOrigin::Relative(const PoseSample& sample) const {
  const double cosYaw = std::cos(m_origin.yawRadians);
  const double sinYaw = std::sin(m_origin.yawRadians);
  const double dx = sample.xMeters - m_origin.xMeters;
  const double dy = sample.yMeters - m_origin.yMeters;
  PoseSample relative = sample;
  relative.xMeters = cosYaw * dx + sinYaw * dy;
  relative.yMeters = -sinYaw * dx + cosYaw * dy;
  relative.zMeters = sample.zMeters - m_origin.zMeters;
  relative.yawRadians = WrapRadians(sample.yawRadians - m_origin.yawRadians);
  relative.vxMetersPerSecond = cosYaw * sample.vxMetersPerSecond + sinYaw * sample.vyMetersPerSecond;
  relative.vyMetersPerSecond = -sinYaw * sample.vxMetersPerSecond + cosYaw * sample.vyMetersPerSecond;
  return relative;
}
