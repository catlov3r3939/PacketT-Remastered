cmake_minimum_required(VERSION 3.16)

project(PacketT LANGUAGES CXX)

find_package(Threads REQUIRED)

set(PACKETT_SOURCES
    src/main.cpp
    src/secondary.cpp
)

function(add_packet_t_variant target optimization)
    add_executable(${target} ${PACKETT_SOURCES})
    target_compile_features(${target} PRIVATE cxx_std_17)
    target_include_directories(${target} PRIVATE include)
    target_compile_options(${target} PRIVATE -Wall -Wextra ${optimization})
    target_link_libraries(${target} PRIVATE Threads::Threads)
endfunction()

add_packet_t_variant(PacketT_O1 -O1)
add_packet_t_variant(PacketT_O2 -O2)
add_packet_t_variant(PacketT_O3 -O3)
add_packet_t_variant(PacketT_Ofast -Ofast)
