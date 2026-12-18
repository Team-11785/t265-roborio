import math


class PoseOrigin:
    """A re-zeroable reference frame: positions and yaw are reported relative to the last reset point."""

    def __init__(self):
        self.translation = (0.0, 0.0, 0.0)
        self.yaw_deg = 0.0

    def reset_to(self, translation, yaw_deg):
        self.translation = (translation.x, translation.y, translation.z)
        self.yaw_deg = yaw_deg

    def relative_position(self, translation):
        dx = translation.x - self.translation[0]
        dy = translation.y - self.translation[1]
        dz = translation.z - self.translation[2]
        cos_yaw, sin_yaw = math.cos(math.radians(self.yaw_deg)), math.sin(math.radians(self.yaw_deg))
        return cos_yaw * dx + sin_yaw * dz, dy, -sin_yaw * dx + cos_yaw * dz

    def relative_yaw(self, yaw_deg):
        return (yaw_deg - self.yaw_deg + 180.0) % 360.0 - 180.0
