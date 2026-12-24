cmake_minimum_required(VERSION 3.16)
project(ChineseEnglishDictionary LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Compiler flags: MSVC (Visual Studio) vs GCC/Clang
if(MSVC)
    add_compile_options(/W4 /utf-8 /D_CRT_SECURE_NO_WARNINGS)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

add_library(dictionary_core STATIC
    src/TextUtils.cpp
    src/HashDictionary.cpp
    src/BstDictionary.cpp
    src/TrieIndex.cpp
    src/CsvStorage.cpp
    src/DictionaryService.cpp
    src/Benchmark.cpp
    src/SeedData.cpp
)
target_include_directories(dictionary_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_executable(dictionary src/main.cpp)
target_link_libraries(dictionary PRIVATE dictionary_core)

add_executable(dictionary_tests tests/tests.cpp)
target_link_libraries(dictionary_tests PRIVATE dictionary_core)

enable_testing()
add_test(NAME dictionary_unit_tests COMMAND dictionary_tests)

# Copy the data directory next to the executable, so `./dictionary` finds it
# when launched from the build tree (including Visual Studio out/build/...).
file(COPY ${CMAKE_CURRENT_SOURCE_DIR}/data DESTINATION ${CMAKE_CURRENT_BINARY_DIR})
