cmake_minimum_required(VERSION 3.24)

project(EQOFitter VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.8 REQUIRED COMPONENTS Core Gui Network Qml Quick QuickControls2)

qt_standard_project_setup(REQUIRES 6.8)

# Warnings for first-party code. Qt headers are pulled in via <> includes and
# silenced through /external so /W4 stays clean.
# /wd4702: C4702 is a code-gen warning that /external cannot silence, and the
# optimizer flags unreachable branches inside Qt template headers.
add_library(eqo_warnings INTERFACE)
target_compile_options(eqo_warnings INTERFACE
    /W4 /permissive- /external:anglebrackets /external:W0 /wd4702
)

# ---------------------------------------------------------------------------
# eqo_core - GUI-free engine: curve model + EqualizerAPO integration.
# ---------------------------------------------------------------------------
qt_add_library(eqo_core STATIC
    src/core/EqCurve.h
    src/core/EqCurve.cpp
    src/core/APOManager.h
    src/core/APOManager.cpp
)
target_include_directories(eqo_core PUBLIC src)
target_link_libraries(eqo_core
    PUBLIC Qt6::Core Qt6::Network
    PRIVATE eqo_warnings shell32 ole32 uuid
)

# ---------------------------------------------------------------------------
# eqo_audio - miniaudio-backed sine tone generator (WASAPI backend only).
# ---------------------------------------------------------------------------
qt_add_library(eqo_audio STATIC
    src/audio/MiniaudioConfig.h
    src/audio/ToneGenerator.h
    src/audio/ToneGenerator.cpp
    src/audio/miniaudio_impl.cpp
)
target_include_directories(eqo_audio PUBLIC src third_party)
target_link_libraries(eqo_audio PUBLIC Qt6::Core)
# miniaudio's translation unit is third-party; keep it at default warning level.
set_source_files_properties(src/audio/ToneGenerator.cpp PROPERTIES
    COMPILE_OPTIONS "/W4;/permissive-;/external:anglebrackets;/external:W0"
)

# ---------------------------------------------------------------------------
# eqo_wizard - wizard state machine + calibration route logic (QML-agnostic).
# ---------------------------------------------------------------------------
qt_add_library(eqo_wizard STATIC
    src/wizard/WizardController.h
    src/wizard/WizardController.cpp
    src/wizard/PreferenceMatcher.h
    src/wizard/PreferenceMatcher.cpp
    src/wizard/LoudnessCalibrator.h
    src/wizard/LoudnessCalibrator.cpp
)
target_link_libraries(eqo_wizard
    PUBLIC eqo_core
    PRIVATE eqo_warnings
)

# ---------------------------------------------------------------------------
# EQOFitter - the QML application.
# ---------------------------------------------------------------------------
qt_add_executable(EQOFitter WIN32
    src/main.cpp
    src/platform/WindowEffects.h
    src/platform/WindowEffects.cpp
)

set_source_files_properties(qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(EQOFitter
    URI EqoFitter
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/Theme.qml
        qml/Card.qml
        qml/PrimaryButton.qml
        qml/WizardScreen.qml
        qml/WelcomeScreen.qml
        qml/ApoSetupScreen.qml
        qml/RouteSelectScreen.qml
        qml/BaselineScreen.qml
        qml/RefinementScreen.qml
        qml/CalibIntroScreen.qml
        qml/CalibAnchorScreen.qml
        qml/CalibBandScreen.qml
        qml/ReviewScreen.qml
        qml/DoneScreen.qml
)

target_link_libraries(EQOFitter PRIVATE
    eqo_core eqo_audio eqo_wizard eqo_warnings
    Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2
    dwmapi
)

# ---------------------------------------------------------------------------
# core_tests - console test harness for the engine + state machine.
# ---------------------------------------------------------------------------
qt_add_executable(core_tests
    tests/core_tests.cpp
)
target_link_libraries(core_tests PRIVATE eqo_core eqo_wizard eqo_warnings)
