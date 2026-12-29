"""Record silent Tesseract clips and matching PNGs using Python 3 and Pillow.

Use capture() with the test owner's window-only grab function or call export()
with an existing sequence of (elapsed seconds, PIL image) samples. No desktop,
input, profile or save access is needed by this module.
"""

from io import BytesIO
from pathlib import Path
from statistics import median
from time import perf_counter, sleep

from PIL import Image


def capture(grab, seconds, fps=20, before_frame=None):
    """Sample the owned client. Keep real times when a frame is late."""
    if seconds <= 0 or fps <= 0:
        raise ValueError("Expected positive duration and frame rate")
    frames = []
    start = perf_counter()
    for index in range(round(seconds * fps)):
        sleep(max(0, start + index / fps - perf_counter()))
        if before_frame:
            before_frame(index)
        now = perf_counter() - start
        picture = grab()
        frames.append((now, picture.convert("RGB")))
    return frames


def verify(stream, size=None, duration=None):
    """Decode every frame. Return frame count and playback time in milliseconds."""
    with Image.open(stream) as clip:
        if clip.format != "WEBP" or clip.n_frames < 2:
            raise ValueError("Expected a moving WebP clip")
        elapsed = 0
        for i in range(clip.n_frames):
            clip.seek(i)
            clip.load()
            if size and clip.size != size:
                raise ValueError("Frame dimensions changed")
            delay = clip.info.get("duration", 0)
            if delay <= 0:
                raise ValueError("Frame has no playback duration")
            elapsed += delay
        if duration is not None and elapsed != duration:
            raise ValueError(f"Playback length changed from {duration} to {elapsed} ms")
        return clip.n_frames, elapsed


def export(stem, samples, still, *, lossless=False):
    """Publish a clip and an unmodified source frame. Never replace an earlier take."""
    stem = Path(stem)
    if stem.suffix:
        raise ValueError("Supply the output name without a file extension")
    video, image = stem.with_suffix(".webp"), stem.with_suffix(".png")
    if video.exists() or image.exists():
        raise FileExistsError(stem)
    if len(samples) < 2 or not 0 <= still < len(samples):
        raise ValueError("Choose a source frame inside the clip")
    frames = [frame for _, frame in samples]
    if any(frame.size != frames[0].size or frame.mode != "RGB" for frame in frames):
        raise ValueError("Expected equal-size RGB frames")
    times = [round((stamp - samples[0][0]) * 1000) for stamp, _ in samples]
    delays = [b - a for a, b in zip(times, times[1:])]
    if min(delays) <= 0:
        raise ValueError("Sample times must increase at millisecond resolution")
    delays.append(round(median(delays)))
    clip = BytesIO()
    frames[0].save(clip, "WEBP", append_images=frames[1:], save_all=True, loop=0,
                   lossless=lossless, quality=86, method=3, duration=delays)
    result = verify(clip, frames[0].size, sum(delays))
    still_image = BytesIO()
    frames[still].save(still_image, "PNG")
    with Image.open(still_image) as check:
        if check.tobytes() != frames[still].tobytes():
            raise ValueError("Screenshot differs from its source frame")
    stem.parent.mkdir(parents=True, exist_ok=True)
    with video.open("xb") as output:
        output.write(clip.getbuffer())
    with image.open("xb") as output:
        output.write(still_image.getbuffer())
    return result
