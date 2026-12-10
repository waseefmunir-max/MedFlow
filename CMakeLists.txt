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
)

# Our own header files (.hpp) live in include/.
target_include_directories(medflow PRIVATE include)

# Show warnings so mistakes are caught early.
if(MSVC)
    target_compile_options(medflow PRIVATE /W4)
else()
    target_compile_options(medflow PRIVATE -Wall -Wextra)
endif()

# Later weeks add the libraries here:
#   libpq  (PostgreSQL) - Week 2/3, when the code first talks to the database
#   SQLite (offline cache) - Week 9
