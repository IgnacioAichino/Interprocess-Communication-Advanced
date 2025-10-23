# Operating Systems II - UNC FCEFyN 2023


# First, we need to specify the CMake version
cmake_minimum_required(VERSION 3.22)

# Then, we setup our project
project(
    CLIENT-SERVER
    VERSION 1.0.0
    LANGUAGES C
)

# Set the C version
set(CMAKE_C_STANDARD 11)
add_compile_options(-Wall -Werror -pedantic  -Wextra -Wextra  -Wconversion)

add_library(cJSON STATIC src/Servers/cJSON.c)



# We create our executable
add_executable(server src/server.c src/Servers/serverLOCAL.c src/Servers/serverIPV4.c src/Servers/serverIPV6.c)
add_executable(clientA src/clientA.c)
add_executable(clientB src/clientB.c)
add_executable(clientC src/clientC.c)

target_include_directories(server PRIVATE "src/include/")

find_library(ZLIB_LIBRARY z)
if (ZLIB_LIBRARY)
    target_link_libraries(server PUBLIC ${ZLIB_LIBRARY})
    target_link_libraries(clientA PUBLIC ${ZLIB_LIBRARY})
    target_link_libraries(clientB PUBLIC ${ZLIB_LIBRARY})
    target_link_libraries(clientC PUBLIC ${ZLIB_LIBRARY})
endif()




target_link_libraries(server PRIVATE cJSON)
target_link_libraries(clientA PRIVATE cJSON)
target_link_libraries(clientB PRIVATE cJSON)
target_link_libraries(clientC PRIVATE cJSON)