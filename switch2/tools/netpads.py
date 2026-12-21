#!/usr/bin/env python3
"""blur-nx Switch 2 test aid: drive the four network controllers (input_net_pads_port, net_pads_switch.cpp).

    netpads.py HOST[:PORT] CMD...      one or more commands, run in order:
      on N              player N's controller connects (no buttons)
      off N             player N's controller goes away
      tap N BTN [ms]    press BTN (A, B, PLUS, UP, A+B ...) on player N for ms (default 120), then release
      hold N BTN [LX LY RX RY]   hold buttons (and sticks, -1..1) until the next command for N
      wait ms           sleep
      state             which controllers are on
Scripted controllers: never a physical-pad pass.
"""
import socket
import sys
import time


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    host, _, port = sys.argv[1].partition(':')
    s = socket.create_connection((host, int(port or 6200)), timeout=5)
    f = s.makefile('rw')

    def send(line):
        f.write(line + '\n')
        f.flush()
        reply = f.readline().strip()
        if not reply.startswith('ok'):
            sys.exit(f'{line!r}: {reply}')
        return reply

    args = sys.argv[2:]
    i = 0
    while i < len(args):
        cmd = args[i]
        if cmd == 'on':
            send(f'pad {args[i + 1]} 0'); i += 2
        elif cmd == 'off':
            send(f'off {args[i + 1]}'); i += 2
        elif cmd == 'tap':
            n, btn = args[i + 1], args[i + 2]
            ms = 120
            i += 3
            if i < len(args) and args[i].isdigit():
                ms = int(args[i]); i += 1
            send(f'pad {n} {btn}')
            time.sleep(ms / 1000)
            send(f'pad {n} 0')
        elif cmd == 'hold':
            n, btn = args[i + 1], args[i + 2]
            i += 3
            sticks = []
            while i < len(args) and len(sticks) < 4:
                try:
                    float(args[i])
                except ValueError:
                    break
                sticks.append(args[i]); i += 1
            send(f'pad {n} {btn} ' + ' '.join(sticks) if sticks else f'pad {n} {btn}')
        elif cmd == 'wait':
            time.sleep(int(args[i + 1]) / 1000); i += 2
        elif cmd == 'state':
            print(send('state')); i += 1
        elif cmd == 'cvar':  # cvar NAME VALUE: a flag set at run time
            print(send(f'cvar {args[i + 1]} {args[i + 2]}')); i += 3
        else:
            sys.exit(f'unknown command {cmd}')
    s.close()


if __name__ == '__main__':
    main()
