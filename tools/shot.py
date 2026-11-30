#!/usr/bin/env python3 -I
"""Grab what is on the screen: tools/shot.py out.png (needs Pillow)"""
import os, sys, termios, time, glob
from PIL import Image
port = glob.glob('/dev/cu.usbmodem*')[0]
fd = os.open(port, os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
a = termios.tcgetattr(fd); a[4] = a[5] = termios.B115200; a[3] &= ~(termios.ICANON | termios.ECHO)
termios.tcsetattr(fd, termios.TCSANOW, a)
time.sleep(0.3); termios.tcflush(fd, termios.TCIFLUSH)
os.write(fd, b"S\n")
buf, t0, need = b"", time.time(), 240 * 240 * 2
while time.time() - t0 < 30:
    try: buf += os.read(fd, 65536)
    except BlockingIOError: time.sleep(0.02)
    k = buf.find(b"SHOT\n")
    if k >= 0 and len(buf) - k - 5 >= need: break
k = buf.find(b"SHOT\n")
if k < 0 or len(buf) - k - 5 < need: sys.exit("no screenshot (got %d bytes)" % len(buf))
px = buf[k + 5:k + 5 + need]
img = Image.new("RGB", (240, 240))
img.putdata([((v >> 11) * 255 // 31, ((v >> 5) & 63) * 255 // 63, (v & 31) * 255 // 31)
             for v in (int.from_bytes(px[i:i + 2], "little") for i in range(0, need, 2))])
img.resize((480, 480), Image.NEAREST).save(sys.argv[1] if len(sys.argv) > 1 else "shot.png")
print("saved")
