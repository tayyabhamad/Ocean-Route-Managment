#pragma once
#include "linklist.h"
#include "Uthil.h"
#include <SFML/Graphics.hpp>
#include <cmath>
#include <limits> 

using namespace sf;

// ==========================================
// 1. OPTIMIZED PRIORITY QUEUE (Reuses Memory)
// ==========================================

template <typename T, typename U>
struct SimplePair {
    T first;
    U second;
    bool operator>(const SimplePair& other) const { return first > other.first; }
    bool operator<(const SimplePair& other) const { return first < other.first; }
    bool operator==(const SimplePair& other) const { return first == other.first && second == other.second; }
};

template <typename T>
void manual_swap(T& a, T& b) {
    T temp = a; a = b; b = temp;
}

template <typename T>
class MinPriorityQueue {
    Vector<T> heap;
public:
    void clear() { heap.clear(); }

    void push(T val) {
        heap.push_back(val);
        int i = heap.size() - 1;
        while (i > 0) {
            int p = (i - 1) / 2;
            if (heap[p] > heap[i]) {
                manual_swap(heap[p], heap[i]);
                i = p;
            }
            else break;
        }
    }

    void pop() {
        if (heap.size() == 0) return;
        heap[0] = heap.back();
        heap.pop_back();
        int i = 0;
        int size = heap.size();
        while (i * 2 + 1 < size) {
            int left = i * 2 + 1;
            int right = i * 2 + 2;
            int smallest = left;
            if (right < size && heap[left] > heap[right]) smallest = right;
            if (heap[i] > heap[smallest]) {
                manual_swap(heap[i], heap[smallest]);
                i = smallest;
            }
            else break;
        }
    }

    T top() {
        if (heap.size() > 0) return heap[0];
        return T();
    }
    bool empty() { return heap.size() == 0; }
};

// ==========================================
// 2. OPTIMIZED NODE
// ==========================================

struct NODE {
    Vector2i pos;
    Vector2i parent;
    float g;
    float f;
    bool visited;
    bool inOpen;
    int searchToken;

    NODE() : pos(0, 0), parent(-1, -1), g(0), f(0), visited(false), inOpen(false), searchToken(0) {}
};

// ==========================================
// 3. VISUALIZATION HELPERS
// ==========================================
struct DebugState {
    bool initialized;
    VertexArray blueLines;
    VertexArray redLines;
    Vector<SimplePair<int, int>> blueEdges;
    Vector<SimplePair<int, int>> redEdges;
    DebugState() : initialized(false), blueLines(sf::Points), redLines(sf::Triangles) {}
};
static DebugState gDebug;

bool TryAddEdge(Vector<SimplePair<int, int>>& list, int a, int b) {
    SimplePair<int, int> edge; edge.first = a; edge.second = b;
    for (int i = 0; i < list.size(); i++) if (list[i] == edge) return false;
    list.push_back(edge); return true;
}

// Helper to draw thick lines (used for the Red Path)
void AddThickSegment(VertexArray& va, const Vector2f& p1, const Vector2f& p2, float thickness, const Color& color) {
    Vector2f dir = p2 - p1;
    float len = std::sqrt(dir.x * dir.x + dir.y * dir.y);
    if (len > 500.0f || len <= 0.0001f) return;
    Vector2f n(-dir.y / len, dir.x / len); n *= (thickness * 0.5f);
    va.append(Vertex(p1 + n, color)); va.append(Vertex(p2 + n, color));
    va.append(Vertex(p2 - n, color)); va.append(Vertex(p1 + n, color));
    va.append(Vertex(p2 - n, color)); va.append(Vertex(p1 - n, color));
}

// ==========================================
// 4. MAIN PATHFINDING
// ==========================================

static Vector<NODE> nodeCache;
static Vector<Vector2f> centerCache;
static int globalSearchToken = 0;
static int cachedWidth = -1;
static int cachedHeight = -1;

inline float fast_distance(const Vector2i& a, const Vector2i& b, int width) {
    float dx = std::abs((float)a.x - b.x);
    if (dx > width / 2.0f) dx = width - dx;
    float dy = std::abs((float)a.y - b.y);
    return std::sqrt((float)((double)dx * dx + (double)dy * dy));
}

Vector<Vector2i>* FindPath(Grid<char>& grid, Vector2i start, Vector2i end, RenderWindow& window, bool debug = true, Sprite* map = nullptr, RectangleShape* bg = nullptr, Text* infoLabel = nullptr, VertexArray* masterPaths = nullptr)
{
    // --- A. Setup Visuals ---
    if (debug) {
        if (!gDebug.initialized) gDebug.initialized = true;
        gDebug.blueLines.clear(); gDebug.redLines.clear();
        gDebug.blueEdges.clear(); gDebug.redEdges.clear();
    }

    // [RENDER FUNCTION] Strictly enforces Red over Blue
    auto renderDebug = [&]() {
        if (!debug) return;
        Event evt; while (window.pollEvent(evt)) { if (evt.type == Event::Closed) window.close(); }

        window.clear();
        if (bg) window.draw(*bg);
        if (map) window.draw(*map);

        // 0. Draw Persistent Paths (Background)
        if (masterPaths && masterPaths->getVertexCount() > 0) window.draw(*masterPaths);

        // 1. Draw Blue Lines (Frontier) - Neon Cyan Glow
        if (gDebug.blueLines.getVertexCount() > 0) {
            RenderStates states; states.blendMode = BlendAdd;
            window.draw(gDebug.blueLines, states);
        }

        // 2. Draw Red Lines (Final Path) - Neon Red Glow
        if (gDebug.redLines.getVertexCount() > 0) {
            RenderStates states; states.blendMode = BlendAdd;
            window.draw(gDebug.redLines, states);
        }

        if (infoLabel) window.draw(*infoLabel);

        window.display();
        };

    // --- B. Validation ---
    if (!grid.IsValid(start.x, start.y) || !grid.IsValid(end.x, end.y)) return new Vector<Vector2i>();
    int endType = grid.GetValue(end.x, end.y);
    if (endType == 1 || endType == 3) return new Vector<Vector2i>();

    // --- C. Lazy Cache Initialization ---
    int width = grid.GetWidth();
    int height = grid.GetHeight();
    auto indexOf = [width](int x, int y) { return (int)((long long)y * (long long)width + (long long)x); };

    if (width != cachedWidth || height != cachedHeight) {
        cachedWidth = width; cachedHeight = height;
        nodeCache.clear(); centerCache.clear();
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                centerCache.push_back(grid.CellToCenter(Vector2i(x, y)));
                NODE n; n.pos = Vector2i(x, y); n.searchToken = 0;
                nodeCache.push_back(n);
            }
        }
        globalSearchToken = 0;
    }

    globalSearchToken++;
    float INF = std::numeric_limits<float>::infinity();

    int startIdx = indexOf(start.x, start.y);
    int endIdx = indexOf(end.x, end.y);

    NODE& startNode = nodeCache[startIdx];
    startNode.searchToken = globalSearchToken;
    startNode.g = 0.0f; startNode.f = 0.0f;
    startNode.parent = Vector2i(-1, -1);
    startNode.visited = false; startNode.inOpen = true;

    static MinPriorityQueue<SimplePair<float, int>> openSet;
    openSet.clear();
    openSet.push({ 0.0f, startIdx });

    bool found = false;

    // Visual Settings
    const int BLUE_DRAW_BATCH = 60000;
    const int DEBUG_SCALE = 2;
    int blueSinceLastDraw = 0;
    int drawCycle = 0; // Tracks loop iterations for throttling

    // --- D. A* Loop ---
    while (!openSet.empty())
    {
        int currentIdx = openSet.top().second;
        openSet.pop();

        NODE& current = nodeCache[currentIdx];
        if (current.visited) continue;
        current.visited = true;

        if (currentIdx == endIdx) { found = true; break; }

        for (int dy = -1; dy <= 1; ++dy) {
            for (int dx = -1; dx <= 1; ++dx) {
                if (dx == 0 && dy == 0) continue;
                int nx = current.pos.x + dx; int ny = current.pos.y + dy;
                if (nx < 0) nx = width - 1; else if (nx >= width) nx = 0;
                if (ny < 0 || ny >= height) continue;

                int type = grid.GetValue(nx, ny);
                if (type == 1 || type == 3) continue;

                int nIdx = indexOf(nx, ny);
                NODE& neighbor = nodeCache[nIdx];

                if (neighbor.searchToken != globalSearchToken) {
                    neighbor.searchToken = globalSearchToken;
                    neighbor.g = INF; neighbor.f = INF;
                    neighbor.visited = false; neighbor.inOpen = false;
                    neighbor.parent = Vector2i(-1, -1);
                }

                if (neighbor.visited) continue;

                float penalty = (type == 2) ? 5000.0f : 0.0f;
                float newG = current.g + fast_distance(current.pos, neighbor.pos, width) + penalty;

                if (newG < neighbor.g) {
                    neighbor.parent = current.pos;
                    neighbor.g = newG;
                    neighbor.f = newG + fast_distance(neighbor.pos, end, width);

                    if (!neighbor.inOpen) {
                        openSet.push({ neighbor.f, nIdx });
                        neighbor.inOpen = true;
                    }

                    // --- E. Visualization Logic (Throttled) ---
                    if (debug) {
                        int currentFill = gDebug.blueEdges.size();
                        // Aggressive Throttling: Draw much less as grid fills
                        int skipFactor = 1 + (currentFill / 20); 

                        drawCycle++;
                        if (drawCycle % skipFactor == 0) {
                            int cX = (current.pos.x / DEBUG_SCALE) * DEBUG_SCALE;
                            int cY = (current.pos.y / DEBUG_SCALE) * DEBUG_SCALE;
                            int nX = (neighbor.pos.x / DEBUG_SCALE) * DEBUG_SCALE;
                            int nY = (neighbor.pos.y / DEBUG_SCALE) * DEBUG_SCALE;

                            if (std::abs(cX - nX) < 100 && (cX != nX || cY != nY)) {
                                int snapC = indexOf(cX, cY); int snapN = indexOf(nX, nY);
                                int a = snapC; int b = snapN; if (a > b) manual_swap(a, b);

                                if (TryAddEdge(gDebug.blueEdges, a, b)) {
                                    // Frontier Effect: Bright dots at the search front
                                    gDebug.blueLines.append(Vertex(centerCache[snapN], Color::Cyan));
                                    blueSinceLastDraw++;
                                    
                                    // Periodic clear creates a "Radar Pulse" effect and stays fast
                                    if (blueSinceLastDraw >= 500) {
                                         if (gDebug.blueLines.getVertexCount() > 1000) gDebug.blueLines.clear();
                                    }

                                    if (blueSinceLastDraw >= BLUE_DRAW_BATCH) {
                                        renderDebug(); blueSinceLastDraw = 0;
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    // --- F. Path Reconstruction & Red Line Animation ---
    Vector<Vector2i>* path = new Vector<Vector2i>();
    if (found) {
        Vector2i trace = end;
        Vector<Vector2i> tempStack;
        while (trace.x != -1 && trace.y != -1) {
            tempStack.push_back(trace);
            if (trace == start) break;
            int idx = indexOf(trace.x, trace.y);
            if (nodeCache[idx].searchToken != globalSearchToken) break;
            trace = nodeCache[idx].parent;
        }
        for (int i = tempStack.size() - 1; i >= 0; i--) path->push_back(tempStack[i]);

        // --- G. Final Path Animation (Red Lines) ---
        if (debug && tempStack.size() > 1) {
            const int RED_DRAW_BATCH = 6;
            int redCount = 0;
            for (int i = 1; i < tempStack.size(); ++i) {
                int idxA = indexOf(tempStack[i - 1].x, tempStack[i - 1].y);
                int idxB = indexOf(tempStack[i].x, tempStack[i].y);
                int ea = idxA; int eb = idxB; if (ea > eb) manual_swap(ea, eb);

                gDebug.redEdges.push_back({ ea, eb });

                // Red lines are thick and OPAQUE, covering the blue lines below
                AddThickSegment(gDebug.redLines, centerCache[idxA], centerCache[idxB], 4.0f, Color::Red);

                redCount++;
                if (redCount >= RED_DRAW_BATCH) { renderDebug(); redCount = 0; }
            }
            renderDebug(); // Final draw call

            // --- [NEW] CLEANING ANIMATION ---
            // Briefly show the final path, then fade it out quickly
            for (int alpha = 255; alpha >= 0; alpha -= 120) { // Near-instant fade
                for (size_t v = 0; v < gDebug.redLines.getVertexCount(); ++v) {
                    gDebug.redLines[v].color.a = (Uint8)alpha;
                }
                renderDebug();
            }
        }
    }
    return path;
}