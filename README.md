# PC Hardware Inventory Manager

A C++17 and Qt6 desktop application for managing PC hardware stock with swappable CSV/JSON persistence, full Undo/Redo history, composable multi-criteria filtering, and an automated `Qt6::Test` unit test suite.

## Tech Stack

- **Language:** C++17
- **GUI & Testing Framework:** Qt 6 (`Qt6::Core`, `Qt6::Widgets`, `Qt6::Test`)
- **Build System:** CMake 3.16+

## Key Features & Architecture

- **Clean OOP Design Patterns:**
  - **Repository Pattern (`repository.h`, `csvrepository.*`, `jsonrepository.*`):** Abstract `Repository` interface supporting seamless switching between CSV and JSON file-backed storage.
  - **Command Pattern (`command.*`, `controller.*`):** Full Undo (`Ctrl+Z`) and Redo (`Ctrl+Y`) stack supporting add, update, and remove operations.
  - **Strategy & Composite Patterns (`filterstrategy.*`):** Composable filters (`FilterByType`, `FilterByMinQuantity`, `FilterByMaxPrice`) combined dynamically with `FilterAND` and `FilterOR`.
- **Desktop GUI (`mainwindow.*`):** Interactive table view for CRUD operations, real-time filter controls, and keyboard shortcuts.
- **Automated Unit Tests (`tests.cpp`):** Covers domain models, CSV/JSON persistence round-trips, Undo/Redo state transitions, and composite filtering logic.

## How to Build & Run

### Prerequisites
- CMake 3.16+
- C++17 compiler (MinGW, MSVC, GCC, or Clang)
- Qt 6 (with `Core`, `Widgets`, and `Test` components)

### Build with CMake
```bash
cmake -B build -DCMAKE_PREFIX_PATH="<PATH_TO_QT6>"
cmake --build build
```

### Run the Application
```bash
./build/InventoryApp
```

### Run Unit Tests
```bash
ctest --test-dir build --output-on-failure
```
