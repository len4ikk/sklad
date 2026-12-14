#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <cmath>
using namespace std;
class Waypoint {
public:
    int id;
    double x, y, z;
    double speed;
    string desc;
    Waypoint() {
        id = 0;
        x = 0; y = 0; z = 0;
        speed = 0;
        desc = "";
    }
    Waypoint(int i, double xx, double yy, double zz,
        double sp, string d) {
        id = i;
        x = xx; y = yy; z = zz;
        speed = sp;
        desc = d;
    }
};
class WaypointManager {
private:
    vector<Waypoint> points;
    string filename;
    int currentIndex;
public:
    WaypointManager(string file) {
        filename = file;
        currentIndex = 0;
    }
    void addWaypoint(int id, double x, double y, double z,
        double speed, string desc) {
        Waypoint wp(id, x, y, z, speed, desc);
        points.push_back(wp);
    }
    bool loadRoute() {
        ifstream file(filename);
        if (!file.is_open()) {
            cout << "Не удалось открыть файл: " << filename << endl;
            return false;
        }
        points.clear();
        currentIndex = 0;
        string line;
        while (getline(file, line)) {
            if (line == "") continue;
            for (int i = 0; i < (int)line.size(); i++) {
                if (line[i] == ',') line[i] = ' ';
            }
            stringstream ss(line);
            int id;
            double x, y, z, speed;
            string desc;

            if (ss >> id >> x >> y >> z >> speed >> desc) {
                Waypoint wp(id, x, y, z, speed, desc);
                points.push_back(wp);
            }
        }
        file.close();
        cout << "Маршрут загружен: " << points.size() << " точек" << endl;
        return true;
    }
    bool saveRoute() {
        ofstream file(filename);
        if (!file.is_open()) {
            cout << "Не удалось открыть файл для записи" << endl;
            return false;
        }
        for (int i = 0; i < (int)points.size(); i++) {
            file << points[i].id << ","
                << points[i].x << ","
                << points[i].y << ","
                << points[i].z << ","
                << points[i].speed << ","
                << points[i].desc << "\n";
        }
        file.close();
        return true;
    }
    double calculateTotalDistance() {
        double total = 0;
        for (int i = 0; i + 1 < (int)points.size(); i++) {
            double dx = points[i + 1].x - points[i].x;
            double dy = points[i + 1].y - points[i].y;
            double dz = points[i + 1].z - points[i].z;
            total = total + sqrt(dx * dx + dy * dy + dz * dz);
        }
        return total;
    }
    Waypoint getNextWaypoint() {
        if (points.size() == 0) {
            Waypoint empty;
            return empty;
        }
        int next = currentIndex + 1;
        if (next >= (int)points.size()) {
            next = (int)points.size() - 1;
        }
        return points[next];
    }
    Waypoint getCurrentWaypoint() {
        if (points.size() == 0) {
            Waypoint empty;
            return empty;
        }
        return points[currentIndex];
    }
    bool checkWaypointReached(double x, double y, double z) {
        if (points.size() == 0) return false;

        double dx = x - points[currentIndex].x;
        double dy = y - points[currentIndex].y;
        double dz = z - points[currentIndex].z;
        double dist = sqrt(dx * dx + dy * dy + dz * dz);
        if (dist <= 5.0) {
            if (currentIndex + 1 < (int)points.size()) {
                currentIndex = currentIndex + 1;
            }
            return true;
        }
        return false;
    }
};
int main() {
    setlocale(LC_ALL, "Russian");
    WaypointManager manager("waypoints.txt");
    manager.loadRoute();
    double total = manager.calculateTotalDistance();
    cout << "Общее расстояние: ";
    cout << (int)total << ".";
    cout << (int)((total - (int)total) * 10);
    cout << " метров" << endl;
    Waypoint cur = manager.getCurrentWaypoint();
    cout << "Текущая точка: " << cur.desc
        << " (" << cur.x << ", " << cur.y << ", " << cur.z << ")" << endl;
    Waypoint next = manager.getNextWaypoint();
    cout << "Следующая точка: " << next.desc
        << " (" << next.x << ", " << next.y << ", " << next.z << ")" << endl;
    return 0;
}