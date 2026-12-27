#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      machine.py
#       Purpose :   What belongs to the Oric in control.py.
#       Date :      27th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       control.py is the same in every emulator. The settings, and what they do, are at its start.
#
# *******************************************************************************************
# *******************************************************************************************

from control import *

NAME = "the Oric"
GREETING = "ORICCONTROL"
ROMS = "oric"
HAS = "tape rewind turbo sound network profile regs load type joy nmi screen"
FRAME_RATE = 1000000 / (312 * 64)   # 50.08 frames a second
REGISTERS = ["A","X","Y","S","P","PC"]
FLAGS = ("P","NV-BDIZC")
JOYSTICK = { "up":1,"down":2,"left":4,"right":8,"fire":16 }
PLAYERS = { "1":"1","2":"2" }
DRIVES = { "a":"0","b":"1","c":"2","d":"3" }

MACHINES = { "atmos":"0","oric1":"1","telestrat":"2" }
#
#       The text on the screen. Attributes, which set colours and so on, are spaces.
#
def ScreenLines(link):
    data = ReadMemory(link,0xBB80,40 * 28)
    return [ "".join(chr(c & 0x7F) if (c & 0x7F) >= 0x20 and (c & 0x7F) < 0x7F else " " for c in data[y * 40:(y + 1) * 40]).rstrip() for y in range(28) ]

@Command("reset [atmos | oric1 | telestrat] [disk | jasmin | nodisk]","turn it off and on, perhaps as another machine",words = (0,2))
def ResetCommand(link,storage,words,args):
    for w in words:
        if w not in ("atmos","oric1","telestrat","disk","jasmin","nodisk"): raise ControlError("reset [atmos | oric1 | telestrat] [disk | jasmin | nodisk]")
    if words:
        oric1 = MACHINES.get(words[0],"0")
        link.Command("RESET",oric1,"1" if "disk" in words else "2" if "jasmin" in words else "0")
    else: link.Command("RESET")

@Command("chips","the VIA's registers, and the AY-3-8912's","memory")
def ChipsCommand(link,storage,words,args):
    data = bytes.fromhex(link.Command("CHIPS"))
    for i,name in enumerate(("VIA","AY ")): print(name," ".join("{0:02X}".format(d) for d in data[i * 16:i * 16 + 16]))
