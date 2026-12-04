#!/usr/bin/env python3
"""
Pure-Python ELF64 patcher for porting Huawei IdeaShare binaries/libraries to Fedora.

Supports:
  --set-interp <path>           Replace PT_INTERP string in-place (must be <= original capacity)
  --set-rpath <path>            Replace DT_RPATH / DT_RUNPATH string in-place (must be <= original len)
  --replace-needed OLD=NEW      Replace a DT_NEEDED string in-place (len(NEW) <= len(OLD))
  --promote-needed <name>       Move a DT_NEEDED entry to slot 0 so its symbols interpose earlier libs
  --replace-cstr OLD=NEW        Replace an exact NUL-terminated .rodata C-string in-place (len(NEW) <= len(OLD))
  --patch-vaddr VADDR:OLD:NEW   Replace exact machine code hex bytes at ELF virtual address VADDR
"""

import argparse
import os
import struct
import sys

PT_INTERP = 3
PT_DYNAMIC = 2

DT_NULL = 0
DT_NEEDED = 1
DT_STRTAB = 5
DT_RPATH = 15
DT_RUNPATH = 29

SHT_DYNSYM = 11
SHT_STRTAB = 3
SHT_DYNAMIC = 6

def parse_elf64(data: bytearray):
    if data[:4] != b"\x7fELF":
        raise ValueError("Not an ELF file")
    if data[4] != 2 or data[5] != 1:
        raise ValueError("Only 64-bit little-endian ELF is supported")

    e_phoff, e_shoff = struct.unpack_from("<QQ", data, 32)
    e_phentsize, e_phnum, e_shentsize, e_shnum, e_shstrndx = struct.unpack_from("<HHHHH", data, 54)

    phdrs = []
    for i in range(e_phnum):
        off = e_phoff + i * e_phentsize
        p_type, p_flags, p_offset, p_vaddr, p_paddr, p_filesz, p_memsz, p_align = struct.unpack_from(
            "<IIQQQQQQ", data, off
        )
        phdrs.append(
            {
                "idx": i,
                "hdr_off": off,
                "p_type": p_type,
                "p_flags": p_flags,
                "p_offset": p_offset,
                "p_vaddr": p_vaddr,
                "p_filesz": p_filesz,
                "p_memsz": p_memsz,
            }
        )

    shdrs = []
    for i in range(e_shnum):
        off = e_shoff + i * e_shentsize
        (
            sh_name,
            sh_type,
            sh_flags,
            sh_addr,
            sh_offset,
            sh_size,
            sh_link,
            sh_info,
            sh_addralign,
            sh_entsize,
        ) = struct.unpack_from("<IIQQQQIIQQ", data, off)
        shdrs.append(
            {
                "idx": i,
                "sh_name": sh_name,
                "sh_type": sh_type,
                "sh_addr": sh_addr,
                "sh_offset": sh_offset,
                "sh_size": sh_size,
                "sh_link": sh_link,
                "sh_entsize": sh_entsize,
            }
        )

    return phdrs, shdrs

def read_cstr(data: bytearray, offset: int) -> bytes:
    end = data.index(0, offset)
    return bytes(data[offset:end])

def find_dynamic_and_dynstr(data: bytearray, phdrs, shdrs):
    dyn_sec = None
    for s in shdrs:
        if s["sh_type"] == SHT_DYNAMIC:
            dyn_sec = s
            break
    if dyn_sec is None:
        return None, None

    dynstr_sec = shdrs[dyn_sec["sh_link"]]
    return dyn_sec, dynstr_sec

def patch_elf(path: str, set_interp=None, set_rpath=None, replace_needed=None, promote_needed=None, replace_cstr=None, patch_vaddr=None):
    with open(path, "rb") as f:
        data = bytearray(f.read())

    phdrs, shdrs = parse_elf64(data)
    modified = False

    if set_interp:
        new_b = set_interp.encode("utf-8") + b"\x00"
        found = False
        for p in phdrs:
            if p["p_type"] == PT_INTERP:
                found = True
                if len(new_b) > p["p_filesz"]:
                    raise ValueError(
                        f"{path}: new PT_INTERP ({len(new_b)}B) exceeds segment size ({p['p_filesz']}B)"
                    )
                start = p["p_offset"]
                end = start + p["p_filesz"]
                data[start:end] = new_b + b"\x00" * (p["p_filesz"] - len(new_b))
                modified = True
                break
        if not found:
            raise ValueError(f"{path}: no PT_INTERP segment found")

    dyn_sec, dynstr_sec = find_dynamic_and_dynstr(data, phdrs, shdrs)
    if dyn_sec is not None:
        dyn_off = dyn_sec["sh_offset"]
        dyn_size = dyn_sec["sh_size"]
        str_off = dynstr_sec["sh_offset"]

        entries = []
        pos = dyn_off
        while pos + 16 <= dyn_off + dyn_size:
            d_tag, d_val = struct.unpack_from("<qQ", data, pos)
            entries.append([pos, d_tag, d_val])
            if d_tag == DT_NULL:
                break
            pos += 16

        if set_rpath is not None:
            new_rb = set_rpath.encode("utf-8")
            for _, d_tag, d_val in entries:
                if d_tag in (DT_RPATH, DT_RUNPATH):
                    s_start = str_off + d_val
                    old_b = read_cstr(data, s_start)
                    if len(new_rb) > len(old_b):
                        raise ValueError(
                            f"{path}: new RPATH '{set_rpath}' ({len(new_rb)}B) > old '{old_b.decode()}' ({len(old_b)}B)"
                        )
                    data[s_start : s_start + len(old_b)] = new_rb + b"\x00" * (len(old_b) - len(new_rb))
                    modified = True

        if replace_needed:
            repl_map = {}
            for item in replace_needed:
                old_s, new_s = item.split("=", 1)
                repl_map[old_s.encode("utf-8")] = new_s.encode("utf-8")

            for _, d_tag, d_val in entries:
                if d_tag == DT_NEEDED:
                    s_start = str_off + d_val
                    old_b = read_cstr(data, s_start)
                    if old_b in repl_map:
                        new_b = repl_map[old_b]
                        if len(new_b) > len(old_b):
                            raise ValueError(
                                f"{path}: replacement '{new_b.decode()}' longer than '{old_b.decode()}'"
                            )
                        data[s_start : s_start + len(old_b)] = new_b + b"\x00" * (len(old_b) - len(new_b))
                        modified = True

        if promote_needed:
            target_b = promote_needed.encode("utf-8")
            needed_indices = [i for i, e in enumerate(entries) if e[1] == DT_NEEDED]
            target_idx = None
            for idx in needed_indices:
                s_val = read_cstr(data, str_off + entries[idx][2])
                if s_val == target_b:
                    target_idx = idx
                    break
            if target_idx is not None and needed_indices and target_idx != needed_indices[0]:
                target_val = entries[target_idx][2]
                ordered_vals = [entries[i][2] for i in needed_indices if i != target_idx]
                ordered_vals.insert(0, target_val)
                for idx, val in zip(needed_indices, ordered_vals):
                    struct.pack_into("<qQ", data, entries[idx][0], DT_NEEDED, val)
                modified = True

    if replace_cstr:
        shstr_sec = shdrs[struct.unpack_from("<H", data, 62)[0]]
        rodata_ranges = []
        for s in shdrs:
            name = read_cstr(data, shstr_sec["sh_offset"] + s["sh_name"])
            if name == b".rodata" and s["sh_size"] > 0:
                rodata_ranges.append((s["sh_offset"], s["sh_offset"] + s["sh_size"]))
        if not rodata_ranges:
            raise ValueError(f"{path}: no .rodata section found for --replace-cstr")

        for item in replace_cstr:
            old_s, new_s = item.split("=", 1)
            old_b = old_s.encode("utf-8") + b"\x00"
            new_b = new_s.encode("utf-8") + b"\x00"
            if len(new_b) > len(old_b):
                raise ValueError(
                    f"{path}: replacement C-string '{new_s}' ({len(new_b)}B) > original '{old_s}' ({len(old_b)}B)"
                )
            padded = new_b + b"\x00" * (len(old_b) - len(new_b))
            hits = 0
            for start, end in rodata_ranges:
                pos = start
                while True:
                    idx = data.find(old_b, pos, end)
                    if idx == -1:
                        break
                    data[idx : idx + len(old_b)] = padded
                    hits += 1
                    modified = True
                    pos = idx + len(old_b)
            if hits == 0:
                raise ValueError(f"{path}: C-string '{old_s}' not found in .rodata")

    if patch_vaddr:
        for item in patch_vaddr:
            vaddr_s, old_hex, new_hex = item.split(":", 2)
            vaddr = int(vaddr_s, 0)
            old_b = bytes.fromhex(old_hex)
            new_b = bytes.fromhex(new_hex)
            if len(old_b) != len(new_b):
                raise ValueError(
                    f"{path}: --patch-vaddr byte length mismatch ({len(old_b)} vs {len(new_b)}) at 0x{vaddr:x}"
                )
            file_off = None
            for s in shdrs:
                if s["sh_addr"] and s["sh_addr"] <= vaddr < s["sh_addr"] + s["sh_size"]:
                    file_off = s["sh_offset"] + (vaddr - s["sh_addr"])
                    break
            if file_off is None:
                raise ValueError(f"{path}: virtual address 0x{vaddr:x} not mapped to any ELF section")
            actual = bytes(data[file_off : file_off + len(old_b)])
            if actual != old_b:
                raise ValueError(
                    f"{path}: at vaddr 0x{vaddr:x} (off 0x{file_off:x}) expected {old_b.hex()}, got {actual.hex()}"
                )
            data[file_off : file_off + len(new_b)] = new_b
            modified = True

    if modified:
        st = os.stat(path)
        tmp = path + ".patchtmp"
        with open(tmp, "wb") as f:
            f.write(data)
        os.chmod(tmp, st.st_mode)
        os.replace(tmp, path)

def main():
    ap = argparse.ArgumentParser(description="Patch ELF64 binaries for Fedora compatibility")
    ap.add_argument("files", nargs="+", help="ELF files to patch")
    ap.add_argument("--set-interp", help="New PT_INTERP path")
    ap.add_argument("--set-rpath", help="New DT_RPATH/DT_RUNPATH value")
    ap.add_argument("--replace-needed", action="append", default=[], help="OLD=NEW DT_NEEDED replacement")
    ap.add_argument("--promote-needed", help="Move named DT_NEEDED entry to position 0")
    ap.add_argument("--replace-cstr", action="append", default=[], help="OLD=NEW exact .rodata C-string replacement")
    ap.add_argument("--patch-vaddr", action="append", default=[], help="VADDR:OLDHEX:NEWHEX byte patch at ELF vaddr")
    args = ap.parse_args()

    for path in args.files:
        patch_elf(
            path,
            set_interp=args.set_interp,
            set_rpath=args.set_rpath,
            replace_needed=args.replace_needed,
            promote_needed=args.promote_needed,
            replace_cstr=args.replace_cstr,
            patch_vaddr=args.patch_vaddr,
        )

if __name__ == "__main__":
    main()
