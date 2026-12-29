#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      getroms.py
#       Purpose :   Finds the Oric's ROMs in a zip file or a directory, whatever they are called.
#       Date :      25th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       python3 getroms.py <zip file or directory> [directory]
#
#       The second is build/roms/oric if not given, where the PC's emulator looks as well as in
#       /systems/roms/oric on its storage. "control.py roms" sends them from there to the SD card. They are
#       known by their SHA-256. Any that aren't there are listed. See documents/roms.md.
#
import hashlib,os,sys,zipfile

TARGET = os.path.join(os.path.dirname(os.path.abspath(__file__)),"../../build/roms/oric")
MOST = 65536                                                                    # Bigger files aren't looked at
ROMS = {                                                                        # Their SHA-256s
    "ed28568574716eef5d7c0fde2568d7a47a6e4b1fbca81daff3be05e45723466d":"basic11b.rom",
    "83d341dab126092f7a6d56f6a92bca0643ff3aa6529d896085004f958c9be2ff":"basic10.rom",
    "1b82882eeaddba463e3f89218fd9eb30147345e540bbccf96bf30c14d2e45941":"microdis.rom",
    "60d9aaaa7e787080779acbf8ad7af81fe9b8851af5e395c2f3bf10c114a76a23":"jasmin.rom", # Only for a Jasmin
    # The rest are only for a Telestrat
    "0ed991887342fba9e4b71668ff4c14ed93c2b3a19b4874dd0282404a1c442094":"telmon24.rom",
    "08eaf63a55a7659a6da7c91cf4a57bb0e2e21ff856d0957928605aa5feed09c6":"hyperbas.rom",
    "49921a9f932f7ecc2947b9b08f0451a393dc48f55317209c44338dc8bcf227ee":"teleass.rom",
    "f213042b9b166b443b8a5a336a325ba4a2ae9482db369754932a7b3c802ed980":"telmatic.rom",
}

def Files(source):
    if os.path.isdir(source):
        for directory,_,names in os.walk(source):
            for name in names:
                path = os.path.join(directory,name)
                if os.path.isfile(path) and os.path.getsize(path) <= MOST: yield open(path,"rb").read()
    else:
        with zipfile.ZipFile(source) as z:
            for i in z.infolist():
                if i.file_size <= MOST: yield z.read(i)

if len(sys.argv) < 2: sys.exit("getroms.py <zip file or directory> [directory]")
target = sys.argv[2] if len(sys.argv) > 2 else TARGET
os.makedirs(target,exist_ok = True)
found = set()
for data in Files(sys.argv[1]):
    name = ROMS.get(hashlib.sha256(data).hexdigest())
    if name is None: continue
    with open(os.path.join(target,name),"wb") as f: f.write(data)
    found.add(name)
for name in sorted(set(ROMS.values()) - found): print(name,"isn't there")
print("{0} of {1} ROMs, in {2}".format(len(found),len(ROMS),target))
sys.exit(len(found) != len(ROMS))
