# TLS stream services for EFI64-DOS

Setup and ordinary applications using the [SDK](https://github.com/EFI64-DOS/system/blob/main/NATIVE_C.md#download-over-https) start a fresh Ring 3 process for each HTTPS transfer. The selected
provider lives at `/bin/OPENSSL.EXE` or `/bin/MBEDTLS.EXE`. Clear OpenSSL
in Setup to use Mbed TLS. Each installation retains one provider for future
Setup runs. Authentication failures stop the transfer.

The build embeds the CA certificates from TLS_ROOTS. Use a trusted public
Mozilla bundle and rebuild the services to refresh the trust store. The
Mbed TLS profile skips certificates using unsupported algorithms. Both
services require a verified chain and a DNS hostname match.

## Stream interface

The first argument after the executable name is the expected DNS name.
The parent supplies three private, non-seekable streams through the EDOS
open/read/write interface. These names exist only in the child file table.

| Path | Reads | Writes |
| --- | --- | --- |
| /ipc/tcp | Encrypted bytes from the connected peer | Encrypted bytes to the peer |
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
LLD resolves static COFF objects and pack.py emits relocatable EDOS images.
Each link produces a .map for reviewing the objects actually included.

The new service sources, entry point, libc adaptations in libc/ and
include/filter_abi.h, and pack.py use [MIT](LICENSE.service). The existing
build tooling remains under [GPLv2](LICENSE). The services compile a subset
of upstream musl sources directly with the target ABI declarations. See
musl-libc/COPYRIGHT for their notices. OpenSSL and the userland Mbed TLS
library use Apache-2.0. See openssl/upstream/LICENSE.txt and
installer/upstream/LICENSE. The build selects the portable entropy backend
and supplies its pool callbacks through the random stream.
