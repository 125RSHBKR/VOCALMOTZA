cmake_minimum_required(VERSION 3.22)
project(VocalMotzaChorus VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ── Fetch JUCE ────────────────────────────────────────────────────────────────
include(FetchContent)

FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        7.0.12
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

# ── Plugin target ─────────────────────────────────────────────────────────────
juce_add_plugin(VocalMotzaChorus
    PLUGIN_MANUFACTURER_CODE Vmtz
    PLUGIN_CODE     Vmc1
    FORMATS         VST3
    PRODUCT_NAME    "VocalMotza Chorus"
    COMPANY_NAME    "VocalMotza"
    COMPANY_WEBSITE ""
    COMPANY_EMAIL   ""
    DESCRIPTION     "Phrase-end chorus for vocals"

    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE

    # Set to TRUE and provide a path to auto-install after build
    COPY_PLUGIN_AFTER_BUILD FALSE
)

# ── Sources ───────────────────────────────────────────────────────────────────
target_sources(VocalMotzaChorus
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
)

# ── Compile definitions ───────────────────────────────────────────────────────
target_compile_definitions(VocalMotzaChorus
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
)

# ── Linked libraries ──────────────────────────────────────────────────────────
target_link_libraries(VocalMotzaChorus
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

juce_generate_juce_header(VocalMotzaChorus)
