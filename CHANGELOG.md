# Changelog

All notable changes to **Algorythm CLI** are documented in this file.

## [v1.4.0] - Algorythm CLI Release

### Added
- **FTXUI Interactive Terminal Interface**: Redesigned the application as a mouse-clickable, keyboard-navigable terminal application.
- **Unified Learning Studios**:
  - Sorting Studio with proportional bar scaling, comparison highlights, swap tracking, and reversible playback.
  - Searching Studio with Linear & Binary Search and automated sorted-input preparation.
  - Data Structures Studio with interactive Singly Linked List, Stack, Queue, and Binary Search Tree operations.
  - Graph Algorithms Studio with BFS, DFS, and Dijkstra's Shortest Path on editable weighted graphs.
  - Algorithm Comparison Studio with side-by-side synchronized dual-engine sorting benchmarks.
  - Settings Studio for playback speed and motion preferences.
- **Cyberpunk Dark Theme**: High-contrast, custom color palette designed for terminal environments.
- **Reversible Execution Engine**: Step-by-step playback with next, previous, play/pause, seek, and restart.

### Changed
- Migrated core algorithm logic, data structures, and controllers from Qt data types to standard C++17 library containers.
- Replaced Qt Test and QML test runners with a standard C++ automated test suite integrated into CTest.

### Removed
- Removed Qt Quick, QML, and desktop window dependencies.
- Removed legacy QML component files and profiler scripts.

### Known Limitations
- Graph visualization displays nodes and edge lists in a structured text layout rather than an arbitrary 2D canvas.
- BST visualization is optimized for tree depths up to 4 levels for optimal terminal fitting.
