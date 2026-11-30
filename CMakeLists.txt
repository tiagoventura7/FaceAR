cmake_minimum_required(VERSION 3.20)

if(APPLE)
    # O Resolume corre nativo em Apple Silicon e Intel: o plugin tem de ser universal.
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.15" CACHE STRING "")
endif()

project(FaceAR VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

option(FACEAR_AVX2 "Usar AVX2 na detecao em x86_64 (~3.5x mais rapido; requer CPU de 2013+)" ON)

# --- dependências (só código-fonte, sem os CMakeLists delas) -----------------
include(FetchContent)
FetchContent_Declare(ffgl
    GIT_REPOSITORY https://github.com/resolume/ffgl.git
    GIT_TAG        5b6e07840277df9ec35a228b9eb067636316350f
    SOURCE_SUBDIR  _nao_usar)
FetchContent_Declare(libfacedetection
    GIT_REPOSITORY https://github.com/ShiqiYu/libfacedetection.git
    GIT_TAG        acf7b254121927e7dced30e233a2e03119f28ea2
    SOURCE_SUBDIR  _nao_usar)
FetchContent_MakeAvailable(ffgl libfacedetection)

set(FFGL_DIR ${ffgl_SOURCE_DIR})
set(FD_DIR   ${libfacedetection_SOURCE_DIR}/src)

set(FD_SOURCES
    ${FD_DIR}/facedetectcnn.cpp
    ${FD_DIR}/facedetectcnn-model.cpp
    ${FD_DIR}/facedetectcnn-data.cpp)

add_library(FaceAR MODULE
    src/FaceAR.cpp
    src/FaceAR.h
    src/FaceDetector.cpp
    src/FaceDetector.h
    src/FaceTracker.h
    src/Accessories.cpp
    src/Accessories.h
    src/BuiltinAssets.h
    ${FFGL_DIR}/source/lib/FFGLSDK.cpp
    ${FD_SOURCES})

target_include_directories(FaceAR PRIVATE
    src
    third_party
    ${FFGL_DIR}/source/lib
    ${FD_DIR})

set_target_properties(FaceAR PROPERTIES PREFIX "" OUTPUT_NAME "FaceAR")

# --- SIMD da libfacedetection ------------------------------------------------
if(APPLE)
    # universal: NEON na fatia arm64, AVX2 (opcional) na fatia x86_64
    set_source_files_properties(${FD_SOURCES} PROPERTIES COMPILE_OPTIONS "SHELL:-Xarch_arm64 -D_ENABLE_NEON")
    target_compile_options(FaceAR PRIVATE "SHELL:-Xarch_arm64 -D_ENABLE_NEON")
    if(FACEAR_AVX2)
        target_compile_options(FaceAR PRIVATE "SHELL:-Xarch_x86_64 -D_ENABLE_AVX2")
        set_source_files_properties(${FD_SOURCES} PROPERTIES COMPILE_OPTIONS
            "SHELL:-Xarch_arm64 -D_ENABLE_NEON;SHELL:-Xarch_x86_64 -mavx2;SHELL:-Xarch_x86_64 -mfma")
    endif()
elseif(FACEAR_AVX2 AND CMAKE_SYSTEM_PROCESSOR MATCHES "AMD64|x86_64")
    target_compile_definitions(FaceAR PRIVATE _ENABLE_AVX2)
    if(MSVC)
        set_source_files_properties(${FD_SOURCES} PROPERTIES COMPILE_OPTIONS "/arch:AVX2")
    else()
        set_source_files_properties(${FD_SOURCES} PROPERTIES COMPILE_OPTIONS "-mavx2;-mfma")
    endif()
elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "arm64|aarch64|ARM64")
    target_compile_definitions(FaceAR PRIVATE _ENABLE_NEON)
endif()

# --- plataforma --------------------------------------------------------------
if(WIN32)
    target_sources(FaceAR PRIVATE platform/FaceAR.def)
    target_compile_definitions(FaceAR PRIVATE GLEW_STATIC NOMINMAX WIN32_LEAN_AND_MEAN _CRT_SECURE_NO_WARNINGS)
    target_include_directories(FaceAR PRIVATE ${FFGL_DIR}/deps/glew-2.1.0/include)
    target_link_libraries(FaceAR PRIVATE
        ${FFGL_DIR}/deps/glew-2.1.0/lib/Release/x64/glew32s.lib
        opengl32 shell32 ole32)
    if(MSVC)
        target_compile_options(FaceAR PRIVATE /utf-8 /MP)
        # runtime estático: a DLL não depende do Visual C++ Redistributable
        set_property(TARGET FaceAR PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    endif()
elseif(APPLE)
    set_target_properties(FaceAR PROPERTIES
        BUNDLE TRUE
        BUNDLE_EXTENSION bundle
        MACOSX_BUNDLE_INFO_PLIST ${CMAKE_CURRENT_SOURCE_DIR}/platform/Info.plist.in
        MACOSX_BUNDLE_GUI_IDENTIFIER "pt.faceartools.ffgl.facear"
        MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION}
        MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION})
    target_compile_definitions(FaceAR PRIVATE GL_SILENCE_DEPRECATION)
    target_link_libraries(FaceAR PRIVATE "-framework OpenGL" "-framework CoreFoundation")
else()
    # Linux: só para compilar/testar (o Resolume não existe em Linux)
    target_compile_definitions(FaceAR PRIVATE GLEW_NO_GLU)
    target_include_directories(FaceAR PRIVATE ${FFGL_DIR}/deps/glew-2.1.0/include)
    find_package(Threads REQUIRED)
    target_link_libraries(FaceAR PRIVATE Threads::Threads)
endif()
