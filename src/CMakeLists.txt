# ── Sources ─────────────────────────────────────────────────────────────
set(SOURCES
    main.cpp

    # Model
    model/ChessPiece.cpp
    model/ChessBoard.cpp
    model/GameState.cpp

    # Engine
    engine/PikafishEngine.cpp
    engine/EngineDeploy.cpp

    # View
    view/MainWindow.cpp
    view/BoardView.cpp
    view/BoardScene.cpp
    view/HomePage.cpp
    view/PvAISetupPage.cpp
    view/HistoryPage.cpp
    view/ReplayDialog.cpp
    view/ReplayPage.cpp

    # Utility
    utility/Logger.cpp
    utility/GameRecorder.cpp

    # Notation Parsers
    utility/notation/NotationParser.cpp
    utility/notation/FenParser.cpp
    utility/notation/IccsParser.cpp
    utility/notation/ChinesePgnParser.cpp
    utility/notation/WxfParser.cpp
)

set(HEADERS
    # Model
    model/ChessPiece.h
    model/ChessBoard.h
    model/GameState.h

    # Engine
    engine/PikafishEngine.h
    engine/EngineDeploy.h

    # View
    view/MainWindow.h
    view/BoardView.h
    view/BoardScene.h
    view/HomePage.h
    view/PvAISetupPage.h
    view/HistoryPage.h
    view/ReplayDialog.h
    view/ReplayPage.h

    # Utility
    utility/Logger.h
    utility/GameRecorder.h

    # Notation Parsers
    utility/notation/NotationParser.h
    utility/notation/FenParser.h
    utility/notation/IccsParser.h
    utility/notation/ChinesePgnParser.h
    utility/notation/WxfParser.h
)

# ── Qt Resources ──────────────────────────────────────────────────────
set(RESOURCES
    resources/resources.qrc
)

# 静态打包时内嵌引擎文件（日常开发跳过，避免 RCC 耗时）
option(STATIC_BUILD "Embed engine in qrc" OFF)
if(STATIC_BUILD)
    list(APPEND RESOURCES resources/engine.qrc)
endif()

# ── Executable ─────────────────────────────────────────────────────────
qt_add_executable(${PROJECT_NAME} WIN32
    ${SOURCES}
    ${HEADERS}
    ${RESOURCES}
)

# 输出文件命名（平台 + 架构）
if(WIN32)
    set_target_properties(${PROJECT_NAME} PROPERTIES
        OUTPUT_NAME "${PROJECT_NAME}_x86_64"
        WIN32_EXECUTABLE TRUE
    )
elseif(ANDROID)
    set_target_properties(${PROJECT_NAME} PROPERTIES
        OUTPUT_NAME "${PROJECT_NAME}_arm64"
    )
endif()

target_include_directories(${PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Svg
    Qt6::SvgWidgets
)

# ── Android assets ─────────────────────────────────────────────────────
if(ANDROID)
    # Copy engine files into APK assets (will be extracted at first run)
    set(ENGINE_ASSETS_DIR "${CMAKE_SOURCE_DIR}/resource/pikafish")
    if(EXISTS "${ENGINE_ASSETS_DIR}")
        file(COPY "${ENGINE_ASSETS_DIR}/" DESTINATION "${CMAKE_BINARY_DIR}/android-build/assets/engines")
    endif()
endif()

# ── Windows: copy engine files next to executable ──────────────────────
if(WIN32)
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/resource"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/resource"
        COMMENT "Copying engine resources to build directory..."
    )
endif()
