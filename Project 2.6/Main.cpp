#include "uthil.h"

// Global pointer to GameUI
GameUI* globalGuiPtr = nullptr;

// --- GLOBAL: Track which port we want to VIEW ---
string g_SelectedPortView = "";

// Callback: Port Selection from Map (Left Click)
void OnPortSelected(string portName) {
    // 1. Update the View variable immediately
    g_SelectedPortView = portName;

    // 2. Update GUI Input
    if (globalGuiPtr != nullptr) {
        globalGuiPtr->setInputDestination(portName);
    }
}

// Callback: Ship Selection from Map (Right Click)
void OnShipSelected(Voyage& v) {
    if (globalGuiPtr != nullptr) {
        // Show Sequence in Right Panel
        globalGuiPtr->setRouteDetails(v.ticket.pathNodes);

        // Show Basic Info
        globalGuiPtr->setTripInfo(v.ticket.primaryCompany + " [" + v.boatID + "]", 0, 0);

        // Log detailed status to Terminal
        globalGuiPtr->updateLog(">> TRACKING: Ship " + v.boatID);
        globalGuiPtr->updateLog(">> STATUS: " + v.currentStatus);

        if (v.currentLegIndex < v.itinerary.size()) {
            globalGuiPtr->updateLog(">> NEXT STOP: " + v.itinerary[v.currentLegIndex].to);
        }
    }
}

// Helper for UI Logic
bool isVectorDifferent(Vector<string>& a, Vector<string>& b) {
    if (a.size() != b.size()) return true;
    for (int i = 0; i < a.size(); i++) {
        if (a[i] != b[i]) return true;
    }
    return false;
}

class Game {
public:
    float height = 1600;
    float width = 900;
    RenderWindow window;
    sf::Clock clock;
    Camera cam;
    Texture mapTexture;
    Sprite map;
    RectangleShape bg;
    Grid<char> grid;

    GameClock time;
    RouteList route;
    GameUI gui;
    PortManagerGUI portMgr;

    bool show;
    bool isEditing;
    RouteData lastFrameData;
    bool isFirstFrame;

    // --- LOGIC STATES ---
    bool pendingBooking;
    bool dataShown;

    Game() : cam(400.0f, 300.0f), grid(1600.0f / 5.0f, 900.0f / 5.0f, 5.0f, { 0.f, 0.f }) {
        isFirstFrame = true;
        pendingBooking = false;
        dataShown = false;
    }

    void Start() {
        window.create(VideoMode(height, width), "Trading Hub");
        window.setFramerateLimit(60);
        globalGuiPtr = &gui;

        // MAP SETUP
        map = setupSprite(mapTexture, "Assets/Map.jpg", { height / 2, width / 2 }, { height, width }, 0.f);
        bg.setSize({ height, width }); bg.setFillColor(Color(2, 12, 22));

        gui.initialize(height, width, route.getPortNames(), route.getCompanyName());
        route.InitializeAllRoutes(grid, window, map, bg);

        portMgr.initialize(&OnPortSelected, &OnShipSelected, route);

        window.setView(window.getDefaultView());
        gui.resetRightPanel();
        isEditing = false; show = false;
    }

    void HandleInput() {
        Event event;
        while (window.pollEvent(event)) {
            if (event.type == Event::Closed) window.close();

            cam.HandleEvent(event);
            grid.HandleInput(event);
            gui.handleEvent(event, window);

            View oldView = window.getView();
            window.setView(cam.GetView());
            portMgr.handleEvent(event, window);
            window.setView(oldView);

            RouteData submit = gui.isConfirmTrigger(event, window);
            RouteData showRoute = gui.isShowTrigger(event, window);

            // --- A. SHOW ROUTE (Manual Search) ---
            if (showRoute.clicked) {
                gui.updateLog(">> SYSTEM: Initiating Search...");

                window.setView(cam.GetView());
                route.FindPathDijkstra(showRoute);
                window.setView(window.getDefaultView());

                // When searching, update view to Origin automatically
                g_SelectedPortView = showRoute.origin;

                gui.resetRightPanel();
                dataShown = false;
                pendingBooking = false;
            }

            // --- B. CONFIRM (Smart Booking) ---
            if (submit.clicked) {
                if (route.searchAnimationDone && route.currentResult.success) {
                    portMgr.RegisterBooking(route.currentResult.pathSequence.front(),
                        route.currentResult.pathSequence.back(),
                        route.currentResult.pathSequence,
                        time,
                        gui.getFormData().date,
                        route);
                    gui.updateLog(">> BOOKING: Voyage Registered!");
                }
                else if (route.appState != RouteList::IDLE && route.appState != RouteList::DONE) {
                    gui.updateLog(">> HOLD: Please wait for calculation...");
                    pendingBooking = true;
                }
                else {
                    gui.updateLog(">> AUTO: Calculating route for booking...");
                    window.setView(cam.GetView());
                    route.FindPathDijkstra(submit);
                    window.setView(window.getDefaultView());

                    // Update view to Origin
                    g_SelectedPortView = submit.origin;

                    gui.resetRightPanel();
                    dataShown = false;
                    pendingBooking = true;
                }
            }

            if (event.type == Event::KeyPressed) {
                if (event.key.code == Keyboard::Tab) isEditing = !isEditing;
                if (event.key.code == Keyboard::M) show = !show;
            }
        }
    }

    void UpdateLogic(float deltaTime) {
        cam.Update(window, height, width);
        time.Update(deltaTime);

        View oldView = window.getView();
        window.setView(cam.GetView());
        portMgr.update(window);
        window.setView(oldView);

        // Update Ship Movement
        portMgr.UpdatePortLogics(time, deltaTime);

        // ==========================================
        // [NEW] UPDATE REVENUE & COVERAGE STATS
        // ==========================================
        gui.setTotalRevenue(portMgr.GetTotalRevenue());
        gui.setOceanCoverage(portMgr.GetOceanCoverage());
        gui.setTotalShips(portMgr.GetTotalShips());
        // Input Changes
        RouteData currentData = gui.getFormData();

        // --- VISUALIZER LOGIC ---
        // 1. Prioritize the Clicked Port (g_SelectedPortView)
        // 2. Fallback to the Typed Origin if no click happened yet
        string portToShow = g_SelectedPortView;
        if (portToShow.empty()) portToShow = currentData.origin;

        // 3. Fetch and Update
        Vector<QueueVisualItem> visualItems = portMgr.GetQueueData(portToShow);
        gui.updateQueueVisuals(visualItems, portToShow);
        // ------------------------------

        Vector<string> liveLogs = route.UpdateAnimation(deltaTime * gui.getCurrentSpeed());
        for (size_t i = 0; i < liveLogs.size(); i++) {
            gui.updateLog(liveLogs[i]);
        }

        // [NEW] Hover Details for Ships and Routes
        sf::Vector2f mouseWorld = window.mapPixelToCoords(sf::Mouse::getPosition(window), cam.GetView());
        Voyage* hoveredShip = portMgr.getHoveredShip(mouseWorld, window);
        RouteEdge* hoveredRoute = route.getHoveredEdge(mouseWorld);

        if (hoveredShip) {
            gui.setHoverDetail("SHIP: " + hoveredShip->boatID + " | STATUS: " + hoveredShip->currentStatus);
        }
        else if (hoveredRoute) {
            std::stringstream ss; ss << std::fixed << std::setprecision(0) << hoveredRoute->cost;
            gui.setHoverDetail("ROUTE: " + hoveredRoute->originName + " -> " + hoveredRoute->destName + " | COST: $" + ss.str());
        }
        else {
            gui.setHoverDetail("");
        }

        if ((route.appState == RouteList::FINAL_REVEAL || route.appState == RouteList::DONE) && !dataShown) {
            SearchResultData res = route.GetSearchResult();
            if (res.success) {
                gui.setRouteDetails(res.pathSequence);
                gui.setTripInfo(res.primaryCompany, res.totalCost, res.totalMinutes);
                gui.updateLog(">> DATA: Route Details Updated.");
                dataShown = true;
            }
            else if (route.appState == RouteList::DONE) {
                gui.updateLog(">> ERROR: No Path Found.");
                dataShown = true;
            }
        }

        if (pendingBooking && route.searchAnimationDone) {
            pendingBooking = false;
            SearchResultData res = route.GetSearchResult();
            if (res.success) {
                portMgr.RegisterBooking(res.pathSequence.front(),
                    res.pathSequence.back(),
                    res.pathSequence,
                    time,
                    currentData.date,
                    route);
                gui.updateLog(">> AUTO-BOOKING: Success!");
            }
            else {
                gui.updateLog(">> BOOKING FAILED: Destination Unreachable.");
            }
        }

        if (isEditing) {
            View current = window.getView(); // Save current (UI) view
            window.setView(cam.GetView());   // Switch to World/Map Camera

            grid.Update(window);             // Now mouse calc is correct!

            window.setView(current);         // Restore UI view
        }
        bool filtersChanged = false;

        if (isFirstFrame) filtersChanged = true;
        else if (currentData.origin != lastFrameData.origin) {
            g_SelectedPortView = currentData.origin;
            if (dataShown) { gui.resetRightPanel(); dataShown = false; route.appState = RouteList::IDLE; }
            lastFrameData = currentData;
        }
        else if (currentData.destination != lastFrameData.destination) {
            if (dataShown) { gui.resetRightPanel(); dataShown = false; route.appState = RouteList::IDLE; }
            lastFrameData = currentData;
        }
        else if (currentData.avoidWeather != lastFrameData.avoidWeather) filtersChanged = true;
        else if (isVectorDifferent(currentData.avoidPorts, lastFrameData.avoidPorts)) filtersChanged = true;
        else if (isVectorDifferent(currentData.selectedCompanies, lastFrameData.selectedCompanies)) filtersChanged = true;

        if (filtersChanged || (!route.searchAnimationDone && route.appState != RouteList::IDLE)) {
            route.setRoute(grid, window, currentData);
            lastFrameData = currentData;
            isFirstFrame = false;
        }

    }

    void UpdateGUI(float dt) {
        sf::View gameView = window.getView();
        window.setView(window.getDefaultView());
        if (!show) gui.update(window, time.GetTimeString(), dt);
        window.setView(gameView);
    }

    void Render() {
        window.clear();
        window.setView(cam.GetView());
        window.draw(bg);
        window.draw(map);

        if (!isEditing) route.DrawRoutes(window);
        if (isEditing) grid.Draw(window, cam.GetView());

        portMgr.draw(window);

        window.setView(window.getDefaultView());
        if (!show) gui.draw(window);

        window.display();
    }

    void Run() {
        Start();
        while (window.isOpen()) {
            sf::Time dt = clock.restart();
            float deltaTime = dt.asSeconds() * gui.getCurrentSpeed();
            HandleInput();
            UpdateLogic(deltaTime);
            UpdateGUI(deltaTime);
            Render();
        }
    }
};

int main() {
    srand(static_cast<unsigned>(time(NULL)));
    Game game;
    game.Run();
    return 0;
}