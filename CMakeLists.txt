# Some workspaces contain the recursive checkout beside the port.
set(ossl "${CMAKE_CURRENT_SOURCE_DIR}/upstream")
if(NOT EXISTS "${ossl}/Configure" AND EXISTS "${EFI64DOS_WORKSPACE}/upstream/include/openssl/ssl.h.in")
    set(ossl "${EFI64DOS_WORKSPACE}/upstream")
else()
    prepare_source(OpenSSL openssl/openssl 3ec19d5652a6f101f179937a6b1159bf7667f794 Configure)
endif()
set(obj "${CMAKE_CURRENT_BINARY_DIR}/user")
file(RELATIVE_PATH libc "${obj}" "${CMAKE_BINARY_DIR}/musl-libc/edos/include")
file(MAKE_DIRECTORY "${obj}")
# OpenSSL's generated Makefiles cannot quote absolute paths with spaces.
file(RELATIVE_PATH rel_src "${obj}" "${ossl}")
file(RELATIVE_PATH rel_port "${obj}" "${CMAKE_CURRENT_SOURCE_DIR}")
add_custom_command(OUTPUT "${obj}/libssl.a" "${obj}/libcrypto.a"
    COMMAND sh "${rel_port}/configure.sh" "${rel_src}"
    COMMAND make -j8 build_generated
    COMMAND sh "${rel_port}/build.sh" "${libc}" "${rel_port}/include" "${rel_src}"
    WORKING_DIRECTORY "${obj}"
    DEPENDS build.sh configure.sh edos.conf include/edos_platform.h "${ossl}/Configure" "${ossl}/VERSION.dat"
    VERBATIM)
add_custom_target(openssl-edos DEPENDS "${obj}/libssl.a" "${obj}/libcrypto.a")

# Only compile upstream musl libc objects. Do not link the SDK's GPL startup,
# syscall adapter or compatibility library into either independent process.
set(musl "${CMAKE_BINARY_DIR}/musl-libc/edos")
set(up "${EFI64DOS_WORKSPACE}/musl-libc/upstream")
set(sources
    ctype/tolower.c internal/floatscan.c internal/intscan.c internal/shgetc.c
    math/copysign.c math/copysignl.c math/fabs.c math/fabsl.c
    math/fmod.c math/fmodl.c math/frexp.c math/frexpl.c
    math/scalbn.c math/scalbnl.c multibyte/internal.c multibyte/mbrtowc.c
    multibyte/mbsinit.c multibyte/wcrtomb.c multibyte/wctomb.c stdio/__toread.c
    stdio/__towrite.c stdio/__uflow.c stdio/fwrite.c stdio/snprintf.c
    stdio/sscanf.c stdio/vfprintf.c stdio/vfscanf.c stdio/vsnprintf.c
    stdio/vsscanf.c stdlib/qsort.c stdlib/qsort_nr.c stdlib/strtol.c
    string/memchr.c string/memcmp.c string/memcpy.c string/memmove.c
    string/memrchr.c string/memset.c string/stpcpy.c string/stpncpy.c
    string/strchr.c string/strchrnul.c string/strcmp.c string/strcpy.c
    string/strcspn.c string/strlen.c string/strncmp.c string/strncpy.c
    string/strnlen.c string/strpbrk.c string/strrchr.c string/strspn.c
    string/strstr.c time/__secs_to_tm.c time/gmtime.c time/gmtime_r.c
    time/time.c
)
list(TRANSFORM sources PREPEND "${up}/src/")
add_library(filter_libc STATIC ${sources})
foreach(header stdio_impl shgetc intscan floatscan libm)
    configure_file("${up}/src/internal/${header}.h" "private/${header}.h" COPYONLY)
endforeach()
target_include_directories(filter_libc PRIVATE libc "${CMAKE_CURRENT_BINARY_DIR}/private" "${up}/arch/generic" "${musl}/include")
target_compile_options(filter_libc PRIVATE ${COMMON_CFLAGS} -O2 -U_WIN32 -U_WIN64 -nostdlibinc
    -Wno-shift-op-parentheses -fno-builtin -include "${CMAKE_CURRENT_SOURCE_DIR}/include/filter_abi.h")
set(mbed "${EFI64DOS_WORKSPACE}/installer")
file(GLOB mbed_sources CONFIGURE_DEPENDS "${mbed}/upstream/library/*.c")
add_library(mbed_client STATIC ${mbed_sources})
target_include_directories(mbed_client PUBLIC "${mbed}/tls" "${mbed}/upstream/include")
target_compile_definitions(mbed_client PUBLIC MBEDTLS_CONFIG_FILE="edos_mbed_config.h")
target_include_directories(mbed_client PRIVATE "${musl}/include")
target_compile_options(mbed_client PRIVATE ${COMMON_CFLAGS} -O2 -U_WIN32 -U_WIN64 -U_MSC_VER -nostdlibinc)
set(CMAKE_C_LINK_EXECUTABLE
    "/opt/homebrew/opt/lld/bin/lld-link /nodefaultlib /entry:_start /subsystem:console /opt:ref /map:<TARGET>.map /out:<TARGET> <OBJECTS> <LINK_LIBRARIES>"
    "python3 \"${CMAKE_CURRENT_SOURCE_DIR}/pack.py\" <TARGET>")
add_executable(MBEDTLS.EXE service.c entry.S channel.S filter.c)
add_library(crypto-support OBJECT service.c channel.S entropy.c)
add_library(ssl-client OBJECT entry.S filter.c client.c)
foreach(provider MBEDTLS.EXE crypto-support ssl-client)
    target_compile_options(${provider} PRIVATE ${COMMON_CFLAGS} -O2 -U_WIN32 -U_WIN64 -U_MSC_VER -nostdlibinc)
    target_include_directories(${provider} PRIVATE "${musl}/include" "${CMAKE_BINARY_DIR}/installer")
endforeach()
foreach(provider crypto-support ssl-client)
    add_dependencies(${provider} openssl-edos)
    target_include_directories(${provider} PRIVATE "${obj}/include" "${ossl}/include")
endforeach()
set_property(TARGET MBEDTLS.EXE APPEND PROPERTY LINK_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/pack.py")
set(outputs "${CMAKE_BINARY_DIR}/OPENSSL.EXE" "${CMAKE_BINARY_DIR}/libcrypto.dynll" "${CMAKE_BINARY_DIR}/libssl.dynll")
add_custom_command(OUTPUT ${outputs}
    COMMAND python3 "${CMAKE_CURRENT_SOURCE_DIR}/link.py" "${EFI64DOS_EDOS_LINKER}"
        "${obj}" "$<TARGET_FILE:filter_libc>" $<TARGET_OBJECTS:crypto-support> -- $<TARGET_OBJECTS:ssl-client>
    WORKING_DIRECTORY "${CMAKE_BINARY_DIR}"
    DEPENDS link.py host-tcc "${EFI64DOS_EDOS_LINKER}" openssl-edos "${obj}/libcrypto.a" "${obj}/libssl.a"
        filter_libc crypto-support ssl-client $<TARGET_OBJECTS:crypto-support> $<TARGET_OBJECTS:ssl-client>
    COMMAND_EXPAND_LISTS VERBATIM)
add_custom_target(OPENSSL.EXE ALL DEPENDS ${outputs})
target_sources(MBEDTLS.EXE PRIVATE fallback.c "${EFI64DOS_WORKSPACE}/musl-libc/upstream/src/network/inet_pton.c")
target_link_libraries(MBEDTLS.EXE PRIVATE mbed_client filter_libc)
