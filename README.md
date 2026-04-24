# Ocean Route Management

Welcome to **Ocean Route Management**! This is a comprehensive C++ application built for maritime simulation, route pathfinding, port management, and logistics tracking. The project features an interactive visual GUI and is configured to be fully portable so that anyone can download and run it easily in Visual Studio.

## Prerequisites
- **Visual Studio 2022** (or compatible) with **Desktop development with C++** workload installed.
- **C++17** standard or later.

## Dependencies
This project uses **SFML 2.6.0** and **TGUI 1.11**.
For your convenience, the required headers (`include/`) and library files (`lib/`) for both SFML and TGUI are already bundled within the `Dependencies/` folder of this repository. The Visual Studio project is pre-configured to use relative paths, so you do not need to download or install these libraries separately.

## How to Build and Run
1. Clone or download this repository.
2. Navigate to the root directory and open `Project 2.6.sln` in Visual Studio.
3. Choose your configuration (e.g., `Debug` or `Release`) and platform (`x64`).
4. Build the solution (`Ctrl + Shift + B`).
5. Run the application (`F5` or `Ctrl + F5`).

## Note on DLLs
The required dynamically linked libraries (`.dll` files) for SFML and TGUI are included in the source folder alongside the executable. If you experience missing `.dll` errors when running from outside Visual Studio, ensure the executable is in the same directory as these DLLs.
