# PC Hardware Inventory Manager

A cross-platform **C++17** and **Qt 6 Widgets** desktop application for managing PC hardware stock. Built with **CMake**, verified by an automated **`Qt6::Test`** unit test suite, and continuously tested on Linux (with AddressSanitizer) and Windows via **GitHub Actions CI**.

## Features

- **Swappable CSV & JSON Persistence:** Switch seamlessly between JSON and RFC-4180 CSV storage via CLI flags (`--storage csv|json`, `--file <path>`) or the **File** menu (Open, New, and Export).
- **Full Undo / Redo History:** Reversible Add, Update, and Remove operations accessible from the toolbar or via `Ctrl+Z` / `Ctrl+Y`.
- **Composable Multi-Criteria Filtering:** Combine category, minimum quantity, and maximum price filters with an **`AND` / `OR`** toggle, a dynamic type dropdown populated from live stock, and one-click **Clear Filter**.
- **Polished Desktop UX:** Numeric-safe sortable inventory table, click-to-autofill edit form, Fusion dark theme, and an automatic first-launch sample dataset (`data/sample_inventory.json`) preloaded with realistic PC components.
- **Automated Unit Testing:** Dedicated `Qt6::Test` suite covering domain models, CSV/JSON persistence round-trips, Undo/Redo stack transitions, and composite filter queries.

## Screenshot / Demo

<!-- TODO: Replace with an application screenshot or short GIF demo -->
> *Screenshot / demo coming soon — place captured media in `docs/` and embed it here.*
<!-- ![PC Hardware Inventory Manager](docs/screenshot.png) -->

## Architecture & Design Patterns

The core business logic lives in the `InventoryCore` static library (zero `Qt6::Widgets` dependency), shared cleanly between the `InventoryApp` GUI executable and the `tests` binary.

- **Repository Pattern (`Repository` → `CSVRepository`, `JSONRepository`):** Abstracts persistence behind a common interface so storage backends can be swapped or exported at runtime.
- **Command Pattern (`Command` → `AddCommand`, `RemoveCommand`, `UpdateCommand`):** Encapsulates every state mutation into reversible command objects managed on `Controller`'s undo/redo stacks.
- **Strategy & Composite Patterns (`FilterStrategy` → `FilterByType`, `FilterByMinQuantity`, `FilterByMaxPrice`, `FilterAND`, `FilterOR`):** Enables modular, runtime-composable filtering pipelines.

```mermaid
classDiagram
    class Item {
        -QString name
        -QString type
        -int quantity
        -double price
    }

    class Repository {
        <<interface>>
        +addItem(Item)
        +removeItem(QString)
        +updateItem(Item)
        +getAllItems() vector~Item~
    }
    class CSVRepository
    class JSONRepository

    Repository <|.. CSVRepository
    Repository <|.. JSONRepository
    Repository ..> Item : stores

    class Command {
        <<interface>>
        +execute()
        +undo()
    }
    class AddCommand
    class RemoveCommand
    class UpdateCommand

    Command <|.. AddCommand
    Command <|.. RemoveCommand
    Command <|.. UpdateCommand
    Command --> Repository : mutates

    class FilterStrategy {
        <<interface>>
        +filter(vector~Item~) vector~Item~
    }
    class FilterByType
    class FilterByMinQuantity
    class FilterByMaxPrice
    class FilterAND
    class FilterOR

    FilterStrategy <|.. FilterByType
    FilterStrategy <|.. FilterByMinQuantity
    FilterStrategy <|.. FilterByMaxPrice
    FilterStrategy <|.. FilterAND
    FilterStrategy <|.. FilterOR
    FilterAND o-- FilterStrategy : composes
    FilterOR o-- FilterStrategy : composes

    class Controller {
        +addItem(Item) bool
        +removeItem(QString) bool
        +updateItem(Item) bool
        +undo() bool
        +redo() bool
        +filterItems(FilterStrategy) vector~Item~
    }

    class MainWindow

    MainWindow --> Controller : delegates
    Controller --> Repository : persists via
    Controller *-- Command : undo/redo stacks
    Controller ..> FilterStrategy : applies
```

## Project Structure

```text
├── .github/workflows/ci.yml   # Linux (ASan) & Windows CI
├── CMakeLists.txt             # InventoryCore, InventoryApp & Qt6::Test targets
├── data/
│   └── sample_inventory.json  # First-launch sample hardware dataset
├── src/
│   ├── main.cpp               # CLI parsing, theme setup & sample seeding
│   ├── model/                 # Item domain entity
│   ├── repository/            # Repository interface, CSV & JSON backends
│   ├── controller/            # Controller, Undo/Redo Commands & Filter strategies
│   └── ui/                    # MainWindow Qt 6 Widgets GUI
└── tests/
    └── tests.cpp              # Automated Qt6::Test unit test suite
```

## Build, Run & Test

### Prerequisites

- **CMake** 3.16+
- **C++17** compiler (MSVC 2022, GCC, Clang, or MinGW)
- **Qt 6** with `Core`, `Widgets`, and `Test` components

### Build

```bash
cmake -B build -DCMAKE_PREFIX_PATH="<PATH_TO_QT6>"
cmake --build build --config Release
```

The build automatically copies `data/sample_inventory.json` next to `InventoryApp` so first-launch sample data is always available.

### Run

```bash
# Default: JSON storage (auto-seeds from data/sample_inventory.json on first launch)
./build/InventoryApp

# Select storage backend explicitly
./build/InventoryApp --storage json
./build/InventoryApp --storage csv

# Target a custom inventory file
./build/InventoryApp --storage csv --file my_stock.csv
./build/InventoryApp --storage json --file data/sample_inventory.json
```

> On Windows multi-config generators (e.g., Visual Studio), the executable is located at `build\Release\InventoryApp.exe`.

### Run Unit Tests

```bash
# Single-config generators (Ninja, Make)
ctest --test-dir build --output-on-failure

# Multi-config generators (Visual Studio)
ctest --test-dir build -C Release --output-on-failure
```
