# Some workspaces contain the recursive checkout beside the port.
set(ossl "${CMAKE_CURRENT_SOURCE_DIR}/upstream")
if(NOT EXISTS "${ossl}/Configure" AND EXISTS "${EFI64DOS_WORKSPACE}/upstream/include/openssl/ssl.h.in")
    set(ossl "${EFI64DOS_WORKSPACE}/upstream")
else()
    prepare_source(OpenSSL openssl/openssl 3ec19d5652a6f101f179937a6b1159bf7667f794 Configure)
endif()
set(obj "${CMAKE_CURRENT_BINARY_DIR}/target")
file(MAKE_DIRECTORY "${obj}")
# OpenSSL's generated Makefiles cannot quote absolute paths with spaces.
file(RELATIVE_PATH rel_src "${obj}" "${ossl}")
file(RELATIVE_PATH rel_port "${obj}" "${CMAKE_CURRENT_SOURCE_DIR}")
add_custom_command(OUTPUT "${obj}/libssl.a" "${obj}/libcrypto.a"
    COMMAND sh "${rel_port}/configure.sh" "${rel_src}"
    COMMAND make -j8 build_generated
    COMMAND sh "${rel_port}/build.sh" "${NEWLIB_DIR}/include" "${rel_port}/include" "${rel_src}"
    WORKING_DIRECTORY "${obj}"
    DEPENDS build.sh configure.sh edos.conf include/edos_platform.h "${ossl}/Configure" "${ossl}/VERSION.dat"
    VERBATIM)
add_custom_target(openssl-edos DEPENDS "${obj}/libssl.a" "${obj}/libcrypto.a")
add_dependencies(KERNEL.EXE openssl-edos)
target_include_directories(KERNEL.EXE PRIVATE "${obj}/include" "${ossl}/include")
target_link_libraries(KERNEL.EXE PRIVATE "${obj}/libssl.a" "${obj}/libcrypto.a")
target_sources(KERNEL.EXE PRIVATE platform.c)
