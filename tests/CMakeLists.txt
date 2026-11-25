# SPDX-FileCopyrightText: 2026 Pascal Klose
# SPDX-License-Identifier: LGPL-3.0-or-later

find_package(Qt6 REQUIRED COMPONENTS Test)

foreach(test parsertest namestest remotetelemetrytest evotest broadcastingtest)
    add_executable(${test} ${test}.cpp)
    set_target_properties(${test} PROPERTIES AUTOMOC ON)
    target_link_libraries(${test} PRIVATE istar-acdata Qt6::Test)
    add_test(NAME ${test} COMMAND ${test})
endforeach()
