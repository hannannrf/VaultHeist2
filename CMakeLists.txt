cmake_minimum_required(VERSION 3.24)
project(EscapeNetwork LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Executables go to bin/<Config> so levels and assets can sit next to them.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/bin)

if(MSVC)
    add_compile_options(/W4 /permissive- /utf-8)
else()
    add_compile_options(-Wall -Wextra)
endif()

# ---- Model: data structures and algorithms (no SFML)
add_library(Model STATIC
    Model/Graph.cpp
    Model/GraphAlgorithms.cpp
    Model/Json.cpp
    Model/LevelManager.cpp
    Model/ScoreManager.cpp
    Model/Validator.cpp
)
target_include_directories(Model PUBLIC Model)

# ---- Tests: console unit tests for the model
add_executable(EscapeNetworkTests Tests/main.cpp)
target_link_libraries(EscapeNetworkTests PRIVATE Model)

# ---- Game: the SFML 3 desktop game
if(NOT SFML_DIR AND EXISTS "C:/SFML/SFML-3.0.2/lib/cmake/SFML")
    set(SFML_DIR "C:/SFML/SFML-3.0.2/lib/cmake/SFML")
endif()
find_package(SFML 3 REQUIRED COMPONENTS Graphics Window Audio System)

add_executable(EscapeNetwork
    Game/main.cpp
    Game/Game.cpp
    Game/SelfTest.cpp
    Game/Demo.cpp
    Game/StateManager.cpp
    Game/Progress.cpp
    Game/ResourceManager.cpp
    Game/Ui.cpp
    Game/Backdrop.cpp
    Game/Effects.cpp
    Game/Art.cpp
    Game/Renderer.cpp
    Game/StatePanel.cpp
    Game/MainMenu.cpp
    Game/CampaignMap.cpp
    Game/MissionBriefing.cpp
    Game/Gameplay.cpp
    Game/ResultScreen.cpp
    Game/Cutscene.cpp
    Game/AudioManager.cpp
)
target_link_libraries(EscapeNetwork PRIVATE Model SFML::Graphics SFML::Window SFML::Audio SFML::System)


# ---- Bench: timing of every algorithm (record = false) and reference results per level
add_executable(EscapeNetworkBench Bench/main.cpp)
target_link_libraries(EscapeNetworkBench PRIVATE Model SFML::System)

# Copy the SFML DLLs, the missions and the assets next to the executables. This runs on every
# build (after all three programs), because MSBuild's incremental clean can remove DLLs that
# a single program's post-build step copied into the shared bin folder.
add_custom_target(CopyRuntime ALL
    COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_RUNTIME_DLLS:EscapeNetwork> $<TARGET_FILE_DIR:EscapeNetwork>
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/levels $<TARGET_FILE_DIR:EscapeNetwork>/levels
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:EscapeNetwork>/assets
    COMMAND_EXPAND_LISTS
)
add_dependencies(CopyRuntime EscapeNetwork EscapeNetworkBench EscapeNetworkTests)
