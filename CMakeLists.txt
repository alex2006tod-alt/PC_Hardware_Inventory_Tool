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
    src/model/item.cpp
    src/model/item.h
    src/repository/repository.h
    src/repository/csvrepository.cpp
    src/repository/csvrepository.h
    src/repository/jsonrepository.cpp
    src/repository/jsonrepository.h
    src/controller/command.cpp
    src/controller/command.h
    src/controller/controller.cpp
    src/controller/controller.h
    src/controller/filterstrategy.cpp
    src/controller/filterstrategy.h
)
target_link_libraries(InventoryCore PUBLIC Qt6::Core)
target_include_directories(InventoryCore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

# -------------------------------
# Main GUI application
# -------------------------------
add_executable(InventoryApp
    src/main.cpp
    src/ui/mainwindow.cpp
    src/ui/mainwindow.h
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

add_executable(tests tests/tests.cpp)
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
