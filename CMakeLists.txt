cmake_minimum_required(VERSION 3.16)

project(TypeGame VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

set(TYPEGAME_WPS_THIRDPARTY_ROOT "" CACHE PATH
	"Optional root of the WPS-provided third-party installation")
option(TYPEGAME_REQUIRE_WPS_QT5
	"Require the resolved Qt5 package to live under TYPEGAME_WPS_THIRDPARTY_ROOT." OFF)

if(TYPEGAME_WPS_THIRDPARTY_ROOT)
	set(TYPEGAME_WPS_QT5_PREFIX "${TYPEGAME_WPS_THIRDPARTY_ROOT}/vcpkg/installed/x64-windows")
	set(TYPEGAME_WPS_QT5_DIR "${TYPEGAME_WPS_QT5_PREFIX}/share/cmake/Qt5")
	if(EXISTS "${TYPEGAME_WPS_QT5_DIR}/Qt5Config.cmake")
		list(PREPEND CMAKE_PREFIX_PATH "${TYPEGAME_WPS_QT5_PREFIX}")
		set(Qt5_DIR "${TYPEGAME_WPS_QT5_DIR}" CACHE PATH "WPS Qt5 CMake package directory" FORCE)
	elseif(TYPEGAME_REQUIRE_WPS_QT5)
		message(FATAL_ERROR
			"WPS Qt5 was not found at ${TYPEGAME_WPS_QT5_DIR}. "
			"Check TYPEGAME_WPS_THIRDPARTY_ROOT or provide Qt5_DIR directly.")
	endif()
endif()

if(NOT Qt5_DIR AND DEFINED ENV{Qt5_DIR})
	set(Qt5_DIR "$ENV{Qt5_DIR}" CACHE PATH "Qt5 CMake package directory")
endif()

if(DEFINED ENV{QTDIR})
	file(TO_CMAKE_PATH "$ENV{QTDIR}" TYPEGAME_ENV_QTDIR)
	if(EXISTS "${TYPEGAME_ENV_QTDIR}/lib/cmake/Qt5/Qt5Config.cmake")
		list(PREPEND CMAKE_PREFIX_PATH "${TYPEGAME_ENV_QTDIR}")
	elseif(EXISTS "${TYPEGAME_ENV_QTDIR}/share/cmake/Qt5/Qt5Config.cmake")
		list(PREPEND CMAKE_PREFIX_PATH "${TYPEGAME_ENV_QTDIR}")
	endif()
endif()

find_package(Qt5 5 CONFIG REQUIRED COMPONENTS Widgets Multimedia Network Test LinguistTools)

if(DEFINED CMAKE_SIZEOF_VOID_P AND NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
	message(FATAL_ERROR
		"The detected Qt5 package is not compatible with this build. Configure this project for x64, "
		"for example with the Visual Studio generator option -A x64.")
endif()

if(TYPEGAME_REQUIRE_WPS_QT5)
	if(NOT TYPEGAME_WPS_THIRDPARTY_ROOT)
		message(FATAL_ERROR
			"TYPEGAME_REQUIRE_WPS_QT5 is ON, but TYPEGAME_WPS_THIRDPARTY_ROOT is empty.")
	endif()
	file(TO_CMAKE_PATH "${Qt5_DIR}" TYPEGAME_FOUND_QT5_DIR)
	file(TO_CMAKE_PATH "${TYPEGAME_WPS_THIRDPARTY_ROOT}" TYPEGAME_EXPECTED_QT_ROOT)
	string(FIND "${TYPEGAME_FOUND_QT5_DIR}" "${TYPEGAME_EXPECTED_QT_ROOT}" TYPEGAME_QT_ROOT_INDEX)
	if(NOT TYPEGAME_QT_ROOT_INDEX EQUAL 0)
		message(FATAL_ERROR
			"Qt5 was found outside the WPS third-party root: ${Qt5_DIR}. "
			"Use the WPS Qt5 package or set TYPEGAME_REQUIRE_WPS_QT5=OFF explicitly.")
	endif()
endif()

set(TYPEGAME_SOURCES
	src/main.cc
	src/apple/apple_controller.h
	src/apple/apple_controller.cc
	src/apple/apple_model.h
	src/apple/apple_model.cc
	src/apple/apple_test_runner.h
	src/apple/apple_test_runner.cc
	src/apple/apple_view.h
	src/apple/apple_view.cc
	src/app/application.h
	src/app/application.cc
	src/app/main_window.h
	src/app/main_window.cc
	src/common/audio/audio_service.h
	src/common/audio/audio_service.cc
	src/common/config/json_config.h
	src/common/config/json_config.cc
	src/common/core/game_lifecycle.h
	src/common/core/game_lifecycle.cc
	src/common/core/letter_deck.h
	src/common/core/letter_deck.cc
	src/common/core/random_source.h
	src/common/core/random_source.cc
	src/common/core/spawn_lane_deck.h
	src/common/core/spawn_lane_deck.cc
	src/common/core/weighted_deck.h
	src/common/logging/logger.h
	src/common/logging/logger.cc
	src/common/resources/resource_service.h
	src/common/resources/resource_service.cc
	src/common/resources/translation_service.h
	src/common/resources/translation_service.cc
	src/common/test/command_line_options.h
	src/common/test/command_line_options.cc
	src/common/test/json_test_io.h
	src/common/test/json_test_io.cc
	src/common/test/test_console.h
	src/common/test/test_console.cc
	src/common/ui/scene_geometry.h
	src/common/ui/scene_geometry.cc
	src/common/ui/settings_dialog_helpers.h
	src/common/ui/settings_dialog_helpers.cc
	src/common/ui/state_strip_button.h
	src/common/ui/state_strip_button.cc
	src/common/ui/sprite_slider.h
	src/common/ui/sprite_slider.cc
	src/space/space_controller.h
	src/space/space_controller.cc
	src/space/space_high_score.h
	src/space/space_high_score.cc
	src/space/space_model.h
	src/space/space_model.cc
	src/space/space_test_runner.h
	src/space/space_test_runner.cc
	src/space/space_view.h
	src/space/space_view.cc
	src/space/word_provider.h
	src/space/word_provider.cc
)

set(TYPEGAME_TRANSLATION_SOURCES
	translations/typegame_zh_CN.ts
)

qt5_add_resources(TYPEGAME_RESOURCE_SOURCES
	resources/typegame.qrc
)

qt5_add_translation(TYPEGAME_TRANSLATION_QM
	${TYPEGAME_TRANSLATION_SOURCES}
)

add_executable(typegame
	${TYPEGAME_SOURCES}
	${TYPEGAME_RESOURCE_SOURCES}
	${TYPEGAME_TRANSLATION_QM}
)

target_include_directories(typegame
	PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(typegame
	PRIVATE
		Qt5::Multimedia
		Qt5::Network
		Qt5::Widgets
)

set_target_properties(typegame PROPERTIES
	OUTPUT_NAME typegame
)

if(MSVC)
	target_compile_options(typegame PRIVATE /W4 /permissive- /utf-8)
endif()

add_custom_command(TARGET typegame POST_BUILD
	COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:typegame>/translations"
	COMMAND ${CMAKE_COMMAND} -E copy_if_different
		${TYPEGAME_TRANSLATION_QM}
		"$<TARGET_FILE_DIR:typegame>/translations"
	VERBATIM
)

enable_testing()

add_executable(common_core_test
	tests/unit/common_core_test.cc
	src/common/config/json_config.h
	src/common/config/json_config.cc
	src/common/core/game_lifecycle.h
	src/common/core/game_lifecycle.cc
	src/common/core/spawn_lane_deck.h
	src/common/core/spawn_lane_deck.cc
	src/common/core/weighted_deck.h
	src/common/logging/logger.h
	src/common/logging/logger.cc
	src/common/resources/resource_service.h
	src/common/resources/resource_service.cc
	src/common/test/command_line_options.h
	src/common/test/command_line_options.cc
	${TYPEGAME_RESOURCE_SOURCES}
)

target_include_directories(common_core_test
	PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(common_core_test
	PRIVATE
		Qt5::Gui
		Qt5::Test
)

if(MSVC)
	target_compile_options(common_core_test PRIVATE /W4 /permissive- /utf-8)
endif()

if(WIN32)
	add_custom_command(TARGET common_core_test POST_BUILD
		COMMAND ${CMAKE_COMMAND} -E copy_if_different
			$<TARGET_FILE:Qt5::Core>
			$<TARGET_FILE:Qt5::Gui>
			$<TARGET_FILE:Qt5::Test>
			"$<TARGET_FILE_DIR:common_core_test>"
		VERBATIM
	)
endif()

add_test(NAME common_core_test COMMAND common_core_test)
set_tests_properties(common_core_test PROPERTIES LABELS "non_ui;unit")

add_executable(apple_model_test
	tests/unit/apple_model_test.cc
	src/apple/apple_model.h
	src/apple/apple_model.cc
	src/apple/apple_test_runner.h
	src/apple/apple_test_runner.cc
	src/common/config/json_config.h
	src/common/config/json_config.cc
	src/common/core/game_lifecycle.h
	src/common/core/game_lifecycle.cc
	src/common/core/letter_deck.h
	src/common/core/letter_deck.cc
	src/common/test/json_test_io.h
	src/common/test/json_test_io.cc
)

add_dependencies(apple_model_test typegame)

target_include_directories(apple_model_test
	PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(apple_model_test
	PRIVATE
		Qt5::Test
)

if(MSVC)
	target_compile_options(apple_model_test PRIVATE /W4 /permissive- /utf-8)
endif()

if(WIN32)
	add_custom_command(TARGET apple_model_test POST_BUILD
		COMMAND ${CMAKE_COMMAND} -E copy_if_different
			$<TARGET_FILE:Qt5::Core>
			$<TARGET_FILE:Qt5::Gui>
			$<TARGET_FILE:Qt5::Multimedia>
			$<TARGET_FILE:Qt5::Network>
			$<TARGET_FILE:Qt5::Test>
			$<TARGET_FILE:Qt5::Widgets>
			"$<TARGET_FILE_DIR:apple_model_test>"
		VERBATIM
	)
endif()

add_test(NAME apple_model_test COMMAND apple_model_test)
set_tests_properties(apple_model_test PROPERTIES LABELS "non_ui;unit")

add_executable(apple_view_test
	tests/unit/apple_view_test.cc
	src/apple/apple_controller.h
	src/apple/apple_controller.cc
	src/apple/apple_model.h
	src/apple/apple_model.cc
	src/apple/apple_view.h
	src/apple/apple_view.cc
	src/common/audio/audio_service.h
	src/common/audio/audio_service.cc
	src/common/core/game_lifecycle.h
	src/common/core/game_lifecycle.cc
	src/common/core/letter_deck.h
	src/common/core/letter_deck.cc
	src/common/core/random_source.h
	src/common/core/random_source.cc
	src/common/core/spawn_lane_deck.h
	src/common/core/spawn_lane_deck.cc
	src/common/resources/resource_service.h
	src/common/resources/resource_service.cc
	src/common/ui/scene_geometry.h
	src/common/ui/scene_geometry.cc
	src/common/ui/settings_dialog_helpers.h
	src/common/ui/settings_dialog_helpers.cc
	src/common/ui/state_strip_button.h
	src/common/ui/state_strip_button.cc
	src/common/ui/sprite_slider.h
	src/common/ui/sprite_slider.cc
	${TYPEGAME_RESOURCE_SOURCES}
)

target_include_directories(apple_view_test
	PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(apple_view_test
	PRIVATE
		Qt5::Multimedia
		Qt5::Test
		Qt5::Widgets
)

if(MSVC)
	target_compile_options(apple_view_test PRIVATE /W4 /permissive- /utf-8)
endif()

if(WIN32)
	add_custom_command(TARGET apple_view_test POST_BUILD
		COMMAND ${CMAKE_COMMAND} -E copy_if_different
			$<TARGET_FILE:Qt5::Core>
			$<TARGET_FILE:Qt5::Gui>
			$<TARGET_FILE:Qt5::Multimedia>
			$<TARGET_FILE:Qt5::Network>
			$<TARGET_FILE:Qt5::Test>
			$<TARGET_FILE:Qt5::Widgets>
			"$<TARGET_FILE_DIR:apple_view_test>"
		VERBATIM
	)
endif()

add_test(NAME apple_view_test COMMAND apple_view_test)
set_tests_properties(apple_view_test PROPERTIES LABELS "ui;unit")

add_executable(space_model_test
	tests/unit/space_model_test.cc
	src/common/core/letter_deck.h
	src/common/core/letter_deck.cc
	src/common/config/json_config.h
	src/common/config/json_config.cc
	src/common/core/game_lifecycle.h
	src/common/core/game_lifecycle.cc
	src/common/test/json_test_io.h
	src/common/test/json_test_io.cc
	src/space/space_high_score.h
	src/space/space_high_score.cc
	src/space/space_model.h
	src/space/space_model.cc
	src/space/space_test_runner.h
	src/space/space_test_runner.cc
	src/space/word_provider.h
	src/space/word_provider.cc
	${TYPEGAME_RESOURCE_SOURCES}
)

add_dependencies(space_model_test typegame)

target_include_directories(space_model_test
	PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(space_model_test
	PRIVATE
		Qt5::Network
		Qt5::Test
)

if(MSVC)
	target_compile_options(space_model_test PRIVATE /W4 /permissive- /utf-8)
endif()

if(WIN32)
	add_custom_command(TARGET space_model_test POST_BUILD
		COMMAND ${CMAKE_COMMAND} -E copy_if_different
			$<TARGET_FILE:Qt5::Core>
			$<TARGET_FILE:Qt5::Gui>
			$<TARGET_FILE:Qt5::Multimedia>
			$<TARGET_FILE:Qt5::Network>
			$<TARGET_FILE:Qt5::Test>
			$<TARGET_FILE:Qt5::Widgets>
			"$<TARGET_FILE_DIR:space_model_test>"
		VERBATIM
	)
endif()

add_test(NAME space_model_test COMMAND space_model_test)
set_tests_properties(space_model_test PROPERTIES LABELS "non_ui;unit")

add_executable(space_view_test
	tests/unit/space_view_test.cc
	src/common/audio/audio_service.h
	src/common/audio/audio_service.cc
	src/common/resources/resource_service.h
	src/common/resources/resource_service.cc
	src/common/ui/state_strip_button.h
	src/common/ui/state_strip_button.cc
	src/common/ui/sprite_slider.h
	src/common/ui/sprite_slider.cc
	src/common/core/letter_deck.h
	src/common/core/letter_deck.cc
	src/common/core/random_source.h
	src/common/core/random_source.cc
	src/common/core/spawn_lane_deck.h
	src/common/core/spawn_lane_deck.cc
	src/common/core/weighted_deck.h
	src/common/core/game_lifecycle.h
	src/common/core/game_lifecycle.cc
	src/common/ui/scene_geometry.h
	src/common/ui/scene_geometry.cc
	src/common/ui/settings_dialog_helpers.h
	src/common/ui/settings_dialog_helpers.cc
	src/space/space_controller.h
	src/space/space_controller.cc
	src/space/space_high_score.h
	src/space/space_high_score.cc
	src/space/space_model.h
	src/space/space_model.cc
	src/space/space_view.h
	src/space/space_view.cc
	src/space/word_provider.h
	src/space/word_provider.cc
	${TYPEGAME_RESOURCE_SOURCES}
)

target_include_directories(space_view_test
	PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(space_view_test
	PRIVATE
		Qt5::Multimedia
		Qt5::Test
		Qt5::Network
		Qt5::Widgets
)

if(MSVC)
	target_compile_options(space_view_test PRIVATE /W4 /permissive- /utf-8)
endif()

if(WIN32)
	add_custom_command(TARGET space_view_test POST_BUILD
		COMMAND ${CMAKE_COMMAND} -E copy_if_different
			$<TARGET_FILE:Qt5::Core>
			$<TARGET_FILE:Qt5::Gui>
			$<TARGET_FILE:Qt5::Multimedia>
			$<TARGET_FILE:Qt5::Network>
			$<TARGET_FILE:Qt5::Test>
			$<TARGET_FILE:Qt5::Widgets>
			"$<TARGET_FILE_DIR:space_view_test>"
		VERBATIM
	)
endif()

add_test(NAME space_view_test COMMAND space_view_test)
set_tests_properties(space_view_test PROPERTIES LABELS "ui;unit")

add_executable(app_compat_test
	tests/unit/app_compat_test.cc
	src/app/main_window.h
	src/app/main_window.cc
	src/apple/apple_controller.h
	src/apple/apple_controller.cc
	src/apple/apple_model.h
	src/apple/apple_model.cc
	src/apple/apple_view.h
	src/apple/apple_view.cc
	src/common/audio/audio_service.h
	src/common/audio/audio_service.cc
	src/common/core/game_lifecycle.h
	src/common/core/game_lifecycle.cc
	src/common/core/letter_deck.h
	src/common/core/letter_deck.cc
	src/common/core/random_source.h
	src/common/core/random_source.cc
	src/common/core/spawn_lane_deck.h
	src/common/core/spawn_lane_deck.cc
	src/common/core/weighted_deck.h
	src/common/resources/resource_service.h
	src/common/resources/resource_service.cc
	src/common/ui/scene_geometry.h
	src/common/ui/scene_geometry.cc
	src/common/ui/settings_dialog_helpers.h
	src/common/ui/settings_dialog_helpers.cc
	src/common/ui/state_strip_button.h
	src/common/ui/state_strip_button.cc
	src/common/ui/sprite_slider.h
	src/common/ui/sprite_slider.cc
	src/space/space_controller.h
	src/space/space_controller.cc
	src/space/space_high_score.h
	src/space/space_high_score.cc
	src/space/space_model.h
	src/space/space_model.cc
	src/space/space_view.h
	src/space/space_view.cc
	src/space/word_provider.h
	src/space/word_provider.cc
	${TYPEGAME_RESOURCE_SOURCES}
)

target_include_directories(app_compat_test
	PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(app_compat_test
	PRIVATE
		Qt5::Multimedia
		Qt5::Network
		Qt5::Test
		Qt5::Widgets
)

if(MSVC)
	target_compile_options(app_compat_test PRIVATE /W4 /permissive- /utf-8)
endif()

if(WIN32)
	add_custom_command(TARGET app_compat_test POST_BUILD
		COMMAND ${CMAKE_COMMAND} -E copy_if_different
			$<TARGET_FILE:Qt5::Core>
			$<TARGET_FILE:Qt5::Gui>
			$<TARGET_FILE:Qt5::Multimedia>
			$<TARGET_FILE:Qt5::Network>
			$<TARGET_FILE:Qt5::Test>
			$<TARGET_FILE:Qt5::Widgets>
			"$<TARGET_FILE_DIR:app_compat_test>"
		VERBATIM
	)
endif()

add_test(NAME app_compat_test_scale_100 COMMAND app_compat_test -v2)
set_tests_properties(app_compat_test_scale_100 PROPERTIES
	LABELS "ui;compatibility;performance"
	ENVIRONMENT "QT_SCALE_FACTOR=1;QT_AUTO_SCREEN_SCALE_FACTOR=0;QT_ENABLE_HIGHDPI_SCALING=1")

add_test(NAME app_compat_test_scale_125 COMMAND app_compat_test -v2)
set_tests_properties(app_compat_test_scale_125 PROPERTIES
	LABELS "ui;compatibility;performance"
	ENVIRONMENT "QT_SCALE_FACTOR=1.25;QT_AUTO_SCREEN_SCALE_FACTOR=0;QT_ENABLE_HIGHDPI_SCALING=1")

add_test(NAME app_compat_test_scale_150 COMMAND app_compat_test -v2)
set_tests_properties(app_compat_test_scale_150 PROPERTIES
	LABELS "ui;compatibility;performance"
	ENVIRONMENT "QT_SCALE_FACTOR=1.5;QT_AUTO_SCREEN_SCALE_FACTOR=0;QT_ENABLE_HIGHDPI_SCALING=1")

add_test(NAME app_compat_test_scale_175 COMMAND app_compat_test -v2)
set_tests_properties(app_compat_test_scale_175 PROPERTIES
	LABELS "ui;compatibility;performance"
	ENVIRONMENT "QT_SCALE_FACTOR=1.75;QT_AUTO_SCREEN_SCALE_FACTOR=0;QT_ENABLE_HIGHDPI_SCALING=1")

add_test(NAME app_compat_test_scale_200 COMMAND app_compat_test -v2)
set_tests_properties(app_compat_test_scale_200 PROPERTIES
	LABELS "ui;compatibility;performance"
	ENVIRONMENT "QT_SCALE_FACTOR=2;QT_AUTO_SCREEN_SCALE_FACTOR=0;QT_ENABLE_HIGHDPI_SCALING=1")

