cmake_minimum_required(VERSION 3.22)

project(Moyari VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ───────── JUCE を取得する(9.0.5) ─────────
# 手元に JUCE があるときは、-DFETCHCONTENT_SOURCE_DIR_JUCE=<フォルダー> でダウンロードを省けます。
include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        9.0.5
    GIT_SHALLOW    TRUE)
FetchContent_MakeAvailable(JUCE)

# ───────── プラグイン本体 ─────────
juce_add_plugin(Moyari
    COMPANY_NAME               "BedroomLab"
    PRODUCT_NAME               "Moyari"
    PLUGIN_MANUFACTURER_CODE   Blab
    PLUGIN_CODE                Myri
    FORMATS                    VST3 Standalone
    IS_SYNTH                   FALSE
    NEEDS_MIDI_INPUT           TRUE
    NEEDS_MIDI_OUTPUT          FALSE
    IS_MIDI_EFFECT             FALSE
    VST3_CATEGORIES            Fx
    COPY_PLUGIN_AFTER_BUILD    FALSE)

target_sources(Moyari PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(Moyari PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

# Linux で開発用ファイルが足りない環境で試すためのスイッチ(Windows では使いません)
if(MOYARI_LINUX_MINIMAL)
    target_compile_definitions(Moyari PUBLIC
        JUCE_ALSA=0 JUCE_JACK=0 JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0 JUCE_USE_XSHM=0 JUCE_USE_XRENDER=0 JUCE_USE_XINPUT=0)
endif()

target_link_libraries(Moyari
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# ソースは UTF-8 で書いてあります(Windows の Visual Studio に伝える)
target_compile_options(Moyari PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/utf-8>)

# ───────── 自動テスト ─────────
option(MOYARI_BUILD_TESTS "Build the sound self-test" ON)
if(MOYARI_BUILD_TESTS)
    add_executable(MoyariSoundTest tests/render.cpp)
    target_compile_options(MoyariSoundTest PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/utf-8>)
endif()

option(MOYARI_BUILD_PLUGIN_TEST "Build the plugin self-test (for development)" OFF)
if(MOYARI_BUILD_PLUGIN_TEST)
    add_executable(MoyariPluginTest tests/plugin_test.cpp)
    target_link_libraries(MoyariPluginTest PRIVATE Moyari juce::juce_audio_utils juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)
endif()
