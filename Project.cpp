/*
    Smart Waste Collection Planner - INDUSTRY GRADE
    ================================================
    DSA used: Graph (adjacency list), Dijkstra (binary heap),
              Clarke-Wright Savings Algorithm,
              2-opt Local Search Improvement,
              Greedy Nearest Neighbor (baseline only)

*/

#include <iostream>
#include <string>
#include <sstream>
#include <algorithm>
#include <vector>
#include <map>
#include <climits>
using namespace std;

#define INF LLONG_MAX / 2

// -------------------------------------------------------
//  Graph structures (Adjacency List)
// -------------------------------------------------------

struct Edge {
    int to;
    int weight;
    Edge* next;
    
    Edge(int t, int w) : to(t), weight(w), next(nullptr) {}
};

struct Graph {
    Edge** adj;
    int vertices;
    
    Graph(int v) : vertices(v) {
        adj = new Edge*[v];
        for (int i = 0; i < v; i++) {
            adj[i] = nullptr;
        }
    }
    
    ~Graph() {
        for (int i = 0; i < vertices; i++) {
            Edge* current = adj[i];
            while (current) {
                Edge* temp = current;
                current = current->next;
                delete temp;
            }
        }
        delete[] adj;
    }
    
    void addEdge(int u, int v, int w) {
        Edge* edge1 = new Edge(v, w);
        edge1->next = adj[u];
        adj[u] = edge1;
        
        Edge* edge2 = new Edge(u, w);
        edge2->next = adj[v];
        adj[v] = edge2;
    }
    
    long long getWeight(int u, int v) {
        Edge* current = adj[u];
        while (current) {
            if (current->to == v) return current->weight;
            current = current->next;
        }
        return INF;
    }
};

// -------------------------------------------------------
//  Binary Min-Heap for Dijkstra
// -------------------------------------------------------

struct HeapNode {
    int vertex;
    long long dist;
};

class MinHeap {
private:
    HeapNode* heap;
    int* pos;
    int capacity;
    int size;
    
    void swap(int i, int j) {
        HeapNode temp = heap[i];
        heap[i] = heap[j];
        heap[j] = temp;
        pos[heap[i].vertex] = i;
        pos[heap[j].vertex] = j;
    }
    
    void heapifyUp(int idx) {
        while (idx > 0 && heap[idx].dist < heap[(idx - 1) / 2].dist) {
            swap(idx, (idx - 1) / 2);
            idx = (idx - 1) / 2;
        }
    }
    
    void heapifyDown(int idx) {
        int smallest = idx;
        int left = 2 * idx + 1;
        int right = 2 * idx + 2;
        
        if (left < size && heap[left].dist < heap[smallest].dist)
            smallest = left;
        if (right < size && heap[right].dist < heap[smallest].dist)
            smallest = right;
        
        if (smallest != idx) {
            swap(idx, smallest);
            heapifyDown(smallest);
        }
    }
    
public:
    MinHeap(int cap) : capacity(cap), size(0) {
        heap = new HeapNode[cap];
        pos = new int[cap];
        for (int i = 0; i < cap; i++) pos[i] = -1;
    }
    
    ~MinHeap() {
        delete[] heap;
        delete[] pos;
    }
    
    bool isEmpty() { return size == 0; }
    bool inHeap(int v) { return pos[v] != -1; }
    
    void insert(int v, long long dist) {
        if (size >= capacity) return;
        heap[size] = {v, dist};
        pos[v] = size;
        size++;
        heapifyUp(size - 1);
    }
    
    HeapNode extractMin() {
        HeapNode min = heap[0];
        pos[min.vertex] = -1;
        
        heap[0] = heap[size - 1];
        pos[heap[0].vertex] = 0;
        size--;
        heapifyDown(0);
        
        return min;
    }
    
    void decreaseKey(int v, long long newDist) {
        int idx = pos[v];
        if (idx != -1 && newDist < heap[idx].dist) {
            heap[idx].dist = newDist;
            heapifyUp(idx);
        }
    }
};

// -------------------------------------------------------
//  Core Data Structures
// -------------------------------------------------------

struct Location {
    string name;
    string type;      // "depot", "bin", "dump"
    int    fill;      // fill % (0-100)
    int    wasteKg;   // estimated kg when collected
};

struct SPResult {
    long long* dist;
    int* parent;
    int size;
    
    SPResult(int n) {
        dist = new long long[n];
        parent = new int[n];
        size = n;
        for (int i = 0; i < n; i++) {
            dist[i] = INF;
            parent[i] = -1;
        }
    }
    
    ~SPResult() {
        delete[] dist;
        delete[] parent;
    }
};

struct Route {
    vector<int> stops;
    long long totalKm;
    int totalWaste;
    int dumpVisits;
    
    Route() : totalKm(0), totalWaste(0), dumpVisits(0) {}
};

// -------------------------------------------------------
//  Globals
// -------------------------------------------------------

vector<Location> locs;
Graph* cityGraph = nullptr;
long long** bestDist = nullptr;
int** bestParent = nullptr;

int depotIdx = -1;
int dumpIdx  = -1;

int fillThreshold;
int truckCapacity;

// -------------------------------------------------------
//  All-Pairs Matrix Management
// -------------------------------------------------------

void allocateAllPairs(int size) {
    bestDist = new long long*[size];
    bestParent = new int*[size];
    
    for (int i = 0; i < size; i++) {
        bestDist[i] = new long long[size];
        bestParent[i] = new int[size];
        for (int j = 0; j < size; j++) {
            bestDist[i][j] = (i == j) ? 0 : INF;
            bestParent[i][j] = -1;
        }
    }
}

void freeAllPairs(int size) {
    if (bestDist) {
        for (int i = 0; i < size; i++) {
            delete[] bestDist[i];
            delete[] bestParent[i];
        }
        delete[] bestDist;
        delete[] bestParent;
        bestDist = nullptr;
        bestParent = nullptr;
    }
}

// -------------------------------------------------------
//  Location & Road Management
// -------------------------------------------------------

int addLoc(string name, string type, int fill = 0) {
    Location loc;
    loc.name = name;
    loc.type = type;
    loc.fill = fill;
    loc.wasteKg = (type == "bin") ? (fill * 80) / 100 : 0;
    locs.push_back(loc);
    return locs.size() - 1;
}

void addRoad(int u, int v, int km) {
    if (!cityGraph) {
        cityGraph = new Graph(locs.size());
    }
    
    if (u >= cityGraph->vertices || v >= cityGraph->vertices) {
        int newSize = max(u, v) + 1;
        Graph* newGraph = new Graph(newSize);
        
        for (int i = 0; i < cityGraph->vertices; i++) {
            Edge* current = cityGraph->adj[i];
            while (current) {
                if (current->to > i) {
                    newGraph->addEdge(i, current->to, current->weight);
                }
                current = current->next;
            }
        }
        
        delete cityGraph;
        cityGraph = newGraph;
    }
    
    cityGraph->addEdge(u, v, km);
}

// -------------------------------------------------------
//  Dijkstra with Binary Heap O(E log V)
// -------------------------------------------------------

SPResult dijkstra(int src) {
    int V = locs.size();
    SPResult sp(V);
    
    if (!cityGraph || src >= V) return sp;
    
    MinHeap heap(V);
    
    sp.dist[src] = 0;
    heap.insert(src, 0);
    
    while (!heap.isEmpty()) {
        HeapNode minNode = heap.extractMin();
        int u = minNode.vertex;
        
        if (minNode.dist > sp.dist[u]) continue;
        
        Edge* current = cityGraph->adj[u];
        while (current) {
            int v = current->to;
            long long newDist = sp.dist[u] + current->weight;
            
            if (newDist < sp.dist[v]) {
                sp.dist[v] = newDist;
                sp.parent[v] = u;
                
                if (heap.inHeap(v)) {
                    heap.decreaseKey(v, newDist);
                } else {
                    heap.insert(v, newDist);
                }
            }
            
            current = current->next;
        }
    }
    
    return sp;
}

void buildAllPairs() {
    int V = locs.size();
    allocateAllPairs(V);
    
    cout << "\n  Computing all-pairs shortest paths...\n";
    
    for (int i = 0; i < V; i++) {
        SPResult sp = dijkstra(i);
        for (int j = 0; j < V; j++) {
            bestDist[i][j] = sp.dist[j];
            bestParent[i][j] = sp.parent[j];
        }
    }
    
    cout << "  Done!\n";
}

void printPath(int src, int dst) {
    if (src == dst) {
        cout << locs[src].name;
        return;
    }
    if (bestParent[src][dst] == -1 || bestDist[src][dst] >= INF) {
        cout << "(no path)";
        return;
    }
    
    vector<int> path;
    int cur = dst;
    while (cur != -1) {
        path.push_back(cur);
        cur = bestParent[src][cur];
    }
    
    for (int i = path.size() - 1; i >= 0; i--) {
        cout << locs[path[i]].name;
        if (i > 0) cout << " -> ";
    }
}

// -------------------------------------------------------
//  GREEDY NEAREST NEIGHBOR (Baseline Only)
// -------------------------------------------------------

Route solveGreedy(vector<int>& bins) {
    Route route;
    int B = bins.size();
    
    if (B == 0) return route;
    
    bool* done = new bool[B]();
    int load = 0;
    int curPos = depotIdx;
    int remaining = B;
    
    route.stops.push_back(depotIdx);
    
    while (remaining > 0) {
        int nearIdx = -1;
        long long nearDist = INF;
        
        for (int i = 0; i < B; i++) {
            if (!done[i] && bestDist[curPos][bins[i]] < nearDist) {
                nearDist = bestDist[curPos][bins[i]];
                nearIdx = i;
            }
        }
        
        if (nearIdx == -1) break;
        
        int b = bins[nearIdx];
        
        if (load + locs[b].wasteKg > truckCapacity) {
            route.totalKm += bestDist[curPos][dumpIdx];
            route.stops.push_back(dumpIdx);
            route.dumpVisits++;
            load = 0;
            curPos = dumpIdx;
        }
        
        route.totalKm += bestDist[curPos][b];
        route.stops.push_back(b);
        load += locs[b].wasteKg;
        route.totalWaste += locs[b].wasteKg;
        done[nearIdx] = true;
        curPos = b;
        remaining--;
    }
    
    if (load > 0) {
        route.totalKm += bestDist[curPos][dumpIdx];
        route.stops.push_back(dumpIdx);
        curPos = dumpIdx;
        route.dumpVisits++;
    }
    
    route.totalKm += bestDist[curPos][depotIdx];
    route.stops.push_back(depotIdx);
    
    delete[] done;
    return route;
}

// -------------------------------------------------------
//  CLARKE-WRIGHT SAVINGS ALGORITHM
// -------------------------------------------------------

struct SavingsElement {
    int i, j;
    long long saving;
    
    bool operator<(const SavingsElement& other) const {
        return saving > other.saving;
    }
};

Route solveClarkeWright(vector<int>& bins) {
    int B = bins.size();
    Route route;
    
    if (B == 0) return route;
    
    // Step 1: Calculate savings for all pairs
    vector<SavingsElement> savings;
    for (int i = 0; i < B; i++) {
        for (int j = i + 1; j < B; j++) {
            if (bestDist[bins[i]][bins[j]] < INF) {
                long long saving = bestDist[depotIdx][bins[i]] + 
                                 bestDist[depotIdx][bins[j]] - 
                                 bestDist[bins[i]][bins[j]];
                if (saving > 0) {
                    savings.push_back({i, j, saving});
                }
            }
        }
    }
    
    // Step 2: Sort savings in descending order
    sort(savings.begin(), savings.end());
    
    // Step 3: Initialize each bin as its own route
    vector<vector<int>> routes;
    vector<int> route_loads;
    for (int i = 0; i < B; i++) {
        routes.push_back({i});
        route_loads.push_back(locs[bins[i]].wasteKg);
    }
    
    // Step 4: Merge routes based on savings
    for (auto& s : savings) {
        int route_i = -1, route_j = -1;
        int pos_i = -1, pos_j = -1;
        
        // Find which routes contain i and j
        for (int r = 0; r < routes.size(); r++) {
            for (int p = 0; p < routes[r].size(); p++) {
                if (routes[r][p] == s.i) {
                    route_i = r;
                    pos_i = p;
                }
                if (routes[r][p] == s.j) {
                    route_j = r;
                    pos_j = p;
                }
            }
        }
        
        // Can only merge different routes at endpoints
        if (route_i != route_j && route_i != -1 && route_j != -1) {
            bool i_endpoint = (pos_i == 0 || pos_i == routes[route_i].size() - 1);
            bool j_endpoint = (pos_j == 0 || pos_j == routes[route_j].size() - 1);
            
            if (i_endpoint && j_endpoint) {
                int combined_load = route_loads[route_i] + route_loads[route_j];
                
                // Only merge if combined load fits truck capacity
                if (combined_load <= truckCapacity) {
                    vector<int> merged;
                    
                    // Four possible merge orientations
                    if (pos_i == 0 && pos_j == routes[route_j].size() - 1) {
                        merged = routes[route_j];
                        merged.insert(merged.end(), routes[route_i].begin(), routes[route_i].end());
                    } else if (pos_i == routes[route_i].size() - 1 && pos_j == 0) {
                        merged = routes[route_i];
                        merged.insert(merged.end(), routes[route_j].begin(), routes[route_j].end());
                    } else if (pos_i == 0 && pos_j == 0) {
                        merged = routes[route_i];
                        reverse(merged.begin(), merged.end());
                        merged.insert(merged.end(), routes[route_j].begin(), routes[route_j].end());
                    } else {
                        merged = routes[route_i];
                        merged.insert(merged.end(), routes[route_j].rbegin(), routes[route_j].rend());
                    }
                    
                    // Remove old routes (higher index first)
                    int max_r = max(route_i, route_j);
                    int min_r = min(route_i, route_j);
                    routes.erase(routes.begin() + max_r);
                    routes.erase(routes.begin() + min_r);
                    route_loads.erase(route_loads.begin() + max_r);
                    route_loads.erase(route_loads.begin() + min_r);
                    
                    // Add merged route
                    routes.push_back(merged);
                    route_loads.push_back(combined_load);
                }
            }
        }
    }
    
    // Step 5: Build final route from merged routes
    route.stops.push_back(depotIdx);
    int cur = depotIdx;
    int cur_load = 0;
    
    for (auto& route_segment : routes) {
        for (int bin_idx : route_segment) {
            int bin = bins[bin_idx];
            int waste = locs[bin].wasteKg;
            
            // Check if we need to dump before collecting
            if (cur_load + waste > truckCapacity) {
                route.totalKm += bestDist[cur][dumpIdx];
                route.stops.push_back(dumpIdx);
                route.dumpVisits++;
                cur = dumpIdx;
                cur_load = 0;
            }
            
            // Collect the bin
            route.totalKm += bestDist[cur][bin];
            route.stops.push_back(bin);
            route.totalWaste += waste;
            cur_load += waste;
            cur = bin;
        }
    }
    
    // Step 6: Final dump and return to depot
    if (cur_load > 0) {
        route.totalKm += bestDist[cur][dumpIdx];
        route.stops.push_back(dumpIdx);
        cur = dumpIdx;
        route.dumpVisits++;
    }
    
    route.totalKm += bestDist[cur][depotIdx];
    route.stops.push_back(depotIdx);
    
    return route;
}

// -------------------------------------------------------
//  2-OPT LOCAL SEARCH IMPROVEMENT
// -------------------------------------------------------

void improveRoute2Opt(Route& route) {
    if (route.stops.size() < 4) return;
    
    bool improved = true;
    int iterations = 0;
    int max_iterations = 1000;
    
    while (improved && iterations < max_iterations) {
        improved = false;
        iterations++;
        
        // Try all possible 2-opt swaps
        for (int i = 1; i < route.stops.size() - 2; i++) {
            for (int j = i + 1; j < route.stops.size() - 1; j++) {
                int a = route.stops[i-1];
                int b = route.stops[i];
                int c = route.stops[j];
                int d = route.stops[j+1];
                
                // Calculate current distance for these edges
                long long old_dist = bestDist[a][b] + bestDist[c][d];
                // Calculate new distance if we reverse the segment
                long long new_dist = bestDist[a][c] + bestDist[b][d];
                
                // If 2-opt swap improves the route, apply it
                if (new_dist < old_dist) {
                    // Reverse the segment between i and j
                    reverse(route.stops.begin() + i, route.stops.begin() + j + 1);
                    
                    // Recalculate total distance
                    route.totalKm = 0;
                    for (int k = 1; k < route.stops.size(); k++) {
                        route.totalKm += bestDist[route.stops[k-1]][route.stops[k]];
                    }
                    
                    improved = true;
                    break;
                }
            }
            if (improved) break;
        }
    }
}

// -------------------------------------------------------
//  Route Comparison & Analysis
// -------------------------------------------------------

struct RouteComparison {
    long long greedyKm;
    long long cwKm;
    long long cw2optKm;
    double improvementOverGreedy;
    double fuelSaved;
    double fuelCostSaved;  // assuming $1.50 per litre
};

RouteComparison compareRoutes(vector<int>& bins) {
    RouteComparison comp;
    
    cout << "\n  Computing routes...\n";
    
    // 1. Greedy Baseline
    Route greedy = solveGreedy(bins);
    comp.greedyKm = greedy.totalKm;
    cout << "  Greedy NNA: " << comp.greedyKm << " km\n";
    
    // 2. Clarke-Wright
    Route cw = solveClarkeWright(bins);
    comp.cwKm = cw.totalKm;
    cout << "  Clarke-Wright: " << comp.cwKm << " km\n";
    
    // 3. Clarke-Wright + 2-opt
    improveRoute2Opt(cw);
    comp.cw2optKm = cw.totalKm;
    cout << "  CW + 2-opt: " << comp.cw2optKm << " km\n";
    
    // Calculate improvements
    if (comp.greedyKm > 0) {
        comp.improvementOverGreedy = ((double)(comp.greedyKm - comp.cw2optKm) / comp.greedyKm) * 100.0;
        comp.fuelSaved = (comp.greedyKm - comp.cw2optKm) / 8.0;  // 8 km per litre
        comp.fuelCostSaved = comp.fuelSaved * 1.50;  // $1.50 per litre
    } else {
        comp.improvementOverGreedy = 0;
        comp.fuelSaved = 0;
        comp.fuelCostSaved = 0;
    }
    
    return comp;
}

// -------------------------------------------------------
//  Input Helpers
// -------------------------------------------------------

static string tokenBuf;

static string nextToken() {
    while (true) {
        istringstream ss(tokenBuf);
        string tok;
        if (ss >> tok) {
            string rest;
            getline(ss, rest);
            size_t s = rest.find_first_not_of(" \t");
            tokenBuf = (s == string::npos) ? "" : rest.substr(s);
            return tok;
        }
        if (!getline(cin, tokenBuf)) { 
            tokenBuf = ""; 
            return ""; 
        }
    }
}

int readInt(const string& prompt) {
    while (true) {
        cout << prompt;
        string tok = nextToken();
        if (!tok.empty()) {
            try {
                size_t pos;
                int val = stoi(tok, &pos);
                if (pos == tok.size()) return val;
            } catch (...) {}
        }
        cout << "  Invalid number, try again: ";
    }
}

int readIntRange(const string& prompt, int lo, int hi) {
    while (true) {
        int val = readInt(prompt);
        if (val >= lo && val <= hi) return val;
        cout << "  Must be between " << lo << " and " << hi << ", try again\n";
    }
}

string readLine(const string& prompt) {
    tokenBuf = "";
    string s;
    cout << prompt;
    getline(cin, s);
    size_t start = s.find_first_not_of(' ');
    return (start == string::npos) ? "" : s.substr(start);
}

// -------------------------------------------------------
//  Display Functions
// -------------------------------------------------------

void printDivider(char c, int len) {
    for (int i = 0; i < len; i++) cout << c;
    cout << "\n";
}

void showSummary() {
    cout << "\n";
    printDivider('=', 50);
    cout << "  CITY LAYOUT SUMMARY\n";
    printDivider('=', 50);
    cout << "  Locations: " << locs.size() << "\n";
    cout << "  Depot: " << locs[depotIdx].name << "\n";
    cout << "  Landfill: " << locs[dumpIdx].name << "\n\n";
    
    cout << "  Bins:\n";
    for (int i = 0; i < locs.size(); i++) {
        if (locs[i].type != "bin") continue;
        cout << "    [" << i << "] " << locs[i].name
             << " -- " << locs[i].fill << "% full (~" 
             << locs[i].wasteKg << " kg)\n";
    }
    printDivider('-', 50);
}

void showBinStatus() {
    cout << "\n";
    printDivider('=', 50);
    cout << "  BIN FILL LEVELS (threshold = " << fillThreshold << "%)\n";
    printDivider('=', 50);
    
    for (int i = 0; i < locs.size(); i++) {
        if (locs[i].type != "bin") continue;
        
        int filled = (locs[i].fill * 20) / 100;
        cout << "  " << locs[i].name << "\n  [";
        for (int b = 0; b < 20; b++)
            cout << (b < filled ? '#' : ' ');
        cout << "]  " << locs[i].fill << "%";
        
        if (locs[i].fill >= fillThreshold)
            cout << "  --> COLLECT";
        cout << "\n\n";
    }
}

void showRoute(Route& r, string title) {
    cout << "\n";
    printDivider('=', 55);
    cout << "  " << title << "\n";
    printDivider('=', 55);
    
    long long cumKm = 0;
    for (int i = 0; i < r.stops.size(); i++) {
        int loc = r.stops[i];
        
        long long step = 0;
        if (i > 0) {
            step = bestDist[r.stops[i-1]][loc];
            cumKm += step;
        }
        
        if (locs[loc].type == "depot")
            cout << "  [DEPOT] ";
        else if (locs[loc].type == "dump")
            cout << "  [DUMP]  ";
        else
            cout << "  [BIN]   ";
        
        cout << locs[loc].name;
        
        if (i > 0) cout << "  (+" << step << " km, total: " << cumKm << " km)";
        if (locs[loc].type == "bin") cout << "  collected ~" << locs[loc].wasteKg << " kg";
        if (locs[loc].type == "dump" && i > 0) cout << "  [emptied]";
        cout << "\n";
        
        if (i > 0 && bestDist[r.stops[i-1]][loc] < INF) {
            cout << "             road: ";
            printPath(r.stops[i-1], loc);
            cout << "\n\n";
        }
    }
    
    printDivider('-', 55);
    cout << "  Total distance: " << r.totalKm << " km\n";
    cout << "  Total waste: " << r.totalWaste << " kg\n";
    cout << "  Mid-route dumps: " << r.dumpVisits << "\n";
    cout << "  Fuel estimate: " << (double)r.totalKm / 8.0 << " litres\n";
    printDivider('=', 55);
}

void showComparison(RouteComparison& comp) {
    cout << "\n";
    printDivider('=', 60);
    cout << "  ROUTE OPTIMIZATION COMPARISON\n";
    printDivider('=', 60);
    
    cout << "\n  Algorithm               Distance    vs Greedy\n";
    printDivider('-', 60);
    
    cout << "  Greedy NNA              " << comp.greedyKm << " km     (baseline)\n";
    cout << "  Clarke-Wright           " << comp.cwKm << " km     ";
    if (comp.cwKm < comp.greedyKm) {
        double imp = ((double)(comp.greedyKm - comp.cwKm) / comp.greedyKm) * 100.0;
        cout << "(-" << imp << "%)";
    }
    cout << "\n";
    
    cout << "  CW + 2-opt              " << comp.cw2optKm << " km     ";
    if (comp.cw2optKm < comp.greedyKm) {
        cout << "(-" << comp.improvementOverGreedy << "%)";
    }
    cout << "\n\n";
    
    printDivider('-', 60);
    cout << "  IMPROVEMENT ANALYSIS (CW + 2-opt vs Greedy)\n";
    printDivider('-', 60);
    
    if (comp.improvementOverGreedy > 0) {
        cout << "  Distance reduction:     " 
             << (comp.greedyKm - comp.cw2optKm) << " km\n";
        cout << "  Improvement:            " 
             << comp.improvementOverGreedy << "%\n";
        cout << "  Fuel saved:             " 
             << comp.fuelSaved << " litres\n";
        cout << "  Cost saved:             $" 
             << comp.fuelCostSaved << " (at $1.50/L)\n";
        
        // Annual projection (assuming daily collection)
        cout << "\n  ANNUAL PROJECTION (365 days)\n";
        cout << "  Yearly distance saved:  " 
             << (comp.greedyKm - comp.cw2optKm) * 365 << " km\n";
        cout << "  Yearly fuel saved:      " 
             << comp.fuelSaved * 365 << " litres\n";
        cout << "  Yearly cost saved:      $" 
             << comp.fuelCostSaved * 365 << "\n";
    } else {
        cout << "  No improvement over greedy baseline.\n";
    }
    
    printDivider('=', 60);
}

// -------------------------------------------------------
//  Reachability Check
// -------------------------------------------------------

bool checkReachability(vector<int>& todaysBins) {
    bool ok = true;
    
    if (bestDist[depotIdx][dumpIdx] >= INF) {
        cout << "\n  ERROR: No path from depot to landfill!\n";
        ok = false;
    }
    
    for (int b : todaysBins) {
        if (bestDist[depotIdx][b] >= INF) {
            cout << "\n  WARNING: " << locs[b].name 
                 << " unreachable from depot!\n";
            ok = false;
        }
        if (bestDist[b][dumpIdx] >= INF) {
            cout << "\n  WARNING: No path from " << locs[b].name 
                 << " to landfill!\n";
            ok = false;
        }
    }
    
    return ok;
}

// -------------------------------------------------------
//  City Setup
// -------------------------------------------------------

void setupCity() {
    cout << "\n--- Step 1: Truck settings ---\n";
    fillThreshold = readIntRange("  Fill threshold % (bins >= this get collected): ", 1, 100);
    truckCapacity = readIntRange("  Truck capacity in kg (e.g., 500): ", 1, 99999);
    
    cout << "\n--- Step 2: Depot ---\n";
    string depotName = readLine("  Depot name: ");
    depotIdx = addLoc(depotName, "depot");
    
    cout << "\n--- Step 3: Landfill ---\n";
    string dumpName = readLine("  Landfill name: ");
    dumpIdx = addLoc(dumpName, "dump");
    
    cout << "\n--- Step 4: Bins ---\n";
    int numBins = readIntRange("  Number of bins: ", 1, 999);
    
    for (int b = 0; b < numBins; b++) {
        cout << "\n  Bin " << (b + 1) << ":\n";
        string bname = readLine("    Name: ");
        int fill = readIntRange("    Fill level % (0-100): ", 0, 100);
        addLoc(bname, "bin", fill);
    }
    
    cout << "\n--- Step 5: Roads ---\n";
    cout << "  Locations:\n";
    for (int i = 0; i < locs.size(); i++)
        cout << "    [" << i << "] " << locs[i].name << " (" << locs[i].type << ")\n";
    
    int numRoads = readIntRange("\n  Number of roads: ", 1, 9999);
    
    for (int r = 0; r < numRoads; r++) {
        cout << "\n  Road " << (r + 1) << ":\n";
        int u = readIntRange("    From index: ", 0, locs.size() - 1);
        int v = readIntRange("    To index: ", 0, locs.size() - 1);
        int km = readIntRange("    Distance (km): ", 1, 99999);
        
        if (u == v) {
            cout << "    Same node, skipping\n";
        } else {
            addRoad(u, v, km);
            cout << "    Added: " << locs[u].name << " <--> " << locs[v].name << "\n";
        }
    }
}

// -------------------------------------------------------
//  Main
// -------------------------------------------------------

int main() {
    printDivider('=', 60);
    cout << "   SMART WASTE COLLECTION PLANNER\n";
    cout << "   Industry-Grade Route Optimization\n";
    cout << "   Clarke-Wright + 2-opt Local Search\n";
    printDivider('=', 60);
    cout << "\n";
    cout << "  Algorithms:\n";
    cout << "     Dijkstra with Binary Heap (O(E log V))\n";
    cout << "     Clarke-Wright Savings (O(N² log N))\n";
    cout << "     2-opt Local Search Improvement\n";
    cout << "     Greedy NNA (baseline comparison)\n";
    cout << "\n  Scalable to hundreds/thousands of locations\n";
    cout << "  Adjacency list for memory efficiency\n";
    cout << "\n";
    
    setupCity();
    showSummary();
    showBinStatus();
    
    // Find bins to collect
    vector<int> todaysBins;
    cout << "\n  Bins for collection:\n";
    for (int i = 0; i < locs.size(); i++) {
        if (locs[i].type == "bin" && locs[i].fill >= fillThreshold) {
            todaysBins.push_back(i);
            cout << "    -> " << locs[i].name << " (" << locs[i].fill 
                 << "%, ~" << locs[i].wasteKg << " kg)\n";
        }
    }
    
    if (todaysBins.empty()) {
        cout << "\n  No bins need collection. Done!\n";
        return 0;
    }
    
    int totalWaste = 0;
    for (int b : todaysBins) totalWaste += locs[b].wasteKg;
    cout << "  Total: " << todaysBins.size() << " bins, ~" << totalWaste << " kg\n";
    
    // Compute shortest paths
    buildAllPairs();
    
    if (!checkReachability(todaysBins)) {
        freeAllPairs(locs.size());
        delete cityGraph;
        return 1;
    }
    
    // Run comparison
    RouteComparison comparison = compareRoutes(todaysBins);
    
    // Show best route (CW + 2-opt)
    Route bestRoute = solveClarkeWright(todaysBins);
    improveRoute2Opt(bestRoute);
    showRoute(bestRoute, "BEST ROUTE (Clarke-Wright + 2-opt)");
    
    // Show comparison
    showComparison(comparison);
    
    cout << "\n  All done! Optimal route computed.\n\n";
    
    // Cleanup
    freeAllPairs(locs.size());
    delete cityGraph;
    
    return 0;
}