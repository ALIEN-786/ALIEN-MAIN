cmake_minimum_required(VERSION 3.18)
project(alien CXX)

add_executable(aliend main.cpp alien.cpp)
set_property(TARGET aliend PROPERTY POSITION_INDEPENDENT_CODE TRUE)
target_link_libraries(aliend log)
target_link_options(aliend PRIVATE -pie -static-libstdc++)

add_executable(alienfind alienfind.cpp)
set_property(TARGET alienfind PROPERTY POSITION_INDEPENDENT_CODE TRUE)
target_link_options(alienfind PRIVATE -pie -static-libstdc++)

set(JNIDIR ${CMAKE_SOURCE_DIR}/../jniLibs/${ANDROID_ABI})

add_custom_command(TARGET aliend POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory ${JNIDIR}
    COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:aliend> ${JNIDIR}/libaliend.so)

add_custom_command(TARGET alienfind POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory ${JNIDIR}
    COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:alienfind> ${JNIDIR}/libalienfind.so)
