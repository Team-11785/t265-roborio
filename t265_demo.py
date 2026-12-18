"""Intel RealSense T265 live demo: fisheye views + 6-DoF pose + top-down trajectory.

Keys: q / Esc = quit, r = re-zero position & heading here, f = toggle fisheye view.
Requires pyrealsense2 2.53.1 (last release with T265 support).
"""
import math
from collections import deque

import cv2
import numpy as np
import pyrealsense2 as rs

from pose_origin import PoseOrigin

MAP_SIZE_PX = 480
MAP_METERS = 6.0
TRAIL_LENGTH = 5000
CONFIDENCE_LABELS = ["Failed", "Low", "Medium", "High"]
CONFIDENCE_COLORS = [(0, 0, 255), (0, 128, 255), (0, 255, 255), (0, 220, 0)]


def start_pipeline():
    config = rs.config()
    config.enable_stream(rs.stream.pose)
    config.enable_stream(rs.stream.fisheye, 1)
    config.enable_stream(rs.stream.fisheye, 2)
    pipeline = rs.pipeline()
    profile = pipeline.start(config)
    device = profile.get_device()
    print(f"Connected: {device.get_info(rs.camera_info.name)} "
          f"S/N {device.get_info(rs.camera_info.serial_number)} "
          f"FW {device.get_info(rs.camera_info.firmware_version)}")
    return pipeline


def yaw_pitch_roll_degrees(rotation):
    w, x, y, z = rotation.w, -rotation.z, rotation.x, -rotation.y
    pitch = -math.asin(max(-1.0, min(1.0, 2.0 * (x * z - w * y))))
    roll = math.atan2(2.0 * (w * x + y * z), w * w - x * x - y * y + z * z)
    yaw = math.atan2(2.0 * (w * z + x * y), w * w + x * x - y * y - z * z)
    return [math.degrees(a) for a in (yaw, pitch, roll)]


def world_to_map_px(x_m, z_m):
    scale = MAP_SIZE_PX / MAP_METERS
    return int(MAP_SIZE_PX / 2 + x_m * scale), int(MAP_SIZE_PX / 2 + z_m * scale)


def draw_grid(canvas):
    for meter in range(-int(MAP_METERS / 2), int(MAP_METERS / 2) + 1):
        offset = world_to_map_px(meter, meter)
        cv2.line(canvas, (offset[0], 0), (offset[0], MAP_SIZE_PX), (50, 50, 50), 1)
        cv2.line(canvas, (0, offset[1]), (MAP_SIZE_PX, offset[1]), (50, 50, 50), 1)
    cv2.putText(canvas, "1 m grid, top-down (X / Z)", (8, MAP_SIZE_PX - 10),
                cv2.FONT_HERSHEY_SIMPLEX, 0.45, (160, 160, 160), 1)


def draw_trajectory(canvas, trail):
    points = np.array([world_to_map_px(x, z) for x, z in trail], dtype=np.int32)
    if len(points) > 1:
        cv2.polylines(canvas, [points], False, (255, 200, 0), 2)


def draw_heading(canvas, x_m, z_m, yaw_deg):
    center = world_to_map_px(x_m, z_m)
    heading = math.radians(yaw_deg)
    tip = (int(center[0] + 25 * math.sin(heading)), int(center[1] - 25 * math.cos(heading)))
    cv2.circle(canvas, center, 7, (0, 0, 255), -1)
    cv2.arrowedLine(canvas, center, tip, (0, 0, 255), 2, tipLength=0.4)


def render_map(trail, position, yaw_deg):
    canvas = np.zeros((MAP_SIZE_PX, MAP_SIZE_PX, 3), np.uint8)
    draw_grid(canvas)
    draw_trajectory(canvas, trail)
    draw_heading(canvas, position[0], position[2], yaw_deg)
    return canvas


def render_telemetry(pose, position, angles, distance_m):
    panel = np.zeros((MAP_SIZE_PX, 360, 3), np.uint8)
    x, y, z = position
    v = pose.velocity
    speed = math.sqrt(v.x ** 2 + v.y ** 2 + v.z ** 2)
    lines = [
        ("POSITION (m)", None),
        (f"  x {x:+7.3f}   y {y:+7.3f}   z {z:+7.3f}", None),
        ("ORIENTATION (deg)", None),
        (f"  yaw {angles[0]:+7.1f}  pitch {angles[1]:+6.1f}", None),
        (f"  roll {angles[2]:+6.1f}", None),
        (f"SPEED        {speed:5.2f} m/s", None),
        (f"DISTANCE     {distance_m:6.2f} m", None),
        (f"CONFIDENCE   {CONFIDENCE_LABELS[pose.tracker_confidence]}",
         CONFIDENCE_COLORS[pose.tracker_confidence]),
        (f"MAP CONF.    {CONFIDENCE_LABELS[pose.mapper_confidence]}",
         CONFIDENCE_COLORS[pose.mapper_confidence]),
        ("", None),
        ("q quit | r reset | f fisheye", (150, 150, 150)),
    ]
    for row, (text, color) in enumerate(lines):
        cv2.putText(panel, text, (12, 36 + row * 38), cv2.FONT_HERSHEY_SIMPLEX,
                    0.55, color or (255, 255, 255), 1, cv2.LINE_AA)
    return panel


def render_fisheyes(frames):
    left = np.asanyarray(frames.get_fisheye_frame(1).get_data())
    right = np.asanyarray(frames.get_fisheye_frame(2).get_data())
    pair = cv2.cvtColor(np.hstack([left, right]), cv2.COLOR_GRAY2BGR)
    width = MAP_SIZE_PX + 360
    return cv2.resize(pair, (width, int(pair.shape[0] * width / pair.shape[1])))


def run():
    pipeline = start_pipeline()
    origin = PoseOrigin()
    trail = deque(maxlen=TRAIL_LENGTH)
    distance_m, show_fisheye = 0.0, True
    try:
        while True:
            frames = pipeline.wait_for_frames()
            pose_frame = frames.get_pose_frame()
            if not pose_frame:
                continue
            pose = pose_frame.get_pose_data()
            absolute_angles = yaw_pitch_roll_degrees(pose.rotation)
            position = origin.relative_position(pose.translation)
            angles = [origin.relative_yaw(absolute_angles[0])] + absolute_angles[1:]
            point = (position[0], position[2])
            if trail:
                distance_m += math.dist(trail[-1], point)
            trail.append(point)
            dashboard = np.hstack([render_map(trail, position, angles[0]),
                                   render_telemetry(pose, position, angles, distance_m)])
            if show_fisheye and frames.get_fisheye_frame(1):
                dashboard = np.vstack([render_fisheyes(frames), dashboard])
            cv2.imshow("T265 Tracking Demo", dashboard)
            key = cv2.waitKey(1) & 0xFF
            if key in (ord("q"), 27):
                break
            if key == ord("r"):
                origin.reset_to(pose.translation, absolute_angles[0])
                trail.clear()
                distance_m = 0.0
            if key == ord("f"):
                show_fisheye = not show_fisheye
    finally:
        pipeline.stop()
        cv2.destroyAllWindows()


if __name__ == "__main__":
    run()
