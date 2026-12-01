#!/usr/bin/env python3
"""Writes the sample files of tests/fixtures/samples (also served by the web demo).

Every sample is written by this script, so that the demo ships nothing it may not
publish. The output is deterministic: running it again gives the same bytes.
Usage: python3 tests/fixtures/make_samples.py
"""

import math
import random
from pathlib import Path

OUT = Path(__file__).resolve().parent / "samples"

SONG_VERSES = [
    (
        "I packed my life in a matchbox, every letter, every sound,\n"
        "I folded up the long days till the corners came around,\n"
        "Nothing lost and nothing broken, only smaller than before,\n"
        "And the key fits in my pocket, and it opens every door."
    ),
    (
        "You can count the repeated pieces, you can write them only once,\n"
        "Point back to where you saw them, like a map of all my months,\n"
        "The rare things cost a little more, the common ones are cheap,\n"
        "And the story stays the same size in the memory I keep."
    ),
    (
        "When you open it tomorrow, every byte is in its place,\n"
        "Not a comma out of order, not a shadow on the face,\n"
        "So I sing it to the giant, so he gives it all back whole,\n"
        "Every line, the same as written: small things \U0001f41c, big soul."
    ),
]
SONG_CHORUS = (
    "Small things, small things \U0001f3b6\n"
    "Carry the whole song,\n"
    "Small things, small things,\n"
    "Nothing went wrong."
)


def song() -> bytes:
    parts = []
    for verse in SONG_VERSES:
        parts += [verse, SONG_CHORUS]
    parts.append(SONG_CHORUS)
    return ("\n\n".join(parts) + "\n").encode()


def notes() -> bytes:
    lines = [
        "Shopping list",
        "- coffee (the strong one)",
        "- 2 kg of flour",
        "- olive oil",
        "Call back before Friday.",
    ]
    return "\r\n".join(lines).encode()


ROWS = [
    ("alice29.txt", "English text", 152089),
    ("asyoulik.txt", "Shakespeare play", 125179),
    ("cp.html", "HTML page", 24603),
    ("fields.c", "C source", 11150),
    ("grammar.lsp", "Lisp source", 3721),
    ("kennedy.xls", "Spreadsheet", 1029744),
    ("lcet10.txt", "Technical text", 426754),
    ("plrabn12.txt", "Poetry", 481861),
    ("ptt5", "Fax image", 513216),
    ("sum", "SPARC executable", 38240),
    ("xargs.1", "Manual page", 4227),
]

PARAGRAPHS = [
    (
        "A file is a sequence of bytes. Most files repeat themselves: words come back, "
        "tags open and close, the same colour fills a whole area of an image."
    ),
    (
        "A compressor writes those repeats once, then points back to them. It also "
        "spends fewer bits on what is likely and more on what is rare."
    ),
    (
        "Lossless means that the decompressor gives back every byte, in the same order, "
        "with nothing added and nothing missing. Text, programs and archives need it."
    ),
    (
        "The size you save depends on the file: a page of HTML often shrinks to a fifth "
        "of its size, while random data cannot shrink at all."
    ),
]


def article() -> bytes:
    nav = "".join(
        f'      <li><a href="#{name}">{name.title()}</a></li>\n'
        for name in ("home", "guides", "reference", "about")
    )
    sections = []
    for index in range(12):
        body = "\n".join(
            f"      <p>{PARAGRAPHS[(index + k) % len(PARAGRAPHS)]}</p>"
            for k in range(3)
        )
        sections.append(
            f'    <section id="part-{index + 1}" class="section">\n'
            f'      <h2 class="section__title">Part {index + 1}: '
            f"{['Bytes', 'Repeats', 'Probabilities', 'Checks'][index % 4]}</h2>\n"
            f"{body}\n    </section>\n"
        )
    rows = "".join(
        f'        <tr class="row"><td class="cell cell--name">{name}</td>'
        f'<td class="cell">{kind}</td><td class="cell cell--number">{size:,}</td></tr>\n'
        for name, kind, size in ROWS
    )
    page = (
        '<!doctype html>\n<html lang="en">\n  <head>\n'
        '    <meta charset="utf-8" />\n'
        "    <title>How compression works</title>\n"
        '    <link rel="stylesheet" href="style.css" />\n  </head>\n  <body>\n'
        '    <nav class="nav">\n    <ul class="nav__list">\n'
        + nav
        + "    </ul>\n    </nav>\n"
        '    <main class="main">\n    <h1 class="title">How compression works</h1>\n'
        + "".join(sections)
        + '    <table class="table">\n      <thead><tr><th>File</th><th>Kind</th>'
        "<th>Size (bytes)</th></tr></thead>\n      <tbody>\n"
        + rows
        + "      </tbody>\n    </table>\n    </main>\n"
        '    <footer class="footer"><p>Written for the antman demo.</p></footer>\n'
        "  </body>\n</html>\n"
    )
    return page.encode()


def ppm(
    width: int,
    height: int,
    pixels,
    comment: str | None = None,
    per_line: int = 1,
    wrap: int = 0,
) -> bytes:
    """Plain PPM text: one sample per line (as GIMP writes it), or wrapped at `wrap`."""
    head = "P3\n" + (f"# {comment}\n" if comment else "") + f"{width} {height}\n255\n"
    samples = [str(value) for pixel in pixels for value in pixel]
    if wrap:
        lines, line = [], ""
        for sample in samples:
            if line and len(line) + 1 + len(sample) > wrap:
                lines.append(line)
                line = sample
            else:
                line = f"{line} {sample}" if line else sample
        lines.append(line)
        return (head + "\n".join(lines) + "\n").encode()
    rows = [
        " ".join(samples[i : i + per_line]) for i in range(0, len(samples), per_line)
    ]
    return (head + "\n".join(rows) + "\n").encode()


def value_noise(rng: random.Random, width: int, height: int, cell: int):
    grid_w, grid_h = width // cell + 2, height // cell + 2
    grid = [[rng.random() for _ in range(grid_w)] for _ in range(grid_h)]

    def at(x: float, y: float) -> float:
        gx, gy = x / cell, y / cell
        x0, y0 = int(gx), int(gy)
        tx, ty = gx - x0, gy - y0
        sx, sy = tx * tx * (3 - 2 * tx), ty * ty * (3 - 2 * ty)
        top = grid[y0][x0] * (1 - sx) + grid[y0][x0 + 1] * sx
        bottom = grid[y0 + 1][x0] * (1 - sx) + grid[y0 + 1][x0 + 1] * sx
        return top * (1 - sy) + bottom * sy

    return at


def sunset() -> bytes:
    """A photo-like picture: sky gradient, sun, hills, texture and sensor noise."""
    width, height = 192, 128
    rng = random.Random(2023)
    clouds = value_noise(rng, width, height, 24)
    grain = value_noise(rng, width, height, 4)
    hill_a = [
        height * 0.62 + 9 * math.sin(x / 23.0) + 5 * math.sin(x / 7.3)
        for x in range(width)
    ]
    hill_b = [
        height * 0.78 + 7 * math.sin(x / 31.0 + 1.7) + 3 * math.sin(x / 5.1)
        for x in range(width)
    ]
    pixels = []
    for y in range(height):
        for x in range(width):
            t = y / height
            red, green, blue = 250 - 60 * t, 150 - 90 * t + 40 * (1 - t), 90 + 110 * t
            cloud = clouds(x, y) - 0.55
            if cloud > 0:
                red, green, blue = (
                    red + 160 * cloud,
                    green + 120 * cloud,
                    blue + 90 * cloud,
                )
            distance = math.hypot(x - 128, y - 70)
            if distance < 18:
                red, green, blue = 255, 236 - distance * 2, 160 - distance * 3
            elif distance < 30:
                glow = (30 - distance) / 12
                red, green = red + 40 * glow, green + 30 * glow
            texture = grain(x, y) * 26 - 13
            if y > hill_b[x]:
                red, green, blue = 46 + texture, 62 + texture, 38 + texture * 0.5
            elif y > hill_a[x]:
                red, green, blue = 92 + texture, 84 + texture, 70 + texture * 0.6
            noise = rng.gauss(0, 2.2)
            pixels.append(
                tuple(max(0, min(255, round(c + noise))) for c in (red, green, blue))
            )
    return ppm(width, height, pixels, comment="sunset, drawn by make_samples.py")


SPRITE = [
    "......KKKK......",
    "....KKYYYYKK....",
    "...KYYYYYYYYK...",
    "..KYYKYYYYKYYK..",
    "..KYYKYYYYKYYK..",
    ".KYYYYYYYYYYYYK.",
    ".KYRRYYYYYYRRYK.",
    ".KYYYKYYYYKYYYK.",
    ".KYYYYKKKKYYYYK.",
    "..KYYYYYYYYYYK..",
    "...KKYYYYYYKK...",
    ".....KKKKKK.....",
    "....KBBBBBBK....",
    "...KBBWBBWBBK...",
    "...KBBBBBBBBK...",
    "....KK....KK....",
]
PALETTE = {
    ".": (120, 200, 255),
    "K": (24, 20, 37),
    "Y": (255, 214, 64),
    "R": (240, 90, 110),
    "B": (70, 90, 200),
    "W": (250, 250, 250),
}


def sprite() -> bytes:
    """Pixel art: a 16 by 16 sprite repeated with variations, a handful of colours."""
    tiles_x, tiles_y = 6, 4
    width, height = 16 * tiles_x, 16 * tiles_y
    pixels = []
    for y in range(height):
        for x in range(width):
            tile = (x // 16 + y // 16) % 3
            symbol = SPRITE[y % 16][x % 16]
            if tile == 1 and symbol == "Y":
                symbol = "R"
            if tile == 2 and symbol == ".":
                pixels.append((150, 230, 170))
                continue
            pixels.append(PALETTE[symbol])
    return ppm(width, height, pixels, comment="pixel art, drawn by make_samples.py")


def noise() -> bytes:
    rng = random.Random(84)
    width = height = 64
    pixels = [
        (rng.randrange(256), rng.randrange(256), rng.randrange(256))
        for _ in range(width * height)
    ]
    return ppm(width, height, pixels, per_line=3)


def wrapped() -> bytes:
    """Netpbm's own layout: samples separated by spaces, lines of at most 70 characters."""
    width, height = 64, 48
    pixels = [
        (x * 4, y * 5, (x * y) % 256) for y in range(height) for x in range(width)
    ]
    return ppm(
        width,
        height,
        pixels,
        comment="gradient, lines wrapped like pnmtoplainpnm",
        wrap=70,
    )


def broken() -> bytes:
    """A P3 header that promises more samples than the file holds."""
    return ppm(16, 16, [(200, 100, 50)] * 256)[:-900]


def samples() -> dict[str, bytes]:
    rng = random.Random(7)
    return {
        "song.txt": song(),
        "notes-crlf.txt": notes(),
        "article.html": article(),
        "sunset.ppm": sunset(),
        "sprite.ppm": sprite(),
        "wrapped.ppm": wrapped(),
        "noise.ppm": noise(),
        "broken.ppm": broken(),
        "empty.txt": b"",
        "one-byte.txt": b"A",
        "all-bytes.bin": bytes(range(256)),
        "zeros.bin": bytes(100_000),
        "random.bin": bytes(rng.randrange(256) for _ in range(4096)),
    }


def main() -> None:
    OUT.mkdir(exist_ok=True)
    for name, content in samples().items():
        (OUT / name).write_bytes(content)
        print(f"{name}: {len(content)} bytes")


if __name__ == "__main__":
    main()
