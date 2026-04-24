#pragma once
#include "uthil.h"

// ==========================================
// SETTINGS
// ==========================================
const float SCAN_SPEED_MULTIPLIER = 15.0f;
const float TRAFFIC_SPEED = 10.0f;
const float ARROW_SPACING = 80.0f;
const float ARROW_SIZE = 1.0f;
const float SEARCH_ANIMATION_INTERVAL = 0.07f;
const float WRAP_THRESHOLD = 500.0f;

// Colors
const Color COL_BACKGROUND = Color(255, 255, 255, 180);
const Color COL_VISITED = Color(255, 200, 0, 255);
const Color COL_FINAL = Color(0, 255, 255, 255);

// Thickness
const float THICK_BG = 0.85f;
const float THICK_ACTIVE = 1.7f;
const float THICK_FINAL = 2.1f;

// ==========================================
// HELPERS
// ==========================================
long long GetAbsoluteMinutes(string date, string time) {
  try {
    int d = stoi(date.substr(0, 2));
    int m = stoi(date.substr(3, 2));
    long long totalDays = ((long long)m * 30) + d;
    int hour = stoi(time.substr(0, 2));
    int min = stoi(time.substr(3, 2));
    return (totalDays * 1440LL) + ((long long)hour * 60LL) + min;
  } catch (...) {
    return 0;
  }
}

Color GetCompanyColor(string company) {
  size_t hash = 0;
  for (char c : company)
    hash = hash + c;
  int index = hash % 4;
  if (index == 0)
    return Color(0, 150, 255);
  if (index == 1)
    return Color(255, 69, 0);
  if (index == 2)
    return Color(50, 205, 50);
  if (index == 3)
    return Color(255, 215, 0);
  return Color::White;
}

Vector2f GetSplinePoint(float t, Vector2f p0, Vector2f p1, Vector2f p2,
                        Vector2f p3) {
  float t2 = t * t;
  float t3 = t2 * t;
  return 0.5f * ((2.0f * p1) + (-p0 + p2) * t +
                 (2.0f * p0 - 5.0f * p1 + 4.0f * p2 - p3) * t2 +
                 (-p0 + 3.0f * p1 - 3.0f * p2 + p3) * t3);
}

Vector2i get_Port_Coordinates(string s) {
  if (s == "Jeddah")
    return {181, 82};
  if (s == "Karachi")
    return {201, 80};
  if (s == "AbuDhabi")
    return {193, 81};
  if (s == "Dubai")
    return {195, 82};
  if (s == "Doha")
    return {191, 80};
  if (s == "Durban")
    return {178, 134};
  if (s == "CapeTown")
    return {164, 141};
  if (s == "PortLouis")
    return {194, 131};
  if (s == "Alexandria")
    return {174, 74};
  if (s == "Athens")
    return {171, 67};
  if (s == "Istanbul")
    return {172, 66};
  if (s == "Genoa")
    return {157, 58};
  if (s == "Marseille")
    return {153, 60};
  if (s == "Lisbon")
    return {143, 64};
  if (s == "Antwerp")
    return {160, 43};
  if (s == "Rotterdam")
    return {154, 49};
  if (s == "Hamburg")
    return {155, 47};
  if (s == "London")
    return {149, 46};
  if (s == "Dublin")
    return {145, 48};
  if (s == "Oslo")
    return {158, 40};
  if (s == "Copenhagen")
    return {161, 45};
  if (s == "Stockholm")
    return {164, 39};
  if (s == "Helsinki")
    return {169, 39};
  if (s == "Mumbai")
    return {207, 85};
  if (s == "Colombo")
    return {214, 100};
  if (s == "Chittagong")
    return {224, 85};
  if (s == "Singapore")
    return {232, 105};
  if (s == "Jakarta")
    return {235, 115};
  if (s == "Manila")
    return {246, 91};
  if (s == "HongKong")
    return {240, 83};
  if (s == "Shanghai")
    return {246, 72};
  if (s == "Busan")
    return {251, 69};
  if (s == "Osaka")
    return {256, 70};
  if (s == "Tokyo")
    return {262, 65};
  if (s == "Vancouver")
    return {52, 55};
  if (s == "LosAngeles")
    return {55, 69};
  if (s == "NewYork")
    return {94, 60};
  if (s == "Montreal")
    return {93, 57};
  if (s == "Sydney")
    return {104, 53};
  if (s == "Melbourne")
    return {258, 145};
  return {0, 0};
}

// ==========================================
// DATA STRUCTURES
// ==========================================
struct SearchResultData {
  float totalCost = 0.0f;
  long long totalMinutes = 0;
  Vector<string> pathSequence;
  string primaryCompany = "-";
  bool success = false;
};

struct RouteInfoPacket {
  string company;
  float cost;
  int departureHour;
  int departureMin;
  int travelDurationMinutes;
  bool found = false;
};

struct SearchNode {
  string currentPort;
  float currentWeight;
  Vector<string> pathHistory;
  bool operator>(const SearchNode &other) const {
    return currentWeight > other.currentWeight;
  }
};

struct RouteEdge {
  string originName, destName, date, depTime, arrTime, company;
  float cost;
  long long departureMinutes, arrivalMinutes;
  Vector<Vector2i> calculatedPath;
  Vector<Vector2f> smoothVisualPath;
  VertexArray baseLineVertices;
  bool isWeather;

  int drawIndexLimit;
  bool isFinalPath;
  bool isSearched;
  bool hasLogged;
  float randomOffset;
  RouteEdge *next;

  RouteEdge(string origin, string d, string dt, string dep, string arr, float c,
            string comp)
      : originName(origin), destName(d), date(dt), depTime(dep), arrTime(arr),
        cost(c), company(comp), isWeather(false), next(nullptr),
        baseLineVertices(Triangles) {
    drawIndexLimit = 0;
    isFinalPath = false;
    isSearched = false;
    hasLogged = false;
    departureMinutes = GetAbsoluteMinutes(date, depTime);
    arrivalMinutes = GetAbsoluteMinutes(date, arrTime);
    if (arrivalMinutes < departureMinutes)
      arrivalMinutes += 1440;
    randomOffset = (float)(rand() % 100);
  }
};

struct PortNode {
  string originName;
  RouteEdge *edgeHead;
  PortNode *next;
  PortNode(string name) : originName(name), edgeHead(nullptr), next(nullptr) {}
};

class RouteList {
public:
  PortNode *head;
  enum AnimState { IDLE, SEARCHING, FINAL_REVEAL, DONE };
  AnimState appState = IDLE;
  Vector<Vector<RouteEdge *>> searchBatches;
  Vector<RouteEdge *> finalPathEdges;
  SearchResultData currentResult;
  int currentBatchIndex = 0;
  int currentFinalEdgeIndex = 0;
  float animationTimer = 0.0f;

  // Timer to track cleanup
  float cleanupTimer = 0.0f;

  // [NEW] Signal for Main.cpp to update map
  bool requestMapUpdate = false;

  bool searchAnimationDone = false;
  Vector<Vector2f> activeScanHeads;
  float totalTimeElapsed = 0.0f;

  RouteList() : head(nullptr) {
    ifstream file("Routes.txt");
    if (file.is_open()) {
      string origin, dest, date, dep, arr, company;
      float cost;
      while (file >> origin >> dest >> date >> dep >> arr >> cost >> company) {
        addRoute(origin, dest, date, dep, arr, cost, company);
      }
      file.close();
    }
  }

  ~RouteList() {
    PortNode *current = head;
    while (current != nullptr) {
      PortNode *next = current->next;
      RouteEdge *edge = current->edgeHead;
      while (edge != nullptr) {
        RouteEdge *nextEdge = edge->next;
        delete edge;
        edge = nextEdge;
      }
      delete current;
      current = next;
    }
  }

  void addRoute(string origin, string dest, string date, string dep, string arr,
                float cost, string company) {
    PortNode *current = head;
    PortNode *targetPort = nullptr;
    while (current != nullptr) {
      if (current->originName == origin) {
        targetPort = current;
        break;
      }
      current = current->next;
    }
    if (targetPort == nullptr) {
      targetPort = new PortNode(origin);
      targetPort->next = head;
      head = targetPort;
    }
    RouteEdge *newEdge =
        new RouteEdge(origin, dest, date, dep, arr, cost, company);
    newEdge->next = targetPort->edgeHead;
    targetPort->edgeHead = newEdge;
  }

  RouteInfoPacket GetEdgeDetails(string origin, string dest) {
    RouteInfoPacket info;
    PortNode *p = head;
    while (p) {
      if (p->originName == origin) {
        RouteEdge *e = p->edgeHead;
        while (e) {
          if (e->destName == dest) {
            info.company = e->company;
            info.cost = e->cost;
            info.departureHour = stoi(e->depTime.substr(0, 2));
            info.departureMin = stoi(e->depTime.substr(3, 2));
            long long dur = e->arrivalMinutes - e->departureMinutes;
            if (dur < 0)
              dur += 1440;
            info.travelDurationMinutes = (int)dur;
            info.found = true;
            return info;
          }
          e = e->next;
        }
      }
      p = p->next;
    }
    return info;
  }

  SearchResultData GetSearchResult() { return currentResult; }

  // [UPDATED] RESET FUNCTION
  // Does NOT clear vertices directly. Instead, sets flags and asks Main to
  // redraw.
  void ResetVisuals() {
    activeScanHeads.clear();
    cleanupTimer = 0.0f;
    PortNode *current = head;
    while (current != nullptr) {
      RouteEdge *edge = current->edgeHead;
      while (edge != nullptr) {
        edge->drawIndexLimit = 0;
        edge->isFinalPath = false;
        edge->isSearched = false;
        edge->hasLogged = false;

        // Signal Main.cpp that we need a redraw (to bring back gray lines)
        requestMapUpdate = true;

        edge = edge->next;
      }
      current = current->next;
    }
  }

  void FindPathDijkstra(RouteData &filters) {
    ResetVisuals();
    // Immediately process the update so the search starts on a clean map
    // Note: The main loop will handle the actual drawing call via the signal
    requestMapUpdate = true;

    searchBatches.clear();
    finalPathEdges.clear();
    currentResult = SearchResultData();
    appState = SEARCHING;
    currentBatchIndex = 0;
    currentFinalEdgeIndex = 0;
    animationTimer = 0.0f;
    searchAnimationDone = false;

    Vector<SearchNode> openSet;
    struct PortCost {
      string name;
      float cost;
    };
    Vector<PortCost> minCosts;

    Vector<string> startPath;
    startPath.push_back(filters.origin);
    SearchNode startNode;
    startNode.currentPort = filters.origin;
    startNode.currentWeight = 0.0f;
    startNode.pathHistory = startPath;
    openSet.push_back(startNode);
    minCosts.push_back({filters.origin, 0.0f});

    while (openSet.size() > 0) {
      int bestIdx = 0;
      float bestDist = 99999999.0f;
      for (int i = 0; i < openSet.size(); i++) {
        if (openSet[i].currentWeight < bestDist) {
          bestDist = openSet[i].currentWeight;
          bestIdx = i;
        }
      }
      SearchNode top = openSet[bestIdx];
      if (openSet.size() > 1)
        openSet[bestIdx] = openSet[openSet.size() - 1];
      openSet.pop_back();

      string u = top.currentPort;
      if (u == filters.destination) {
        currentResult.success = true;
        currentResult.totalCost = top.currentWeight;
        currentResult.pathSequence = top.pathHistory;
        break;
      }

      PortNode *portPtr = head;
      while (portPtr != nullptr && portPtr->originName != u)
        portPtr = portPtr->next;
      if (portPtr == nullptr)
        continue;

      Vector<RouteEdge *> thisWave;
      RouteEdge *edge = portPtr->edgeHead;
      while (edge != nullptr) {
        bool skip = false;
        if (filters.avoidWeather && edge->isWeather)
          skip = true;
        for (int i = 0; i < filters.avoidPorts.size(); i++)
          if (filters.avoidPorts[i] == edge->destName)
            skip = true;
        if (!filters.selectedCompanies.empty()) {
          bool found = false;
          for (int i = 0; i < filters.selectedCompanies.size(); i++)
            if (filters.selectedCompanies[i] == edge->company)
              found = true;
          if (!found)
            skip = true;
        }
        if (skip) {
          edge = edge->next;
          continue;
        }

        // [NEW] Filter by Min/Max Cost and Time Cap
        float edgeCost = edge->cost;
        float edgeTime = (float)(edge->arrivalMinutes - edge->departureMinutes);
        if (edgeTime < 0)
          edgeTime += 1440;

        if (!filters.minCost.empty() && edgeCost < stof(filters.minCost))
          skip = true;
        if (!filters.maxCost.empty() && edgeCost > stof(filters.maxCost))
          skip = true;
        if (!filters.maxTime.empty() && edgeTime > stof(filters.maxTime))
          skip = true;

        if (skip) {
          edge = edge->next;
          continue;
        }

        thisWave.push_back(edge);

        float weight =
            (filters.selectedSortOption == 1)
                ? (float)(edge->arrivalMinutes - edge->departureMinutes)
                : edge->cost;
        if (weight < 0)
          weight += 1440;
        float newDist = top.currentWeight + weight;

        bool foundInMin = false;
        int minIdx = -1;
        for (int k = 0; k < minCosts.size(); k++) {
          if (minCosts[k].name == edge->destName) {
            foundInMin = true;
            minIdx = k;
            break;
          }
        }

        if (!foundInMin || newDist < minCosts[minIdx].cost) {
          if (!foundInMin)
            minCosts.push_back({edge->destName, newDist});
          else
            minCosts[minIdx].cost = newDist;
          SearchNode neighbor;
          neighbor.currentPort = edge->destName;
          neighbor.currentWeight = newDist;
          neighbor.pathHistory = top.pathHistory;
          neighbor.pathHistory.push_back(edge->destName);
          openSet.push_back(neighbor);
        }
        edge = edge->next;
      }
      if (thisWave.size() > 0)
        searchBatches.push_back(thisWave);
    }

    if (currentResult.success) {
      for (size_t i = 0; i < currentResult.pathSequence.size() - 1; i++) {
        string from = currentResult.pathSequence[i];
        string to = currentResult.pathSequence[i + 1];
        PortNode *p = head;
        while (p && p->originName != from)
          p = p->next;
        if (p) {
          RouteEdge *e = p->edgeHead;
          RouteEdge *bestEdge = nullptr;
          while (e) {
            if (e->destName == to) {
              bool skip = false;
              if (filters.avoidWeather && e->isWeather)
                skip = true;
              if (!filters.selectedCompanies.empty()) {
                bool found = false;
                for (int k = 0; k < filters.selectedCompanies.size(); k++)
                  if (filters.selectedCompanies[k] == e->company)
                    found = true;
                if (!found)
                  skip = true;
              }
              if (!skip) {
                bestEdge = e;
                break;
              }
            }
            e = e->next;
          }
          if (bestEdge)
            finalPathEdges.push_back(bestEdge);
        }
      }

      if (!finalPathEdges.empty()) {
        currentResult.primaryCompany = finalPathEdges[0]->company;
        long long startT = finalPathEdges[0]->departureMinutes;
        long long endT = finalPathEdges.back()->arrivalMinutes;
        currentResult.totalMinutes = endT - startT;
      }
    } else {
      appState = DONE;
      searchAnimationDone = true;
    }
  }

  // [UPDATED] ANIMATION UPDATE
  Vector<string> UpdateAnimation(float deltaTime) {
    Vector<string> newLogs;
    totalTimeElapsed += deltaTime;

    // === 1. TIMER CLEANUP ===
    if (appState == DONE && searchAnimationDone) {
      cleanupTimer += deltaTime;

      // Wait 5 seconds, then reset
      if (cleanupTimer > 5.0f) {
        ResetVisuals();
        appState = IDLE;
        newLogs.push_back(">> RESETTING MAP...");
      }
      return newLogs;
    }

    animationTimer += deltaTime;
    while (animationTimer >= SEARCH_ANIMATION_INTERVAL) {
      animationTimer -= SEARCH_ANIMATION_INTERVAL;
      activeScanHeads.clear();
      if (appState == SEARCHING) {
        if (currentBatchIndex < searchBatches.size()) {
          bool batchComplete = true;
          Vector<RouteEdge *> &currentEdges = searchBatches[currentBatchIndex];
          for (size_t i = 0; i < currentEdges.size(); i++) {
            RouteEdge *edge = currentEdges[i];
            int maxPoints = edge->smoothVisualPath.size();
            if (edge->drawIndexLimit == 0 && !edge->hasLogged) {
              edge->hasLogged = true;
              newLogs.push_back("> Scanning: " + edge->originName + " -> " +
                                edge->destName);
            }
            if (edge->drawIndexLimit < maxPoints) {
              edge->drawIndexLimit += (int)SCAN_SPEED_MULTIPLIER;
              if (edge->drawIndexLimit > maxPoints)
                edge->drawIndexLimit = maxPoints;
              batchComplete = false;
              if (edge->drawIndexLimit > 0 &&
                  edge->drawIndexLimit <= maxPoints) {
                int sparkIdx = edge->drawIndexLimit - 1;
                if (sparkIdx < edge->smoothVisualPath.size())
                  activeScanHeads.push_back(edge->smoothVisualPath[sparkIdx]);
              }
            } else {
              edge->isSearched = true;
            }
          }
          if (batchComplete)
            currentBatchIndex++;
        } else {
          appState = FINAL_REVEAL;
          activeScanHeads.clear();
          newLogs.push_back(">> SEARCH COMPLETE.");
          newLogs.push_back(">> CALCULATING OPTIMAL PATH...");

          // Clear search lines immediately so Cyan path looks clean
          PortNode *p = head;
          while (p) {
            RouteEdge *e = p->edgeHead;
            while (e) {
              e->isSearched = false;
              e->drawIndexLimit = 0;
              e->isFinalPath = false;
              e->hasLogged = false;
              e = e->next;
            }
            p = p->next;
          }
          requestMapUpdate = true; // Refresh map here too
        }
      } else if (appState == FINAL_REVEAL) {
        if (currentFinalEdgeIndex < finalPathEdges.size()) {
          RouteEdge *edge = finalPathEdges[currentFinalEdgeIndex];
          edge->isFinalPath = true;

          int maxPoints = edge->smoothVisualPath.size();
          if (edge->drawIndexLimit == 0 && !edge->hasLogged) {
            edge->hasLogged = true;
            newLogs.push_back(">> ACQUIRED LINK: " + edge->destName);
          }
          if (edge->drawIndexLimit < maxPoints) {
            edge->drawIndexLimit += (int)SCAN_SPEED_MULTIPLIER;
            if (edge->drawIndexLimit > maxPoints)
              edge->drawIndexLimit = maxPoints;
            if (edge->drawIndexLimit > 0 && edge->drawIndexLimit <= maxPoints) {
              int sparkIdx = edge->drawIndexLimit - 1;
              if (sparkIdx < edge->smoothVisualPath.size())
                activeScanHeads.push_back(edge->smoothVisualPath[sparkIdx]);
            }
          } else {
            currentFinalEdgeIndex++;
          }
        } else {
          appState = DONE;
          searchAnimationDone = true;
          activeScanHeads.clear();
          newLogs.push_back(">> ROUTE LOCKED. READY FOR DEPARTURE.");
        }
      }
    }
    return newLogs;
  }

  void setRoute(Grid<char> &grid, RenderWindow &window, RouteData &filters) {
    PortNode *currentPort = head;
    while (currentPort != nullptr) {
      RouteEdge *currentEdge = currentPort->edgeHead;
      while (currentEdge != nullptr) {
        bool isVisible = true;
        if (filters.avoidWeather && currentEdge->isWeather)
          isVisible = false;
        for (int i = 0; i < filters.avoidPorts.size(); i++)
          if (filters.avoidPorts[i] == currentEdge->destName)
            isVisible = false;
        if (!filters.selectedCompanies.empty()) {
          bool found = false;
          for (int i = 0; i < filters.selectedCompanies.size(); i++)
            if (filters.selectedCompanies[i] == currentEdge->company)
              found = true;
          if (!found)
            isVisible = false;
        }

        // === IMPORTANT: Clears old drawing before adding new vertices ===
        currentEdge->baseLineVertices.clear();

        if (isVisible && currentEdge->smoothVisualPath.size() > 1) {
          Vector<Vector2f> &path = currentEdge->smoothVisualPath;
          int visibleLimit = currentEdge->drawIndexLimit;
          Color activeColor = COL_BACKGROUND;
          float thickness = THICK_BG;
          if (currentEdge->isFinalPath) {
            activeColor = COL_FINAL;
            thickness = THICK_FINAL;
          } else if (currentEdge->isSearched || visibleLimit > 0) {
            activeColor = COL_VISITED;
            thickness = THICK_ACTIVE;
          }

          for (int j = 0; j < visibleLimit - 1; j++) {
            if (std::abs(path[j].x - path[j + 1].x) > WRAP_THRESHOLD)
              continue;
            appendThickLine(currentEdge->baseLineVertices, path[j], path[j + 1],
                            thickness, activeColor);
          }
          Color dimColor = GetCompanyColor(currentEdge->company);
          
          if (appState == SEARCHING || appState == FINAL_REVEAL) {
              if (currentEdge->isSearched || currentEdge->drawIndexLimit > 0) {
                  dimColor.a = 150; // Increased opacity for visited/active routes
              } else {
                  dimColor.a = 10;  // Ultra-low opacity for untouched routes
              }
          } else {
              dimColor.a = 80;
          }
          
          int start = (visibleLimit > 0) ? visibleLimit : 0;
          for (int j = start; j < path.size() - 1; j++) {
            if (std::abs(path[j].x - path[j + 1].x) > WRAP_THRESHOLD)
              continue;
            appendThickLine(currentEdge->baseLineVertices, path[j],
                            path[j + 1], THICK_BG, dimColor);
          }
        }
        currentEdge = currentEdge->next;
      }
      currentPort = currentPort->next;
    }
  }

  void DrawRoutes(RenderWindow &window) {
    // LAYER 1: BG GLOW (Subtle blur)
    PortNode *currentPort = head;
    while (currentPort != nullptr) {
      RouteEdge *currentEdge = currentPort->edgeHead;
      while (currentEdge != nullptr) {
        if (currentEdge->baseLineVertices.getVertexCount() > 0) {
          // Draw twice for glow effect
          RenderStates states;
          states.blendMode = BlendAdd; // Additive blending for glow

          // 1. Draw outer soft glow
          for (size_t v = 0; v < currentEdge->baseLineVertices.getVertexCount();
               ++v) {
            currentEdge->baseLineVertices[v].color.a = 30; // Very faint
          }
          window.draw(currentEdge->baseLineVertices, states);

          // 2. Draw inner core
          for (size_t v = 0; v < currentEdge->baseLineVertices.getVertexCount();
               ++v) {
            if (currentEdge->isFinalPath)
              currentEdge->baseLineVertices[v].color.a = 255;
            else if (currentEdge->isSearched)
              currentEdge->baseLineVertices[v].color.a = 180;
            else
              currentEdge->baseLineVertices[v].color.a = 110;
          }
          window.draw(currentEdge->baseLineVertices);
        }
        currentEdge = currentEdge->next;
      }
      currentPort = currentPort->next;
    }

    // TRAFFIC: Animated Data Pulses
    currentPort = head;
    while (currentPort != nullptr) {
      RouteEdge *currentEdge = currentPort->edgeHead;
      while (currentEdge != nullptr) {
        if (currentEdge->baseLineVertices.getVertexCount() > 0) {
          Vector<Vector2f> &path = currentEdge->smoothVisualPath;
          int visibleLimit = currentEdge->drawIndexLimit;
          if (appState == IDLE || appState == DONE)
            visibleLimit = path.size();
          if (visibleLimit < 2)
            visibleLimit = 0;

          if (visibleLimit > 5) {
            Color pulseColor = GetCompanyColor(currentEdge->company);
            if (currentEdge->isFinalPath)
              pulseColor = Color::Cyan;
            else if (currentEdge->isSearched)
              pulseColor = Color::Yellow;

            float dynamicOffset =
                fmod((totalTimeElapsed * TRAFFIC_SPEED * 2.0f) +
                         currentEdge->randomOffset,
                     ARROW_SPACING);
            for (float i = dynamicOffset; i < visibleLimit - 1;
                 i += ARROW_SPACING) {
              int idx = (int)i;
              if (idx >= visibleLimit - 1)
                break;

              // Draw a glowing "Data Packet" streak
              for (int s = 0; s < 5; s++) { // 5-segment tail
                int sIdx = idx - s;
                if (sIdx < 0 || sIdx >= visibleLimit - 1)
                  continue;

                Vector2f p1 = path[sIdx];
                Vector2f p2 = path[sIdx + 1];
                if (std::abs(p1.x - p2.x) > WRAP_THRESHOLD)
                  continue;

                Color tailColor = pulseColor;
                tailColor.a = 255 / (s + 1); // Fade tail

                RectangleShape streak({5.0f, 2.0f});
                streak.setOrigin(2.5f, 1.0f);
                streak.setPosition(p1);
                streak.setFillColor(tailColor);
                float angle =
                    atan2(p2.y - p1.y, p2.x - p1.x) * 180.0f / 3.14159f;
                streak.setRotation(angle);
                window.draw(streak);
              }
            }
          }
        }
        currentEdge = currentEdge->next;
      }
      currentPort = currentPort->next;
    }

    // SPARKS
    for (Vector2f pos : activeScanHeads) {
      Color sparkColor = (appState == FINAL_REVEAL) ? COL_FINAL : COL_VISITED;
      CircleShape glow(5);
      glow.setOrigin(5, 5);
      glow.setPosition(pos);
      sparkColor.a = 200;
      glow.setFillColor(sparkColor);
      CircleShape core(2);
      core.setOrigin(2, 2);
      core.setPosition(pos);
      core.setFillColor(Color::White);
      window.draw(glow);
      window.draw(core);
    }
  }

  void GenerateSmoothPath(RouteEdge *edge, Grid<char> &grid) {
    edge->smoothVisualPath.clear();
    Vector<Vector2i> &gridPath = edge->calculatedPath;
    if (gridPath.size() < 2)
      return;

    // [NEW] Company-based Offset to prevent overlap
    Vector2f companyOffset(0.f, 0.f);
    size_t hash = 0;
    for (char c : edge->company)
      hash += c;
    float offsetMag =
        ((float)(hash % 7) - 3.0f) * 1.5f; // Small shift based on company name

    Vector<Vector2f> keyPoints;
    for (int i = 0; i < gridPath.size(); i += 5) {
      Vector2f p = grid.CellToCenter({gridPath[i].x, gridPath[i].y});
      keyPoints.push_back(p);
    }
    if (gridPath.size() % 5 != 0)
      keyPoints.push_back(
          grid.CellToCenter({gridPath.back().x, gridPath.back().y}));

    if (keyPoints.size() < 4) {
      for (auto &p : keyPoints)
        edge->smoothVisualPath.push_back(p);
      return;
    }

    for (size_t i = 0; i < keyPoints.size() - 1; i++) {
      Vector2f p0 = (i == 0) ? keyPoints[0] : keyPoints[i - 1];
      Vector2f p1 = keyPoints[i];
      Vector2f p2 = keyPoints[i + 1];
      Vector2f p3 =
          (i + 2 >= keyPoints.size()) ? keyPoints.back() : keyPoints[i + 2];

      if (std::abs(p1.x - p2.x) > WRAP_THRESHOLD) {
        edge->smoothVisualPath.push_back(p1);
        continue;
      }

      int segments = 20;
      for (int j = 0; j < segments; j++) {
        Vector2f pt = GetSplinePoint((float)j / segments, p0, p1, p2, p3);

        // Apply Perpendicular Offset
        Vector2f dir = p2 - p1;
        float len = sqrt(dir.x * dir.x + dir.y * dir.y);
        if (len > 0) {
          Vector2f perp(-dir.y / len, dir.x / len);
          pt += perp * offsetMag;
        }

        edge->smoothVisualPath.push_back(pt);
      }
    }
    edge->smoothVisualPath.push_back(keyPoints.back());
  }

  // [NEW] Hover detection for routes
  RouteEdge *getHoveredEdge(Vector2f mousePos, float threshold = 5.0f) {
    PortNode *p = head;
    while (p) {
      RouteEdge *e = p->edgeHead;
      while (e) {
        if (e->smoothVisualPath.size() > 1) {
          for (size_t i = 0; i < e->smoothVisualPath.size() - 1; ++i) {
            Vector2f p1 = e->smoothVisualPath[i];
            Vector2f p2 = e->smoothVisualPath[i + 1];
            if (std::abs(p1.x - p2.x) > WRAP_THRESHOLD)
              continue;

            // Line segment distance check
            float l2 = pow(p2.x - p1.x, 2) + pow(p2.y - p1.y, 2);
            if (l2 == 0.0)
              continue;
            float t = std::max(
                0.0f, std::min(1.0f, ((mousePos.x - p1.x) * (p2.x - p1.x) +
                                      (mousePos.y - p1.y) * (p2.y - p1.y)) /
                                         l2));
            Vector2f projection = p1 + t * (p2 - p1);
            if (sqrt(pow(mousePos.x - projection.x, 2) +
                     pow(mousePos.y - projection.y, 2)) < threshold)
              return e;
          }
        }
        e = e->next;
      }
      p = p->next;
    }
    return nullptr;
  }

  void InitializeAllRoutes(Grid<char> &grid, RenderWindow &window, Sprite &map,
                           RectangleShape &bg) {
    cout << "Calculating all routes..." << endl;

    // Setup Progress Info Text
    sf::Font font;
    if (!font.loadFromFile("Font/arial.ttf")) {
      cout << "Warning: Could not load Font/arial.ttf for initialization text."
           << endl;
    }
    sf::Text info;
    info.setFont(font);
    info.setCharacterSize(24);
    info.setFillColor(sf::Color::Cyan);
    info.setOutlineColor(sf::Color(0, 0, 0, 150));
    info.setOutlineThickness(2);
    info.setPosition(40, 40);

    // [NEW] Persistent storage for found paths
    sf::VertexArray masterPaths(
        sf::Triangles); // Using Triangles for compatibility with thick lines

    PortNode *currentPort = head;
    while (currentPort != nullptr) {
      RouteEdge *currentEdge = currentPort->edgeHead;
      while (currentEdge != nullptr) {
        info.setString("SCANNING WORLD NETWORK: " + currentPort->originName +
                       " -> " + currentEdge->destName);

        Vector<Vector2i> *foundPath = (Vector<Vector2i> *)FindPath(
            grid, get_Port_Coordinates(currentPort->originName),
            get_Port_Coordinates(currentEdge->destName), window, false, &map,
            &bg, &info, &masterPaths);
        if (foundPath != nullptr) {
          currentEdge->calculatedPath = *foundPath;
          GenerateSmoothPath(currentEdge, grid);

          // [NEW] Add discovered path to master list so it stays visible
          if (currentEdge->smoothVisualPath.size() > 1) {
            for (size_t i = 0; i < currentEdge->smoothVisualPath.size() - 1;
                 ++i) {
              if (std::abs(currentEdge->smoothVisualPath[i].x -
                           currentEdge->smoothVisualPath[i + 1].x) >
                  WRAP_THRESHOLD)
                continue;
              appendThickLine(masterPaths, currentEdge->smoothVisualPath[i],
                              currentEdge->smoothVisualPath[i + 1], 1.5f,
                              Color(0, 200, 255, 100));
            }
          }

          delete foundPath;
        }
        currentEdge = currentEdge->next;
      }
      currentPort = currentPort->next;
    }
  }

  Vector<string> getPortNames() {
    Vector<string> names;
    PortNode *current = head;
    while (current != nullptr) {
      names.push_back(current->originName);
      current = current->next;
    }
    return names;
  }
  Vector<string> getCompanyName() {
    Vector<string> companies;
    PortNode *currentPort = head;
    while (currentPort != nullptr) {
      RouteEdge *currentEdge = currentPort->edgeHead;
      while (currentEdge != nullptr) {
        bool exists = false;
        for (auto &c : companies)
          if (c == currentEdge->company)
            exists = true;
        if (!exists)
          companies.push_back(currentEdge->company);
        currentEdge = currentEdge->next;
      }
      currentPort = currentPort->next;
    }
    return companies;
  }
};