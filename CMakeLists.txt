cmake_minimum_required(VERSION 3.21)
project(Algorythm LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

set(FTXUI_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(FTXUI_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    ftxui
    GIT_REPOSITORY https://github.com/ArthurSonzogni/FTXUI.git
    GIT_TAG v5.0.0
)
FetchContent_MakeAvailable(ftxui)

add_library(algorythm_core STATIC
    src/algorithms/sortingalgorithms.cpp
    src/algorithms/searchalgorithms.cpp
    src/datastructures/structures.cpp
    src/engine/playbackcontroller.cpp
    src/controllers/settingscontroller.cpp
    src/controllers/structurecontroller.cpp
    src/controllers/graphcontroller.cpp
)
target_include_directories(algorythm_core PUBLIC src)

add_executable(algorythm
    src/main.cpp
)
target_link_libraries(algorythm PRIVATE
    algorythm_core
    ftxui::screen
    ftxui::dom
    ftxui::component
)

if(MINGW)
    target_link_options(algorythm PRIVATE -static -static-libgcc -static-libstdc++)
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(AlgorythmAlgorithmTests
        tests/algorithm_tests.cpp
    )
    target_link_libraries(AlgorythmAlgorithmTests PRIVATE algorythm_core)
    if(MINGW)
        target_link_options(AlgorythmAlgorithmTests PRIVATE -static -static-libgcc -static-libstdc++)
    endif()
    add_test(NAME algorithm_tests COMMAND AlgorythmAlgorithmTests)
endif()
