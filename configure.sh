#!/bin/sh
set -eu
perl "$1/Configure" --config="$(dirname "$0")/edos.conf" edos64 no-usdt no-pic no-shared no-asm no-threads no-dso no-module no-tests no-apps no-docs no-sock no-stdio no-ui-console no-engine no-async no-quic no-dtls no-comp no-posix-io no-filenames no-autoerrinit no-secure-memory no-afalgeng no-capieng no-legacy no-deprecated no-ocsp no-cmp no-cms no-ts no-srp no-scrypt no-aria no-camellia no-sm4 no-bf no-cast no-des no-idea no-rc2 no-rc4 no-md4 no-whirlpool no-dsa no-ml-dsa no-ml-kem no-slh-dsa no-fips no-pinshared --with-rand-seed=none
