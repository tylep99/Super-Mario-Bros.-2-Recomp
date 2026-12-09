#----------------------------------------------------------------
# Generated CMake target import file for configuration "RelWithDebInfo".
#----------------------------------------------------------------

# Commands may need to know the format version.
set(CMAKE_IMPORT_FILE_VERSION 1)

# Import target "recomp-mod-core::core" for configuration "RelWithDebInfo"
set_property(TARGET recomp-mod-core::core APPEND PROPERTY IMPORTED_CONFIGURATIONS RELWITHDEBINFO)
set_target_properties(recomp-mod-core::core PROPERTIES
  IMPORTED_LINK_INTERFACE_LANGUAGES_RELWITHDEBINFO "C;CXX"
  IMPORTED_LOCATION_RELWITHDEBINFO "${_IMPORT_PREFIX}/lib/recomp_mod_core.lib"
  )

list(APPEND _cmake_import_check_targets recomp-mod-core::core )
list(APPEND _cmake_import_check_files_for_recomp-mod-core::core "${_IMPORT_PREFIX}/lib/recomp_mod_core.lib" )

# Import target "recomp-mod-core::hash" for configuration "RelWithDebInfo"
set_property(TARGET recomp-mod-core::hash APPEND PROPERTY IMPORTED_CONFIGURATIONS RELWITHDEBINFO)
set_target_properties(recomp-mod-core::hash PROPERTIES
  IMPORTED_LINK_INTERFACE_LANGUAGES_RELWITHDEBINFO "C"
  IMPORTED_LOCATION_RELWITHDEBINFO "${_IMPORT_PREFIX}/lib/recomp_mod_hash.lib"
  )

list(APPEND _cmake_import_check_targets recomp-mod-core::hash )
list(APPEND _cmake_import_check_files_for_recomp-mod-core::hash "${_IMPORT_PREFIX}/lib/recomp_mod_hash.lib" )

# Commands beyond this point should not need to know the version.
set(CMAKE_IMPORT_FILE_VERSION)
