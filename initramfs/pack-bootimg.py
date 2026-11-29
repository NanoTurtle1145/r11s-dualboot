#!/usr/bin/env python3
"""Pack an Android boot image (header v1) for the R11S.

Uses a known-good 4096-byte reference header (boot-header.bin) when present,
otherwise builds a header with default addresses. Kernel/ramdisk are padded
to the page size.
"""
import argparse, struct, sys

PAGE = 4096
DEFAULT_CMDLINE = (b"console=tty0 console=ttyMSM0,115200n8 "
                   b"earlycon=msm_serial_dm,0xc170000 loglevel=7 panic=10 "
                   b"fbcon=rotate:2 log_buf_len=8M")


def header(ref_path, cmdline=None):
    try:
        data = bytearray(open(ref_path, "rb").read())
        if len(data) >= PAGE and data[:8] == b"ANDROID!":
            data = data[:PAGE]
        else:
            data = None
    except OSError:
        data = None
    if data is None:
        data = bytearray(PAGE)
        data[:8] = b"ANDROID!"
        # kernel_addr, ramdisk_addr, tags_addr, page_size, header_version
        struct.pack_into("<I", data, 12, 0x00008000)
        struct.pack_into("<I", data, 20, 0x01000000)
        struct.pack_into("<I", data, 28, 0x00000100)
        struct.pack_into("<I", data, 36, PAGE)
        struct.pack_into("<I", data, 40, 1)
        data[64:64 + len(DEFAULT_CMDLINE)] = DEFAULT_CMDLINE
    if cmdline:
        c = cmdline.encode()[:511]
        data[64:64 + 511] = b"\x00" * 511
        data[64:64 + len(c)] = c
    return data


def pad(b, page):
    return b + b"\x00" * ((-len(b)) % page)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--kernel", required=True)
    ap.add_argument("--ramdisk", required=True)
    ap.add_argument("--output", required=True)
    ap.add_argument("--header", default="boot-header.bin")
    ap.add_argument("--cmdline", default=None)
    ap.add_argument("--second", default=None)
    a = ap.parse_args()

    k = open(a.kernel, "rb").read()
    r = open(a.ramdisk, "rb").read()
    s = open(a.second, "rb").read() if a.second else b""
    h = header(a.header, a.cmdline)
    page = struct.unpack("<I", h[36:40])[0] or PAGE
    struct.pack_into("<I", h, 8, len(k))
    struct.pack_into("<I", h, 16, len(r))
    struct.pack_into("<I", h, 24, len(s))
    for i in range(576, 576 + 8 * 32):
        h[i] = 0
    out = pad(bytes(h), page) + pad(k, page) + pad(r, page) + pad(s, page)
    open(a.output, "wb").write(out)
    print(f"wrote {a.output} ({len(out)} bytes, page {page}, kernel {len(k)}, ramdisk {len(r)})")


if __name__ == "__main__":
    main()
