cmake_minimum_required(VERSION 3.20)
project(SMB2RecompSetup LANGUAGES CXX RC)

set(ROOT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/..")
set(PAYLOAD_DIR "${ROOT_DIR}/build/Release")
set(GAME_EXE "${PAYLOAD_DIR}/SMB2USA-native.exe")
set(LAUNCHER_EXE "${PAYLOAD_DIR}/SMB2USA.exe")
set(SDL2_DLL "${PAYLOAD_DIR}/SDL2.dll")
set(CONCRT_DLL "${PAYLOAD_DIR}/concrt140.dll")
set(MSVCP_DLL "${PAYLOAD_DIR}/msvcp140.dll")
set(MSVCP1_DLL "${PAYLOAD_DIR}/msvcp140_1.dll")
set(MSVCP2_DLL "${PAYLOAD_DIR}/msvcp140_2.dll")
set(MSVCP_ATOMIC_DLL "${PAYLOAD_DIR}/msvcp140_atomic_wait.dll")
set(MSVCP_CODECVT_DLL "${PAYLOAD_DIR}/msvcp140_codecvt_ids.dll")
set(VCRUNTIME_DLL "${PAYLOAD_DIR}/vcruntime140.dll")
set(VCRUNTIME1_DLL "${PAYLOAD_DIR}/vcruntime140_1.dll")
set(CONFIG_INI "${PAYLOAD_DIR}/config.ini")
set(REPLAY_MANIFEST "${PAYLOAD_DIR}/mods/packages/nesrecomp.developer.replay/1.0.0/manifest.toml")
set(UI_ASSET_FILES
    "${PAYLOAD_DIR}/assets/fonts/LatoLatin-Bold.ttf"
    "${PAYLOAD_DIR}/assets/fonts/LatoLatin-Regular.ttf"
    "${PAYLOAD_DIR}/assets/fonts/NotoSansSymbols2-Regular.ttf"
    "${PAYLOAD_DIR}/assets/fonts/OpenMoji-black-glyf.ttf"
    "${PAYLOAD_DIR}/assets/img/brand_mark.tga"
    "${PAYLOAD_DIR}/assets/img/brand_nes.tga"
    "${PAYLOAD_DIR}/assets/img/flags.png"
    "${PAYLOAD_DIR}/assets/img/pad_nes.tga"
    "${PAYLOAD_DIR}/assets/img/verdict_bad.tga"
    "${PAYLOAD_DIR}/assets/img/verdict_none.tga"
    "${PAYLOAD_DIR}/assets/img/verdict_ok.tga"
    "${PAYLOAD_DIR}/assets/img/verdict_warn.tga")

foreach(file IN ITEMS GAME_EXE LAUNCHER_EXE SDL2_DLL CONCRT_DLL MSVCP_DLL MSVCP1_DLL MSVCP2_DLL MSVCP_ATOMIC_DLL MSVCP_CODECVT_DLL VCRUNTIME_DLL VCRUNTIME1_DLL CONFIG_INI REPLAY_MANIFEST)
    if(NOT EXISTS "${${file}}")
        message(FATAL_ERROR "Required packaged game file is missing: ${${file}}")
    endif()
    file(TO_CMAKE_PATH "${${file}}" ${file}_RC)
endforeach()
set(UI_ASSET_IDS 114 115 116 117 118 119 120 121 122 123 124 125)
set(UI_ASSET_RC_LINES "")
set(UI_ASSET_RC_CHECKS "")
set(index 0)
foreach(asset IN LISTS UI_ASSET_FILES)
    list(GET UI_ASSET_IDS ${index} asset_id)
    file(TO_CMAKE_PATH "${asset}" asset_rc)
    string(APPEND UI_ASSET_RC_LINES "#define IDR_UI_${index} ${asset_id}\nIDR_UI_${index} RCDATA \"${asset_rc}\"\n")
    list(APPEND UI_ASSET_RC_CHECKS "${asset}")
    math(EXPR index "${index} + 1")
endforeach()
foreach(asset IN LISTS UI_ASSET_RC_CHECKS)
    if(NOT EXISTS "${asset}")
        message(FATAL_ERROR "Required UI asset is missing: ${asset}")
    endif()
endforeach()

configure_file(resources.rc.in "${CMAKE_CURRENT_BINARY_DIR}/setup_resources.rc" @ONLY)
add_executable(setup WIN32 setup.cpp "${CMAKE_CURRENT_BINARY_DIR}/setup_resources.rc")
target_compile_features(setup PRIVATE cxx_std_17)
target_compile_definitions(setup PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(setup PRIVATE bcrypt ole32 shell32 shlwapi)
if(MSVC)
    set_property(TARGET setup PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()
set_target_properties(setup PROPERTIES
    OUTPUT_NAME "setup"
    RUNTIME_OUTPUT_DIRECTORY "${ROOT_DIR}")
foreach(config DEBUG RELEASE RELWITHDEBINFO MINSIZEREL)
    set_target_properties(setup PROPERTIES RUNTIME_OUTPUT_DIRECTORY_${config} "${ROOT_DIR}")
endforeach()
