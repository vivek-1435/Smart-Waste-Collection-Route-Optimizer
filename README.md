# ♻️ Smart Waste Collection Planner

A C++ based project that helps plan garbage collection routes using **Data Structures and Algorithms (DSA)**.

The system finds the shortest distances between city locations, identifies garbage bins that need collection, and creates a collection route while considering the truck's carrying capacity.

## 📌 Project Overview

In cities, garbage collection trucks need to visit multiple locations to collect waste. Choosing an inefficient route can increase travel distance, fuel consumption, and collection time.

The Smart Waste Collection Planner solves this problem using Graphs, Dijkstra's Shortest Path Algorithm, Priority Queue, and Greedy Algorithm.

The main objective is to create a simple and efficient waste collection route.

## 🎯 Project Objectives

- Find the shortest distance between different locations.
- Identify garbage bins that need collection.
- Select the nearest available garbage bin.
- Manage truck waste capacity.
- Visit the landfill when the truck reaches its capacity limit.
- Calculate the total distance travelled.
- Return the truck to the starting depot.

## 🛠️ Technologies Used

| Technology | Purpose |
|---|---|
| C++ | Programming language |
| STL | Built-in data structures |
| Graph | Represent city roads |
| Vector | Store locations and routes |
| Priority Queue | Help find shortest paths |
| Dijkstra Algorithm | Calculate shortest distances |
| Greedy Algorithm | Select the nearest bin |

## 🧠 DSA Concepts Used

### 1. Graph (Adjacency List)
The city is represented as a graph.

- Vertices represent locations such as depot, landfill, and garbage bins.
- Edges represent roads.
- Weights represent distances between locations.

### 2. Dijkstra's Shortest Path Algorithm
Dijkstra's algorithm finds the shortest distance from one location to other reachable locations.

It helps the truck find the shortest road distance between collection points.

### 3. Priority Queue
A Min Priority Queue is used in Dijkstra's algorithm to process the location with the smallest known distance first.

### 4. Greedy Algorithm (Nearest Neighbor)
The Greedy approach selects the nearest uncollected garbage bin from the truck's current location.

It repeats this process until all reachable selected bins are processed.

**Note:** Greedy does not guarantee the globally shortest collection route. It provides a simple route based on locally nearest choices.

## ⚙️ How the Project Works

1. Enter the garbage collection threshold.
2. Enter the truck's maximum capacity.
3. Enter the depot name.
4. Enter the landfill name.
5. Enter the number of garbage bins.
6. Enter each bin's name and fill percentage.
7. Enter the roads connecting the locations and their distances.
8. The program calculates shortest distances using Dijkstra's algorithm.
9. It selects bins whose fill percentage meets the threshold.
10. The Greedy algorithm selects the nearest available bin.
11. The truck visits the landfill when it cannot collect the next bin without exceeding capacity.
12. Finally, the truck returns to the depot and displays the collection route.

## 📥 Sample Input

```text
Collection threshold: 60
Truck capacity: 150

Depot name: CityDepot
Landfill name: CityLandfill

Number of bins: 3

BinA
Fill percentage: 90

BinB
Fill percentage: 70

BinC
Fill percentage: 40

Number of roads: 5

Road 1: 0 2 5
Road 2: 0 3 8
Road 3: 2 3 3
Road 4: 2 1 6
Road 5: 3 1 4
```

**Location indexes:**

| Index | Location |
|---|---|
| 0 | CityDepot |
| 1 | CityLandfill |
| 2 | BinA |
| 3 | BinB |
| 4 | BinC |

Each road contains three values: starting location index, ending location index, and distance in kilometres.

## 📤 Expected Output

The program identifies:

- BinA: 90% full (72 kg).
- BinB: 70% full (56 kg).
- BinC: 40% full (ignored because it is below the threshold).

It then calculates the shortest distances and generates a collection route.

The actual route and total distance depend on the entered road network.

## 🚀 How to Run the Project

### Step 1: Install a C++ compiler

Install GCC or Clang.

### Step 2: Clone the repository

```bash
git clone https://github.com/your-username/smart-waste-collection-planner.git
```

### Step 3: Open the project folder

```bash
cd smart-waste-collection-planner
```

### Step 4: Compile the program

```bash
g++ -std=c++17 main.cpp -o waste_planner
```

### Step 5: Run the program

```bash
./waste_planner
```

On Windows:

```bash
waste_planner.exe
```

## ⏱️ Time Complexity

Let:

- V = Number of locations.
- E = Number of roads.
- B = Number of garbage bins selected for collection.

| Algorithm | Time Complexity |
|---|---|
| Graph creation | O(V + E) |
| Dijkstra with Priority Queue | O((V + E) log V) |
| All-pairs Dijkstra | O(V(V + E) log V) |
| Greedy route selection | O(B²) |

## 🌟 Key Features

- Shortest path calculation.
- Automatic bin selection based on fill percentage.
- Truck capacity management.
- Nearest-bin selection.
- Landfill visits.
- Total route distance calculation.
- Interactive console-based input.

## ⚠️ Current Limitations

- The project uses manually entered road distances.
- Bin waste is estimated based on fill percentage.
- The truck follows a Greedy route, which may not be globally optimal.
- The project does not use real-time GPS or IoT sensors.
- The current implementation is a console-based application.
- Unreachable locations and invalid input require additional validation.

## 🔮 Future Improvements

- Integrate Google Maps API for real-world road distances.
- Add GPS-based truck tracking.
- Connect IoT sensors to garbage bins.
- Develop a web-based dashboard.
- Add multiple garbage collection trucks.
- Implement advanced route optimization algorithms.
- Store collection records in a database.

## 👨‍💻 Project Information

**Project Name:** Smart Waste Collection Planner

**Programming Language:** C++

**Project Domain:** Data Structures and Algorithms

**Main Algorithms:** Dijkstra's Shortest Path and Greedy Nearest Neighbor

**Project Type:** Console-Based Application

---

**Conclusion
