#!/usr/bin/env python3
#
#       The Telestrat's serial port : a program that uses TeleMon's own calls sends back each byte that comes, with 1
#       added. So TeleMon's interrupts and buffers are tried too. Run it from anywhere, once build/oric is built and
#       its ROMs are in build/roms/oric. TCP port 6511 must be free.
#
import os, shutil, socket, subprocess, sys, tempfile, time

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.normpath(os.path.join(HERE, "../.."))
sys.path.insert(0, os.path.join(TOP, "source/scripts"))
import control
ROMS = sys.argv[1] if len(sys.argv) > 1 else os.path.join(TOP, "build/roms/oric")
PROGRAM = bytes([0x78, 0xA9, 0x07, 0x8D, 0x21, 0x03, 0x58,                          # SEI : LDA #7 : STA $0321 : CLI  TeleMon at $C000
                 0xA9, 0x83, 0x00, 0x00,                                            # LDA #$83 : BRK XOP0           RS232 in on channel 0
                 0xA9, 0x90, 0x00, 0x02,                                            # LDA #$90 : BRK XOP2           out on channel 2 (1 is the Minitel)
                 0x00, 0x08, 0xB0, 0xFC,                                            # BRK XRD0 : BCS                until one has come
                 0x18, 0x69, 0x01, 0x00, 0x12,                                      # CLC : ADC #1 : BRK XWR2
                 0x4C, 0x0F, 0x40])                                                 # JMP $400F
STORE = PROGRAM[:7] + bytes([0xA9, 0x1C, 0x8D, 0x1F, 0x03,                            # LDA #$1C : STA $031F         4800 baud : XRD0 is too slow for 9600
               0xA9, 0x00, 0x85, 0xF0, 0xA9, 0x50, 0x85, 0xF1,                      # The same start, then to $5000 onwards
               0x00, 0x08, 0xB0, 0xFC, 0xA0, 0x00, 0x91, 0xF0,                      # BRK XRD0 : BCS : LDY #0 : STA ($F0),Y
               0xE6, 0xF0, 0xD0, 0xF4, 0xE6, 0xF1, 0xD0, 0xF0])
failed = 0

def Exchange(uart, data, seconds):
    uart.sendall(data);uart.settimeout(0.5);back = b"";end = time.time() + seconds
    while len(back) < len(data) and time.time() < end:
        try: back += uart.recv(4096)
        except socket.timeout: pass
    return back

with tempfile.TemporaryDirectory() as tmp:
    shutil.copytree(ROMS, os.path.join(tmp, "systems/roms/oric"))
    with socket.socket() as s: s.bind(("127.0.0.1", 0));port = str(s.getsockname()[1])
    p = subprocess.Popen([os.path.join(TOP, "build/oric"), "-storage", tmp, "-headless", "-telestrat", "-uart", "-control", port],
                         env = dict(os.environ, SDL_VIDEODRIVER = "dummy", SDL_AUDIODRIVER = "dummy"), stdout = subprocess.DEVNULL, stderr = subprocess.DEVNULL)
    try:
        time.sleep(8)
        link = control.Link("tcp:127.0.0.1:" + port)
        uart = socket.create_connection(("127.0.0.1", 6511))
        control.WriteMemory(link, 0x4000, PROGRAM)
        link.Command("SETREG", "PC", "4000")
        time.sleep(1)
        Exchange(uart, b"", 0);uart.settimeout(1);uart.recv(99)                      # What TeleMon sends to a Minitel as it opens
        for name, data in (("one byte", b"A"), ("a line", b"HELLO, ORIC\r"), ("every byte", bytes(range(256)))):
            begun = time.time();back = Exchange(uart, data, 12)
            right = back == bytes((b + 1) & 255 for b in data)
            print("{0:<12} : {1}, {2} of {3} back in {4:.1f}s".format(name, "right" if right else "WRONG " + back[:24].hex(" "), len(back), len(data), time.time() - begun))
            failed += not right
        data = bytes(i * 7 & 255 for i in range(1000))
        back = b"".join(Exchange(uart, data[i:i + 100], 5) for i in range(0, 1000, 100))
        right = back == bytes((b + 1) & 255 for b in data);failed += not right
        print("{0:<12} : {1}, 100 at a time".format("1000 bytes", "right" if right else "WRONG"))
        control.WriteMemory(link, 0x400F, STORE);link.Command("SETREG", "PC", "400F");time.sleep(0.5)
        data = bytes((i * 11 + (i >> 8)) & 255 for i in range(4000));begun = time.time()
        uart.sendall(data)
        while time.time() < begun + 16 and control.ReadMemory(link, 0xF0, 2) != bytes([0xA0, 0x5F]): time.sleep(0.1)
        back = control.ReadMemory(link, 0x5000, 4000);right = back == data;failed += not right
        print("{0:<12} : {1}, received without a pause at 4800 baud in {2:.1f}s".format("4000 bytes", "right" if right else "WRONG", time.time() - begun))
        control.SavePNG(os.path.join(tmp, "a.png"), control.Rows(link))
        if len(sys.argv) > 2: shutil.copy(os.path.join(tmp, "a.png"), sys.argv[2])
    finally: p.terminate();p.wait()
sys.exit(1 if failed else 0)
