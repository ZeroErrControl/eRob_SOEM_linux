# Protobuf messages exchanged with the rover process over unix sockets (ethercat.proto)
# Ubuntu: sudo apt install protobuf-compiler libprotobuf-dev

# newer protobuf installs a CMake config package, older ones (Ubuntu apt) use CMake's FindProtobuf module
find_package(Protobuf CONFIG QUIET)
if(NOT Protobuf_FOUND)
    find_package(Protobuf REQUIRED)
endif()

add_library(urt_proto STATIC ethercat.proto)
target_link_libraries(urt_proto PUBLIC protobuf::libprotobuf)
target_include_directories(urt_proto PUBLIC ${CMAKE_CURRENT_BINARY_DIR})
protobuf_generate(TARGET urt_proto LANGUAGES cpp)
