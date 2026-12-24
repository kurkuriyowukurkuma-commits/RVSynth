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
find_package(SndFile REQUIRED)
find_package(SampleRate REQUIRED)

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
add_executable(VocaSynth WIN32 MACOSX_BUNDLE
    src/app/main.cpp
    src/app/main_window.cpp
    src/app/piano_roll_widget.cpp
    src/app/voicebank_manager.cpp
    src/app/convert_bridge.cpp
    resources/resources.qrc
)
target_link_libraries(VocaSynth PRIVATE
    vocasynth_core
    Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Multimedia
)
target_include_directories(VocaSynth PRIVATE include)

# ---------------------------------------------------------------------------
# Bundled default DiffSinger voice + RVC feature/pitch models
# These ship as plain ONNX files, loaded by vocasynth_core at runtime.
# ---------------------------------------------------------------------------
install(DIRECTORY models/default_voice/ DESTINATION models/default_voice)
install(FILES models/hubert_base.onnx models/rmvpe.onnx DESTINATION models)

# ---------------------------------------------------------------------------
# Embedded Python runtime, used ONLY offline/internally by the pth->onnx
# converter tool. Never required by, or exposed to, the end user.
# See tools/pth2onnx/ for details.
# ---------------------------------------------------------------------------
install(DIRECTORY tools/pth2onnx/embedded_runtime/ DESTINATION tools/pth2onnx/runtime)
install(FILES tools/pth2onnx/convert.py DESTINATION tools/pth2onnx)

install(TARGETS VocaSynth RUNTIME DESTINATION bin BUNDLE DESTINATION .)
