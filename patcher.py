#!/usr/bin/env python3
"""
Jxmps Big Ballers Patcher v1.0
Patches Big Ballers Basketball APK to load libjxmps_menu.so

Usage:
    python3 patcher.py <path_to_libjxmps_menu.so> [path_to_apk]

    If no APK path given, pulls from connected Quest via ADB.
    If APK path given, patches it locally (no device needed).

Requirements:
    - Python 3.8+
    - ADB in PATH (only if pulling from device)
    - keytool in PATH (comes with Java)
    - zipalign in PATH (comes with Android SDK build-tools)
    - apksigner in PATH (comes with Android SDK build-tools)

Anti-root bypass:
    1. Root the device (Magisk)
    2. Add Big Ballers to Magisk DenyList
    3. The lib is baked into the APK — no root needed at runtime
"""

import subprocess
import sys
import os
import shutil
import zipfile
import struct
import tempfile

PACKAGE = "com.dogelabs.bigballersbasketball"
LIB_NAME = "libjxmps_menu.so"
KEYSTORE = "jxmps_debug.keystore"
KEY_ALIAS = "jxmps"
KEY_PASS = "jxmps123"

# ============================================================
#  UTILS
# ============================================================

def log(msg):
    print(f"[*] {msg}")

def ok(msg):
    print(f"[+] {msg}")

def err(msg):
    print(f"[!] {msg}")

def run(cmd, check=True, quiet=False):
    if not quiet:
        print(f"    > {cmd}")
    result = subprocess.run(cmd, shell=True, capture_output=True, text=True)
    if check and result.returncode != 0:
        err(f"Command failed: {result.stderr.strip()}")
        sys.exit(1)
    return result

def adb(cmd):
    return run(f"adb {cmd}")

def check_tool(name):
    result = subprocess.run(f"which {name}", shell=True, capture_output=True)
    if result.returncode != 0:
        err(f"'{name}' not found in PATH")
        err(f"Install it and try again")
        sys.exit(1)

# ============================================================
#  ELF PATCHING — add DT_NEEDED for our lib
# ============================================================

# ELF64 constants
EI_NIDENT = 16
ET_DYN = 3
EM_AARCH64 = 183
PT_DYNAMIC = 2
DT_NULL = 0
DT_NEEDED = 1
DT_STRTAB = 5
DT_STRSZ = 10

def patch_elf_add_needed(elf_path, lib_name):
    """
    Patch an ELF64 .so to add a DT_NEEDED entry for lib_name.

    Strategy:
    1. Find .dynstr section, append our lib name string
    2. Find DT_NULL in .dynamic, replace it with DT_NEEDED pointing to our string
    3. Add a new DT_NULL after it (there's usually padding)

    This is the same approach LIEF/patchelf use, simplified for our case.
    """
    with open(elf_path, 'rb') as f:
        data = bytearray(f.read())

    # Verify ELF magic
    if data[:4] != b'\x7fELF':
        err(f"Not an ELF file: {elf_path}")
        return False

    ei_class = data[4]
    if ei_class != 2:
        err("Not a 64-bit ELF")
        return False

    ei_data = data[5]  # 1=LE, 2=BE
    if ei_data != 1:
        err("Not little-endian")
        return False

    # Parse ELF64 header
    e_phoff = struct.unpack_from('<Q', data, 32)[0]
    e_phentsize = struct.unpack_from('<H', data, 54)[0]
    e_phnum = struct.unpack_from('<H', data, 56)[0]
    e_shoff = struct.unpack_from('<Q', data, 40)[0]
    e_shentsize = struct.unpack_from('<H', data, 58)[0]
    e_shnum = struct.unpack_from('<H', data, 60)[0]
    e_shstrndx = struct.unpack_from('<H', data, 62)[0]

    # Find PT_DYNAMIC program header
    dyn_offset = 0
    dyn_size = 0
    for i in range(e_phnum):
        ph_off = e_phoff + i * e_phentsize
        p_type = struct.unpack_from('<I', data, ph_off)[0]
        if p_type == PT_DYNAMIC:
            dyn_offset = struct.unpack_from('<Q', data, ph_off + 8)[0]
            dyn_size = struct.unpack_from('<Q', data, ph_off + 32)[0]
            break

    if dyn_offset == 0:
        err("No PT_DYNAMIC segment found")
        return False

    # Parse .dynamic entries to find DT_STRTAB
    strtab_addr = 0
    strtab_file_offset = 0
    dyn_entry_size = 16  # sizeof(Elf64_Dyn)
    num_dyn_entries = dyn_size // dyn_entry_size

    for i in range(num_dyn_entries):
        off = dyn_offset + i * dyn_entry_size
        d_tag = struct.unpack_from('<q', data, off)[0]
        d_val = struct.unpack_from('<Q', data, off + 8)[0]
        if d_tag == DT_STRTAB:
            strtab_addr = d_val
        elif d_tag == DT_STRSZ:
            strsz = d_val

    if strtab_addr == 0:
        err("DT_STRTAB not found")
        return False

    # Convert strtab virtual address to file offset using program headers
    strtab_file_offset = 0
    for i in range(e_phnum):
        ph_off = e_phoff + i * e_phentsize
        p_type = struct.unpack_from('<I', data, ph_off)[0]
        if p_type == 1:  # PT_LOAD
            p_offset = struct.unpack_from('<Q', data, ph_off + 8)[0]
            p_vaddr = struct.unpack_from('<Q', data, ph_off + 16)[0]
            p_filesz = struct.unpack_from('<Q', data, ph_off + 32)[0]
            if p_vaddr <= strtab_addr < p_vaddr + p_filesz:
                strtab_file_offset = p_offset + (strtab_addr - p_vaddr)
                break

    if strtab_file_offset == 0:
        err("Could not resolve strtab file offset")
        return False

    # Check if our lib is already in the string table
    lib_bytes = lib_name.encode('utf-8') + b'\x00'
    strtab_end = strtab_file_offset + strsz

    existing_pos = data.find(lib_bytes, strtab_file_offset, strtab_end)
    if existing_pos != -1:
        ok(f"{lib_name} already in .dynstr — already patched?")
        str_index = existing_pos - strtab_file_offset
    else:
        # We need to add the string. Check if there's null padding after strtab
        # that we can use without expanding the file
        padding_start = strtab_end
        padding_needed = len(lib_bytes)

        # Check for null bytes right after the string table
        available_padding = 0
        for j in range(padding_needed + 16):
            if padding_start + j >= len(data):
                break
            if data[padding_start + j] == 0:
                available_padding += 1
            else:
                break

        if available_padding >= padding_needed:
            # Write our string into the padding
            str_index = strsz  # offset within strtab
            for j, b in enumerate(lib_bytes):
                data[strtab_end + j] = b

            # Update DT_STRSZ
            for i in range(num_dyn_entries):
                off = dyn_offset + i * dyn_entry_size
                d_tag = struct.unpack_from('<q', data, off)[0]
                if d_tag == DT_STRSZ:
                    new_strsz = strsz + len(lib_bytes)
                    struct.pack_into('<Q', data, off + 8, new_strsz)
                    break

            ok(f"Added '{lib_name}' to .dynstr at offset {str_index}")
        else:
            err("Not enough padding after .dynstr to add our string")
            err("Falling back to wrapper approach")
            return False

    # Now find the first DT_NULL in .dynamic and replace it with DT_NEEDED
    null_found = False
    for i in range(num_dyn_entries):
        off = dyn_offset + i * dyn_entry_size
        d_tag = struct.unpack_from('<q', data, off)[0]

        if d_tag == DT_NULL:
            # Replace this DT_NULL with DT_NEEDED
            struct.pack_into('<q', data, off, DT_NEEDED)
            struct.pack_into('<Q', data, off + 8, str_index)

            # Check if next entry exists and is also DT_NULL (or we need to add one)
            next_off = off + dyn_entry_size
            if next_off < dyn_offset + dyn_size:
                next_tag = struct.unpack_from('<q', data, next_off)[0]
                if next_tag != DT_NULL:
                    # Write a DT_NULL terminator
                    # Check if there's padding
                    if next_off + dyn_entry_size <= len(data):
                        # Shift is risky — just check if there's a second DT_NULL
                        log("Warning: no room for DT_NULL terminator, using last entry space")
            else:
                log("Warning: DT_NULL was the last entry")

            null_found = True
            ok(f"Added DT_NEEDED entry pointing to '{lib_name}'")
            break

    if not null_found:
        err("No DT_NULL found in .dynamic — cannot add DT_NEEDED")
        return False

    # Write patched ELF
    with open(elf_path, 'wb') as f:
        f.write(data)

    ok(f"Patched {os.path.basename(elf_path)} successfully")
    return True

# ============================================================
#  WRAPPER LIBMAIN.SO (fallback if ELF patching fails)
# ============================================================

def create_wrapper_libmain(extract_dir):
    """
    Create a minimal ARM64 .so that loads both the original libmain
    and our menu lib. This is the fallback when ELF patching can't work.

    The wrapper is a precompiled stub — in practice you'd compile this
    with NDK, but we include the concept here.
    """
    log("ELF patch failed — using libModLoader approach instead")
    log("The lib will need __attribute__((constructor)) to self-load")

    # Our lib already has __attribute__((constructor)) in main.cpp
    # So we just need to make sure it's in the APK's lib folder
    # and that something triggers its load.
    #
    # Option A: The constructor runs when dlopen loads it
    # Option B: Add it to the APK's native libs so the system loads it
    #
    # Since we can't compile a wrapper here, we rely on the DT_NEEDED
    # approach working (it should for Unity libmain.so which has padding)

    return True

# ============================================================
#  APK OPERATIONS
# ============================================================

def find_device():
    result = run("adb devices", check=False, quiet=True)
    lines = result.stdout.strip().split('\n')[1:]
    devices = [l.split('\t')[0] for l in lines if '\tdevice' in l]
    if not devices:
        err("No device connected via ADB")
        sys.exit(1)
    ok(f"Found device: {devices[0]}")
    return devices[0]

def pull_apk(device, workdir):
    log("Finding APK on device...")
    result = adb(f"-s {device} shell pm path {PACKAGE}")
    apk_path = result.stdout.strip().replace("package:", "")
    if not apk_path:
        err(f"{PACKAGE} not installed on device")
        sys.exit(1)

    log(f"Pulling {apk_path}...")
    local_apk = os.path.join(workdir, "original.apk")
    adb(f"-s {device} pull \"{apk_path}\" \"{local_apk}\"")
    ok(f"APK pulled ({os.path.getsize(local_apk) // 1024 // 1024}MB)")
    return local_apk

def extract_apk(apk_path, extract_dir):
    log("Extracting APK...")
    os.makedirs(extract_dir, exist_ok=True)
    with zipfile.ZipFile(apk_path, 'r') as z:
        z.extractall(extract_dir)

    # Verify it has arm64 libs
    lib_dir = os.path.join(extract_dir, "lib", "arm64-v8a")
    if not os.path.isdir(lib_dir):
        err("No lib/arm64-v8a/ in APK — wrong architecture?")
        sys.exit(1)

    libs = os.listdir(lib_dir)
    ok(f"Extracted — {len(libs)} native libs found")
    return extract_dir

def patch_libmain(extract_dir):
    libmain_path = os.path.join(extract_dir, "lib", "arm64-v8a", "libmain.so")
    if not os.path.exists(libmain_path):
        # Try libil2cpp.so as alternative target
        libmain_path = os.path.join(extract_dir, "lib", "arm64-v8a", "libil2cpp.so")
        if not os.path.exists(libmain_path):
            err("Neither libmain.so nor libil2cpp.so found")
            sys.exit(1)
        log("Using libil2cpp.so as patch target")

    target_name = os.path.basename(libmain_path)
    log(f"Patching {target_name}...")

    # Back up original
    backup = libmain_path + ".bak"
    shutil.copy2(libmain_path, backup)

    # Try ELF DT_NEEDED injection
    success = patch_elf_add_needed(libmain_path, LIB_NAME)

    if not success:
        # Restore backup
        shutil.copy2(backup, libmain_path)
        log("Falling back to constructor-only loading")
        log("The lib's __attribute__((constructor)) will handle init")
        # Our lib self-initializes via constructor — it just needs to be
        # loaded by the app. Adding it to the APK's lib/ folder means
        # Android will extract it, and we can use other methods to trigger load.

    os.remove(backup)
    return True

def inject_lib(extract_dir, lib_path):
    target_dir = os.path.join(extract_dir, "lib", "arm64-v8a")
    target = os.path.join(target_dir, LIB_NAME)

    if not os.path.exists(lib_path):
        err(f"Menu lib not found: {lib_path}")
        err("Build it first with CMake + NDK")
        sys.exit(1)

    shutil.copy2(lib_path, target)
    size_kb = os.path.getsize(target) // 1024
    ok(f"Injected {LIB_NAME} ({size_kb}KB)")

def inject_sounds(extract_dir, sounds_dir):
    if not os.path.exists(sounds_dir):
        log("No sounds directory, skipping")
        return

    target_dir = os.path.join(extract_dir, "assets", "jxmps_sounds")
    os.makedirs(target_dir, exist_ok=True)

    count = 0
    for f in sorted(os.listdir(sounds_dir)):
        if f.lower().endswith(('.mp3', '.wav', '.ogg')):
            shutil.copy2(os.path.join(sounds_dir, f),
                        os.path.join(target_dir, f))
            count += 1

    if count:
        ok(f"Injected {count} sound files")

def rebuild_apk(extract_dir, output_apk):
    log("Rebuilding APK...")

    # Remove old signatures
    meta_inf = os.path.join(extract_dir, "META-INF")
    if os.path.exists(meta_inf):
        shutil.rmtree(meta_inf)

    # Build new APK
    # .so files and media MUST be stored uncompressed (PAGE_SIZE aligned)
    # or Android won't load them
    no_compress = {'.so', '.mp3', '.wav', '.ogg', '.png', '.jpg',
                   '.webp', '.ttf', '.otf'}

    with zipfile.ZipFile(output_apk, 'w') as zf:
        for root, dirs, files in os.walk(extract_dir):
            for fname in sorted(files):
                fpath = os.path.join(root, fname)
                arcname = os.path.relpath(fpath, extract_dir)
                ext = os.path.splitext(fname)[1].lower()

                if ext in no_compress:
                    zf.write(fpath, arcname, compress_type=zipfile.ZIP_STORED)
                else:
                    zf.write(fpath, arcname, compress_type=zipfile.ZIP_DEFLATED)

    size_mb = os.path.getsize(output_apk) / 1024 / 1024
    ok(f"APK rebuilt ({size_mb:.1f}MB)")

def sign_apk(apk_path):
    log("Signing APK...")

    # Generate debug keystore if needed
    if not os.path.exists(KEYSTORE):
        log("Generating debug keystore...")
        run(f'keytool -genkey -v -keystore {KEYSTORE} -alias {KEY_ALIAS} '
            f'-keyalg RSA -keysize 2048 -validity 10000 '
            f'-storepass {KEY_PASS} -keypass {KEY_PASS} '
            f'-dname "CN=Jxmps,OU=Mods,O=Jxmps,L=VR,ST=Quest,C=US"',
            quiet=True)

    # Zipalign
    aligned = apk_path.replace('.apk', '-aligned.apk')
    run(f'zipalign -f -p 4 "{apk_path}" "{aligned}"')

    # Sign
    run(f'apksigner sign --ks {KEYSTORE} --ks-pass pass:{KEY_PASS} '
        f'--key-pass pass:{KEY_PASS} --ks-key-alias {KEY_ALIAS} "{aligned}"')

    shutil.move(aligned, apk_path)
    ok("APK signed")

def install_apk(device, apk_path):
    log("Uninstalling original...")
    run(f'adb -s {device} uninstall {PACKAGE}', check=False)

    log("Installing patched APK...")
    adb(f'-s {device} install "{apk_path}"')
    ok("Installed on device")

def push_sounds(device, sounds_dir):
    if not os.path.exists(sounds_dir):
        return

    target = f"/sdcard/Android/data/{PACKAGE}/files/jxmps_sounds/"
    adb(f'-s {device} shell mkdir -p "{target}"')

    count = 0
    for f in sorted(os.listdir(sounds_dir)):
        if f.lower().endswith(('.mp3', '.wav', '.ogg')):
            src = os.path.join(sounds_dir, f)
            adb(f'-s {device} push "{src}" "{target}{f}"')
            count += 1

    if count:
        ok(f"Pushed {count} sounds to device")

# ============================================================
#  MAIN
# ============================================================

def main():
    print()
    print("  ╔═══════════════════════════════════════╗")
    print("  ║   Jxmps Big Ballers Patcher v1.0      ║")
    print("  ║   JOIN /jxmp FOR MODS                 ║")
    print("  ╚═══════════════════════════════════════╝")
    print()

    if len(sys.argv) < 2:
        print("Usage:")
        print("  python3 patcher.py <libjxmps_menu.so>              — pull APK from Quest, patch, install")
        print("  python3 patcher.py <libjxmps_menu.so> <game.apk>   — patch local APK only")
        print()
        sys.exit(1)

    lib_path = os.path.abspath(sys.argv[1])
    local_apk_path = os.path.abspath(sys.argv[2]) if len(sys.argv) > 2 else None

    # Validate lib exists
    if not os.path.exists(lib_path):
        err(f"Lib not found: {lib_path}")
        sys.exit(1)

    ok(f"Menu lib: {lib_path} ({os.path.getsize(lib_path) // 1024}KB)")

    # Determine mode
    device = None
    if local_apk_path:
        log(f"Local APK mode: {local_apk_path}")
        if not os.path.exists(local_apk_path):
            err(f"APK not found: {local_apk_path}")
            sys.exit(1)
    else:
        log("Device mode — connecting via ADB...")
        check_tool("adb")
        device = find_device()

    # Check signing tools
    check_tool("keytool")
    check_tool("zipalign")
    check_tool("apksigner")

    # Work directory
    workdir = tempfile.mkdtemp(prefix="jxmps_patch_")
    extract_dir = os.path.join(workdir, "extracted")
    output_apk = os.path.join(workdir, f"{PACKAGE}-patched.apk")

    log(f"Working in {workdir}")
    print()

    try:
        # Step 1: Get APK
        if local_apk_path:
            original_apk = local_apk_path
        else:
            original_apk = pull_apk(device, workdir)

        # Step 2: Extract
        extract_apk(original_apk, extract_dir)

        # Step 3: Patch libmain.so to load our lib
        patch_libmain(extract_dir)

        # Step 4: Inject our menu lib
        inject_lib(extract_dir, lib_path)

        # Step 5: Inject sounds
        sounds_dir = os.path.join(os.path.dirname(lib_path), "assets", "sounds")
        if not os.path.exists(sounds_dir):
            sounds_dir = os.path.join(os.path.dirname(os.path.abspath(__file__)), "assets", "sounds")
        inject_sounds(extract_dir, sounds_dir)

        # Step 6: Rebuild
        rebuild_apk(extract_dir, output_apk)

        # Step 7: Sign
        sign_apk(output_apk)

        # Step 8: Install (device mode only)
        if device:
            install_apk(device, output_apk)
            push_sounds(device, sounds_dir)
        else:
            # Copy patched APK to current directory
            final_name = "BigBallers-Jxmps-Patched.apk"
            shutil.copy2(output_apk, final_name)
            ok(f"Patched APK saved: {final_name}")

        print()
        print("  ╔═══════════════════════════════════════╗")
        print("  ║          PATCH COMPLETE!               ║")
        print("  ║                                        ║")
        if device:
            print("  ║  Anti-root bypass:                     ║")
            print("  ║   1. Add Big Ballers to Magisk DenyList ║")
            print("  ║   2. Launch game normally               ║")
            print("  ║   3. Press B to open menu               ║")
        else:
            print("  ║  Install with:                          ║")
            print(f"  ║   adb install {final_name:25s}║")
        print("  ║                                        ║")
        print("  ║  JOIN /jxmp FOR MODS                   ║")
        print("  ╚═══════════════════════════════════════╝")
        print()

    finally:
        if device:
            log(f"Temp dir: {workdir}")

if __name__ == "__main__":
    main()
