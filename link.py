# SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
"""Use the upstream COFF archives only as build inputs to the native EDOS linker."""
from pathlib import Path
from subprocess import check_call, check_output
import sys

tcc, objects, libc = sys.argv[1:4]
split = sys.argv.index("--")
support, client = sys.argv[4:split], sys.argv[split+1:]
crypto, ssl = [str(Path(objects) / f"lib{name}.a") for name in ("crypto", "ssl")]


def symbols(*files):
    defined, required = set(), set()
    nm = "/opt/homebrew/opt/llvm/bin/llvm-nm"
    for line in check_output([nm, "--extern-only", "--format=posix", *files], text=True).splitlines():
        parts = line.split()
        if len(parts) == 4:
            (required if parts[1] == "U" else defined).add(parts[0])
    return defined, required - defined


def roots(names):
    return [arg for name in sorted(names) for arg in ("-u", name)]


_, app_refs = symbols(*client)
ssl_defs, ssl_refs = symbols(ssl)
crypto_defs, _ = symbols(crypto, libc)
# Include the actual dependency closure, including imported constant data.
check_call([tcc, "-shared", *support, *roots((ssl_refs | app_refs) & crypto_defs),
            crypto, libc, "-o", "libcrypto.dynll"])
check_call([tcc, "-shared", *roots(app_refs & ssl_defs), ssl, "libcrypto.dynll", "-o", "libssl.dynll"])
check_call([tcc, "-nostdlib", *client, "libssl.dynll", "libcrypto.dynll", "-o", "OPENSSL.EXE"])
