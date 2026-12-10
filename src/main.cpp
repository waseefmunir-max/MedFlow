// main.cpp - MedFlow entry point.
// For now it only proves that the build works (Task 7, Week 2).

#include <iostream>
#include <optional>
#include <string>

int main() {
    // std::optional only exists from C++17, so this line only compiles
    // if the C++17 setting in CMakeLists.txt is working.
    std::optional<std::string> message = "MedFlow build works (C++17)";

    std::cout << *message << '\n';
    return 0;
}
