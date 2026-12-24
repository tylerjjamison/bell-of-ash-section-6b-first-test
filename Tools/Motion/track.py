# Reads the movements out of a video of one person and saves them as numbers. The video itself is never copied.
# Needs: pip install mediapipe numpy scipy, ffmpeg, and pose_landmarker_heavy.task from Google's MediaPipe models.
# Usage: python3 track.py <video> <start second> <length> <pose_landmarker_heavy.task> <out.npy>
import sys, subprocess, numpy as np, mediapipe as mp
from mediapipe.tasks.python import vision, BaseOptions
video, start, length, model, out = sys.argv[1:6]; W, H = 540, 960
feed = subprocess.Popen(['ffmpeg', '-nostdin', '-v', 'error', '-ss', start, '-t', length, '-i', video, '-vf', f'fps=30,scale={W}:{H}', '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-'], stdout=subprocess.PIPE)
eye = vision.PoseLandmarker.create_from_options(vision.PoseLandmarkerOptions(base_options=BaseOptions(model_asset_path=model), running_mode=vision.RunningMode.VIDEO, min_pose_detection_confidence=.4))
rows = []
while len(raw := feed.stdout.read(W * H * 3)) == W * H * 3:
    seen = eye.detect_for_video(mp.Image(image_format=mp.ImageFormat.SRGB, data=np.frombuffer(raw, np.uint8).reshape(H, W, 3).copy()), int(len(rows) * 1000 / 30))
    rows.append([[p.x, p.y, p.z, p.visibility] for p in seen.pose_world_landmarks[0]] if seen.pose_world_landmarks else [[np.nan] * 4] * 33)
np.save(out, np.array(rows)); print(len(rows), 'frames')
