# CMake reads this together with the engine's own CMakeLists.txt.
function(finish_h4)
  # Parts of the engine register themselves when the program starts, so all of
  # them have to be linked in. Debian's CMake names these two libraries twice in
  # that case, and then nothing links. Take them whole once, and let the linker
  # skip the repeats.
  set_property(TARGET h4 PROPERTY LINK_LIBRARY_OVERRIDE "DEFAULT,recomp_runtime,recomp_mss32")
  target_link_options(h4 PRIVATE
    "LINKER:--whole-archive,$<TARGET_FILE:recomp_runtime>,$<TARGET_FILE:recomp_mss32>,--no-whole-archive")

  # Only with the Flip's changes. The original engine builds without.
  if(FLIP_CODE)
    file(GLOB_RECURSE sources CONFIGURE_DEPENDS "${FLIP_CODE}/*.cpp")
    target_sources(h4 PRIVATE ${sources})
    target_include_directories(h4 PRIVATE "${FLIP_CODE}")
    target_compile_definitions(h4 PRIVATE MIYOO_FLIP)
  endif()
endfunction()

# Wait until the engine has defined h4.
cmake_language(DEFER CALL finish_h4)
