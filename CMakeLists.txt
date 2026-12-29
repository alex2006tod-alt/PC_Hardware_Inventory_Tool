cmake_minimum_required(VERSION 3.16)
project(PC_Hardware_Inventory_Tool LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Find required Qt6 packages
find_package(Qt6 REQUIRED COMPONENTS Core Widgets Test)

# -------------------------------
# Source files for the main app
# -------------------------------
set(APP_SOURCES
    main.cpp
    mainwindow.cpp
    controller.cpp
    command.cpp
    item.cpp
    csvrepository.cpp
    jsonrepository.cpp
    filterstrategy.cpp
)

set(APP_HEADERS
    mainwindow.h
    controller.h
    command.h
    item.h
    repository.h
    csvrepository.h
    jsonrepository.h
    filterstrategy.h
)

# -------------------------------
# Build the main application
# -------------------------------
add_executable(InventoryApp ${APP_SOURCES} ${APP_HEADERS})
target_link_libraries(InventoryApp Qt6::Core Qt6::Widgets)

# -------------------------------
# Unit tests
# -------------------------------
enable_testing()

add_executable(tests
    tests.cpp
    item.cpp
    csvrepository.cpp
    jsonrepository.cpp
    controller.cpp
    command.cpp
    filterstrategy.cpp
)
target_link_libraries(tests Qt6::Core Qt6::Test)

add_test(NAME AllTests COMMAND tests)
