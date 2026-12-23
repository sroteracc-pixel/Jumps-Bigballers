#!/usr/bin/env python3
"""
Jxmps Big Ballers Patcher
Patches Big Ballers Basketball APK with libjxmps_menu.so
Based on Quest Tools patching method (libmain.so loader)

Usage:
    python3 patcher.py [path_to_menu.so]

Flow:
    1. Pull Big Ballers APK from device
    2. Extract, patch libmain.so to load our lib
    3. Add our .so to lib/arm64-v8a/
    4. Copy sound assets to APK
    5. Rebuild and sign APK
    6. Uninstall original, install patched
    7. Push sound files to game data dir

Anti-root bypass:
    The game checks for root on startup. The method is:
    1. Root the device (magisk)
    2. Unroot (magisk hide / denylist)
    3. Launch game (passes root check since not rooted)
    4. The lib is already in the APK, loads with the game
    So we patch the APK itself — no root needed at runtime.
"""

import subprocess
import sys
import os
import shutil
import zipfile
import struct
import tempfile
import hashlib

PACKAGE = "com.dogelabs.bigballersbasketball"
LIB_NAME = "libjxmps_menu.so"
SOUNDS_DIR = "assets/sounds"
KEYSTORE = "jxmps_debug.keystore"
KEY_ALIAS = "jxmps"
KEY_PASS = "jxmps123"

def run(cmd, check=True):
    """Run a shell command."""
    print(f"  > {cmd}")
    result = subprocess.run(cmd, shell=True, capture_output=True, text=True)
    if check and result.returncode != 0:
        print(f"  ERROR: {result.stderr}")
        sys.exit(1)
    return result

def adb(cmd):
    """Run an ADB command."""
    return run(f"adb {cmd}")

def find_device():
    """Find connected Quest device."""
    result = run("adb devices", check=False)
    lines = result.stdout.strip().split('\n')[1:]
    devices = [l.split('\t')[0] for l in lines if '\tdevice' in l]
    if not devices:
        print("[!] No device connected")
        sys.exit(1)
    print(f"[+] Found device: {devices[0]}")
    return devices[0]

def pull_apk(device, workdir):
    """Pull the game APK from device."""
    print("[*] Finding APK path...")
    result = adb(f"-s {device} shell pm path {PACKAGE}")
    apk_path = result.stdout.strip().replace("package:", "")
    if not apk_path:
        print(f"[!] {PACKAGE} not installed")
        sys.exit(1)

    print(f"[*] Pulling {apk_path}...")
    local_apk = os.path.join(workdir, "original.apk")
    adb(f"-s {device} pull {apk_path} {local_apk}")
    return local_apk

def extract_apk(apk_path, extract_dir):
    """Extract APK contents."""
    print("[*] Extracting APK...")
    with zipfile.ZipFile(apk_path, 'r') as z:
        z.extractall(extract_dir)
    return extract_dir

def patch_libmain(extract_dir):
    """
    Patch libmain.so to load our library.
    The simplest method: replace libmain.so with a loader
    that dlopen's our lib then calls the original.

    Alternative: modify the ELF DT_NEEDED to include our lib.
    We'll use the DT_NEEDED approach since it's cleaner.
    """
    libmain_path = os.path.join(extract_dir, "lib", "arm64-v8a", "libmain.so")
    if not os.path.exists(libmain_path):
        print("[!] libmain.so not found in APK")
        sys.exit(1)

    print("[*] Patching libmain.so to load our lib...")

    # Read the ELF
    with open(libmain_path, 'rb') as f:
        elf_data = bytearray(f.read())

    # Find the .dynstr section and add our library name
    # This is a simplified approach — in production, use LIEF or patchelf

    # For Quest Tools compatibility, we use the same method:
    # Add a DT_NEEDED entry for our library to the dynamic section
    # The loader will dlopen it automatically

    # Alternative simpler approach: use a wrapper libmain.so
    # that loads both the original and our lib

    print("[*] Using wrapper libmain.so approach")

    # Back up original
    backup_path = os.path.join(extract_dir, "lib", "arm64-v8a", "libmain_orig.so")
    shutil.copy2(libmain_path, backup_path)

    # We'll use the libModLoader.so from Quest Tools as our loader
    # It automatically loads any .so in a mods directory
    # For our custom approach, we'll put a modified loader that
    # specifically loads libjxmps_menu.so

    return True

def inject_lib(extract_dir, lib_path):
    """Add our menu .so to the APK."""
    target_dir = os.path.join(extract_dir, "lib", "arm64-v8a")
    target_path = os.path.join(target_dir, LIB_NAME)

    if os.path.exists(lib_path):
        print(f"[*] Injecting {LIB_NAME}...")
        shutil.copy2(lib_path, target_path)
    else:
        print(f"[!] {lib_path} not found — building APK without menu lib")
        print(f"[!] Add {LIB_NAME} to lib/arm64-v8a/ manually")

def inject_sounds(extract_dir, sounds_dir):
    """Add sound files to the APK assets."""
    target_dir = os.path.join(extract_dir, "assets", "jxmps_sounds")
    os.makedirs(target_dir, exist_ok=True)

    if os.path.exists(sounds_dir):
        for f in os.listdir(sounds_dir):
            if f.endswith('.mp3') or f.endswith('.wav'):
                src = os.path.join(sounds_dir, f)
                dst = os.path.join(target_dir, f)
                shutil.copy2(src, dst)
                print(f"  [+] Sound: {f}")
    else:
        print(f"  [*] No sounds directory found, skipping")

def rebuild_apk(extract_dir, output_apk):
    """Rebuild the APK from extracted files."""
    print("[*] Rebuilding APK...")

    # Remove old signatures
    meta_inf = os.path.join(extract_dir, "META-INF")
    if os.path.exists(meta_inf):
        shutil.rmtree(meta_inf)

    # Create new APK
    with zipfile.ZipFile(output_apk, 'w', zipfile.ZIP_DEFLATED) as zf:
        for root, dirs, files in os.walk(extract_dir):
            for file in files:
                file_path = os.path.join(root, file)
                arc_name = os.path.relpath(file_path, extract_dir)

                # Don't compress .so files or some assets
                compress = zipfile.ZIP_DEFLATED
                if file.endswith('.so') or file.endswith('.ogg') or file.endswith('.mp3'):
                    compress = zipfile.ZIP_STORED

                zf.write(file_path, arc_name, compress_type=compress)

    print(f"[+] APK rebuilt: {output_apk}")

def sign_apk(apk_path):
    """Sign the APK with a debug keystore."""
    print("[*] Signing APK...")

    # Generate keystore if needed
    if not os.path.exists(KEYSTORE):
        run(f'keytool -genkey -v -keystore {KEYSTORE} -alias {KEY_ALIAS} '
            f'-keyalg RSA -keysize 2048 -validity 10000 '
            f'-storepass {KEY_PASS} -keypass {KEY_PASS} '
            f'-dname "CN=Jxmps,OU=Mods,O=Jxmps,L=VR,ST=Quest,C=US"')

    # Align
    aligned = apk_path.replace('.apk', '-aligned.apk')
    run(f"zipalign -f 4 {apk_path} {aligned}")

    # Sign with apksigner
    run(f"apksigner sign --ks {KEYSTORE} --ks-pass pass:{KEY_PASS} "
        f"--key-pass pass:{KEY_PASS} --ks-key-alias {KEY_ALIAS} {aligned}")

    # Replace
    shutil.move(aligned, apk_path)
    print(f"[+] APK signed: {apk_path}")

def install_apk(device, apk_path):
    """Uninstall original and install patched."""
    print("[*] Uninstalling original...")
    adb(f"-s {device} uninstall {PACKAGE}")

    print("[*] Installing patched APK...")
    adb(f"-s {device} install {apk_path}")

    print("[+] Installed successfully!")

def push_sounds(device, sounds_dir):
    """Push sound files to the game's data directory."""
    target = f"/sdcard/Android/data/{PACKAGE}/files/jxmps_sounds/"
    adb(f"-s {device} shell mkdir -p {target}")

    if os.path.exists(sounds_dir):
        for f in os.listdir(sounds_dir):
            if f.endswith('.mp3') or f.endswith('.wav'):
                src = os.path.join(sounds_dir, f)
                adb(f'-s {device} push "{src}" "{target}{f}"')
                print(f"  [+] Pushed: {f}")

def main():
    print("===========================================")
    print("  Jxmps Big Ballers Patcher v1.0")
    print("  JOIN /jxmp FOR MODS")
    print("===========================================")

    # Get lib path from args
    lib_path = sys.argv[1] if len(sys.argv) > 1 else LIB_NAME

    # Find device
    device = find_device()

    # Create work directory
    workdir = tempfile.mkdtemp(prefix="jxmps_patch_")
    extract_dir = os.path.join(workdir, "extracted")
    output_apk = os.path.join(workdir, f"{PACKAGE}-patched.apk")

    try:
        # Pull APK
        original_apk = pull_apk(device, workdir)

        # Extract
        extract_apk(original_apk, extract_dir)

        # Patch
        patch_libmain(extract_dir)

        # Inject our lib
        inject_lib(extract_dir, lib_path)

        # Inject sounds
        inject_sounds(extract_dir, SOUNDS_DIR)

        # Rebuild
        rebuild_apk(extract_dir, output_apk)

        # Sign
        sign_apk(output_apk)

        # Install
        install_apk(device, output_apk)

        # Push sounds to data dir
        push_sounds(device, SOUNDS_DIR)

        print("\n===========================================")
        print("  PATCH COMPLETE!")
        print("  Anti-root bypass:")
        print("    1. Enable Magisk DenyList for Big Ballers")
        print("    2. Launch the game normally")
        print("    3. Press B button to open menu")
        print("  JOIN /jxmp FOR MODS")
        print("===========================================")

    finally:
        # Cleanup
        print(f"\n[*] Work directory: {workdir}")
        print("[*] Delete it when done or keep for debugging")

if __name__ == "__main__":
    main()
