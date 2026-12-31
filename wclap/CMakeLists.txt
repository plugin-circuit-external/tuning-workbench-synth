# Tuning Workbench Synth as a WCLAP, see circuit-forge/cmake/circuit-forge.cmake for the two configurations.
cmake_minimum_required(VERSION 3.25)
project(tuning-workbench-synth-wclap VERSION 0.9.0 LANGUAGES C CXX ASM)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CIRCUIT_FORGE "${CMAKE_CURRENT_LIST_DIR}/../../circuit-forge" CACHE PATH "circuit-forge checkout")

set(CIRCUIT_FORGE_JUCE_DEFINITIONS
    JucePlugin_Name="tuning-workbench-synth" JucePlugin_Desc="tuning-workbench-synth" JucePlugin_Manufacturer="Surge Synth Team"
    JucePlugin_VersionString="${PROJECT_VERSION}" JucePlugin_IsSynth=1 JucePlugin_WantsMidiInput=1
    JucePlugin_ProducesMidiOutput=0 JucePlugin_IsMidiEffect=0 JucePlugin_EditorRequiresKeyboardFocus=0)
include("${CIRCUIT_FORGE}/cmake/circuit-forge-juce.cmake")

set(ROOT "${CMAKE_CURRENT_LIST_DIR}/..")
set(BUNDLE "${CMAKE_BINARY_DIR}/tuning-workbench-synth.wclap")
set(GENERATED "${CMAKE_CURRENT_BINARY_DIR}/generated")

# A copy of a submodule's file, with pairs of texts replaced
function(patched from to)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${ROOT}/lib/${from}")
    file(READ "${ROOT}/lib/${from}" text)
    math(EXPR last "${ARGC} - 1")
    if(ARGC GREATER 2)
        foreach(i RANGE 2 ${last} 2)
            math(EXPR j "${i} + 1")
            string(FIND "${text}" "${ARGV${i}}" position)
            if(position EQUAL -1)
                message(FATAL_ERROR "${from} has no \"${ARGV${i}}\"")
            endif()
            string(REPLACE "${ARGV${i}}" "${ARGV${j}}" text "${text}")
        endforeach()
    endif()
    file(CONFIGURE OUTPUT "${GENERATED}/${to}" CONTENT "${text}" @ONLY)
endfunction()

# Reading a line is from a gist without a licence in the original: wclap/shim/getline.h does it here
patched(tuning-library/include/Tunings.h Tunings.h)
patched(tuning-library/include/TuningsImpl.h TuningsImpl.h
    "#include <cmath>\n" "#include <cmath>\n#include \"getline.h\"\n"
    "// Thank you to: https://gist.github.com/josephwb/df09e3a71679461fc104\ninline std::istream &getlineEndingIndependent(std::istream &is, std::string &t)\n{" "#if 0\n{"
    "inline double locale_atof(" "#endif\ninline double locale_atof(")

file(GLOB RESOURCES CONFIGURE_DEPENDS "${ROOT}/Resources/factory_patches/*.twsxml")
if(CIRCUIT_FORGE_VARIANT STREQUAL "editor")
    list(APPEND RESOURCES "${ROOT}/Resources/FiraCode-Regular.ttf" "${ROOT}/Resources/TWSLogo_Inverted_NoBG_120.png")
endif()
circuit_forge_binary_data(BINARY_DATA BinaryData ${RESOURCES})
set(ENGINE "${ROOT}/Source/PluginProcessor.cpp" "${ROOT}/Source/TWSVoice.cpp" ${BINARY_DATA})

if(CIRCUIT_FORGE_VARIANT STREQUAL "editor")
    # A page has no menus and dialogs that the code waits for
    patched(surgesynthteam_tuningui/surgesynthteam_tuningui.cpp surgesynthteam_tuningui/surgesynthteam_tuningui.cpp)
    patched(surgesynthteam_tuningui/surgesynthteam_tuningui.h surgesynthteam_tuningui/surgesynthteam_tuningui.h
        "auto result = rmbMenu->show();\n            if( result == 1 )\n                exportToCSV();"
        "rmbMenu->showMenuAsync( juce::PopupMenu::Options(), [this]( int result ) {\n                if( result == 1 )\n                    exportToCSV();\n            } );"
        "juce::FileChooser fc( \"Export CSV to...\", juce::File(), \"*.csv\" );\n        if( fc.browseForFileToSave(true) )\n        {\n            auto f = fc.getResult();"
        "fileChooser = std::make_unique<juce::FileChooser>( \"Export CSV to...\", juce::File( \"/tuning.csv\" ), \"*.csv\" );\n        fileChooser->launchAsync( juce::FileBrowserComponent::saveMode, [this]( const juce::FileChooser &fc )\n        {\n            auto f = fc.getResult();\n            if( f == juce::File() )\n                return;"
        "                                                        \"OK\" );\n\n            }\n        }\n"
        "                                                        \"OK\" );\n\n            }\n        } );\n"
        "std::unique_ptr<juce::PopupMenu> rmbMenu;" "std::unique_ptr<juce::PopupMenu> rmbMenu;\n    std::unique_ptr<juce::FileChooser> fileChooser;")

    set(GIT_BRANCH "main") # of the original
    set(GIT_COMMIT_HASH "ddf9cef")
    configure_file("${ROOT}/Source/version.cpp.in" "${GENERATED}/version.cpp" @ONLY)

    # The original writes with the system's font, except for the scales
    circuit_forge_binary_data(WEB_FONTS WebFonts "${CIRCUIT_FORGE}/.toolchains/fonts/DejaVuSans.ttf")

    set(TARGET tuning_workbench_synth_editor)
    add_executable(${TARGET} editor.cpp ${ENGINE} "${ROOT}/Source/PluginEditor.cpp" "${ROOT}/Source/TWSAbout.cpp"
        "${ROOT}/Source/TWSKBMGenerator.cpp" "${ROOT}/Source/TWSMainPanel.cpp" "${ROOT}/Source/TWSTextAndControls.cpp"
        "${ROOT}/Source/TWSTuningGrid.cpp" "${GENERATED}/version.cpp"
        "${GENERATED}/surgesynthteam_tuningui/surgesynthteam_tuningui.cpp" ${WEB_FONTS})
    target_compile_definitions(${TARGET} PRIVATE TWS_PAGE=1)
    circuit_forge_editor(${TARGET} BUNDLE "${BUNDLE}" PAGE "${CMAKE_CURRENT_LIST_DIR}/index.html")
else()
    set(TARGET tuning_workbench_synth_module)
    add_executable(${TARGET} module.cpp ${ENGINE} "${CIRCUIT_FORGE}/modules/wclap_juce/plugin.cpp")
    target_compile_definitions(${TARGET} PRIVATE TWS_HEADLESS=1)
    circuit_forge_module(${TARGET} BUNDLE "${BUNDLE}")
    add_custom_command(TARGET ${TARGET} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy "${ROOT}/LICENSE" "${BUNDLE}/LICENSE" VERBATIM)
endif()

target_include_directories(${TARGET} PRIVATE "${CMAKE_CURRENT_LIST_DIR}/shim" "${GENERATED}" "${ROOT}/Source")
target_compile_options(${TARGET} PRIVATE -w)
target_link_libraries(${TARGET} PRIVATE circuit_forge_juce)
