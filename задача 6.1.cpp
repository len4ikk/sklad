#include <iostream>
#include <fstream>
#include <vector>
#include <cmath>
#include <iomanip>
#include <sstream> 
using namespace std;
struct Point {
    double x, y, z, speed, time;
};
class TrajectoryLogger {
    string filename;
    vector<Point> points;
public:
    TrajectoryLogger(string& f) : filename(f) {}

    void addPoint(double x, double y, double z, double speed, double time) {
        points.push_back({ x, y, z, speed, time });
    }
    bool saveToCSV() {
        ofstream f(filename);
        if (!f) return false;
        f << "time,x,y,z,speed\n";
        f << fixed << setprecision(1);
        for (auto& p : points)
            f << p.time << "," << p.x << "," << p.y << ","
            << p.z << "," << p.speed << "\n";
        return true;
    }
    bool loadFromCSV() {
        ifstream f(filename);
        if (!f) return false;
        points.clear();
        string line;
        getline(f, line); 
        while (getline(f, line)) {
            if (line.empty()) continue;
            Point p;
            stringstream ss(line);
            string cell;
            getline(ss, cell, ',');
            p.time = stod(cell);
            getline(ss, cell, ',');
            p.x = stod(cell);
            getline(ss, cell, ',');
            p.y = stod(cell);
            getline(ss, cell, ',');
            p.z = stod(cell);
            getline(ss, cell, ',');
            p.speed = stod(cell);
            points.push_back(p);
        }
        return true;
    }
    double calculateTotalDistance() {
        double total = 0;
        for (size_t i = 1; i < points.size(); i++) {
            double dx = points[i].x - points[i - 1].x;
            double dy = points[i].y - points[i - 1].y;
            double dz = points[i].z - points[i - 1].z;
            total += sqrt(dx * dx + dy * dy + dz * dz);
        }
        return total;
    }
    double findMaxSpeed() {
        double maxS = 0;
        for (auto& p : points)
            if (p.speed > maxS) maxS = p.speed;
        return maxS;
    }
    void printStatistics() {
        cout << "Точек загружено: " << points.size() << "\n";
        cout << "Дистанция: " << calculateTotalDistance() << " м\n";
        cout << "Макс. скорость: " << findMaxSpeed() << " м/с\n";
    }
};
int main() {
    setlocale(LC_ALL, "Russian");
    TrajectoryLogger logger("trajectory.csv");
    logger.addPoint(10.5, 20.3, 100.0, 25.0, 0.0);
    logger.addPoint(15.2, 25.1, 105.0, 27.5, 1.5);
    logger.addPoint(20.8, 30.7, 110.0, 30.0, 3.0);
    logger.saveToCSV();
    cout << "--- Данные сохранены ---\n\n";
    logger = TrajectoryLogger("trajectory.csv");
    logger.loadFromCSV();
    cout << "--- Данные загружены из файла ---\n";
    logger.printStatistics();
    return 0;
}
