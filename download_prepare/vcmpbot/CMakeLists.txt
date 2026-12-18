cmake_minimum_required(VERSION 3.10)
project(vcmpbot CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

find_package(Threads REQUIRED)
find_package(ZLIB REQUIRED)

# SLikeNet master is used for 0.4.7.1 (this directory, patched for VC:MP message
# id order + protocol 47) and for 04rel004/04rel006 (protocol_old/include
# overlays protocol 6 + standard message id order).
set(SLNET_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/slikenet/Source")
set(SLNET_OLD_INCLUDE "${CMAKE_CURRENT_SOURCE_DIR}/protocol_old/include")
file(GLOB SLNET_SOURCES "${SLNET_DIR}/src/*.cpp")

# The older SLikeNet fork from the VC:MP 0.4.7.0 client is used for 0.4.7.0.
# It carries the 0.4.7.0 UDP bit-shifted-zlib transport layer in the *_0470
# source files.
set(SLNET_0470_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/slikenet_0470/Source")
file(GLOB SLNET_0470_SOURCES "${SLNET_0470_DIR}/src/*.cpp")
list(FILTER SLNET_0470_SOURCES EXCLUDE REGEX "/RakPeer\\.cpp$")
list(FILTER SLNET_0470_SOURCES EXCLUDE REGEX "/RakNetSocket2\\.cpp$")
list(FILTER SLNET_0470_SOURCES EXCLUDE REGEX "/RakNetSocket2_Berkley\\.cpp$")

function(vcmp_config_slnet target)
  target_compile_definitions(${target} PRIVATE _RETAIL)
  if(WIN32)
    target_compile_definitions(${target} PUBLIC _RAKNET_LIB WIN32_LEAN_AND_MEAN NOMINMAX)
    target_link_libraries(${target} PUBLIC ws2_32 winmm)
  else()
    target_link_libraries(${target} PUBLIC Threads::Threads ${CMAKE_DL_LIBS})
  endif()
endfunction()

add_library(slikenet STATIC ${SLNET_SOURCES})
target_include_directories(slikenet PUBLIC
  "${SLNET_DIR}/include"
  "${SLNET_DIR}"
)
vcmp_config_slnet(slikenet)

add_library(slikenet_old STATIC ${SLNET_SOURCES})
target_include_directories(slikenet_old PUBLIC
  "${SLNET_OLD_INCLUDE}"
  "${SLNET_DIR}/include"
  "${SLNET_DIR}"
)
vcmp_config_slnet(slikenet_old)

add_library(slikenet_0470 STATIC ${SLNET_0470_SOURCES})
target_include_directories(slikenet_0470 PUBLIC
  "${SLNET_0470_DIR}/include"
  "${SLNET_0470_DIR}"
)
if(NOT MSVC)
  # RakNetSocket2_Berkley_0470.cpp uses the MSVC intrinsic _byteswap_ulong.
  target_compile_definitions(slikenet_0470 PRIVATE _byteswap_ulong=__builtin_bswap32)
endif()
vcmp_config_slnet(slikenet_0470)
target_link_libraries(slikenet_0470 PUBLIC ZLIB::ZLIB)

set(VCMPBOT_SOURCES
  src/main.cpp
  src/join.cpp
  src/text.cpp
)

add_executable(vcmpbot ${VCMPBOT_SOURCES})
target_link_libraries(vcmpbot PRIVATE slikenet ZLIB::ZLIB)
set_target_properties(vcmpbot PROPERTIES OUTPUT_NAME vcmpbot)

# VC:MP 04rel004 (RakNet protocol 6 + old VCMP app protocol).
add_executable(vcmpbot_old ${VCMPBOT_SOURCES})
target_compile_definitions(vcmpbot_old PRIVATE VCMP_OLD_PROTOCOL=1)
target_link_libraries(vcmpbot_old PRIVATE slikenet_old ZLIB::ZLIB)
set_target_properties(vcmpbot_old PROPERTIES OUTPUT_NAME vcmpbot_old)

# VC:MP 04rel006 (same protocol 6 transport; different client->server ids).
add_executable(vcmpbot_rel006 ${VCMPBOT_SOURCES})
target_compile_definitions(vcmpbot_rel006 PRIVATE VCMP_OLD_PROTOCOL=1 VCMP_OLD_REL006=1)
target_link_libraries(vcmpbot_rel006 PRIVATE slikenet_old ZLIB::ZLIB)
set_target_properties(vcmpbot_rel006 PROPERTIES OUTPUT_NAME vcmpbot_rel006)

# VC:MP 0.4.7.0 (RakNet protocol 47 + UDP compression layer + shifted app ids).
add_executable(vcmpbot_0470 ${VCMPBOT_SOURCES})
target_compile_definitions(vcmpbot_0470 PRIVATE VCMP_0470=1)
target_link_libraries(vcmpbot_0470 PRIVATE slikenet_0470 ZLIB::ZLIB)
set_target_properties(vcmpbot_0470 PROPERTIES OUTPUT_NAME vcmpbot_0470)
