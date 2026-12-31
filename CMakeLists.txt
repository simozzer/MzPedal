cmake_minimum_required(VERSION 3.22)

project(MzPedal VERSION 0.13.1 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

#
# The effects are the pedal's own, plain C++. JUCE, for the sound card, is compiled from beside
# this repository; override with -DJUCE_PATH=.
#
set(JUCE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../JUCE" CACHE PATH "Where JUCE is checked out")

set(ENGINE_SOURCES
    Source/Pedal/Pedal.cpp
    Source/Pedal/Effects.cpp
    Source/Pedal/Commands.cpp
    Source/Pedal/Practice.cpp
    Source/Pedal/Drums.cpp
    Source/Pedal/Store.cpp
    Source/Panel/Panel.cpp
    Source/Panel/Screen.cpp)

set(ENGINE_INCLUDES Source)

#
# The checks, and the benchmark: no JUCE and no sound card, so they run anywhere - on the
# build machine, and on the Pi itself (PedalCheck --bench).
#
add_executable(PedalCheck Tests/PedalCheck.cpp ${ENGINE_SOURCES})
target_include_directories(PedalCheck PRIVATE ${ENGINE_INCLUDES})
if(MSVC)
    target_compile_options(PedalCheck PRIVATE /W4)
else()
    target_compile_options(PedalCheck PRIVATE -Wall -Wextra)
endif()

enable_testing()
add_test(NAME pedal COMMAND PedalCheck)

#
# The program: a JUCE console app, no window - the sound card and MIDI through JUCE (ALSA on
# Linux), nothing of its GUI, so it needs no X11 and runs on Raspberry Pi OS Lite.
#
option(PEDAL_APP "Build the program, as well as the checks (needs JUCE)" ON)

if(PEDAL_APP)
    if(NOT EXISTS "${JUCE_PATH}/CMakeLists.txt")
        message(FATAL_ERROR "No JUCE at ${JUCE_PATH} - clone it beside this repository, or pass -DJUCE_PATH=")
    endif()
    add_subdirectory("${JUCE_PATH}" JUCE)

    juce_add_console_app(MzPedal
        PRODUCT_NAME "mzpedal"
        COMPANY_NAME "simozzer"
        VERSION      "${PROJECT_VERSION}")

    set_target_properties(MzPedal PROPERTIES OUTPUT_NAME "mzpedal")   # the name it is run by
    target_sources(MzPedal PRIVATE Source/Main.cpp ${ENGINE_SOURCES})
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        target_sources(MzPedal PRIVATE Source/Panel/Hardware.cpp)   # the Pi's GPIO and I2C
    endif()
    target_include_directories(MzPedal PRIVATE ${ENGINE_INCLUDES})

    target_compile_definitions(MzPedal PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_JACK=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
        MZPEDAL_VERSION="${PROJECT_VERSION}")

    target_link_libraries(MzPedal
        PRIVATE
            juce::juce_audio_devices
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags
            juce::juce_recommended_warning_flags)
endif()
