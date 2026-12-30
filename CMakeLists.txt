cmake_minimum_required(VERSION 3.24)
project(Akrion VERSION 0.3.0 LANGUAGES C CXX)
set(AKRION_PRERELEASE "rc.2")
set(AKRION_VERSION "${PROJECT_VERSION}")
if(AKRION_PRERELEASE)
    string(APPEND AKRION_VERSION "-${AKRION_PRERELEASE}")
endif()
file(WRITE "${CMAKE_BINARY_DIR}/release-version.txt" "${AKRION_VERSION}\n")
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC OFF)
find_package(Qt6 6.5 REQUIRED COMPONENTS Core Network Gui Qml Quick QuickControls2 SerialPort LinguistTools)
option(QT_AGENT_SAFE_BUILD "Use explicit Qt code generation" ON)
set(AKRION_PLATFORM "${CMAKE_SYSTEM_NAME}-${CMAKE_SYSTEM_PROCESSOR}")
set(AKRION_BUILD_ID "qt${Qt6_VERSION}-${CMAKE_CXX_COMPILER_ID}${CMAKE_CXX_COMPILER_VERSION}-${CMAKE_SIZEOF_VOID_P}-${CMAKE_BUILD_TYPE}")
add_library(akrion-sdk INTERFACE)
target_compile_definitions(akrion-sdk INTERFACE AKRION_VERSION="${AKRION_VERSION}")
target_include_directories(akrion-sdk INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(akrion-sdk INTERFACE Qt6::Core)
target_compile_definitions(akrion-sdk INTERFACE AKRION_PLATFORM="${AKRION_PLATFORM}" AKRION_BUILD_ID="${AKRION_BUILD_ID}")
qt_wrap_cpp(host_moc src/host/runtime.h src/host/updates.h)
add_library(akrion-host STATIC src/host/runtime.cpp src/host/updates.cpp ${host_moc})
target_include_directories(akrion-host PUBLIC src)
target_link_libraries(akrion-host PUBLIC akrion-sdk Qt6::Network)
add_executable(akrion src/cli/main.cpp)
target_link_libraries(akrion PRIVATE akrion-host)
qt_add_executable(akrion-gui src/main.cpp)
qt_wrap_cpp(appearance_moc src/gui/appearance.h)
add_library(akrion-appearance STATIC src/gui/appearance.cpp ${appearance_moc})
target_include_directories(akrion-appearance PUBLIC src)
target_link_libraries(akrion-appearance PUBLIC Qt6::Gui)
qt_wrap_cpp(windowframe_moc src/gui/windowframe.h)
add_library(akrion-window-frame STATIC src/gui/windowframe.cpp ${windowframe_moc})
target_include_directories(akrion-window-frame PUBLIC src)
target_link_libraries(akrion-window-frame PUBLIC Qt6::Gui)
if(WIN32)
    target_link_libraries(akrion-window-frame PRIVATE dwmapi user32)
endif()
target_link_libraries(akrion-gui PRIVATE akrion-appearance akrion-window-frame)
set(translation_source "${CMAKE_CURRENT_SOURCE_DIR}/i18n/qml_zh_CN.ts")
set(translation_catalog "${CMAKE_CURRENT_BINARY_DIR}/qml_zh_CN.qm")
add_custom_target(update-translations
    COMMAND Qt6::lupdate qml src examples/plugins/hello -extensions qml,cpp,h
            -source-language en -target-language zh_CN -no-obsolete -locations none
            -ts "${translation_source}"
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" VERBATIM)
add_custom_command(OUTPUT "${translation_catalog}"
    COMMAND Qt6::lrelease "${translation_source}" -nounfinished -qm "${translation_catalog}"
    DEPENDS "${translation_source}" VERBATIM)
qt_add_resources(akrion-appearance translations PREFIX "/qml/qml/i18n"
    BASE "${CMAKE_CURRENT_BINARY_DIR}" FILES "${translation_catalog}")
qt_add_resources(akrion-gui shell PREFIX "/qml" FILES qml/Shell.qml)
file(GLOB ui_qml CONFIGURE_DEPENDS "qml/Akrion/Ui/*")
qt_add_resources(akrion-gui ui PREFIX "/qt/qml" BASE qml FILES ${ui_qml})
install(DIRECTORY qml/Akrion DESTINATION share/akrion/qml)
target_link_libraries(akrion-gui PRIVATE akrion-host Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2)
set_target_properties(akrion-gui PROPERTIES WIN32_EXECUTABLE TRUE MACOSX_BUNDLE TRUE)
set(AKRION_CORE_SOURCES
    src/core/types.cpp
    src/core/types.h
    src/core/frame_decoder.cpp
    src/core/frame_decoder.h
    src/core/frame_validator.cpp
    src/core/frame_validator.h
    src/core/statistics.cpp
    src/core/statistics.h
    src/core/run_storage.cpp
    src/core/run_storage.h
    src/core/data_source.cpp
    src/core/data_source.h
    src/core/component_registry.cpp
    src/core/component_registry.h
    src/core/component_pipeline.cpp
    src/core/component_pipeline.h
    src/core/builtin_components.cpp
    src/core/builtin_components.h
    src/core/capture_session.cpp
    src/core/capture_session.h
    src/package/runpackage.cpp
    src/package/runpackage.h
)

qt_add_library(akrion-core STATIC ${AKRION_CORE_SOURCES})
set_target_properties(akrion-core PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
target_include_directories(akrion-core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(akrion-core PUBLIC Qt6::Core Qt6::SerialPort)


function(akrion_plugin name)
    qt_wrap_cpp(plugin_moc "src/plugins/${name}/plugin.h" OPTIONS "-I${CMAKE_CURRENT_SOURCE_DIR}/include" "-I${CMAKE_CURRENT_SOURCE_DIR}/src")
    add_library(akrion-${name} MODULE "src/plugins/${name}/plugin.cpp" ${plugin_moc} ${ARGN})
    set_target_properties(akrion-${name} PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
    target_link_libraries(akrion-${name} PRIVATE akrion-sdk)
    target_include_directories(akrion-${name} PRIVATE src)
    set_target_properties(akrion-${name} PROPERTIES PREFIX "" OUTPUT_NAME "akrion-${name}"
        LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bundled/akrion.${name}"
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bundled/akrion.${name}")
    file(GENERATE OUTPUT "${CMAKE_BINARY_DIR}/bundled/akrion.${name}/plugin.json" CONTENT
        "{\"id\":\"akrion.${name}\",\"name\":\"${name}\",\"version\":\"${PROJECT_VERSION}\",\"api\":2,\"platform\":\"${AKRION_PLATFORM}\",\"build\":\"${AKRION_BUILD_ID}\",\"entry\":\"$<TARGET_FILE_NAME:akrion-${name}>\",\"requires\":[]}")
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/plugins/${name}/Panel.qml")
        configure_file("src/plugins/${name}/Panel.qml" "bundled/akrion.${name}/Panel.qml" COPYONLY)
    endif()
    add_dependencies(akrion akrion-${name})
    add_dependencies(akrion-gui akrion-${name})
    install(TARGETS akrion-${name} LIBRARY DESTINATION "bin/bundled/akrion.${name}" RUNTIME DESTINATION "bin/bundled/akrion.${name}")
    install(FILES "${CMAKE_BINARY_DIR}/bundled/akrion.${name}/plugin.json" DESTINATION "bin/bundled/akrion.${name}")
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/plugins/${name}/Panel.qml")
        install(FILES "src/plugins/${name}/Panel.qml" DESTINATION "bin/bundled/akrion.${name}")
    endif()
endfunction()
qt_wrap_cpp(source_panel_moc src/plugins/common/sourcepanel.h)
akrion_plugin(ndjson)
target_link_libraries(akrion-ndjson PRIVATE akrion-core)
akrion_plugin(serial ${source_panel_moc})
target_link_libraries(akrion-serial PRIVATE Qt6::SerialPort)
akrion_plugin(algorithms ${source_panel_moc})
target_link_libraries(akrion-algorithms PRIVATE akrion-core)
qt_wrap_cpp(wave_moc src/gui/waveformcontroller.h src/gui/waveformview.h)
akrion_plugin(waveform src/gui/waveformcontroller.cpp src/gui/waveformbuffer.cpp src/gui/waveformview.cpp ${wave_moc})
target_link_libraries(akrion-waveform PRIVATE Qt6::Gui Qt6::Quick Qt6::Qml)
qt_wrap_cpp(record_moc src/plugins/records/recorder.h)
akrion_plugin(records src/plugins/records/recorder.cpp src/plugins/records/commands.cpp ${record_moc})
target_link_libraries(akrion-records PRIVATE akrion-core)
include(CTest)
if(BUILD_TESTING)
    add_executable(akrion-algorithms-plugin-tests tests/algorithms_plugin_tests.cpp)
    set_target_properties(akrion-algorithms-plugin-tests PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
    target_link_libraries(akrion-algorithms-plugin-tests PRIVATE akrion-host akrion-appearance Qt6::Qml Qt6::Quick Qt6::QuickControls2)
    qt_add_resources(akrion-algorithms-plugin-tests algorithms_ui PREFIX "/qt/qml" BASE qml FILES ${ui_qml})
    add_dependencies(akrion-algorithms-plugin-tests akrion-algorithms akrion-ndjson akrion-fixture)
    add_test(NAME akrion-algorithms-plugin-tests COMMAND akrion-algorithms-plugin-tests "$<TARGET_FILE_DIR:akrion-algorithms>" "$<TARGET_FILE_DIR:akrion-ndjson>" "$<TARGET_FILE_DIR:akrion-fixture>")
    set_tests_properties(akrion-algorithms-plugin-tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software" ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")

    add_executable(akrion-serial-plugin-tests tests/serial_plugin_tests.cpp)
    set_target_properties(akrion-serial-plugin-tests PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
    target_link_libraries(akrion-serial-plugin-tests PRIVATE akrion-host akrion-appearance Qt6::Qml Qt6::Quick Qt6::QuickControls2)
    qt_add_resources(akrion-serial-plugin-tests serial_ui PREFIX "/qt/qml" BASE qml FILES ${ui_qml})
    add_dependencies(akrion-serial-plugin-tests akrion-serial akrion-ndjson akrion-fixture)
    add_test(NAME akrion-serial-plugin-tests COMMAND akrion-serial-plugin-tests "$<TARGET_FILE_DIR:akrion-serial>" "$<TARGET_FILE_DIR:akrion-ndjson>" "$<TARGET_FILE_DIR:akrion-fixture>")
    set_tests_properties(akrion-serial-plugin-tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software" ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")

    add_executable(akrion-ndjson-plugin-tests tests/ndjson_plugin_tests.cpp)
    set_target_properties(akrion-ndjson-plugin-tests PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
    target_link_libraries(akrion-ndjson-plugin-tests PRIVATE akrion-host)
    add_dependencies(akrion-ndjson-plugin-tests akrion-ndjson akrion-fixture)
    add_test(NAME akrion-ndjson-plugin-tests COMMAND akrion-ndjson-plugin-tests "$<TARGET_FILE_DIR:akrion-ndjson>" "$<TARGET_FILE_DIR:akrion-fixture>")
    set_tests_properties(akrion-ndjson-plugin-tests PROPERTIES ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")

    add_executable(akrion-ui-module-tests tests/ui_module_tests.cpp)
    set_target_properties(akrion-ui-module-tests PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
    target_link_libraries(akrion-ui-module-tests PRIVATE akrion-appearance Qt6::Qml Qt6::Quick Qt6::QuickControls2)
    qt_add_resources(akrion-ui-module-tests module_ui PREFIX "/qt/qml" BASE qml FILES ${ui_qml})
    add_test(NAME akrion-ui-module-tests COMMAND akrion-ui-module-tests)
    set_tests_properties(akrion-ui-module-tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software" ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")

    add_executable(akrion-update-tests tests/update_tests.cpp)
    target_link_libraries(akrion-update-tests PRIVATE akrion-host)
    add_test(NAME akrion-update-tests COMMAND akrion-update-tests)
    set_tests_properties(akrion-update-tests PROPERTIES ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
    add_executable(akrion-host-tests tests/host_tests.cpp)
    set_target_properties(akrion-host-tests PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
    target_link_libraries(akrion-host-tests PRIVATE akrion-host)
    add_dependencies(akrion-host-tests akrion-fixture)
    add_test(NAME akrion-host-tests COMMAND akrion-host-tests "$<TARGET_FILE_DIR:akrion-fixture>")
    set_tests_properties(akrion-host-tests PROPERTIES
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")

    qt_add_executable(akrion-workbench-tests tests/workbench_tests.cpp)
    target_link_libraries(akrion-workbench-tests PRIVATE akrion-host akrion-appearance akrion-window-frame Qt6::Qml Qt6::Quick Qt6::QuickControls2)
    qt_add_resources(akrion-workbench-tests test_shell PREFIX "/qml" FILES qml/Shell.qml)
    qt_add_resources(akrion-workbench-tests test_ui PREFIX "/qt/qml" BASE qml FILES ${ui_qml})
    add_test(NAME akrion-workbench-tests COMMAND akrion-workbench-tests)
    set_tests_properties(akrion-workbench-tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software" ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
    add_executable(akrion-appearance-tests tests/appearance_tests.cpp)
    target_link_libraries(akrion-appearance-tests PRIVATE akrion-appearance)
    add_test(NAME akrion-appearance-tests COMMAND akrion-appearance-tests)
    set_tests_properties(akrion-appearance-tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
    add_executable(akrion-gui-runtime-tests tests/gui_runtime_tests.cpp)
    target_link_libraries(akrion-gui-runtime-tests PRIVATE akrion-host Qt6::Gui)
    add_test(NAME akrion-gui-runtime-tests COMMAND akrion-gui-runtime-tests)
    set_tests_properties(akrion-gui-runtime-tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
    add_executable(akrion-runtime-tests tests/runtime_tests.cpp)
    target_link_libraries(akrion-runtime-tests PRIVATE akrion-host)
    add_test(NAME akrion-runtime-tests COMMAND akrion-runtime-tests)
    set_tests_properties(akrion-runtime-tests PROPERTIES ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
    add_executable(akrion-stream-benchmark tests/stream_benchmark.cpp src/gui/waveformcontroller.cpp src/gui/waveformbuffer.cpp ${wave_moc})
    # Only the controller moc is needed; the view moc needs its implementation.
    target_sources(akrion-stream-benchmark PRIVATE src/gui/waveformview.cpp)
    target_link_libraries(akrion-stream-benchmark PRIVATE akrion-host akrion-core akrion-appearance akrion-window-frame Qt6::Gui Qt6::Quick Qt6::Qml Qt6::QuickControls2)
    qt_add_resources(akrion-stream-benchmark bench_shell PREFIX "/qml" FILES qml/Shell.qml)
    qt_add_resources(akrion-stream-benchmark bench_ui PREFIX "/qt/qml" BASE qml FILES ${ui_qml})
    if(WIN32)
        target_link_libraries(akrion-stream-benchmark PRIVATE psapi)
    endif()
    qt_wrap_cpp(fixture_moc tests/fixtures/plugin.h OPTIONS "-I${CMAKE_CURRENT_SOURCE_DIR}/include")
    add_library(akrion-fixture MODULE tests/fixtures/plugin.cpp ${fixture_moc})
    target_link_libraries(akrion-fixture PRIVATE akrion-sdk)
    set_target_properties(akrion-fixture PROPERTIES PREFIX "" LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/fixtures/test.fixture" RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/fixtures/test.fixture")
    file(GENERATE OUTPUT "${CMAKE_BINARY_DIR}/fixtures/test.fixture/plugin.json" CONTENT "{\"id\":\"test.fixture\",\"name\":\"Test fixture\",\"version\":\"1.0.0\",\"api\":2,\"platform\":\"${AKRION_PLATFORM}\",\"build\":\"${AKRION_BUILD_ID}\",\"entry\":\"$<TARGET_FILE_NAME:akrion-fixture>\",\"requires\":[]}")
    find_package(Python3 COMPONENTS Interpreter)
    if(Python3_Interpreter_FOUND)
        add_test(NAME akrion-plugin-integration COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tests/plugin_integration.py" "${CMAKE_BINARY_DIR}")
        set_tests_properties(akrion-plugin-integration PROPERTIES ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
    endif()
    add_executable(akrion-package-tests tests/runpackage_tests.cpp)
    set_target_properties(akrion-package-tests PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
    target_link_libraries(akrion-package-tests PRIVATE akrion-core Qt6::Core)
    add_test(NAME akrion-package-tests COMMAND akrion-package-tests)
    set_tests_properties(akrion-package-tests PROPERTIES
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>"
    )

    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/core_tests.cpp")
        add_executable(akrion-core-tests tests/core_tests.cpp)
        set_target_properties(akrion-core-tests PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
        target_link_libraries(akrion-core-tests PRIVATE akrion-core Qt6::Core Qt6::SerialPort)
        add_test(NAME akrion-core-tests COMMAND akrion-core-tests)
        set_tests_properties(akrion-core-tests PROPERTIES
            ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>"
        )
    endif()

    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/component_tests.cpp")
        add_executable(akrion-component-tests tests/component_tests.cpp)
        set_target_properties(akrion-component-tests PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
        target_link_libraries(akrion-component-tests PRIVATE akrion-core Qt6::Core)
        add_test(NAME akrion-component-tests COMMAND akrion-component-tests)
        set_tests_properties(akrion-component-tests PROPERTIES
            ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>"
        )
    endif()

    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/component_c_abi_tests.c")
        add_executable(akrion-component-c-abi-tests tests/component_c_abi_tests.c)
        set_target_properties(akrion-component-c-abi-tests PROPERTIES
            AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
        target_include_directories(akrion-component-c-abi-tests PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/include")
        add_test(NAME akrion-component-c-abi-tests COMMAND akrion-component-c-abi-tests)
    endif()

    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/waveform_tests.cpp")
        add_executable(akrion-waveform-tests
            tests/waveform_tests.cpp
            src/gui/waveformbuffer.cpp
            src/gui/waveformbuffer.h
            src/gui/waveformcontroller.cpp
            src/gui/waveformcontroller.h
        )
        if(QT_AGENT_SAFE_BUILD)
            qt_wrap_cpp(_akrion_waveform_test_moc src/gui/waveformcontroller.h)
            target_sources(akrion-waveform-tests PRIVATE ${_akrion_waveform_test_moc})
            set_target_properties(akrion-waveform-tests PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
        else()
            set_target_properties(akrion-waveform-tests PROPERTIES AUTOMOC ON AUTOUIC OFF AUTORCC OFF)
        endif()
        target_include_directories(akrion-waveform-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
        target_link_libraries(akrion-waveform-tests PRIVATE Qt6::Core Qt6::Gui)
        add_test(NAME akrion-waveform-tests COMMAND akrion-waveform-tests)
        set_tests_properties(akrion-waveform-tests PROPERTIES
            ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>"
        )
    endif()
endif()


include(GNUInstallDirs)
install(TARGETS akrion akrion-gui BUNDLE DESTINATION . RUNTIME DESTINATION bin)
install(DIRECTORY include/ DESTINATION include)
