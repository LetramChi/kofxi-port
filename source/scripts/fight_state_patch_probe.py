#!/usr/bin/env python3
"""Load an existing fight savestate and patch team.leader in-place."""
import argparse, pathlib, subprocess, sys, time
from gdb_client import GdbClient

DEBUGGER = pathlib.Path('/home/tortita/flycast-debugger')
ROM = pathlib.Path('/home/tortita/Documents/Flycast CDI/kofxi.zip')
PAD = DEBUGGER / 'virtual_pad_daemon.py'
P1, P2 = 0x8C27CBA4, 0x8C27CD9C

def main():
    ap=argparse.ArgumentParser()
    ap.add_argument('--slot',type=int,default=3)
    ap.add_argument('--mode',choices=('none','follow','show'),default='show')
    ap.add_argument('--seconds',type=float,default=20)
    args=ap.parse_args(); procs=[]
    try:
        for side in ('P1','P2'):
            procs.append(subprocess.Popen([sys.executable,str(PAD),side],cwd=DEBUGGER,start_new_session=True))
        fly=[str(DEBUGGER/'flycast-gdb'),'-config',
             'config:Debug.GDBEnabled=yes,config:Debug.GDBWaitForConnection=no,'
             'config:Dreamcast.AutoLoadState=yes,config:Dreamcast.SavestateSlot='+str(args.slot),str(ROM)]
        procs.append(subprocess.Popen(fly,cwd=DEBUGGER,start_new_session=True))
        time.sleep(6)
        c=GdbClient(); c.interrupt()
        print('savestate cargado y pausado',flush=True)
        deadline=time.monotonic()+args.seconds
        while True:
            vals=[]
            for base in (P1,P2):
                leader=c.read_mem(base+1,1)[0]; point=c.read_mem(base+3,1)[0]
                vals.append((leader,point))
                if args.mode!='show':
                    value=point if args.mode=='follow' else 0xff
                    c.write_mem(base+1,bytes([value]))
            print('P1 leader/point=%02x/%02x P2 leader/point=%02x/%02x' % (vals[0][0],vals[0][1],vals[1][0],vals[1][1]),flush=True)
            if args.mode=='show' or time.monotonic()>=deadline: break
            c.cont(); time.sleep(.25); c.interrupt()
        c.close()
    finally:
        for p in reversed(procs):
            if p.poll() is None: p.terminate()
if __name__=='__main__': main()
