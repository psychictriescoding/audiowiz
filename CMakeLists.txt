cmake_minimum_required(VERSION 3.22)
project(AudioWiz VERSION 0.2.0 LANGUAGES CXX)
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.6 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(AudioWiz
 COMPANY_NAME "p$ychic" BUNDLE_ID "com.psychic.audiowiz"
 PLUGIN_MANUFACTURER_CODE Psyc PLUGIN_CODE Awiz FORMATS VST3
 PRODUCT_NAME "Audio Wiz" DESCRIPTION "Low-latency broadcast audio send"
 IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE
 IS_MIDI_EFFECT FALSE EDITOR_WANTS_KEYBOARD_FOCUS FALSE COPY_PLUGIN_AFTER_BUILD FALSE)
juce_generate_juce_header(AudioWiz)
target_sources(AudioWiz PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/SharedAudioRing.cpp)
target_compile_features(AudioWiz PRIVATE cxx_std_20)
target_compile_definitions(AudioWiz PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(AudioWiz PRIVATE juce::juce_audio_utils juce::juce_audio_processors juce::juce_gui_extra
 PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

juce_add_gui_app(AudioWizBridge PRODUCT_NAME "Audio Wiz Bridge" COMPANY_NAME "p$ychic" VERSION "0.2.0")
juce_generate_juce_header(AudioWizBridge)
target_sources(AudioWizBridge PRIVATE Bridge/Main.cpp Source/SharedAudioRing.cpp)
target_compile_features(AudioWizBridge PRIVATE cxx_std_20)
target_compile_definitions(AudioWizBridge PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(AudioWizBridge PRIVATE juce::juce_audio_utils juce::juce_gui_extra
 juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
