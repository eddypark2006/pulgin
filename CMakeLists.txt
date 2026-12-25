cmake_minimum_required(VERSION 3.24)
project(MyStudioPlugins VERSION 1.0.0)

# macOS: Apple Silicon + Intel 유니버설 빌드
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Build architectures")

include(FetchContent)

FetchContent_Declare(
    JUCE
    URL https://github.com/juce-framework/JUCE/archive/refs/tags/8.0.4.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)

# Signalsmith Stretch 가 쓰는 선형대수 라이브러리 (git clone 대신 압축 파일로 받아 CI 가 멈추지 않게)
FetchContent_Declare(
    signalsmith-linear
    URL https://github.com/Signalsmith-Audio/linear/archive/refs/tags/0.6.4.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)

# 고품질 실시간 피치 시프터 (MIT 라이선스)
FetchContent_Declare(
    signalsmith-stretch
    URL https://github.com/Signalsmith-Audio/signalsmith-stretch/archive/refs/tags/1.4.0.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)

# Apple Accelerate 경로 대신 Linux에서 검증한 범용 FFT 사용
set(SIGNALSMITH_USE_ACCELERATE OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(JUCE signalsmith-stretch)

add_subdirectory(WaveScope)
add_subdirectory(PinkLeap)
