cmake_minimum_required(VERSION 3.20)
project(SuperMarioBros2USARecomp C CXX)

set(NESRECOMP_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/nesrecomp" CACHE PATH "NESRecomp engine checkout")
set(NESRECOMP_ROM "${CMAKE_CURRENT_SOURCE_DIR}/Super Mario Bros. 2 (USA) (Rev 1).nes" CACHE FILEPATH "Input ROM")

# 1. Build the RecompAchievements C library
add_subdirectory(RecompAchievements)

include("${NESRECOMP_ROOT}/runner/cyc/project.cmake")

# 2. Pass achievements_hooks.c into HOST_EXTRAS
nesrecomp_add_cycle_game(SMB2USA_native
    ROM "${NESRECOMP_ROM}"
    GAME_CONFIG "${CMAKE_CURRENT_SOURCE_DIR}/game.toml"
    PLAYERS 1
    HOST_EXTRAS "${CMAKE_CURRENT_SOURCE_DIR}/achievements.c"
)
set_target_properties(SMB2USA_native PROPERTIES OUTPUT_NAME "SMB2USA-native")

# 3. Link RecompAchievements to SMB2USA_native (the actual game executable)
target_link_libraries(SMB2USA_native PRIVATE rl_achievements)
target_include_directories(SMB2USA_native PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/RecompAchievements/include")

# Your existing Windows launcher executable (unchanged)
add_executable(SMB2USA WIN32 game_launcher.cpp)
target_compile_features(SMB2USA PRIVATE cxx_std_17)
target_compile_definitions(SMB2USA PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(SMB2USA PRIVATE shell32)
if(MSVC)
    set_property(TARGET SMB2USA PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()
