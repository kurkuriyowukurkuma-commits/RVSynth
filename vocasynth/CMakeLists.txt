cmake_minimum_required(VERSION 3.21)
project(VocaSynth LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# ---------------------------------------------------------------------------
# Dependencies
# ---------------------------------------------------------------------------
find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Multimedia)

# ONNX Runtime (C++ API, no Python dependency at all)
set(ONNXRUNTIME_ROOT "${CMAKE_SOURCE_DIR}/third_party/onnxruntime" CACHE PATH "ONNX Runtime install dir")
find_library(ONNXRUNTIME_LIB
    NAMES onnxruntime
    PATHS "${ONNXRUNTIME_ROOT}/lib"
    REQUIRED
)
set(ONNXRUNTIME_INCLUDE "${ONNXRUNTIME_ROOT}/include")

# libsndfile + libsamplerate for WAV IO / resampling (both plain C, no Python)
find_package(SndFile QUIET CONFIG)
if(NOT TARGET SndFile::sndfile)
    find_path(SNDFILE_INCLUDE_DIR sndfile.h)
    find_library(SNDFILE_LIBRARY NAMES sndfile)
    if(NOT SNDFILE_INCLUDE_DIR OR NOT SNDFILE_LIBRARY)
        message(FATAL_ERROR "libsndfile development files were not found")
    endif()
    add_library(SndFile::sndfile UNKNOWN IMPORTED)
    set_target_properties(SndFile::sndfile PROPERTIES
        IMPORTED_LOCATION "${SNDFILE_LIBRARY}"
        INTERFACE_INCLUDE_DIRECTORIES "${SNDFILE_INCLUDE_DIR}"
    )
endif()

find_package(SampleRate QUIET CONFIG)
if(NOT TARGET SampleRate::samplerate)
    find_path(SAMPLERATE_INCLUDE_DIR samplerate.h)
    find_library(SAMPLERATE_LIBRARY NAMES samplerate)
    if(NOT SAMPLERATE_INCLUDE_DIR OR NOT SAMPLERATE_LIBRARY)
        message(FATAL_ERROR "libsamplerate development files were not found")
    endif()
    add_library(SampleRate::samplerate UNKNOWN IMPORTED)
    set_target_properties(SampleRate::samplerate PROPERTIES
        IMPORTED_LOCATION "${SAMPLERATE_LIBRARY}"
        INTERFACE_INCLUDE_DIRECTORIES "${SAMPLERATE_INCLUDE_DIR}"
    )
endif()

# ---------------------------------------------------------------------------
# Core library: synthesis + conversion pipeline (no UI deps, testable standalone)
# ---------------------------------------------------------------------------
add_library(vocasynth_core STATIC
    src/core/score_project.cpp
    src/core/diffsinger_engine.cpp
    src/core/rvc_engine.cpp
    src/core/pitch_extractor.cpp
    src/core/pipeline.cpp
    src/core/voicebank.cpp
    src/core/audio_io.cpp
)
target_include_directories(vocasynth_core PUBLIC
    include
    ${ONNXRUNTIME_INCLUDE}
)
target_link_libraries(vocasynth_core PUBLIC
    ${ONNXRUNTIME_LIB}
    SndFile::sndfile
    SampleRate::samplerate
)

# ---------------------------------------------------------------------------
# GUI application
# ---------------------------------------------------------------------------
set(VOCASYNTH_SOURCES
    src/app/main.cpp
    src/app/main_window.cpp
    src/app/piano_roll_widget.cpp
    src/app/voicebank_manager.cpp
    src/app/convert_bridge.cpp
    include/vocasynth/main_window.h
    include/vocasynth/piano_roll_widget.h
    include/vocasynth/voicebank_manager.h
    include/vocasynth/convert_bridge.h
)
if(EXISTS "${CMAKE_SOURCE_DIR}/resources/resources.qrc")
    list(APPEND VOCASYNTH_SOURCES resources/resources.qrc)
endif()

add_executable(VocaSynth WIN32 MACOSX_BUNDLE ${VOCASYNTH_SOURCES})
target_link_libraries(VocaSynth PRIVATE
    vocasynth_core
    Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Multimedia
)
target_include_directories(VocaSynth PRIVATE include)

# ---------------------------------------------------------------------------
# Bundled default DiffSinger voice + RVC feature/pitch models
# These ship as plain ONNX files, loaded by vocasynth_core at runtime.
# ---------------------------------------------------------------------------
if(EXISTS "${CMAKE_SOURCE_DIR}/models/default_voice")
    install(DIRECTORY models/default_voice/ DESTINATION models/default_voice)
endif()
foreach(VOCASYNTH_MODEL models/hubert_base.onnx models/rmvpe.onnx)
    if(EXISTS "${CMAKE_SOURCE_DIR}/${VOCASYNTH_MODEL}")
        install(FILES "${VOCASYNTH_MODEL}" DESTINATION models)
    endif()
endforeach()

# ---------------------------------------------------------------------------
# Embedded Python runtime, used ONLY offline/internally by the pth->onnx
# converter tool. Never required by, or exposed to, the end user.
# See tools/pth2onnx/ for details.
# ---------------------------------------------------------------------------
if(EXISTS "${CMAKE_SOURCE_DIR}/tools/pth2onnx/embedded_runtime")
    install(DIRECTORY tools/pth2onnx/embedded_runtime/ DESTINATION tools/pth2onnx/runtime)
endif()
install(FILES tools/pth2onnx/convert.py DESTINATION tools/pth2onnx)

install(TARGETS VocaSynth RUNTIME DESTINATION bin BUNDLE DESTINATION .)
