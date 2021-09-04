add_subdirectory(quick_tests)
add_subdirectory(cpu)

target_sources(Shonen
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/cpu.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/memory.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/GameBoy.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/instruction_actions.cpp
)