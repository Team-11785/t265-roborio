#include "MountIndependentHeading.h"

#include <cmath>
#include <numbers>

namespace {

constexpr Vector3 kCameraRight{1.0, 0.0, 0.0};
constexpr Vector3 kCameraBack{0.0, 0.0, 1.0};
constexpr double kRightToForwardRadians = std::numbers::pi / 2.0;
constexpr double kBackToForwardRadians = std::numbers::pi;

Vector3 Cross(const Vector3& a, const Vector3& b) {
  return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

Vector3 RotateIntoWorld(const rs2_quaternion& q, const Vector3& v) {
  const Vector3 axis{q.x, q.y, q.z};
  const Vector3 t = Cross(axis, v);
  const Vector3 t2{2.0 * t.x, 2.0 * t.y, 2.0 * t.z};
  const Vector3 c = Cross(axis, t2);
  return {v.x + q.w * t2.x + c.x, v.y + q.w * t2.y + c.y, v.z + q.w * t2.z + c.z};
}

/** Angle of a world vector's horizontal part in the robot plane (forward = -Z, left = -X). */
double HorizontalAngle(const Vector3& world) {
  return std::atan2(-world.x, -world.z);
}

}  // namespace

MountIndependentHeading::ReferenceAxis MountIndependentHeading::MostHorizontalAxis(const rs2_quaternion& orientation) {
  const double rightVertical = std::abs(RotateIntoWorld(orientation, kCameraRight).y);
  const double backVertical = std::abs(RotateIntoWorld(orientation, kCameraBack).y);
  if (rightVertical <= backVertical) {
    return {kCameraRight, kRightToForwardRadians};
  }
  return {kCameraBack, kBackToForwardRadians};
}

double MountIndependentHeading::HeadingRadians(const rs2_quaternion& orientation) {
  if (!m_reference) {
    m_reference = MostHorizontalAxis(orientation);
  }
  const Vector3 world = RotateIntoWorld(orientation, m_reference->bodyAxis);
  return std::remainder(HorizontalAngle(world) + m_reference->robotForwardOffsetRadians, 2.0 * std::numbers::pi);
}
