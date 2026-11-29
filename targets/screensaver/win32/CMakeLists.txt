# Copyright (c) 2026 Dzmitry Minko
# SPDX-License-Identifier: MIT

add_executable(MonsterCatVisualizerScreensaver WIN32
    main.cpp
    commandLineParser.cpp
    nativeWindow.cpp
    screensaver.cpp
    settingsStorage.cpp
    configurationDialog.cpp
    configurationControls.cpp
    application.manifest
)

target_compile_definitions(MonsterCatVisualizerScreensaver
    PRIVATE
        NOMINMAX
        WIN32_LEAN_AND_MEAN
)

target_link_libraries(MonsterCatVisualizerScreensaver
    PRIVATE
        MonsterCatVisualizerOpenGL
        glfw
        user32
        gdi32
        advapi32
        comctl32
)

set_target_properties(MonsterCatVisualizerScreensaver
    PROPERTIES SUFFIX ".scr"
)
