# Performance and Memory Analysis Report

## 1. Executive Summary

This report details the findings of a static analysis of the C++ project, which identified the root causes of excessive memory consumption (~900MB) and slow startup performance.

The investigation concludes that the primary issues are not caused by the size of `grid_data.txt`, but rather by a design pattern where the application pre-calculates and stores a massive amount of rendering data for every possible route at startup. This leads to a cascade of performance and memory problems.

-   **High Memory Usage:** Caused by storing a large `sf::VertexArray` for every single route defined in `Routes.txt`.
-   **Slow Startup Time:** Caused by running a computationally expensive A* pathfinding algorithm for all routes sequentially when the application starts.

This report provides a detailed breakdown of the problematic functions and offers concrete solutions to refactor the code for an on-demand, memory-efficient approach.

## 2. Root Cause Analysis

### 2.1. High Memory Consumption (~900MB)

The core of the memory issue lies in the `RouteEdge` struct within `Project 2.6/Routes.h`.

```cpp
// In Project 2.6/Routes.h
struct RouteEdge {
    string Port_of_Origin;
    string Destination_Port;
    float distance;
    string Transport_Type;
    vector<pair<int, int>> calculatedPath; // This is small and acceptable
    sf::VertexArray drawVertices;         // <<< MEMORY BOTTLENECK
};
```

The `drawVertices` member is a vertex array used to render the route on the map. In the `RouteList::setRoute` function, after the A* algorithm finds a path, the code generates a thick, visually appealing line by creating a series of quadrilaterals. This process generates a large number of vertices for each route.

When `route.setRoute(grid, window)` is called in `Main.cpp`, this is done for **every route** loaded from `Routes.txt`. The cumulative size of these vertex arrays for thousands of routes results in the ~900MB of RAM being allocated.

### 2.2. Slow Startup Performance

The slow startup is a direct consequence of the same `setRoute` function.

```cpp
// In Project 2.6/Routes.h
void setRoute(Grid<int, 20, 29>& grid, sf::RenderWindow& window) {
    RouteNode* temp = head;
    while (temp != nullptr) {
        // ... (pathfinding logic)
        temp->route.calculatedPath = FindPath(start, end, grid); // <<< PERFORMANCE BOTTLENECK
        // ... (vertex generation)
        temp = temp->next;
    }
}
```

The `FindPath` function, located in `Project 2.6/PathFinding.h`, implements the A* search algorithm. This is a computationally intensive task, especially on a grid of the given size. The `setRoute` function iterates through every route and calls `FindPath` for each one. This loop, executing thousands of times at startup, is the reason the application takes a long time to become interactive.

## 3. Ranking of Problematic Functions

1.  **`RouteList::setRoute`** (`Project 2.6/Routes.h`)
    -   **Impact:** **CRITICAL** (High Memory, High Time Complexity)
    -   **Reason:** This function orchestrates the entire problem. It iterates through all routes, triggers the expensive pathfinding for each one, and stores the memory-intensive vertex data.

2.  **`FindPath`** (`Project 2.6/PathFinding.h`)
    -   **Impact:** **HIGH** (High Time Complexity)
    -   **Reason:** The A* algorithm is inherently complex. Executing it thousands of times in a tight loop at startup is the primary cause of the slow load time.

3.  **`RouteList::addRoute` & `get_Port_Coordinates`** (`Project 2.6/Routes.h`)
    -   **Impact:** LOW (Inefficient Lookups)
    -   **Reason:** These functions use linear searches (a `while` loop over a linked list and a long `if-else` chain). While not the main bottleneck, they are inefficient. For a large number of ports, these lookups will become noticeably slow.

## 4. Recommended Solutions

The key to solving both the memory and performance issues is to shift from a "pre-calculate everything" model to an **"on-demand" model**. Only calculate paths and generate vertices when they are actually needed.

### 4.1. Step 1: Eliminate Vertex Pre-Calculation (Memory Fix)

Modify the `RouteEdge` struct to remove the `drawVertices` member. The path itself (`calculatedPath`) is small and can be cached.

**In `Project 2.6/Routes.h`:**

```cpp
// OLD
struct RouteEdge {
    // ...
    vector<pair<int, int>> calculatedPath;
    sf::VertexArray drawVertices; // Remove this line
};

// NEW
struct RouteEdge {
    // ...
    vector<pair<int, int>> calculatedPath;
};
```

### 4.2. Step 2: Implement On-Demand Pathfinding (Performance Fix)

Change the logic to only calculate a path when a user selects or needs to view a specific route, not all at once.

**In `Project 2.6/Main.cpp`:**

-   **Remove** the call to `route.setRoute(grid, window)` from your `Start()` or initialization function. This is the most important change to fix the startup delay.

**In `Project 2.6/Routes.h`:**

-   Create a new function, let's call it `calculateAndCachePathIfNeeded`, that checks if a route's `calculatedPath` is empty. If it is, it runs `FindPath` and stores the result.

```cpp
// Add a new function to RouteList in Routes.h
void calculateAndCachePathIfNeeded(RouteEdge& route, Grid<int, 20, 29>& grid) {
    if (route.calculatedPath.empty()) {
        pair<int, int> start = get_Port_Coordinates(route.Port_of_Origin);
        pair<int, int> end = get_Port_Coordinates(route.Destination_Port);
        route.calculatedPath = FindPath(start, end, grid);
    }
}
```

### 4.3. Step 3: Implement On-the-Fly Rendering (Memory Fix)

In your main application loop, when you need to draw a route, first ensure its path is calculated, and then generate the vertices for rendering in a temporary `sf::VertexArray`. Do not store them.

**In `Main.cpp` (inside the main loop):**

```cpp
// Example of what the drawing logic might look like
// This would be inside your main while(window.isOpen()) loop

// 1. Get the currently selected or visible route (e.g., from GUI interaction)
RouteEdge* selectedRoute = route.findRoute("PortA", "PortB"); // You'll need a way to find routes

if (selectedRoute) {
    // 2. Ensure its path is calculated and cached
    route.calculateAndCachePathIfNeeded(*selectedRoute, grid);

    // 3. Generate vertices just for this frame
    if (!selectedRoute->calculatedPath.empty()) {
        sf::VertexArray tempVertices;
        // Your existing vertex generation logic from setRoute goes here,
        // but it operates on 'selectedRoute->calculatedPath' and fills 'tempVertices'.
        
        // 4. Draw the temporary vertices
        window.draw(tempVertices);
    }
}
```

### 4.4. Step 4: Optimize Data Structures (Efficiency Fix)

For a significant long-term performance gain in lookups, replace the linked list for routes and the `if-else` chain for port coordinates with hash maps (`std::unordered_map`).

**Suggestion for `Routes.h`:**

```cpp
#include <unordered_map>
#include <string>

// Instead of a linked list...
// Use a map where the key is a combination of origin and destination.
std::unordered_map<std::string, RouteEdge> routes; 

// You can create a unique key like this:
std::string key = originPort + "-" + destPort;
```

**Suggestion for `get_Port_Coordinates`:**

```cpp
#include <unordered_map>
#include <string>

// Create a map at startup to store port coordinates
std::unordered_map<std::string, std::pair<int, int>> portCoordinates;

void initializePortCoordinates() {
    portCoordinates["New York"] = {1, 2};
    portCoordinates["London"] = {3, 4};
    // ... load all of them here once
}

// The function becomes a fast, clean lookup
std::pair<int, int> get_Port_Coordinates(const std::string& port) {
    return portCoordinates.at(port); // or use .find() for safety
}
```

## 5. Conclusion

By implementing these changes, you will transform the application's architecture from a slow, memory-intensive batch process to a fast, efficient on-demand system.

-   **Memory usage** will drop dramatically from ~900MB to a few megabytes, as you will no longer be storing rendering data.
-   **Startup time** will become nearly instantaneous because the expensive pathfinding calculations are deferred until they are needed.
-   The application will be more **scalable and responsive** as you add more routes and ports.
