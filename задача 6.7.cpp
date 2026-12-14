#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>
using namespace std;
class WaypointSorter {
private:
    struct Waypoint {
        int id;
        double x, y, z;
        string name;
        double distance;
    };
    vector<Waypoint> waypoints;
public:
    bool loadWaypoints(const string& filename) {
        ifstream file(filename);
        string line;
        while (getline(file, line)) {
            for (int i = 0; i < (int)line.size(); i++) {
                if (line[i] == ',') line[i] = ' ';
            }
            stringstream ss(line);
            Waypoint wp;
            ss >> wp.id >> wp.x >> wp.y >> wp.z >> wp.name;
            wp.distance = 0;
            waypoints.push_back(wp);
        }
        file.close();
        return true;
    }
    void calculateDistances(double current_x, double current_y, double current_z) {
        for (int i = 0; i < (int)waypoints.size(); i++) {
            double dx = waypoints[i].x - current_x;
            double dy = waypoints[i].y - current_y;
            double dz = waypoints[i].z - current_z;
            waypoints[i].distance = sqrt(dx * dx + dy * dy + dz * dz);
        }
    }
    void sortByDistance() {
        auto compareByDistance = [](const Waypoint& a, const Waypoint& b) {
            return a.distance < b.distance;
            };
        sort(waypoints.begin(), waypoints.end(), compareByDistance);
    }
    void saveSortedWaypoints(const string& filename) {
        ofstream file(filename);

        for (int i = 0; i < (int)waypoints.size(); i++) {
            file << waypoints[i].id << ","
                << waypoints[i].x << ","
                << waypoints[i].y << ","
                << waypoints[i].z << ","
                << waypoints[i].name << ","
                << waypoints[i].distance << "\n";
        }
        file.close();
    }
    void printWaypoints() {
        for (int i = 0; i < (int)waypoints.size(); i++) {
            cout << waypoints[i].id << " "
                << waypoints[i].name << " distance="
                << waypoints[i].distance << endl;
        }
    }
};

int main() {
    setlocale(LC_ALL, "Russian");
    WaypointSorter sorter;
    sorter.loadWaypoints("waypoints.txt");
    sorter.calculateDistances(800, 600, 1800);
    sorter.sortByDistance();
    sorter.saveSortedWaypoints("waypoints_sorted.txt");
    sorter.printWaypoints();

    return 0;
}