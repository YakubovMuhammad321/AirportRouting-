#include <iostream>
#include <vector>
#include <map>
#include <utility>
#include <climits>
#include <queue>
#include <functional>
#include <set>
#include <algorithm>
#include <cctype>
#include <string>
#include <fstream>
#include <sstream>
#include <iomanip>
using namespace std;

using Graph = map<string, vector<pair<string, int>>>;

// Load directed flight connections from the CSV file.
bool loadGraph(const string& filename, Graph& graph) {
    ifstream file(filename);
    if (!file) {
        cout << "Unable to open " << filename << endl;
        return false;
    }

    string line;
    getline(file, line); // Skip CSV header.
    int routes = 0;

    while (getline(file, line)) {
        if (line.empty()) continue;
        stringstream ss(line);
        string origin, destination;
        int time;

        if (!getline(ss, origin, ',') ||
            !getline(ss, destination, ',') ||
            !(ss >> time) || origin.empty() ||
            destination.empty() || time < 0 || time == INT_MAX) {
            cout << "Invalid flight record: " << line << endl;
            return false;
        }

        graph[origin].push_back({destination, time});
        graph[destination]; // Include airports with no outgoing flights.
        routes++;
    }

    cout << "Airports loaded: " << graph.size() << endl;
    cout << "Flight routes loaded: " << routes << endl;
    return routes > 0;
}

// Display airport codes only, 15 per line.
void displayAirports(const Graph& graph) {
    cout << "\nAvailable airports:\n";
    int count = 0;
    for (const auto& airport : graph) {
        cout << left << setw(5) << airport.first;
        if (++count % 15 == 0) cout << '\n';
    }
    cout << "\n\nTotal airports: " << graph.size() << endl;
}

// Accept uppercase and lowercase airport codes.
void uppercase(string& code) {
    for (char& c : code) {
        c = static_cast<char>(toupper(static_cast<unsigned char>(c)));
    }
}

// Find the shortest route, optionally explaining every step.
void dijkstra(const Graph& graph, const string& start,
              const string& destination, map<string, int>& distance,
              map<string, string>& previous, bool showSteps) {
    distance.clear();
    previous.clear();
    for (const auto& airport : graph) {
        distance[airport.first] = INT_MAX;
    }
    distance[start] = 0;

    priority_queue<pair<int, string>, vector<pair<int, string>>,
                   greater<pair<int, string>>> pq;
    set<string> visited;
    pq.push({0, start});
    int step = 0;

    if (showSteps) {
        cout << "\nInitialize " << start << " to 0 and all others to infinity.\n";
    }

    while (!pq.empty()) {
        int currentDistance = pq.top().first;
        string u = pq.top().second;
        pq.pop();

        if (visited.count(u)) {
            if (showSteps) {
                cout << "Skip outdated queue entry: " << u
                     << " (" << currentDistance << " min)\n";
            }
            continue;
        }
        visited.insert(u);

        if (showSteps) {
            cout << "\nStep " << ++step << ": Select " << u
                 << " (" << currentDistance << " min, smallest in queue)\n";
        }

        // The destination's shortest distance is now finalized.
        if (u == destination) {
            if (showSteps) cout << "Destination finalized. Search complete.\n";
            break;
        }

        for (const auto& flight : graph.at(u)) {
            string v = flight.first;
            int weight = flight.second;

            if (visited.count(v)) {
                if (showSteps) cout << "  Skip " << v << ": already finalized\n";
                continue;
            }

            // Avoid integer overflow when adding travel times.
            if (currentDistance >= INT_MAX - weight) continue;
            int newDistance = currentDistance + weight;

            if (showSteps) {
                cout << "  " << u << " -> " << v << ": "
                     << currentDistance << " + " << weight << " = "
                     << newDistance << " min; old = ";
                if (distance[v] == INT_MAX) cout << "Infinity";
                else cout << distance[v];
            }

            if (newDistance < distance[v]) {
                distance[v] = newDistance;
                previous[v] = u;
                pq.push({newDistance, v});
                if (showSteps) cout << " | UPDATE, push into queue\n";
            } else if (showSteps) {
                cout << " | Keep existing distance\n";
            }
        }
    }
}

// Follow predecessors backwards, then reverse the path.
vector<string> reconstructPath(const string& start, const string& destination,
                               const map<string, string>& previous) {
    vector<string> path;
    string current = destination;
    while (current != start) {
        path.push_back(current);
        current = previous.at(current);
    }
    path.push_back(start);
    reverse(path.begin(), path.end());
    return path;
}

int main() {
    Graph graph;
    if (!loadGraph("us_flights_2025.csv", graph)) return 1;

    cout << "\n===== US Airport Routing System =====\n";
    displayAirports(graph);

    string start, destination;
    cout << "\nEnter departure airport: ";
    if (!(cin >> start)) return 0;
    cout << "Enter destination airport: ";
    if (!(cin >> destination)) return 0;
    uppercase(start);
    uppercase(destination);

    if (!graph.count(start) || !graph.count(destination)) {
        cout << "Invalid airport!\n";
        return 0;
    }

    map<string, int> distance;
    map<string, string> previous;
    dijkstra(graph, start, destination, distance, previous, false);

    if (distance[destination] == INT_MAX) {
        cout << "\nNo route available.\n";
    } else {
        vector<string> path = reconstructPath(start, destination, previous);
        cout << "\nShortest path: ";
        for (size_t i = 0; i < path.size(); i++) {
            if (i > 0) cout << " -> ";
            cout << path[i];
        }
        cout << "\nTotal time: " << distance[destination] << " minutes\n";
    }

    string answer;
    cout << "\nShow how Dijkstra chose the route? (y/n): ";
    if (cin >> answer) {
        uppercase(answer);
        if (answer == "Y" || answer == "YES") {
            cout << "\n===== Dijkstra Step-by-Step =====\n";
            dijkstra(graph, start, destination, distance, previous, true);

            if (distance[destination] != INT_MAX) {
                vector<string> path = reconstructPath(start, destination, previous);
                cout << "\nFinal route breakdown:\n";
                for (size_t i = 1; i < path.size(); i++) {
                    cout << path[i - 1] << " -> " << path[i] << ": "
                         << distance[path[i]] - distance[path[i - 1]]
                         << " min\n";
                }
                cout << "Total time: " << distance[destination] << " minutes\n";
            } else {
                cout << "No route available. Queue exhausted.\n";
            }
        }
    }
    return 0;
}
