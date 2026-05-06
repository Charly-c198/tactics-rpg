cmake_minimum_required(VERSION 3.20)
project(TacticsRPG LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# SFML path
set(SFML_DIR "D:/libs/SFML-2.6.1")
set(CMAKE_PREFIX_PATH ${SFML_DIR})

find_package(SFML 2.6 COMPONENTS graphics window system REQUIRED)

add_executable(tactics_rpg
    src/main.cpp
    src/Game.cpp
    src/Map.cpp
    src/Unit.cpp
)

target_include_directories(tactics_rpg PRIVATE src)
target_link_libraries(tactics_rpg PRIVATE sfml-graphics sfml-window sfml-system)

# Copy DLLs to output directory
add_custom_command(TARGET tactics_rpg POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${SFML_DIR}/bin/sfml-graphics-2.dll"
        "${SFML_DIR}/bin/sfml-window-2.dll"
        "${SFML_DIR}/bin/sfml-system-2.dll"
        $<TARGET_FILE_DIR:tactics_rpg>
)
