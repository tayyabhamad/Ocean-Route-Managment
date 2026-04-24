#pragma once
#include "uthil.h"
#include <cmath>

namespace PortConfig {
    const float ICON_BASE_SCALE = 0.03f;
    const float HOVER_OFFSET_Y = 15.0f;
    const float BASE_RESOLUTION_WIDTH = 1920.0f;
    const float MIN_SCALE_LIMIT = 0.04f;
    const float MAX_SCALE_LIMIT = 0.06f;
    const float HITBOX_TIGHTNESS = 0.4f;
    const float GRID_SCALE = 5.0f;
    const float SHIP_SPEED_KNOTS = 100.0f;
    const float SHIP_BASE_SCALE = 0.12f;
    const float SHIP_MIN_SCALE = 0.09f;
    const float SHIP_MAX_SCALE = 0.24f;
}

struct VoyageLeg {
    string from, to, company;
    int depDay, depHour, depMin;
    int arrDay, arrHour, arrMin;
    long long totalDurationMinutes;
    long long startAbsMinutes;
    RouteEdge* linkedEdge;
    float cost; // Added cost to the leg for revenue calculation
};

struct Booking {
    string origin, destination;
    int departureDay, departureHour;
    Vector<string> pathNodes;
    string primaryCompany;
    float totalTicketCost; // Store total cost here
};

struct Voyage {
    string boatID;
    Booking ticket;
    string currentStatus;
    string finalDest;
    Vector<VoyageLeg> itinerary;
    int currentLegIndex;
    float visualProgress;
    Voyage() : boatID(""), currentStatus("INVALID"), currentLegIndex(0), visualProgress(0.f) {}
};

class PortIcon : public Widget {
public:
    Sprite iconSprite;
    Label* hoverLabel;
    Text queueLabel;
    string portName;
    int dailyPortCharge;
    Queue<Voyage> dockingQueue;
    Vector<Voyage> activeBoats;
    bool isHovered;

    PortIcon() : hoverLabel(nullptr), isHovered(false), dailyPortCharge(0) {}
    PortIcon(string name, int cost, Vector2f pos, Texture& tex, Font& font) {
        portName = name; dailyPortCharge = cost; isHovered = false;
        iconSprite.setTexture(tex);
        FloatRect bounds = iconSprite.getLocalBounds();
        iconSprite.setOrigin(bounds.width / 2.f, bounds.height / 2.f);
        iconSprite.setPosition(pos);

        hoverLabel = new Label(font, name + " ($" + to_string(cost) + "/day)", 14);
        hoverLabel->setBackgroundColor(Color(0, 40, 80, 180)); hoverLabel->setTextColor(Color(0, 255, 255));
        hoverLabel->setPadding(5.0f); hoverLabel->setCornerRadius(5.0f); hoverLabel->setShadowEnabled(true); hoverLabel->isVisible = false;

        queueLabel.setFont(font); queueLabel.setCharacterSize(12); queueLabel.setFillColor(Color::Yellow);
        queueLabel.setOutlineColor(Color::Black); queueLabel.setOutlineThickness(1.0f);
        queueLabel.setString(""); queueLabel.setPosition(pos.x + 10, pos.y + 10);
    }
    PortIcon(const PortIcon& other) {
        portName = other.portName; dailyPortCharge = other.dailyPortCharge;
        isHovered = other.isHovered; iconSprite = other.iconSprite; queueLabel = other.queueLabel;
        if (other.hoverLabel) hoverLabel = new Label(*other.hoverLabel); else hoverLabel = nullptr;
        dockingQueue = other.dockingQueue;
        activeBoats = other.activeBoats;
    }
    ~PortIcon() {}

    void updateVisuals(float scaleFactor, bool forceHover) {
        float finalScale = PortConfig::ICON_BASE_SCALE * scaleFactor;
        if (finalScale < PortConfig::MIN_SCALE_LIMIT) finalScale = PortConfig::MIN_SCALE_LIMIT;
        if (finalScale > PortConfig::MAX_SCALE_LIMIT) finalScale = PortConfig::MAX_SCALE_LIMIT;
        iconSprite.setScale(finalScale, finalScale);
        if (hoverLabel) {
            hoverLabel->setScale(scaleFactor, scaleFactor);
            float yOffset = (iconSprite.getGlobalBounds().height / 2.0f) + (PortConfig::HOVER_OFFSET_Y * scaleFactor);
            hoverLabel->setPosition(iconSprite.getPosition().x, iconSprite.getPosition().y - yOffset);
        }
        if (!dockingQueue.is_empty()) {
            queueLabel.setString("[Q: " + to_string(dockingQueue.size()) + "]");
            queueLabel.setScale(scaleFactor, scaleFactor);
            queueLabel.setPosition(iconSprite.getPosition().x + (10 * scaleFactor), iconSprite.getPosition().y - (10 * scaleFactor));
        }
        else { queueLabel.setString(""); }

        isHovered = forceHover;
        if (isHovered) { iconSprite.setColor(Color(200, 255, 255)); if (hoverLabel) hoverLabel->isVisible = true; }
        else { iconSprite.setColor(Color::White); if (hoverLabel) hoverLabel->isVisible = false; }
    }

    float getClickableRadius() { return (iconSprite.getGlobalBounds().width / 2.0f) * PortConfig::HITBOX_TIGHTNESS; }
    Vector2f getPosition() { return iconSprite.getPosition(); }
    void draw(RenderWindow& window) {
        window.draw(iconSprite); window.draw(queueLabel);
        if (isHovered && hoverLabel) window.draw(*hoverLabel);
    }
};

class PortManagerGUI {
private:
    Texture iconTexture;
    Texture shipTexture;
    Font font;
    Vector<PortIcon> ports;

    // Track selected ship
    string selectedBoatID = "";

    // [NEW] Total Accumulated Revenue
    long long totalRevenue = 0;

    void (*onPortClicked)(string);
    void (*onShipSelected)(Voyage&);

public:
    PortManagerGUI() { onPortClicked = nullptr; onShipSelected = nullptr; }

    void initialize(void (*portCallback)(string), void (*shipCallback)(Voyage&), RouteList& routeSystem) {
        if (!iconTexture.loadFromFile("Assets/PortIcon.png")) cout << "Error: Assets/PortIcon.png missing." << endl;
        if (!shipTexture.loadFromFile("Assets/ship.png")) cout << "Error: Assets/ship.png missing." << endl;
        if (!font.loadFromFile("Font/arial.ttf")) cout << "Error: Font/arial.ttf missing." << endl;

        iconTexture.setSmooth(true);
        shipTexture.setSmooth(true);

        onPortClicked = portCallback;
        onShipSelected = shipCallback;

        ifstream file("PortCharges.txt");
        if (!file.is_open()) return;
        string pName; int charge, cx, cy;
        while (file >> pName >> charge >> cx >> cy) {
            float worldX = (float)cx * PortConfig::GRID_SCALE;
            float worldY = (float)cy * PortConfig::GRID_SCALE;
            PortIcon newPort(pName, charge, Vector2f(worldX, worldY), iconTexture, font);
            ports.push_back(newPort);
        }
        file.close();
        LoadBookings(routeSystem);
    }

    // [NEW] Get Revenue
    long long GetTotalRevenue() const { return totalRevenue; }

    // [NEW] Get Ocean Coverage (Active Ships / 150)
    float GetOceanCoverage() const {
        int totalActiveShips = 0;
        for (int i = 0; i < ports.size(); i++) {
            totalActiveShips += ports[i].activeBoats.size();
        }
        // Calculate percentage (0.0 to 100.0) based on max 150 ships
        float percentage = ((float)totalActiveShips / 150.0f) * 100.0f;
        if (percentage > 100.0f) percentage = 100.0f;
        return percentage;
    }
    int GetTotalShips() const {
        int totalActiveShips = 0;
        for (int i = 0; i < ports.size(); i++) {
            totalActiveShips += ports[i].activeBoats.size();
        }
        return totalActiveShips;
    }
    void GenerateItinerary(Voyage& voyage, int startDay, int startHour, RouteList& routeInfo) {
        voyage.itinerary.clear();
        int currentDay = startDay;
        int currentHour = startHour;
        int currentMin = 0;
        voyage.ticket.totalTicketCost = 0; // Reset cost

        for (int i = 0; i < voyage.ticket.pathNodes.size() - 1; i++) {
            string from = voyage.ticket.pathNodes[i];
            string to = voyage.ticket.pathNodes[i + 1];
            RouteInfoPacket legInfo = routeInfo.GetEdgeDetails(from, to);

            RouteEdge* edgePtr = nullptr;
            PortNode* pNode = routeInfo.head;
            while (pNode) {
                if (pNode->originName == from) {
                    RouteEdge* e = pNode->edgeHead;
                    while (e) {
                        if (e->destName == to && e->company == legInfo.company) { edgePtr = e; break; }
                        e = e->next;
                    }
                }
                if (edgePtr) break; pNode = pNode->next;
            }
            VoyageLeg leg;
            leg.from = from; leg.to = to; leg.company = legInfo.company;
            leg.linkedEdge = edgePtr;

            // [NEW] Capture cost
            leg.cost = legInfo.cost;
            voyage.ticket.totalTicketCost += leg.cost;

            if (currentHour > legInfo.departureHour || (currentHour == legInfo.departureHour && currentMin > legInfo.departureMin)) currentDay++;
            leg.depDay = currentDay; leg.depHour = legInfo.departureHour; leg.depMin = legInfo.departureMin;
            leg.totalDurationMinutes = legInfo.travelDurationMinutes;
            leg.startAbsMinutes = (long long)leg.depDay * 1440LL + (long long)leg.depHour * 60LL + leg.depMin;
            long long arrAbs = leg.startAbsMinutes + leg.totalDurationMinutes;
            leg.arrDay = arrAbs / 1440;
            int rem = arrAbs % 1440;
            leg.arrHour = rem / 60; leg.arrMin = rem % 60;
            currentDay = leg.arrDay; currentHour = leg.arrHour + 2; currentMin = leg.arrMin;
            voyage.itinerary.push_back(leg);
        }
    }

    void RegisterBooking(string origin, string dest, Vector<string> path, GameClock& currentTime, string dateInput, RouteList& routeInfo) {
        Voyage newVoyage;
        newVoyage.boatID = "B-" + to_string(rand() % 9000 + 1000);
        newVoyage.ticket.origin = origin; newVoyage.ticket.destination = dest;
        newVoyage.ticket.pathNodes = path; newVoyage.finalDest = dest;
        newVoyage.currentLegIndex = 0; newVoyage.visualProgress = 0.f; newVoyage.currentStatus = "WAITING";
        int startDay = currentTime.day;
        if (!dateInput.empty()) { try { startDay = stoi(dateInput); } catch (...) { startDay = currentTime.day; } }
        if (startDay < currentTime.day) startDay = currentTime.day;
        newVoyage.ticket.departureDay = startDay;
        newVoyage.ticket.departureHour = currentTime.hour + 1;
        if (newVoyage.ticket.departureHour >= 24) { newVoyage.ticket.departureHour = 0; newVoyage.ticket.departureDay++; }

        GenerateItinerary(newVoyage, newVoyage.ticket.departureDay, newVoyage.ticket.departureHour, routeInfo);

        // [NEW] Add to Total Revenue
        totalRevenue += (long long)newVoyage.ticket.totalTicketCost;

        if (newVoyage.itinerary.size() > 0) newVoyage.ticket.primaryCompany = newVoyage.itinerary[0].company;
        for (int i = 0; i < ports.size(); i++) {
            if (ports[i].portName == origin) {
                ports[i].dockingQueue.enqueue(newVoyage);
                SaveBookings(); break;
            }
        }
    }

    void UpdatePortLogics(GameClock& globalTime, float deltaTime) {
        bool changed = false;
        double currentAbsTimeFloat = (double)globalTime.day * 1440.0 + (double)globalTime.hour * 60.0 + (double)globalTime.minute + (double)globalTime.timer;
        for (int i = 0; i < ports.size(); i++) {
            int qSize = ports[i].dockingQueue.size();
            for (int k = 0; k < qSize; k++) {
                Voyage v = ports[i].dockingQueue.front(); ports[i].dockingQueue.dequeue();
                bool readyToSail = false;
                if (v.currentLegIndex < v.itinerary.size()) {
                    VoyageLeg& leg = v.itinerary[v.currentLegIndex];
                    if (currentAbsTimeFloat >= (double)leg.startAbsMinutes) {
                        readyToSail = true; v.currentStatus = "SAILING";
                        ports[i].activeBoats.push_back(v); changed = true;
                    }
                }
                if (!readyToSail) ports[i].dockingQueue.enqueue(v);
            }
            for (int b = 0; b < ports[i].activeBoats.size(); b++) {
                Voyage& boat = ports[i].activeBoats[b];
                VoyageLeg& leg = boat.itinerary[boat.currentLegIndex];
                double timeSailing = currentAbsTimeFloat - (double)leg.startAbsMinutes;
                if (leg.totalDurationMinutes > 0) boat.visualProgress = (float)(timeSailing / (double)leg.totalDurationMinutes);
                else boat.visualProgress = 1.0f;
                if (boat.visualProgress >= 1.0f) {
                    boat.visualProgress = 0.0f; boat.currentLegIndex++; changed = true;
                    ports[i].activeBoats.erase(b); b--;
                    if (boat.currentLegIndex < boat.itinerary.size()) {
                        string nextPortName = boat.itinerary[boat.currentLegIndex].from;
                        for (int k = 0; k < ports.size(); k++) {
                            if (ports[k].portName == nextPortName) {
                                boat.currentStatus = "DOCKED"; ports[k].dockingQueue.enqueue(boat); break;
                            }
                        }
                    }
                }
            }
        }
        if (changed) SaveBookings();
    }

    Vector<QueueVisualItem> GetQueueData(string portName) const {
        Vector<QueueVisualItem> items;
        for (int i = 0; i < ports.size(); i++) {
            if (ports[i].portName == portName) {
                if (!ports[i].dockingQueue.is_empty()) {
                    Queue<Voyage> temp = ports[i].dockingQueue;
                    while (!temp.is_empty()) {
                        Voyage v = temp.front(); temp.dequeue();
                        QueueVisualItem item;
                        int dDay = 0, dHour = 0, dMin = 0;
                        if (v.currentLegIndex < v.itinerary.size()) {
                            VoyageLeg& leg = v.itinerary[v.currentLegIndex];
                            dDay = leg.depDay; dHour = leg.depHour; dMin = leg.depMin;
                            item.color = GetCompanyColor(leg.company);
                        }
                        else { item.color = Color::White; }
                        string minStr = (dMin < 10) ? "0" + to_string(dMin) : to_string(dMin);
                        item.text = "To " + v.ticket.destination + " | Dep: Day " + to_string(dDay) + " @" + to_string(dHour) + ":" + minStr;
                        items.push_back(item);
                    }
                }
                return items;
            }
        }
        return items;
    }

    void handleEvent(Event& e, const RenderWindow& w) {
        if (e.type == Event::MouseButtonPressed && e.mouseButton.button == Mouse::Left) {
            for (int i = ports.size() - 1; i >= 0; i--) {
                if (ports[i].isHovered) { if (onPortClicked) onPortClicked(ports[i].portName); return; }
            }
        }
        if (e.type == Event::MouseButtonPressed && e.mouseButton.button == Mouse::Right) {
            Vector2f m = w.mapPixelToCoords(Mouse::getPosition(w), w.getView());
            float viewRatio = w.getView().getSize().x / w.getSize().x;
            float shipHitRadius = (35.0f * viewRatio) / 2.0f;

            for (int i = 0; i < ports.size(); i++) {
                for (int b = 0; b < ports[i].activeBoats.size(); b++) {
                    Voyage& v = ports[i].activeBoats[b];
                    if (v.currentLegIndex < v.itinerary.size()) {
                        VoyageLeg& l = v.itinerary[v.currentLegIndex];
                        if (l.linkedEdge && l.linkedEdge->smoothVisualPath.size() > 1) {
                            Vector<Vector2f>& path = l.linkedEdge->smoothVisualPath;
                            float floatIndex = v.visualProgress * (path.size() - 1);
                            int idx = (int)floatIndex; if (idx >= path.size() - 1) idx = path.size() - 2;
                            float t = floatIndex - idx;
                            Vector2f pos = path[idx] + (path[idx + 1] - path[idx]) * t;
                            float dist = sqrt(pow(m.x - pos.x, 2) + pow(m.y - pos.y, 2));
                            if (dist < shipHitRadius * 1.5f) {
                                selectedBoatID = v.boatID;
                                if (onShipSelected) onShipSelected(v);
                                return;
                            }
                        }
                    }
                }
            }
        }
    }

    void update(const RenderWindow& w) {
        Vector2f m = w.mapPixelToCoords(Mouse::getPosition(w), w.getView());
        int h = -1;
        for (int i = ports.size() - 1; i >= 0; i--) {
            if (sqrt(pow(m.x - ports[i].getPosition().x, 2) + pow(m.y - ports[i].getPosition().y, 2)) < ports[i].getClickableRadius()) { h = i; break; }
        }
        for (int i = 0; i < ports.size(); i++) ports[i].updateVisuals(w.getView().getSize().x / PortConfig::BASE_RESOLUTION_WIDTH, i == h);
    }

    void draw(RenderWindow& w) {
        float zoomFactor = w.getView().getSize().x / PortConfig::BASE_RESOLUTION_WIDTH;
        float finalShipScale = PortConfig::SHIP_BASE_SCALE * zoomFactor;
        if (finalShipScale > PortConfig::SHIP_MAX_SCALE) {
            finalShipScale = PortConfig::SHIP_MAX_SCALE;
        }

        for (int i = 0; i < ports.size(); i++) ports[i].draw(w);

        if (selectedBoatID != "") {
            for (int i = 0; i < ports.size(); i++) {
                for (int b = 0; b < ports[i].activeBoats.size(); b++) {
                    Voyage& v = ports[i].activeBoats[b];
                    if (v.boatID == selectedBoatID) {
                        for (int k = v.currentLegIndex; k < v.itinerary.size(); k++) {
                            VoyageLeg& leg = v.itinerary[k];
                            if (leg.linkedEdge) {
                                Vector<Vector2f>& pts = leg.linkedEdge->smoothVisualPath;
                                if (pts.size() > 1) {
                                    VertexArray routeLine(LinesStrip);
                                    for (int p = 0; p < pts.size(); p++) {
                                        routeLine.append(Vertex(pts[p], Color::Red));
                                    }
                                    w.draw(routeLine);
                                }
                            }
                        }
                    }
                }
            }
        }

        for (int i = 0; i < ports.size(); i++) {
            for (int b = 0; b < ports[i].activeBoats.size(); b++) {
                Voyage& v = ports[i].activeBoats[b];
                if (v.currentLegIndex < v.itinerary.size()) {
                    VoyageLeg& l = v.itinerary[v.currentLegIndex];
                    if (l.linkedEdge && l.linkedEdge->smoothVisualPath.size() > 1) {
                        Vector<Vector2f>& path = l.linkedEdge->smoothVisualPath;
                        float floatIndex = v.visualProgress * (path.size() - 1);
                        int idx = (int)floatIndex; if (idx >= path.size() - 1) idx = path.size() - 2;
                        float t = floatIndex - idx;
                        Vector2f currentPos = path[idx] + (path[idx + 1] - path[idx]) * t;
                        Vector2f dir = path[idx + 1] - path[idx];
                        float angleDeg = atan2(dir.y, dir.x) * 180.0f / 3.14159f;

                        Sprite ship; ship.setTexture(shipTexture);
                        FloatRect bounds = ship.getLocalBounds();
                        ship.setOrigin(bounds.width / 2.0f, bounds.height / 2.0f);
                        ship.setPosition(currentPos);
                        ship.setRotation(angleDeg);
                        
                        float sScale = finalShipScale;
                        if (sScale < PortConfig::SHIP_MIN_SCALE) sScale = PortConfig::SHIP_MIN_SCALE;
                        if (sScale > PortConfig::SHIP_MAX_SCALE) sScale = PortConfig::SHIP_MAX_SCALE;
                        ship.setScale(sScale, sScale);

                        // Neon Ship Visual: Holographic / Digital Signature
                        if (v.boatID == selectedBoatID) ship.setColor(Color(255, 255, 0, 220));
                        else {
                            Color c = GetCompanyColor(l.company);
                            c.a = 180; // Semi-transparent holographic look
                            ship.setColor(c);
                        }

                        // Add glowing core pulse
                        CircleShape core(3.0f * zoomFactor);
                        if (core.getRadius() < 2.0f) core.setRadius(2.0f);
                        core.setOrigin(core.getRadius(), core.getRadius());
                        core.setPosition(currentPos);
                        core.setFillColor(v.boatID == selectedBoatID ? Color::Yellow : Color::Cyan);
                        
                        w.draw(core);
                        w.draw(ship);
                    }
                }
            }
        }
    }

    // [NEW] Get hovered ship for detail overlay
    Voyage* getHoveredShip(Vector2f mousePos, const RenderWindow& w) {
        float zoomFactor = w.getView().getSize().x / PortConfig::BASE_RESOLUTION_WIDTH;
        float hitRadius = 25.0f * zoomFactor;

        for (int i = 0; i < ports.size(); i++) {
            for (int b = 0; b < ports[i].activeBoats.size(); b++) {
                Voyage& v = ports[i].activeBoats[b];
                if (v.currentLegIndex < v.itinerary.size()) {
                    VoyageLeg& l = v.itinerary[v.currentLegIndex];
                    if (l.linkedEdge && l.linkedEdge->smoothVisualPath.size() > 1) {
                        Vector<Vector2f>& path = l.linkedEdge->smoothVisualPath;
                        float floatIndex = v.visualProgress * (path.size() - 1);
                        int idx = (int)floatIndex; if (idx >= path.size() - 1) idx = path.size() - 2;
                        float t = floatIndex - idx;
                        Vector2f pos = path[idx] + (path[idx + 1] - path[idx]) * t;
                        
                        if (sqrt(pow(mousePos.x - pos.x, 2) + pow(mousePos.y - pos.y, 2)) < hitRadius) return &v;
                    }
                }
            }
        }
        return nullptr;
    }

    void SaveBookings() {
        ofstream file("ActiveVoyages.txt");
        if (!file.is_open()) return;
        file << ports.size() << endl;
        // [NEW] Save total revenue
        file << totalRevenue << endl;

        for (int i = 0; i < ports.size(); i++) {
            file << ports[i].portName << " " << ports[i].dockingQueue.size() << " " << ports[i].activeBoats.size() << endl;
            if (!ports[i].dockingQueue.is_empty()) {
                Queue<Voyage> temp = ports[i].dockingQueue;
                while (!temp.is_empty()) {
                    Voyage v = temp.front(); temp.dequeue();
                    file << v.boatID << " " << v.ticket.origin << " " << v.ticket.destination << " "
                        << v.ticket.departureDay << " " << v.ticket.departureHour << " "
                        << v.currentLegIndex << " " << v.visualProgress << " " << v.currentStatus << " ";
                    file << v.ticket.pathNodes.size();
                    for (int n = 0; n < v.ticket.pathNodes.size(); n++) file << " " << v.ticket.pathNodes[n];
                    file << endl;
                }
            }
            for (int b = 0; b < ports[i].activeBoats.size(); b++) {
                Voyage v = ports[i].activeBoats[b];
                file << v.boatID << " " << v.ticket.origin << " " << v.ticket.destination << " "
                    << v.ticket.departureDay << " " << v.ticket.departureHour << " "
                    << v.currentLegIndex << " " << v.visualProgress << " " << v.currentStatus << " ";
                file << v.ticket.pathNodes.size();
                for (int n = 0; n < v.ticket.pathNodes.size(); n++) file << " " << v.ticket.pathNodes[n];
                file << endl;
            }
        }
        file.close();
    }

    void LoadBookings(RouteList& routeInfo) {
        ifstream file("ActiveVoyages.txt");
        if (!file.is_open()) return;
        int portCount;
        if (!(file >> portCount)) return;

        // [NEW] Load total revenue (if available in file format)
        // Note: Old save files might crash here if not handled, so ensure you delete ActiveVoyages.txt once
        if (!(file >> totalRevenue)) totalRevenue = 0;

        for (int i = 0; i < portCount; i++) {
            string pName; int dockedCount, activeCount;
            file >> pName >> dockedCount >> activeCount;
            int pIndex = -1;
            for (int k = 0; k < ports.size(); k++) { if (ports[k].portName == pName) { pIndex = k; break; } }
            if (pIndex == -1) continue;
            auto ReadVoyage = [&](Voyage& v) {
                int nodeCount;
                file >> v.boatID >> v.ticket.origin >> v.ticket.destination
                    >> v.ticket.departureDay >> v.ticket.departureHour
                    >> v.currentLegIndex >> v.visualProgress >> v.currentStatus >> nodeCount;
                for (int n = 0; n < nodeCount; n++) { string node; file >> node; v.ticket.pathNodes.push_back(node); }
                v.finalDest = v.ticket.destination;
                GenerateItinerary(v, v.ticket.departureDay, v.ticket.departureHour, routeInfo);
                if (v.itinerary.size() > 0) v.ticket.primaryCompany = v.itinerary[0].company;
                };
            for (int d = 0; d < dockedCount; d++) { Voyage v; ReadVoyage(v); ports[pIndex].dockingQueue.enqueue(v); }
            for (int a = 0; a < activeCount; a++) { Voyage v; ReadVoyage(v); ports[pIndex].activeBoats.push_back(v); }
        }
        file.close();
    }
};