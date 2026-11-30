#!/usr/bin/env python3
"""Easy installer: copies sLaunch XMB Remastered onto a Switch SD card (UMS or card reader).

Usage:
    python3 tools/install.py                 # asks for the SD card path
    python3 tools/install.py /Volumes/SWITCH # macOS
    python3 tools/install.py E:\\            # Windows
Add --extras to also install the in-game Quick Settings overlay + Ultrahand (R3 trigger).
Your current menu.dnro (and ovlmenu.ovl with --extras) is backed up first.
"""
import os, shutil, sys, time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

def copy_tree(src, sd, backup):
    for base, _, files in os.walk(src):
        for f in files:
            if f.startswith('.') and f != '.overlays':
                continue
            s = os.path.join(base, f)
            rel = os.path.relpath(s, src)
            d = os.path.join(sd, rel)
            if os.path.exists(d) and rel.endswith(('.dnro', 'ovlmenu.ovl')):
                b = os.path.join(backup, rel)
                os.makedirs(os.path.dirname(b), exist_ok=True)
                shutil.copy2(d, b)
                print(f'  backed up  {rel}')
            os.makedirs(os.path.dirname(d), exist_ok=True)
            shutil.copyfile(s, d)
            print(f'  installed  {rel}')

def main():
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    extras = '--extras' in sys.argv
    sd = args[0] if args else input('Path to your Switch SD card: ').strip().strip('"')
    if not os.path.isdir(os.path.join(sd, 'atmosphere')):
        sys.exit(f'{sd} does not look like a Switch SD card (no atmosphere/ folder).')
    if not os.path.isdir(os.path.join(sd, 'qlaunch-ext')):
        sys.exit('sLaunch v2.5.2 is not installed on this card (no qlaunch-ext/). Install it first.')
    backup = os.path.join(sd, 'backup', 'xmb-remastered-' + time.strftime('%Y%m%d-%H%M%S'))
    print(f'Installing to {sd}')
    copy_tree(os.path.join(ROOT, 'sdcard'), sd, backup)
    if extras:
        copy_tree(os.path.join(ROOT, 'sdcard-extras'), sd, backup)
    for base, _, files in os.walk(sd):          # macOS leaves ._ files that confuse the Switch
        for f in files:
            if f.startswith('._'):
                try: os.remove(os.path.join(base, f))
                except OSError: pass
        if base.count(os.sep) - sd.count(os.sep) > 3:
            continue
    print('\nDone. Eject the card, boot CFW, set sLaunch to XMB + PS3 style, then fully restart.')
    if os.path.isdir(backup):
        print(f'Your old files are in {os.path.relpath(backup, sd)}/ on the card.')

if __name__ == '__main__':
    main()
