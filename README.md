# Algorythm CLI

An interactive CLI for learning and exploring algorithms and data structures.

Developed and maintained by **Rayyan**.

**Algorythm CLI** is a terminal-based learning studio that visualizes sorting, searching, data structures, graph algorithms, and dual-algorithm comparisons through interactive step-by-step playback. Built with **C++17** and **FTXUI**, it features a cyberpunk-inspired dark aesthetic, responsive terminal layouts, and full support for both mouse clicks and keyboard navigation.

---

## Key Features

- **Sorting Algorithms Studio**: Step through Bubble Sort, Selection Sort, Insertion Sort, Merge Sort, and Quick Sort with real-time proportional bar charts, operation narration, comparison counters, and swap metrics.
- **Searching Algorithms Studio**: Visualize Linear Search and Binary Search with target tracing, midpoint inspection, and automated sorted-input preparation.
- **Data Structures Studio**: Inspect and manipulate Singly Linked Lists, Stacks, Queues, and Binary Search Trees with real-time insertions, deletions, searches, and traversals (Inorder, Preorder, Postorder, Level-order).
- **Graph Algorithms Studio**: Run Breadth-First Search (BFS), Depth-First Search (DFS), and Dijkstra's Shortest Path on weighted graphs with live node addition, edge editing, and shortest-path computation.
- **Algorithm Comparison Studio**: Side-by-side synchronized dual-engine sorting benchmark on shared input.
- **Interactive Playback**: Step forward, step backward, pause/play, seek, and adjust playback speed dynamically.
- **Progressive Disclosure**: Access pseudocode, active variable snapshots, and execution invariants via contextual `[Details]` drawers without cluttering the screen.
- **Mouse & Keyboard Support**: Click controls directly or navigate seamlessly with arrow keys and shortcuts.

---

## Technology Stack

- **Language**: C++17
- **Terminal UI Framework**: [FTXUI v5.0.0](https://github.com/ArthurSonzogni/FTXUI)
- **Build System**: CMake (3.21+) & Ninja / Make
- **Testing**: CTest with comprehensive automated test coverage
- **Zero GUI Dependencies**: Fully decoupled from Qt, QML, and desktop window managers.

---

## Installation & Build

### Prerequisites
- CMake 3.21 or higher
- C++17 compatible compiler (GCC 9+, Clang 10+, or MSVC 2019+)
- Ninja (recommended) or Make

### Build Steps

```bash
# Clone the repository
git clone https://github.com/oohhhyyaa1/algorithm_simulator.git
cd algorithm_simulator

# Configure the project
cmake -B build -G "Ninja" -DBUILD_TESTING=ON

# Compile the executable
cmake --build build

# Run unit tests
ctest --test-dir build --output-on-failure
```

### Running the Application

```bash
# On Linux / macOS
./build/algorythm

# On Windows
.\build\algorythm.exe
# or double-click run.bat
```

---

## Controls & Shortcuts

| Action | Keyboard | Mouse |
|---|---|---|
| **Navigate Menus & Controls** | `Up` / `Down` / `Tab` / `Shift+Tab` | Hover / Click |
| **Select / Activate** | `Enter` | Click |
| **Play / Pause** | `Space` | Click `[Play/Pause]` |
| **Step Forward / Backward** | `Right` / `Left` | Click `[Next]` / `[Previous]` |
| **Restart Visualization** | `R` / `r` | Click `[Restart]` |
| **Return to Main Menu** | `Esc` | Click `[Menu]` |
| **Exit Application** | `Q` / `q` (from Main Menu) | Click `Exit` |

---

## Project Structure

```text
├── CMakeLists.txt          # CMake build configuration with FetchContent for FTXUI
├── README.md               # Project documentation
├── run.bat                 # Windows quick-launch script
├── src/
│   ├── main.cpp            # TUI screens, event loop, and component routers
│   ├── ui/
│   │   └── theme.h         # Cyberpunk dark color theme and element styles
│   ├── algorithms/
│   │   ├── sortingalgorithms.h/cpp   # Bubble, Selection, Insertion, Merge, Quick Sort
│   │   └── searchalgorithms.cpp      # Linear and Binary Search execution logic
│   ├── datastructures/
│   │   ├── structures.h              # Data structure declarations
│   │   └── structures.cpp            # Data structure implementations
│   ├── controllers/
│   │   ├── structurecontroller.h/cpp # Data structure state & traversal controller
│   │   ├── graphcontroller.h/cpp     # Graph execution, editing & pathfinding
│   │   ├── settingscontroller.h      # Preferences, speed & history declarations
│   │   └── settingscontroller.cpp    # Preferences and activity history behavior
│   └── engine/
│       ├── step.h                    # ExecutionStep snapshot definition
│       └── playbackcontroller.h/cpp  # Reversible step navigation and timing engine
└── tests/
    └── algorithm_tests.cpp # Test suite for sorting, searching, structures, and graphs
```

---

## Testing

The test suite validates algorithm correctness, edge cases (empty arrays, single elements, reverse-sorted inputs), data structure invariants, shortest paths, and playback reversibility.

```bash
ctest --test-dir build --output-on-failure
```

---

## Roadmap

- [x] Complete migration from Qt Quick/QML to pure C++17 and FTXUI.
- [x] Responsive layout with vertical proportional sorting bars.
- [x] Dual-engine sorting comparison.
- [x] Live editable graphs with Dijkstra shortest path.
- [ ] Custom graph layout visualizer with 2D coordinate positioning.
- [ ] Additional algorithms (Radix Sort, Heap Sort, A* Search, AVL Trees).
- [ ] Export execution trace to JSON / Markdown report.

---

## License

This project is licensed under the MIT License. See [LICENSE](LICENSE) for details.
