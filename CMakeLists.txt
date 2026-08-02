cmake_minimum_required(VERSION 3.22)
project(LiveCue VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# --- Descarga JUCE automaticamente (no hace falta instalarlo a mano) ---
include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        7.0.12
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_gui_app(LiveCue
    PRODUCT_NAME "LiveCue"
    COMPANY_NAME "TuEstudio"
)

target_sources(LiveCue PRIVATE
    Source/Main.cpp
    Source/MainComponent.cpp
)

target_compile_definitions(LiveCue PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:LiveCue,JUCE_PRODUCT_NAME>"
    JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:LiveCue,JUCE_VERSION>"
)

target_link_libraries(LiveCue PRIVATE
    juce::juce_audio_utils
    juce::juce_audio_formats
    juce::juce_audio_devices
    juce::juce_gui_extra
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)

juce_generate_juce_header(LiveCue)