# CMakeLists.txt - the build recipe for MedFlow (Task 7, Week 2)
#
# Build (run from the repo folder):
#   cmake -S . -B build
#   cmake --build build
# Run:
#   ./build/medflow          (Windows: build\medflow.exe)

cmake_minimum_required(VERSION 3.16)

project(MedFlow LANGUAGES CXX)

# Use C++17, and nothing older (proposal section 11).
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# The program. Add every new .cpp file to this list.
add_executable(medflow
    src/main.cpp
    src/PgRepository.cpp
    src/InventoryService.cpp
)

# Our own header files (.hpp) live in include/.
target_include_directories(medflow PRIVATE include)

# Show warnings so mistakes are caught early.
if(MSVC)
    target_compile_options(medflow PRIVATE /W4)
else()
    target_compile_options(medflow PRIVATE -Wall -Wextra)
endif()

# libpq: the PostgreSQL client library (Task 12).
# Ubuntu: sudo apt install libpq-dev
find_package(PostgreSQL REQUIRED)
target_link_libraries(medflow PRIVATE PostgreSQL::PostgreSQL)

# Later weeks add more libraries here:
#   SQLite (offline cache) - Week 9
