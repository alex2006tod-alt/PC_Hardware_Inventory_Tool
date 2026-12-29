cmake_minimum_required(VERSION 3.16)
project(PC_Hardware_Inventory_Tool LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)

# Find required Qt6 packages
find_package(Qt6 REQUIRED COMPONENTS Core Widgets Test)

# -------------------------------
# Core library shared by app & tests
# -------------------------------
add_library(InventoryCore STATIC
    item.cpp
    item.h
    repository.h
    csvrepository.cpp
    csvrepository.h
    jsonrepository.cpp
    jsonrepository.h
    command.cpp
    command.h
    controller.cpp
    controller.h
    filterstrategy.cpp
    filterstrategy.h
)
target_link_libraries(InventoryCore PUBLIC Qt6::Core)
target_include_directories(InventoryCore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

# -------------------------------
# Main GUI application
# -------------------------------
add_executable(InventoryApp
    main.cpp
    mainwindow.cpp
    mainwindow.h
)
target_link_libraries(InventoryApp PRIVATE InventoryCore Qt6::Widgets)
set_target_properties(InventoryApp PROPERTIES WIN32_EXECUTABLE TRUE)

add_custom_command(TARGET InventoryApp POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory
        "$<TARGET_FILE_DIR:InventoryApp>/data"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/data/sample_inventory.json"
        "$<TARGET_FILE_DIR:InventoryApp>/data/sample_inventory.json"
    COMMENT "Copying sample_inventory.json alongside InventoryApp"
)

# -------------------------------
# Unit tests
# -------------------------------
enable_testing()

add_executable(tests tests.cpp)
target_link_libraries(tests PRIVATE InventoryCore Qt6::Test)

add_test(NAME AllTests COMMAND tests)

# -------------------------------
# Compiler warnings
# -------------------------------
foreach(target IN ITEMS InventoryCore InventoryApp tests)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra)
    endif()
endforeach()
