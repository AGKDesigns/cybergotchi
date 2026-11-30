#!/usr/bin/env python3 -I
"""Send the current time to the board ("T<unix seconds>") and echo what it says back."""
import os, sys, termios, time
port = sys.argv[1]
fd = os.open(port, os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
a = termios.tcgetattr(fd)
a[4] = a[5] = termios.B115200
a[3] &= ~(termios.ICANON | termios.ECHO)
termios.tcsetattr(fd, termios.TCSANOW, a)
time.sleep(2.5)                      # let it boot
os.write(fd, f"T{int(time.time())}\n".encode())
buf, t0 = b"", time.time()
while time.time() - t0 < 1.5:
    try: buf += os.read(fd, 4096)
    except BlockingIOError: time.sleep(0.05)
print("board:", "time set" if b"time set" in buf else "no reply (clock not set)")
