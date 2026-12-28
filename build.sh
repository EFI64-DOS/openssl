#!/bin/sh
set -eu
# Select the portable no-directory backend without changing upstream.
cat "$3/include/openssl/e_os2.h" > include/openssl/e_os2.h
echo "#undef OPENSSL_SYS_UNIX" >> include/openssl/e_os2.h
make -j8 build_libs CC=/opt/homebrew/opt/llvm/bin/clang AR=/opt/homebrew/opt/llvm/bin/llvm-ar RANLIB=/opt/homebrew/opt/llvm/bin/llvm-ranlib CFLAGS="--target=x86_64-unknown-windows -ffreestanding -fno-stack-protector -mno-stack-arg-probe -mno-red-zone -U_WIN32 -U_WIN64 -U_MSC_VER -nostdlibinc -include edos_platform.h -D__STDC__=1 -D_GNU_SOURCE -I$1 -I$2 -Os -Wno-macro-redefined" 
# Retain the platform-independent pool lifecycle while sourcing all entropy
# through the entropy descriptor, including automatic DRBG reseeds.
llvm=/opt/homebrew/opt/llvm/bin
member=libdefault-lib-rand_unix.o
"$llvm/llvm-objcopy" --redefine-sym=ossl_pool_acquire_entropy=ossl_unix_pool_acquire_entropy \
    "providers/implementations/rands/seeding/$member" "$member"
"$llvm/llvm-ar" rcs libcrypto.a "$member"
# The one-request service always opts out with OPENSSL_INIT_NO_ATEXIT.
# EDOS has no Windows CRT termination table.
member=libcrypto-lib-init.o
"$llvm/llvm-objcopy" --remove-section='.CRT$XTX' "crypto/$member" "$member"
"$llvm/llvm-ar" rcs libcrypto.a "$member"
