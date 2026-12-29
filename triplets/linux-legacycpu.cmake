# Custom vcpkg triplet for x86-64 Linux hosts with AVX/F16C/BMI1/ABM
# but without AVX2/FMA/AVX-512 (e.g. the Forgejo CI runner).
set(VCPKG_TARGET_ARCHITECTURE x64)
set(VCPKG_CRT_LINKAGE dynamic)
set(VCPKG_LIBRARY_LINKAGE static)
set(VCPKG_CMAKE_SYSTEM_NAME Linux)

if(PORT STREQUAL "joltphysics")
    list(APPEND VCPKG_CMAKE_CONFIGURE_OPTIONS
        -DUSE_AVX=ON
        -DUSE_AVX2=OFF
        -DUSE_FMADD=OFF
        -DUSE_AVX512=OFF
    )
endif()
