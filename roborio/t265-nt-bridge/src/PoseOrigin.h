#pragma once

#include "PoseSample.h"

/** A re-zeroable reference frame: samples are reported relative to the pose captured at the last reset. */
class PoseOrigin {
 public:
  void ResetTo(const PoseSample& sample);
  PoseSample Relative(const PoseSample& sample) const;

 private:
  PoseSample m_origin;
};
