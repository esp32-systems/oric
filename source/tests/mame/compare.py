#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      compare.py
#       Purpose :   Compares the picture with MAME's, for screens of random bytes.
#       Date :      25th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#           compare.py [first] [count]          Which screens. Each number is a different one
#
#       Each is a tape made here, that fills $9800-$BFDF with random bytes and stops. So it has every attribute,
#       in text and hires, and changes of mode in the middle of lines. (Not 60Hz, as it moves the picture.) Both
#       emulators load it, and their pictures should be the same, but flashing can be on or off.
#
#       It needs MAME, and its ROMs for "orica" in $MAMEROMS. MAME is only run, and nothing of it is here.
#
# *******************************************************************************************

import concurrent.futures,os,random,struct,subprocess,sys,tempfile,zlib

START,END = 0x9800,0xBFDF
WIDTH,HEIGHT = 240,224
EMULATOR = os.path.join(os.path.dirname(os.path.abspath(__file__)),"../../../build/oric")
ROMS = os.environ.get("MAMEROMS","roms")

def Tape(seed):
    r = random.Random(seed)
    data = bytearray(r.randrange(256) for _ in range(END - START + 1))
    for i in range(0xA000 - START,len(data)):
        if r.random() < 0.7: data[i] |= 0x20 if r.random() < 0.5 else 0x40      # Fewer attributes
        if data[i] & 0x78 == 0x18: data[i] |= 2                                 # 50Hz
    data[:4] = [ 0x78,0x4C,(START + 1) & 0xFF,(START + 1) >> 8 ]                # SEI, and JMP to itself
    header = bytes([ 0,0,0x80,0xC7,END >> 8,END & 0xFF,START >> 8,START & 0xFF,0 ])
    return b"\x16" * 8 + b"\x24" + header + b"R\0" + bytes(data)

def ReadPNG(name):                                                              # RGB, no interlace
    data,at,packed = open(name,"rb").read(),8,b""
    while at < len(data):
        size,kind = struct.unpack(">I4s",data[at:at + 8])
        if kind == b"IDAT": packed += data[at + 8:at + 8 + size]
        at += size + 12
    raw,stride,rows,above = zlib.decompress(packed),WIDTH * 3,[],bytearray(WIDTH * 3)
    for y in range(HEIGHT):
        kind,row = raw[y * (stride + 1)],bytearray(raw[y * (stride + 1) + 1:(y + 1) * (stride + 1)])
        for i in range(stride):
            a,b,c = row[i - 3] if i > 2 else 0,above[i],above[i - 3] if i > 2 else 0
            if kind == 4:
                p = a + b - c
                add = min((abs(p - a),0,a),(abs(p - b),1,b),(abs(p - c),2,c))[2]
            else: add = (0,a,b,(a + b) // 2)[kind]
            row[i] = (row[i] + add) & 0xFF
        rows.append(bytes(row));above = row
    return rows

def ReadPPM(name):                                                              # The display, 4 x 3
    data = open(name,"rb").read()
    data = data[data.index(b"255\n") + 4:]
    rows = []
    for y in range(HEIGHT):
        row = data[(24 + y * 3) * 3840 + 160 * 3:(24 + y * 3) * 3840 + 1120 * 3]
        rows.append(b"".join(row[i:i + 3] for i in range(0,len(row),12)))
    return rows

def Compare(seed):
    with tempfile.TemporaryDirectory() as d:
        tape = os.path.join(d,"r.tap")
        open(tape,"wb").write(Tape(seed))
        subprocess.run(["mame","orica","-rompath",ROMS,"-cass",tape,"-video","none","-sound","none","-nothrottle","-skip_gameinfo",
            "-seconds_to_run","95","-autoboot_delay","5","-autoboot_command",'CLOAD""\\n',"-snapshot_directory",d,"-cfg_directory",d,
            "-nvram_directory",d],cwd = os.getcwd(),env = dict(os.environ,PATH = os.environ["PATH"] + ":/usr/games"),capture_output = True)
        ours = []
        for frames in (900,916):
            picture = os.path.join(d,"{0}.ppm".format(frames))
            subprocess.run([EMULATOR,"-storage",d,"-headless","-speed","0","-frames",str(frames),"-load",tape,"-screenshot",picture],capture_output = True)
            ours.append(ReadPPM(picture))
        theirs = ReadPNG(os.path.join(d,"orica","0000.png"))
    wrong = [ sum(o[y][i:i + 3] != theirs[y][i:i + 3] for y in range(HEIGHT) for i in range(0,WIDTH * 3,3)) for o in ours ]
    if min(wrong) and "-v" in sys.argv:
        o = ours[wrong.index(min(wrong))]
        for y in range(HEIGHT):
            cells = [ x for x in range(40) if o[y][x * 18:x * 18 + 18] != theirs[y][x * 18:x * 18 + 18] ]
            if cells: print("  line",y,"cells",cells)
    return seed,min(wrong)

numbers = [ int(a) for a in sys.argv[1:] if a.isdigit() ]
first,count = (numbers + [1,4][len(numbers):])[:2]
bad = 0
with concurrent.futures.ThreadPoolExecutor(4) as pool:
    for seed,wrong in pool.map(Compare,range(first,first + count)):
        print("Screen {0} : {1}".format(seed,"the same" if wrong == 0 else "{0} pixels different".format(wrong)))
        bad += wrong != 0
print("FAILED" if bad else "passed")
sys.exit(bad != 0)
