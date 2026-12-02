cmake_minimum_required(VERSION 3.15)

set(CMAKE_OSX_DEPLOYMENT_TARGET "10.15" CACHE STRING "Minimum macOS version")
project(opus17 VERSION 0.2.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

if(MINGW)
  # self-contained binaries: no libstdc++/libgcc/winpthread DLLs needed next to the host or the program
  set(O17_STATIC "-static -static-libgcc -static-libstdc++")
  set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} ${O17_STATIC}")
  set(CMAKE_MODULE_LINKER_FLAGS "${CMAKE_MODULE_LINKER_FLAGS} ${O17_STATIC}")
  set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} ${O17_STATIC}")
endif()

# Local changes to DPF, applied to the submodule at configure time (idempotent):
# choosing the standalone's audio driver and device, and ASIO on Windows
find_package(Git REQUIRED)
foreach(patch ${CMAKE_SOURCE_DIR}/patches/dpf-native-audio-devices.patch)
  execute_process(COMMAND "${GIT_EXECUTABLE}" apply --ignore-whitespace --reverse --check "${patch}" WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}/dpf"
                  RESULT_VARIABLE already OUTPUT_QUIET ERROR_QUIET)
  if(NOT already EQUAL 0)
    execute_process(COMMAND "${GIT_EXECUTABLE}" apply --ignore-whitespace "${patch}" WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}/dpf" RESULT_VARIABLE res)
    if(NOT res EQUAL 0)
      message(FATAL_ERROR "Could not apply ${patch} to dpf")
    endif()
    message(STATUS "Opus17: applied ${patch}")
  endif()
endforeach()
add_subdirectory(dpf)

# the standalone program (DPF's "jack" target: JACK if it is running, otherwise the system's audio)
set(O17_TARGETS vst3 clap lv2 jack)

add_compile_definitions(PFFFT_STATIC_DEFINE)   # pffft is linked statically
add_library(o17_pffft STATIC third_party/pffft/pffft.c third_party/pffft/pffft_common.c)
target_include_directories(o17_pffft PUBLIC third_party/pffft)
set_target_properties(o17_pffft PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(MSVC)
  target_compile_definitions(o17_pffft PRIVATE _USE_MATH_DEFINES)
else()
  target_compile_options(o17_pffft PRIVATE -O3)
endif()

dpf_add_plugin(Opus17
  TARGETS ${O17_TARGETS}
  USE_FILE_BROWSER
  FILES_DSP plugin/Opus17Plugin.cpp
  FILES_UI  plugin/Opus17UI.cpp)

target_include_directories(Opus17 PUBLIC plugin engine third_party/pffft)
target_link_libraries(Opus17-dsp PRIVATE o17_pffft)

if(MSVC)
  target_compile_options(Opus17 PUBLIC /fp:fast /O2)
  target_compile_definitions(Opus17 PUBLIC _USE_MATH_DEFINES NOMINMAX)
else()
  target_compile_options(Opus17 PUBLIC -O3 -ffast-math -fno-finite-math-only)
endif()

# ASIO in the standalone (Windows, MinGW). The ASIO SDK is used under its GPLv3 option, so a standalone
# built with it is distributed under the GPL version 3 (see README). The plugins do not contain it.
option(O17_ASIO "Build the Windows standalone with ASIO (Steinberg ASIO SDK, GPLv3 option)" ON)
if(WIN32 AND MINGW AND O17_ASIO AND TARGET Opus17-jack)
  set(ASIO_DIR "${CMAKE_SOURCE_DIR}/third_party/asiosdk")
  target_compile_definitions(Opus17-jack PRIVATE DPF_RTAUDIO_ASIO)
  target_include_directories(Opus17-jack PRIVATE
    "${ASIO_DIR}/common" "${ASIO_DIR}/host" "${ASIO_DIR}/host/pc" "${CMAKE_SOURCE_DIR}/third_party/iasiothiscallresolver")
  target_sources(Opus17-jack PRIVATE
    "${ASIO_DIR}/common/asio.cpp"
    "${ASIO_DIR}/host/asiodrivers.cpp"
    "${ASIO_DIR}/host/pc/asiolist.cpp"
    "${CMAKE_SOURCE_DIR}/third_party/iasiothiscallresolver/iasiothiscallresolver.cpp")
  target_link_libraries(Opus17-jack PRIVATE ole32 advapi32 user32)
  message(STATUS "Opus17: standalone with ASIO")
endif()

# Offline tools (no plugin framework): voicing, rendering, timing
option(O17_TOOLS "Build the offline engine tools" ON)
if(O17_TOOLS AND NOT WIN32)
  foreach(t voicer render bench)
    add_executable(o17_${t} tools/${t}.cpp)
    target_include_directories(o17_${t} PRIVATE engine)
    target_compile_options(o17_${t} PRIVATE -O3 -ffast-math -fno-finite-math-only)
  endforeach()
  find_package(Threads)
  if(Threads_FOUND)
    target_link_libraries(o17_voicer PRIVATE Threads::Threads)
  endif()
endif()
