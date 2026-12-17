"""Compose only native moving frames, including the original photo used by the game's newspaper."""

import subprocess
from concurrent.futures import ThreadPoolExecutor
from functools import lru_cache
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw
from typography import decorate, reveal, smooth


@lru_cache(None)
def warm(amount):
    # Sunlit exteriors meet the neutral white paper during the shutter flash.
    p = np.arange(256)
    return [
        int(x)
        for channel in [(1, 14, 8, 2), (2, 3, 3, 0), (3, -5, -8, -4)]
        for x in np.clip(np.rint(p + amount * np.interp(p, [0, 82, 191, 255], channel)), 0, 255)
    ]


def open_rgb(path):
    with Image.open(path) as im:
        if im.size != (1920, 1080):
            raise ValueError(f"Check resolution of {path}")
        return im.convert("RGB")


class Movie:
    def __init__(self, dest, shots, sources, ff):
        self.dest, self.sources, self.shots, self.ff = dest, sources, shots, ff
        self.photo = open_rgb(sources["A"] / "frame_00713.png")
        self.issue = open_rgb(
            sources["A"] / f"frame_{next(s.first for s in shots if s.source == 'R'):05d}.png"
        )
        self.plan = [(shot, j) for shot in shots for j in range(shot.length)]

    def frame(self, i):
        shot, j = self.plan[i]
        if shot.source == "R":
            return reveal(self.photo, self.issue, j)
        p = self.sources[shot.source] / f"frame_{shot.first + j:05d}.png"
        im = open_rgb(p)
        if 1290 <= i < 1524:
            im = im.point(warm(0.85))
        if 825 <= i < 900:
            # Push into the wind dial while the native answer changes, leaving both numbers in frame.
            w = 1880 - 100 * smooth(j / 74)
            h = w * 9 / 16
            cx = 960
            cy = 540 - 5 * smooth(j / 74)
            im = im.resize(
                (1920, 1080),
                Image.Resampling.LANCZOS,
                box=(cx - w / 2, cy - h / 2, cx + w / 2, cy + h / 2),
            )
        return decorate(im, i)

    def proof(self):
        indices = [x.start + x.length // 2 for x in self.shots]
        indices.extend([1524, 1544, 1561, 1575, 1588, 1606])
        self.sheet(indices, "proof.jpg", 4, 456)

    def sheet(self, indices, name, cols, width):
        h = width * 9 // 16
        out = Image.new(
            "RGB", ((width + 9) * cols, (h + 17) * ((len(indices) + cols - 1) // cols)), "#101c26"
        )
        d = ImageDraw.Draw(out)

        def thumb(i):
            return self.frame(i).resize((width, h), Image.Resampling.LANCZOS)

        with ThreadPoolExecutor(5) as pool:
            for r, im in enumerate(pool.map(thumb, indices)):
                x = r % cols * (width + 9)
                y = r // cols * (h + 17)
                out.paste(im, (x, y))
                d.text((x + 5, y + h), f"{indices[r] / 30:06.2f} s / {indices[r]:04d}", fill="white")
        out.save(self.dest / name, quality=94)

    def encode(self):
        movie = self.dest / "FirstDay.mp4"
        if movie.exists():
            raise FileExistsError("Use a new --out directory")
        filters = (
            "scale=1920:1080:in_range=full:out_range=tv:out_color_matrix=bt709,format=yuv420p,"
            "eq=contrast=1.018:saturation=1.045:brightness=0.004,"
            "fade=t=in:s=0:n=5,fade=t=out:s=1781:n=18,"
            "setparams=range=limited:color_primaries=bt709:color_trc=bt709:colorspace=bt709"
        )
        cmd = [
            self.ff,
            "-hide_banner",
            "-loglevel",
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
            str(self.dest / "master.wav"),
            "-i",
            str(Path(__file__).with_name("captions.zh.srt")),
            "-map",
            "0:v:0",
            "-map",
            "1:a:0",
            "-map",
            "2:s:0",
            "-c:s",
            "mov_text",
            "-metadata:s:s:0",
            "language=zho",
            "-metadata:s:s:0",
            "handler_name=简体中文",
            "-disposition:s:0",
            "0",
            "-filter_threads",
            "3",
            "-vf",
            filters,
            "-c:v",
            "libx264",
            "-preset",
            "fast",
            "-crf",
            "16",
            "-threads",
            "10",
            "-pix_fmt",
            "yuv420p",
            "-profile:v",
            "high",
            "-level:v",
            "4.1",
            "-g",
            "60",
            "-maxrate",
            "28M",
            "-bufsize",
            "52M",
            "-color_range",
            "tv",
            "-colorspace",
            "bt709",
            "-color_primaries",
            "bt709",
            "-color_trc",
            "bt709",
            "-c:a",
            "aac",
            "-b:a",
            "256k",
            "-ar",
            "48000",
            "-movflags",
            "+faststart",
            "-metadata",
            "title=宁六路219号 · 第一天，气象楼前见",
            "-metadata",
            "comment=原创配乐《一人一份》 · 游戏实机剪辑 · © OpenStreetMap contributors https://www.openstreetmap.org/copyright · https://github.com/wangsh788-creator/NUIST-OpenWorld",
            str(movie),
        ]
        with subprocess.Popen(cmd, stdin=subprocess.PIPE) as p:
            try:
                with ThreadPoolExecutor(6) as pool:
                    for k in range(0, len(self.plan), 30):
                        for im in pool.map(self.frame, range(k, k + 30)):
                            p.stdin.write(im.tobytes())
                        if k % 150 == 0:
                            print("Encoded", k + 30, flush=True)
            finally:
                p.stdin.close()
            if p.wait() != 0:
                raise RuntimeError("FFmpeg did not complete")
        print(movie, movie.stat().st_size, flush=True)
