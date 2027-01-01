#!/usr/bin/env python3
"""Ordinary documented QMP transport for a privately owned Xemu test guest.
No guest memory writes, game commands, source state changes, or external input.
"""
import json
import re
import select
import subprocess
import time

# QEMU qcode keyboard keys delivered to an actual standard USB HID keyboard.
KEYS = frozenset(
    "a b c d e f g h i j k l m n o p q r s t u v w x y z "
    "1 2 3 4 5 6 7 8 9 0 ret esc tab spc up down left right "
    "shift shift_r ctrl ctrl_r alt alt_r backspace insert delete "
    "home end pgup pgdn f1 f2 f3 f4 f5 f6 f7 f8 f9 f10 f11 f12 kp_0 kp_1"
    .split()
)

class QMPError(RuntimeError):
    pass

class QMP:
    """JSON line transport connected to a private Xemu -qmp stdio subprocess."""
    def __init__(self, process: subprocess.Popen, log=None):
        self.process=process
        self.log=log
        self.buffer=bytearray()
        self.next_id=0
        self.events=[]
        self.attached=False

    def receive(self, timeout=15):
        deadline=time.monotonic()+timeout
        while b"\n" not in self.buffer:
            remaining=deadline-time.monotonic()
            if remaining<=0:
                raise TimeoutError("QMP reply timed out")
            fd=self.process.stdout.fileno()
            if not select.select([fd],[],[],remaining)[0]:
                raise TimeoutError("QMP reply timed out")
            import os
            data=os.read(fd,65536)
            if not data:
                raise QMPError("emulator exited")
            self.buffer.extend(data)
        line,_,rest=self.buffer.partition(b"\n")
        self.buffer=bytearray(rest)
        if self.log:
            self.log.write(line.decode("utf-8","replace")+"\n")
            self.log.flush()
        return json.loads(line)

    def initialize(self):
        hello=self.receive(30)
        if "QMP" not in hello:
            raise QMPError("not a QMP monitor")
        self.command("qmp_capabilities")

    def command(self, name, args=None, timeout=15):
        self.next_id+=1
        ident=self.next_id
        request={"execute":name,"id":ident}
        if args is not None: request["arguments"]=args
        data=json.dumps(request,separators=(",",":")).encode()+b"\n"
        self.process.stdin.write(data)
        self.process.stdin.flush()
        deadline=time.monotonic()+timeout
        while True:
            reply=self.receive(max(.001,deadline-time.monotonic()))
            if "event" in reply:
                self.events.append(reply)
                continue
            if reply.get("id")!=ident:
                raise QMPError("unexpected QMP reply ID")
            if "error" in reply:
                raise QMPError(str(reply["error"]))
            if "return" not in reply:
                raise QMPError("missing QMP return")
            return reply["return"]

    def attach_usb_keyboard(self):
        """Actual standard emulated USB peripheral; no source game injection."""
        if self.attached:
            raise QMPError("test keyboard already attached")
        result=self.command("device_add",{"driver":"usb-kbd","port":"1.3","id":"kbd"})
        self.attached=True
        return result

    def tap(self, keys, hold_ms=160):
        """Deliver ordinary standard key down/up via actual emulated USB HID.
        Caller must first verify attachment and visible/observed UI.
        """
        if not self.attached:
            raise QMPError("test real keyboard not attached")
        keys=list(keys)
        if not keys or len(keys)>4 or len(set(keys))!=len(keys) or any(k not in KEYS for k in keys):
            raise ValueError("unsupported standard key combination")
        if not 1<=hold_ms<=5000:
            raise ValueError("bounded ordinary key hold")
        return self.command("send-key",{"keys":[{"type":"qcode","data":k} for k in keys],"hold-time":hold_ms})

    def read_words(self,address,count):
        """Read only a known self-owned, mapped receipt selected by caller."""
        if not (0x10000<=address<0x80000000 and address%4==0 and 1<=count<=4096):
            raise ValueError("invalid bounded source-receipt range")
        text=self.command("human-monitor-command",{"command-line":f"x /{count}wx 0x{address:x}"},timeout=20)
        words=[]
        for line in text.splitlines():
            match=re.fullmatch(r"[0-9a-fA-F]+:\s*(.*)",line)
            if match:
                words.extend(int(x,16) for x in re.findall(r"0x([0-9a-fA-F]{8})\b",match.group(1)))
        if len(words)!=count:
            return None
        return words

    def stable_receipt(self,address,count,magic,sequence_index=6):
        first=self.read_words(address,count)
        if first is None or first[:len(magic)]!=list(magic) or first[sequence_index]&1:
            return None
        second=self.read_words(address,count)
        return first if first==second else None

    def quit(self):
        return self.command("quit")
