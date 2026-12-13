"""Verify rendered AprilTags against the official tag36h11 images (run outside Unreal).

Takes viewport screenshots produced by capture_field_views (square-on tag views),
finds each black tag square, samples its 8x8 cells and compares them with every
rotation/mirror of all 32 official images. PASS = the expected ID matches with
0 wrong cells, unrotated and unmirrored.

    python verify_apriltags.py <screenshot.png> <expected_id> [<expected_id> ...]
"""
import sys
from PIL import Image

SRC = "CAD/Source/AprilTags/tag36_11_%05d.png"


def official(i):
    im = Image.open(SRC % i).convert("L")
    return [[1 if im.getpixel((x, y)) < 128 else 0 for x in range(1, 9)] for y in range(1, 9)]


def variants(g):
    out, cur = {}, g
    for k in range(4):
        out["rot%d" % (k * 90)] = cur
        out["rot%d_mirror" % (k * 90)] = [row[::-1] for row in cur]
        cur = [list(r) for r in zip(*cur[::-1])]
    return out


def find_squares(im, thresh=None):
    """Bounding boxes of large dark connected regions (the tag black squares)."""
    w, h = im.size
    px = im.load()
    if thresh is None:   # adaptive: halfway between the darkest pixels and the image median
        vals = sorted(im.resize((96, 48)).getdata())
        thresh = (vals[len(vals) // 50] + vals[len(vals) // 2]) / 2
    seen = bytearray(w * h)
    boxes = []
    for y in range(0, h, 2):
        for x in range(0, w, 2):
            if seen[y * w + x] or px[x, y] >= thresh:
                continue
            stack, x0, x1, y0, y1, n = [(x, y)], x, x, y, y, 0
            seen[y * w + x] = 1
            while stack:
                cx, cy = stack.pop()
                n += 1
                x0, x1, y0, y1 = min(x0, cx), max(x1, cx), min(y0, cy), max(y1, cy)
                for nx, ny in ((cx + 2, cy), (cx - 2, cy), (cx, cy + 2), (cx, cy - 2)):
                    if 0 <= nx < w and 0 <= ny < h and not seen[ny * w + nx] and px[nx, ny] < thresh:
                        seen[ny * w + nx] = 1
                        stack.append((nx, ny))
            bw, bh = x1 - x0, y1 - y0
            # a tag's black border ring: big, roughly square, not filling its box (interior has white cells)
            if bw > 60 and bh > 60 and 0.8 < bw / bh < 1.25 and n * 4 < bw * bh * 0.9:
                boxes.append((x0, y0, x1, y1))
    return sorted(boxes)


def sample(im, box):
    """8x8 cell values: median of a 3x3 patch per cell, thresholded halfway between the tag's own
    black ring (outer cells) and its white quiet zone (just outside the ring), so a soft shadow
    across part of the tag doesn't flip cells."""
    x0, y0, x1, y1 = box
    px = im.load()
    cw, ch = (x1 - x0) / 8.0, (y1 - y0) / 8.0

    def patch(cx, cy):
        W, H = im.size
        vals = sorted(px[min(W - 1, max(0, int(cx + dx * cw / 6))), min(H - 1, max(0, int(cy + dy * ch / 6)))]
                      for dx in (-1, 0, 1) for dy in (-1, 0, 1))
        return vals[4]

    cells = [[patch(x0 + (c + 0.5) * cw, y0 + (r + 0.5) * ch) for c in range(8)] for r in range(8)]
    ring = [cells[r][c] for r in range(8) for c in range(8) if r in (0, 7) or c in (0, 7)]
    w, h = im.size
    quiet = [patch(min(w - 1, max(0, x)), min(h - 1, max(0, y))) for x, y in
             ((x0 - 0.5 * cw, (y0 + y1) / 2), (x1 + 0.5 * cw, (y0 + y1) / 2),
              ((x0 + x1) / 2, y0 - 0.5 * ch), ((x0 + x1) / 2, y1 + 0.5 * ch))]
    t = (sorted(ring)[len(ring) // 2] + sorted(quiet)[len(quiet) // 2]) / 2
    return [[1 if v < t else 0 for v in row] for row in cells]


def main(path, expected):
    im = Image.open(path).convert("L")
    boxes = []
    for t in (40, 60, 90, None):                     # lighting differs per view; try several thresholds
        boxes += find_squares(im, t)
    # The camera looks square-on at the expected tag, so only judge the square nearest the image centre.
    w, h = im.size
    boxes = sorted(boxes, key=lambda b: ((b[0] + b[2]) / 2 - w / 2) ** 2 + ((b[1] + b[3]) / 2 - h / 2) ** 2)[:1]
    results = []
    for box in boxes:
        g = sample(im, box)
        best = min((sum(a != b for ra, rb in zip(g, v) for a, b in zip(ra, rb)), i, k)
                   for i in range(1, 33) for k, v in variants(official(i)).items())
        aspect = (box[3] - box[1]) / (box[2] - box[0])
        results.append({"box": box, "aspect_h_w": round(aspect, 3), "id": best[1], "orientation": best[2], "wrong_cells": best[0]})
    ok = all(r["wrong_cells"] == 0 and r["orientation"] == "rot0" and 0.97 < r["aspect_h_w"] < 1.03 for r in results) \
        and sorted(r["id"] for r in results) == sorted(expected)
    for r in results:
        print(r)
    print("PASS" if ok else "FAIL", "expected", sorted(expected))
    return ok


if __name__ == "__main__":
    sys.exit(0 if main(sys.argv[1], [int(a) for a in sys.argv[2:]]) else 1)
