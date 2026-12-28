# OpenSSL on EFI64-DOS

This port builds static libssl and libcrypto for the kernel from the OpenSSL
revision in CMakeLists.txt. Configuration prefers openssl/upstream, accepts an
existing sibling upstream checkout of OpenSSL and otherwise fetches the pin.
The supplied checkout is a 4.2.0 development snapshot. See upstream/LICENSE.txt
for the Apache-2.0 terms. Review licensing before redistributing a combined kernel.

Build the openssl-edos target through the system CMake project with Perl,
make and Homebrew LLVM. The EDOS configuration uses 64-bit long long,
portable C, static providers, no threads, no loadable modules and no host
sockets or configuration files. Generated files stay in the build tree.
Reconfigure in a fresh build directory when changing the upstream revision.

The installer uses a custom BIO for lwIP. HTTPS requires DNS, synchronized
UTC, RDRAND, TLS 1.2 or newer, a verified certificate chain to the configured
ISRG roots and a matching DNS name. The kernel supplies both initial and
reseed entropy through DevRandom. Failed entropy requests stop TLS setup.
Package source hashes are checked independently. In QEMU use -cpu max and
an e1000 adapter with user networking. Account digests retain their previous
format, salt, iteration count and constant-time comparison.

The EFI64-DOS platform adapter is GPL-2.0-only. Upstream OpenSSL retains
its Apache-2.0 license. See the [distribution review](https://github.com/EFI64-DOS/system/blob/main/THIRD_PARTY.md#before-a-binary-release)
before distributing any combined kernel binary.
