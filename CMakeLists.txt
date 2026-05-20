cmake_minimum_required(VERSION 3.16)
project(emirp_search CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_BUILD_TYPE Release)
set(CMAKE_CXX_FLAGS_RELEASE "-O3 -march=native -DNDEBUG")

find_package(PkgConfig REQUIRED)
pkg_check_modules(PARI REQUIRED pari)

set(COMMON_SRC
    src/sieve.cpp
    src/candidate_gen.cpp
    src/logger.cpp
    src/progress.cpp
    src/pfgw.cpp
)

# Fast digit-string validation (no primality test, completes in seconds)
add_executable(validate src/validate.cpp ${COMMON_SRC} src/pari_wrapper.cpp)
target_link_libraries(validate ${PARI_LIBRARIES})
target_include_directories(validate PRIVATE ${PARI_INCLUDE_DIRS})

# Main sieve + prove binary
add_executable(emirp_search src/main.cpp ${COMMON_SRC} src/pari_wrapper.cpp)
target_link_libraries(emirp_search ${PARI_LIBRARIES})
target_include_directories(emirp_search PRIVATE ${PARI_INCLUDE_DIRS})
