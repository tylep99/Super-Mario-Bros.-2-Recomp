cmake_minimum_required(VERSION 3.20)
project(SuperMarioBros2USARecomp C CXX)
set(NESRECOMP_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/nesrecomp" CACHE PATH "NESRecomp engine checkout")
set(NESRECOMP_ROM "${CMAKE_CURRENT_SOURCE_DIR}/Super Mario Bros. 2 (USA) (Rev 1).nes" CACHE FILEPATH "Input ROM")
include("${NESRECOMP_ROOT}/runner/cyc/project.cmake")

# Recomp Achievements SDK
set(RL_ACHIEVEMENTS_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/rl-achievements/sdk" CACHE PATH "Recomp Achievements SDK checkout")
if(EXISTS "${RL_ACHIEVEMENTS_ROOT}/CMakeLists.txt")
    add_subdirectory("${RL_ACHIEVEMENTS_ROOT}" "${CMAKE_BINARY_DIR}/rl-achievements")
endif()

nesrecomp_add_cycle_game(SMB2USA_native ROM "${NESRECOMP_ROM}" GAME_CONFIG "${CMAKE_CURRENT_SOURCE_DIR}/game.toml" PLAYERS 1 HOST_EXTRAS "${CMAKE_CURRENT_SOURCE_DIR}/achievements.c")
set_target_properties(SMB2USA_native PROPERTIES OUTPUT_NAME "SMB2USA-native")

if(TARGET rl_achievements)
    target_link_libraries(SMB2USA_native PRIVATE rl_achievements)
endif()

add_executable(SMB2USA WIN32 game_launcher.cpp)
target_compile_features(SMB2USA PRIVATE cxx_std_17)
target_compile_definitions(SMB2USA PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(SMB2USA PRIVATE shell32)
if(MSVC)
    set_property(TARGET SMB2USA PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()
