cmake_minimum_required(VERSION 3.18)
project(alien CXX)

set(OUT ${CMAKE_SOURCE_DIR}/../assets)

file(GLOB LIBCXX_LIST
    "${CMAKE_ANDROID_NDK}/toolchains/llvm/prebuilt/*/sysroot/usr/lib/aarch64-linux-gnu/libc++_shared.so")
list(LENGTH LIBCXX_LIST LIBCXX_N)
if(LIBCXX_N GREATER 0)
    list(GET LIBCXX_LIST 0 LIBCXX)
endif()

add_executable(aliend main.cpp alien.cpp)
set_property(TARGET aliend PROPERTY POSITION_INDEPENDENT_CODE TRUE)
target_link_libraries(aliend log)
target_link_options(aliend PRIVATE -pie -static-libstdc++)

add_executable(alienfind alienfind.cpp)
set_property(TARGET alienfind PROPERTY POSITION_INDEPENDENT_CODE TRUE)
target_link_options(alienfind PRIVATE -pie -static-libstdc++)

add_custom_command(TARGET aliend POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory ${OUT}
    COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:aliend> ${OUT}/aliend)

add_custom_command(TARGET alienfind POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory ${OUT}
    COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:alienfind> ${OUT}/alienfind)

if(LIBCXX_N GREATER 0)
    add_custom_command(TARGET aliend POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${LIBCXX} ${OUT}/libc++_shared.so)
endif()
