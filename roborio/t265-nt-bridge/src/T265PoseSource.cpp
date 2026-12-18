#include "T265PoseSource.h"

namespace {

PoseSample ToRobotFrame(const rs2_pose& pose, double headingRadians, double timestampMs) {
  PoseSample sample;
  sample.xMeters = -pose.translation.z;
  sample.yMeters = -pose.translation.x;
  sample.zMeters = pose.translation.y;
  sample.yawRadians = headingRadians;
  sample.vxMetersPerSecond = -pose.velocity.z;
  sample.vyMetersPerSecond = -pose.velocity.x;
  sample.trackerConfidence = static_cast<int>(pose.tracker_confidence);
  sample.timestampSeconds = timestampMs / 1000.0;
  return sample;
}

}  // namespace

T265PoseSource::T265PoseSource() {
  rs2::config config;
  config.enable_stream(RS2_STREAM_POSE, RS2_FORMAT_6DOF);
  m_pipeline.start(config);
}

T265PoseSource::~T265PoseSource() {
  m_pipeline.stop();
}

std::optional<PoseSample> T265PoseSource::WaitForSample(unsigned int timeoutMs) {
  rs2::frameset frames;
  if (!m_pipeline.try_wait_for_frames(&frames, timeoutMs)) {
    return std::nullopt;
  }
  auto poseFrame = frames.first_or_default(RS2_STREAM_POSE).as<rs2::pose_frame>();
  if (!poseFrame) {
    return std::nullopt;
  }
  const rs2_pose pose = poseFrame.get_pose_data();
  return ToRobotFrame(pose, m_heading.HeadingRadians(pose.rotation), poseFrame.get_timestamp());
}
