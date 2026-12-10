
#include <iostream>
#include <vector>
#include <queue>
#include <string>
#include <climits>
using namespace std;

const long long INF = LLONG_MAX;

// Store location details
struct Location {
    string name;
    string type;
    int fill;
    int waste;
};

// Graph using adjacency list
vector<vector<pair<int, int>>> graph;

// Store all locations
vector<Location> locations;

// Dijkstra's Algorithm
vector<long long> dijkstra(int source) {

    int n = locations.size();

    vector<long long> dist(n, INF);

    // Min priority queue
    priority_queue<
        pair<long long, int>,
        vector<pair<long long, int>>,
        greater<pair<long long, int>>
    > pq;

    dist[source] = 0;
    pq.push({0, source});

    while (!pq.empty()) {

        int u = pq.top().second;
        long long distance = pq.top().first;
        pq.pop();

        if (distance > dist[u])
            continue;

        for (auto road : graph[u]) {

            int v = road.first;
            int weight = road.second;

            if (dist[u] + weight < dist[v]) {

                dist[v] = dist[u] + weight;

                pq.push({dist[v], v});
            }
        }
    }

    return dist;
}

int main() {

    int threshold, capacity;

    // Step 1: Truck settings
    cout << "Enter bin collection threshold (%): ";
    cin >> threshold;

    cout << "Enter truck capacity (kg): ";
    cin >> capacity;

    // Step 2: Depot
    Location depot;

    cout << "Enter depot name: ";
    cin >> depot.name;

    depot.type = "depot";
    depot.fill = 0;
    depot.waste = 0;

    locations.push_back(depot);

    int depotIndex = 0;

    // Step 3: Landfill
    Location landfill;

    cout << "Enter landfill name: ";
    cin >> landfill.name;

    landfill.type = "landfill";
    landfill.fill = 0;
    landfill.waste = 0;

    locations.push_back(landfill);

    int landfillIndex = 1;

    // Step 4: Waste bins
    int n;

    cout << "Enter number of bins: ";
    cin >> n;

    for (int i = 0; i < n; i++) {

        Location bin;

        cout << "\nEnter bin name: ";
        cin >> bin.name;

        cout << "Enter fill percentage: ";
        cin >> bin.fill;

        bin.type = "bin";

        // 100% full bin = approximately 80 kg
        bin.waste = (bin.fill * 80) / 100;

        locations.push_back(bin);
    }

    // Step 5: Create graph
    int totalLocations = locations.size();

    graph.resize(totalLocations);

    int roads;

    cout << "\nEnter number of roads: ";
    cin >> roads;

    for (int i = 0; i < roads; i++) {

        int u, v, distance;

        cout << "\nEnter starting location index: ";
        cin >> u;

        cout << "Enter ending location index: ";
        cin >> v;

        cout << "Enter distance in km: ";
        cin >> distance;

        // Roads are bidirectional
        graph[u].push_back({v, distance});
        graph[v].push_back({u, distance});
    }

    // Step 6: Find shortest distances
    vector<vector<long long>> dist(totalLocations);

    for (int i = 0; i < totalLocations; i++) {
        dist[i] = dijkstra(i);
    }

    // Step 7: Find bins requiring collection
    vector<int> bins;

    cout << "\nBins requiring collection:\n";

    for (int i = 2; i < totalLocations; i++) {

        if (locations[i].fill >= threshold) {

            cout << locations[i].name << " - "
                 << locations[i].waste << " kg\n";

            if (locations[i].waste <= capacity) {
                bins.push_back(i);
            }
            else {
                cout << "Truck capacity is too small for this bin.\n";
            }
        }
    }

    if (bins.empty()) {
        cout << "\nNo bins available for collection.\n";
        return 0;
    }

    // Step 8: Create collection route
    int current = depotIndex;
    int load = 0;

    long long totalDistance = 0;

    vector<int> route;

    route.push_back(depotIndex);

    while (!bins.empty()) {

        int nearestBin = -1;
        long long minimumDistance = INF;

        // Find nearest bin
        for (int bin : bins) {

            if (dist[current][bin] < minimumDistance) {

                minimumDistance = dist[current][bin];
                nearestBin = bin;
            }
        }

        // No reachable bin
        if (nearestBin == -1 ||
            minimumDistance == INF) {
            break;
        }

        // Check truck capacity
        if (load + locations[nearestBin].waste > capacity) {

            totalDistance += dist[current][landfillIndex];

            route.push_back(landfillIndex);

            current = landfillIndex;
            load = 0;

            if (dist[current][nearestBin] == INF) {
                cout << "Cannot reach the next bin from landfill.\n";
                break;
            }
        }

        // Travel to bin
        totalDistance += dist[current][nearestBin];

        route.push_back(nearestBin);

        load += locations[nearestBin].waste;

        current = nearestBin;

        // Remove collected bin
        for (int i = 0; i < bins.size(); i++) {

            if (bins[i] == nearestBin) {

                bins.erase(bins.begin() + i);
                break;
            }
        }
    }

    // Step 9: Empty truck at landfill
    if (load > 0) {

        if (dist[current][landfillIndex] == INF) {
            cout << "Cannot reach landfill!\n";
            return 0;
        }

        totalDistance += dist[current][landfillIndex];

        route.push_back(landfillIndex);

        current = landfillIndex;
    }

    // Step 10: Return to depot
    if (dist[current][depotIndex] == INF) {
        cout << "Cannot return to depot!\n";
        return 0;
    }

    totalDistance += dist[current][depotIndex];

    route.push_back(depotIndex);

    // Step 11: Display final route
    cout << "\n========== FINAL COLLECTION ROUTE ==========\n";

    for (int location : route) {

        cout << locations[location].name;

        if (location == depotIndex)
            cout << " [DEPOT]";

        else if (location == landfillIndex)
            cout << " [LANDFILL]";

        cout << " -> ";
    }

    cout << "\n\nTotal Distance: "
         << totalDistance << " km";

    cout << "\nTotal Waste Collected: "
         << "Approximately " << load << " kg";

    cout << "\n============================================\n";

    return 0;
}
