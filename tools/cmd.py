#!/usr/bin/env python3 -I
"""Send one command line to the board and print its reply: tools/cmd.py Q"""
import os, sys, termios, time, glob
port = glob.glob('/dev/cu.usbmodem*')[0]
fd = os.open(port, os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
a = termios.tcgetattr(fd); a[4] = a[5] = termios.B115200; a[3] &= ~(termios.ICANON | termios.ECHO)
termios.tcsetattr(fd, termios.TCSANOW, a)
time.sleep(float(sys.argv[2]) if len(sys.argv) > 2 else 0.3)
os.write(fd, (sys.argv[1] + "\n").encode())
buf, t0 = b"", time.time()
while time.time() - t0 < 1.0:
    try: buf += os.read(fd, 4096)
    except BlockingIOError: time.sleep(0.05)
print(buf.decode(errors='replace').strip()[-400:])
