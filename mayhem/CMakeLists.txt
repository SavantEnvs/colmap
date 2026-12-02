# Fuzz build of COLMAP: configures upstream unchanged as a subdirectory, then adds one libFuzzer
# binary and one standalone reproducer per harness in mayhem/harnesses/.
cmake_minimum_required(VERSION 3.28)
project(colmap_fuzz LANGUAGES C CXX)

add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/.. colmap)

set(FUZZ_ENGINE "" CACHE STRING "libFuzzer link flag")
set(STANDALONE_MAIN_OBJ "" CACHE FILEPATH "pre-compiled standalone driver object")
# Upstream adds src/ and its feature definitions per directory/target, not as usage requirements.
get_target_property(COLMAP_FUZZ_DEFS colmap_util COMPILE_DEFINITIONS)
set(COLMAP_FUZZ_INCLUDES ${CMAKE_CURRENT_SOURCE_DIR}/../src ${CMAKE_CURRENT_SOURCE_DIR}/../src/thirdparty)
set(LSAN_OFF_SRC "${CMAKE_CURRENT_SOURCE_DIR}/lsan_off.cc" CACHE FILEPATH "LeakSanitizer off-switch TU")

set(COLMAP_FUZZ_TARGETS
    fuzz_database
    fuzz_reconstruction_binary
    fuzz_reconstruction_text
    fuzz_ply_points
    fuzz_ply_mesh
    fuzz_bitmap
    fuzz_rig_config
    fuzz_mvs_mat
    fuzz_mvs_vis
    fuzz_sift_text
    fuzz_sim3
    fuzz_visual_index)

add_custom_target(colmap_fuzzers)
foreach(t ${COLMAP_FUZZ_TARGETS})
  add_dependencies(colmap_fuzzers ${t} ${t}-standalone)
  add_executable(${t} harnesses/${t}.cc ${LSAN_OFF_SRC})
  target_link_libraries(${t} PRIVATE colmap_controllers colmap_mvs colmap_retrieval colmap_feature colmap_scene colmap_sensor colmap_util)
  target_link_options(${t} PRIVATE ${FUZZ_ENGINE})
  target_include_directories(${t} PRIVATE ${COLMAP_FUZZ_INCLUDES})
  target_compile_definitions(${t} PRIVATE ${COLMAP_FUZZ_DEFS})
  set_target_properties(${t} PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${FUZZ_OUT_DIR})
  add_executable(${t}-standalone harnesses/${t}.cc ${LSAN_OFF_SRC} ${STANDALONE_MAIN_OBJ})
  target_link_libraries(${t}-standalone PRIVATE colmap_controllers colmap_mvs colmap_retrieval colmap_feature colmap_scene colmap_sensor colmap_util)
  target_include_directories(${t}-standalone PRIVATE ${COLMAP_FUZZ_INCLUDES})
  target_compile_definitions(${t}-standalone PRIVATE ${COLMAP_FUZZ_DEFS})
  set_target_properties(${t}-standalone PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${FUZZ_OUT_DIR})
endforeach()

# Seed generator for the committed corpora (not built by build.sh; build it by name).
add_executable(colmap_seedgen EXCLUDE_FROM_ALL tools/seedgen.cc)
target_link_libraries(colmap_seedgen PRIVATE colmap_controllers colmap_mvs colmap_retrieval colmap_feature colmap_scene colmap_sensor colmap_util)
target_include_directories(colmap_seedgen PRIVATE ${COLMAP_FUZZ_INCLUDES})
target_compile_definitions(colmap_seedgen PRIVATE ${COLMAP_FUZZ_DEFS})
