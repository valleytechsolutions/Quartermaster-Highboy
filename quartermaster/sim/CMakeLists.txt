# Copyright (c) 2025 HIGH CODE LLC
#
# TentacleOS is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation, either version 3 of the License, or
# (at your option) any later version.
#
# TentacleOS is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with TentacleOS. If not, see <https://www.gnu.org/licenses/>.

cmake_minimum_required(VERSION 3.20)
project(quartermaster_highboy_sim C CXX)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 14)
get_filename_component(QM_ROOT "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
set(QM_CORE "${QM_ROOT}/components/Core")
set(QM_UI "${QM_ROOT}/components/Applications/qm_ui")
set(QM_STORAGE "${QM_ROOT}/components/Service/qm_storage")
set(QM_GPS "${QM_ROOT}/../firmware_p4/components/Service/wardrive")
if(NOT QM_LVGL_DIR)
  message(FATAL_ERROR "Set QM_LVGL_DIR to LVGL 9.4.0")
endif()
if(WIN32 AND NOT QM_SDL_DIR)
  message(FATAL_ERROR "Set QM_SDL_DIR to the matching SDL2 MinGW development directory")
endif()
set(LV_CONF_PATH "${CMAKE_CURRENT_LIST_DIR}/lv_conf.h" CACHE STRING "" FORCE)
set(CONFIG_LV_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_BUILD_DEMOS OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_USE_THORVG_INTERNAL OFF CACHE BOOL "" FORCE)
add_subdirectory("${QM_LVGL_DIR}" lvgl)
add_library(qm_core STATIC "${QM_CORE}/qm_radio_core/qm_tones.c" "${QM_CORE}/qm_radio_core/qm_radio_core.c" "${QM_CORE}/qm_core/qm_core.c" "${QM_CORE}/qm_core/qm_wire.c" "${QM_GPS}/wardrive_gps.c"
  "${QM_CORE}/qm_classifier/qm_classifier.cpp"
  "${QM_CORE}/qm_classifier/ported/drive.cpp" "${QM_CORE}/qm_classifier/ported/signatures.cpp"
  "${QM_CORE}/qm_classifier/ported/zero_signatures.cpp" "${QM_CORE}/qm_classifier/ported/zero_wifi.cpp"
  "${QM_STORAGE}/qm_storage.c")
target_include_directories(qm_core PUBLIC "${QM_CORE}/qm_radio_core/include" "${QM_CORE}/qm_core/include" "${QM_GPS}/include" "${QM_STORAGE}/include")
target_include_directories(qm_core PRIVATE "${QM_CORE}/qm_classifier/ported")
target_compile_options(qm_core PRIVATE -Wall -Wextra)
add_library(qm_ui STATIC "${QM_UI}/qm_ui.c" "${QM_UI}/qm_assets.c")
target_include_directories(qm_ui PUBLIC "${QM_UI}/include")
target_link_libraries(qm_ui PUBLIC qm_core lvgl)
add_executable(quartermaster_highboy_sim qm_sim.c)
target_compile_definitions(quartermaster_highboy_sim PRIVATE SDL_MAIN_HANDLED)
if(WIN32)
  target_include_directories(quartermaster_highboy_sim PRIVATE "${QM_SDL_DIR}/include/SDL2")
  target_link_libraries(quartermaster_highboy_sim PRIVATE qm_ui "${QM_SDL_DIR}/lib/libSDL2.dll.a")
  target_link_options(quartermaster_highboy_sim PRIVATE -mwindows)
  add_custom_command(TARGET quartermaster_highboy_sim POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different
    "${QM_SDL_DIR}/bin/SDL2.dll" "$<TARGET_FILE_DIR:quartermaster_highboy_sim>")
else()
  find_package(SDL2 REQUIRED)
  target_link_libraries(quartermaster_highboy_sim PRIVATE qm_ui SDL2::SDL2)
  target_link_libraries(qm_core PUBLIC m)
endif()
add_executable(qm_core_tests "${QM_ROOT}/tests/test_core.cpp")
target_link_libraries(qm_core_tests PRIVATE qm_core)
enable_testing()
add_test(NAME core COMMAND qm_core_tests)

add_executable(qm_alert_reference_tests "${QM_ROOT}/tests/test_alert_reference.cpp")
target_link_libraries(qm_alert_reference_tests PRIVATE qm_core)
add_test(NAME alert_reference COMMAND qm_alert_reference_tests)

add_executable(qm_radio_tests "${QM_ROOT}/tests/test_radios.cpp")
target_link_libraries(qm_radio_tests PRIVATE qm_core)
add_test(NAME radios COMMAND qm_radio_tests)

add_executable(qm_ui_tests "${QM_ROOT}/tests/test_ui.cpp")
target_link_libraries(qm_ui_tests PRIVATE qm_ui)
add_test(NAME ui COMMAND qm_ui_tests)

foreach(test_target qm_core_tests qm_alert_reference_tests qm_radio_tests qm_ui_tests)
  target_compile_options(${test_target} PRIVATE -UNDEBUG)
endforeach()
if(MINGW)
  foreach(target quartermaster_highboy_sim qm_core_tests qm_alert_reference_tests qm_radio_tests qm_ui_tests)
    target_link_options(${target} PRIVATE -static-libgcc -static-libstdc++)
  endforeach()
endif()
