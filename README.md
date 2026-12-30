# TLS stream service for EFI64-DOS

Setup and ordinary applications using the [SDK](https://github.com/EFI64-DOS/system/blob/main/NATIVE_C.md#download-over-https) start a fresh Ring 3 process for each HTTPS transfer. Setup always installs `/bin/OPENSSL.EXE`. Authentication failures stop the transfer.

Setup installs a PEM bundle generated from TLS_ROOTS at
`/etc/ssl/certs/ca-certificates.crt`. Each request reads a fresh snapshot.
Use the output of the tls-roots target, with root ownership and mode 0644.
The kernel rejects empty files, files larger than 512 KiB, non-root owners
and group or world write permission. The service must require a verified chain and a DNS hostname match.

## Stream interface

The first argument after the executable name is the expected DNS name.
The parent supplies three private, non-seekable streams through the EDOS
open/read/write interface. These names exist only in the child file table.

| Path | Reads | Writes |
| --- | --- | --- |
| /ipc/tcp | Encrypted bytes from the connected peer | Encrypted bytes to the peer |
| /ipc/ca | System CA bundle in PEM format | Denied |
| /ipc/random | Hardware entropy | Denied |

The helper calls `SYS_TLS_SOCKETPAIR(AF_UNIX, SOCK_STREAM, 0)` once.
The kernel hands the peer directly to the active Setup or SDK exchange.
The returned descriptor reads one HTTP request (at most 65535 bytes)
followed by EOF. Writes carry the verified plaintext response. Each
write can be short, and the kernel drains the response synchronously.
The pair has no filesystem name or public listener. Closing the last
descriptor releases both queues. This private syscall is unavailable
to ordinary apps. Upgrade the helper, libraries and kernel together.

Exit zero indicates a verified handshake, a complete transfer and a TLS
close notification. The parent discards output on failure. The service
has no shared address space with its caller and receives no account data.
The installer controls DNS, UTC synchronization, TCP timeouts, HTTP framing
and the separate source digest checks. Use QEMU with `-cpu max -nic user,model=e1000`.

## Building and licenses

Build the OPENSSL.EXE target through the system CMake project.
OpenSSL uses the pinned 4.2.0 development snapshot.
The build supports an existing OpenSSL checkout in openssl/upstream or a
sibling upstream directory. Perl, make, Homebrew LLVM and LLD are required.
The OpenSSL build uses upstream COFF archives as intermediate inputs.
`link.py` uses llvm-nm and edos-tcc to build native `libcrypto.dynll` and
`libssl.dynll`, then links the service against both export tables. Install
both libraries together in `/usr/lib64`. The EDOS
loader resolves the service imports before entering its restricted process.
These libraries use the service's private allocation and IPC layer. Native
C clients should use `edos_tls.h`.

Use the GPLv3-or-later option for the TLS service linked with Apache-2.0
libraries. [LICENSE.service](LICENSE.service) preserves the MIT notice for
earlier versions. The service compiles a subset
of upstream musl sources directly with the target ABI declarations. See
musl-libc/COPYRIGHT for their notices. OpenSSL uses Apache-2.0. See openssl/upstream/LICENSE.txt. The build selects the portable entropy backend
and supplies its pool callbacks through the random stream.

## License

Original EFI64-DOS contributions use [GPL-2.0-only OR GPL-3.0-or-later](LICENSE), subject to the exceptions listed there.
