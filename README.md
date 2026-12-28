# TLS stream services for EFI64-DOS

Setup and ordinary applications using the [SDK](https://github.com/EFI64-DOS/system/blob/main/NATIVE_C.md#download-over-https) start a fresh Ring 3 process for each HTTPS transfer. The selected
provider lives at `/bin/OPENSSL.EXE` or `/bin/MBEDTLS.EXE`. Clear OpenSSL
in Setup to use Mbed TLS. Each installation retains one provider for future
Setup runs. Authentication failures stop the transfer.

Setup installs a PEM bundle generated from TLS_ROOTS at
`/etc/ssl/certs/ca-certificates.crt`. Each request reads a fresh snapshot.
Use the output of the tls-roots target, with root ownership and mode 0644.
The kernel rejects empty files, files larger than 512 KiB, non-root owners
and group or world write permission. The
Mbed TLS profile skips certificates using unsupported algorithms. Both
services require a verified chain and a DNS hostname match.

## Stream interface

The first argument after the executable name is the expected DNS name.
The parent supplies four private, non-seekable streams through the EDOS
open/read/write interface. These names exist only in the child file table.

| Path | Reads | Writes |
| --- | --- | --- |
| /ipc/tcp | Encrypted bytes from the connected peer | Encrypted bytes to the peer |
| /ipc/ca | System CA bundle in PEM format | Denied |
| /ipc/random | Hardware entropy | Denied |
| /ipc/data | One plaintext request under 2048 bytes | Plaintext response chunks |

Exit zero indicates a verified handshake, a complete transfer and a TLS
close notification. The parent discards output on failure. The service
has no shared address space with its caller and receives no account data.
The installer controls DNS, UTC synchronization, TCP timeouts, HTTP framing
and the separate source digest checks. Use QEMU with `-cpu max -nic user,model=e1000`.

## Building and licenses

Build targets OPENSSL.EXE and MBEDTLS.EXE through the system CMake project.
OpenSSL uses the pinned 4.2.0 development snapshot and Mbed TLS uses 3.6.6.
The build supports an existing OpenSSL checkout in openssl/upstream or a
sibling upstream directory. Perl, make, Homebrew LLVM and LLD are required.
The OpenSSL build uses upstream COFF archives as intermediate inputs.
`link.py` uses llvm-nm and edos-tcc to build native `libcrypto.dynll` and
`libssl.dynll`, then links the service against both export tables. Install
both libraries together in `/usr/lib64` when selecting OpenSSL. The EDOS
loader resolves the service imports before entering its restricted process.
These libraries use the service's private allocation and IPC layer. Native
C clients should use `edos_tls.h`. Mbed TLS still uses LLD and pack.py
and has no dependency on the OpenSSL libraries.

Use the GPLv3-or-later option for the TLS services linked with Apache-2.0
libraries. [LICENSE.service](LICENSE.service) preserves the MIT notice for
earlier versions. The services compile a subset
of upstream musl sources directly with the target ABI declarations. See
musl-libc/COPYRIGHT for their notices. OpenSSL and the userland Mbed TLS
library use Apache-2.0. See openssl/upstream/LICENSE.txt and
installer/upstream/LICENSE. The build selects the portable entropy backend
and supplies its pool callbacks through the random stream.

## License

Original EFI64-DOS contributions use [GPL-2.0-only OR GPL-3.0-or-later](LICENSE), subject to the exceptions listed there.
