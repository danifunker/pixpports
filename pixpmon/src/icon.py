# icon.py OUT.ico: the icon of PiXPMon, a magnifying glass over three lines of a list
import struct, sys
def image(n):
    px = []
    for y in range(n):
        for x in range(n):
            u, v = (x + .5) * 32 / n, (y + .5) * 32 / n; c = (0, 0, 0, 0)
            if 2 <= u < 25 and 2 <= v < 29: c = (255, 255, 255, 255) if 3 <= u < 24 and 3 <= v < 28 else (90, 100, 120, 255)
            for k, q in enumerate(((60, 120, 210), (60, 160, 80), (220, 120, 40), (150, 150, 160))):
                if 5 <= u < 22 and 6 + 5 * k <= v < 8 + 5 * k: c = q + (255,)
            d = ((u - 19) ** 2 + (v - 18) ** 2) ** .5
            if d < 6.2: c = tuple(int(a * .45 + b * .55) for a, b in zip((c if c[3] else (200, 225, 250, 255))[:3], (190, 220, 250))) + (255,)
            if 6.2 <= d < 8.2: c = (40, 60, 100, 255)
            if d >= 7.8 and abs((u - 19) - (v - 18)) < 2.4 and u > 23 and u + v < 59: c = (40, 60, 100, 255)
            px.append(c)
    b = struct.pack('<IiiHHIIiiII', 40, n, n * 2, 1, 32, 0, n * n * 4, 0, 0, 0, 0)
    for y in range(n - 1, -1, -1): b += b''.join(struct.pack('BBBB', p[2], p[1], p[0], p[3]) for p in px[y * n:y * n + n])
    w = (n + 31) // 32 * 4
    return b + b''.join(bytes(sum((px[y * n + x * 8 + i][3] == 0) << (7 - i) for i in range(8)) if x * 8 < n else 0 for x in range(w)) for y in range(n - 1, -1, -1))
I = [(n, image(n)) for n in (16, 32, 48)]; at = 6 + 16 * len(I); o = struct.pack('<HHH', 0, 1, len(I))
for n, d in I: o += struct.pack('<BBBBHHII', n, n, 0, 0, 1, 32, len(d), at); at += len(d)
open(sys.argv[1], 'wb').write(o + b''.join(d for _, d in I))
