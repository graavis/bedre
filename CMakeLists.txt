cmake_minimum_required(VERSION 3.22)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
project(Bedre VERSION 1.0.3 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(JUCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../JUCE" CACHE PATH "JUCE 9 source folder")
if(EXISTS "${JUCE_DIR}/CMakeLists.txt")
  add_subdirectory("${JUCE_DIR}" JUCE EXCLUDE_FROM_ALL)
else()
  include(FetchContent)
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 9.0.7 GIT_SHALLOW ON)
  FetchContent_MakeAvailable(JUCE)
endif()

if(APPLE)
  enable_language(OBJCXX)
  set(FORMATS AU VST3 Standalone)
else()
  set(FORMATS VST3 Standalone)
endif()

if(UNIX AND NOT APPLE)
  set(NEEDS_CURL TRUE) # the update notice needs https; libcurl is looked for when used, so a computer without it still loads Bedre
  set(CURL_DEF JUCE_LOAD_CURL_SYMBOLS_LAZILY=1)
else()
  set(NEEDS_CURL FALSE)
  set(CURL_DEF JUCE_USE_CURL=0)
endif()

juce_add_plugin(Bedre
  COMPANY_NAME "internetadraugi" BUNDLE_ID "lv.bedre.drums"
  PLUGIN_MANUFACTURER_CODE Bdre PLUGIN_CODE Bed1
  FORMATS ${FORMATS} PRODUCT_NAME "Bedre"
  IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE NEEDS_MIDI_OUTPUT FALSE NEEDS_CURL ${NEEDS_CURL}
  VST3_CATEGORIES Instrument Drum AU_MAIN_TYPE kAudioUnitType_MusicDevice
  COPY_PLUGIN_AFTER_BUILD FALSE)

juce_add_binary_data(BedreData SOURCES assets/factory.zip assets/grooves.bin
  assets/Montserrat-Medium.ttf assets/Montserrat-SemiBold.ttf assets/Montserrat-Bold.ttf)

set(SRC Source/Library.cpp Source/Engine.cpp Source/Processor.cpp Source/Updates.cpp Source/Editor.cpp)
target_sources(Bedre PRIVATE ${SRC})
set(DEFS JUCE_WEB_BROWSER=0 ${CURL_DEF} JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_REPORT_APP_USAGE=0)
target_compile_definitions(Bedre PUBLIC ${DEFS})
set(LIBS BedreData juce::juce_audio_utils juce::juce_dsp)
target_link_libraries(Bedre PRIVATE ${LIBS} PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
if(MSVC)
  target_compile_options(Bedre PUBLIC /utf-8)
endif()

if(UNIX AND NOT APPLE)
  # the C++ library goes inside and only the VST3 functions are visible, so Bedre runs on many systems and can't clash with the DAW
  file(WRITE "${CMAKE_BINARY_DIR}/exports" "{ global: ModuleEntry; ModuleExit; GetPluginFactory; local: *; };\n")
  target_link_options(Bedre_VST3 PRIVATE -static-libstdc++ -static-libgcc "-Wl,--version-script=${CMAKE_BINARY_DIR}/exports" -Wl,-z,defs -Wl,--as-needed)
endif()

option(BEDRE_TESTS "Build the test program" OFF)
if(BEDRE_TESTS)
  target_compile_definitions(Bedre PUBLIC JUCE_MODAL_LOOPS_PERMITTED=1)
  add_executable(BedreTest tests/test.cpp)
  target_link_libraries(BedreTest PRIVATE Bedre)
  target_include_directories(BedreTest PRIVATE $<TARGET_PROPERTY:Bedre,INCLUDE_DIRECTORIES>)
  target_compile_definitions(BedreTest PRIVATE $<TARGET_PROPERTY:Bedre,COMPILE_DEFINITIONS>)
  if(NOT MSVC)
    target_compile_options(BedreTest PRIVATE -Wno-everything)
  endif()
  juce_add_console_app(BedreHost) # opens an installed Bedre from the outside, like a DAW
  target_sources(BedreHost PRIVATE tests/host.cpp)
  target_compile_definitions(BedreHost PRIVATE JUCE_PLUGINHOST_VST3=1 JUCE_PLUGINHOST_AU=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1)
  target_include_directories(BedreHost PRIVATE "${juce_SOURCE_DIR}/modules/juce_audio_processors_headless/format_types/VST3_SDK" "${JUCE_DIR}/modules/juce_audio_processors_headless/format_types/VST3_SDK")
  target_link_libraries(BedreHost PRIVATE juce::juce_audio_processors)
  if(APPLE)
    target_link_libraries(BedreHost PRIVATE "-framework CoreFoundation" "-framework CoreAudioKit")
  endif()
endif()
