"""The original 13-camera assembly of Window Light."""

import subprocess
from concurrent.futures import ThreadPoolExecutor

from flourish import title_frame
from timeline import FF, HERE, read

goal = HERE / "WindowLight.mp4"


def frame(i):
    n, j = divmod(i, 90)
    return title_frame(read(n, j + 7), n, j, j + 7).tobytes()


def encode():
    if goal.exists():
        raise FileExistsError(goal)
    cmd = [
        str(FF),
        "-v",
        "error",
        "-n",
        "-f",
        "rawvideo",
        "-pix_fmt",
        "rgb24",
        "-s",
        "1920x1080",
        "-r",
        "30",
        "-i",
        "pipe:0",
        "-i",
        str(HERE / "master.wav"),
        "-filter_threads",
        "2",
        "-vf",
        "scale=1920:1080:in_range=full:out_range=tv:out_color_matrix=bt709,format=yuv420p,eq=saturation=1.055:contrast=1.024:brightness=0.004,fade=in:start_frame=0:nb_frames=5,fade=out:start_frame=1152:nb_frames=17",
        "-c:v",
        "libx264",
        "-preset",
        "fast",
        "-threads",
        "10",
        "-profile:v",
        "high",
        "-level:v",
        "4.1",
        "-pix_fmt",
        "yuv420p",
        "-color_range",
        "tv",
        "-colorspace",
        "bt709",
        "-color_primaries",
        "bt709",
        "-color_trc",
        "bt709",
        "-crf",
        "15",
        "-maxrate",
        "32M",
        "-bufsize",
        "54M",
        "-g",
        "90",
        "-c:a",
        "aac",
        "-b:a",
        "256k",
        "-ar",
        "48000",
        "-movflags",
        "+faststart",
        "-metadata",
        "title=宁六路219号 · 四座楼",
        "-metadata",
        "comment=原创配乐《窗边的光》 · 游戏实机 · © OpenStreetMap contributors https://www.openstreetmap.org/copyright · https://github.com/wangsh788-creator/NUIST-OpenWorld",
        str(goal),
    ]
    p = subprocess.Popen(cmd, stdin=subprocess.PIPE)
    with ThreadPoolExecutor(6) as pool:
        for k in range(0, 1170, 30):
            for raw in pool.map(frame, range(k, k + 30)):
                p.stdin.write(raw)
    p.stdin.close()
    if p.wait():
        raise RuntimeError("FFmpeg did not finish")
    print(goal, goal.stat().st_size)


if __name__ == "__main__":
    encode()
