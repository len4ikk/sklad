#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
using namespace std;
class Target {
public:
    int id;
    string name;
    double x, y, z;
    double priority;
    double distance;
    Target(int i, string n, double xx, double yy, double zz,
        double pr, double dist) {
        id = i;
        name = n;
        x = xx;
        y = yy;
        z = zz;
        priority = pr;
        distance = dist;
    }
    void print() {
        cout << "ID: " << id
            << ", " << name
            << ", Position: (" << x << ", " << y << ", " << z << ")"
            << ", Priority: " << priority
            << ", Distance: " << distance << endl;
    }
};
class TargetManager {
private:
    vector<Target> targets;
    string filename;
public:
    TargetManager(string file) {
        filename = file;
    }
    void addTarget(int id, string name, double x, double y, double z,
        double priority, double distance) {
        Target t(id, name, x, y, z, priority, distance);
        targets.push_back(t);
    }
    bool removeTarget(int target_id) {
        for (int i = 0; i < (int)targets.size(); i++) {
            if (targets[i].id == target_id) {
                targets.erase(targets.begin() + i);
                return true;
            }
        }
        return false;
    }
    void printTargets() {
        cout << "Цели в системе:" << endl;
        for (int i = 0; i < (int)targets.size(); i++) {
            targets[i].print();
        }
    }
    void saveTargetsToFile() {
        ofstream file(filename);
        if (!file.is_open()) {
            cout << "Не удалось открыть файл для записи" << endl;
            return;
        }
        for (int i = 0; i < (int)targets.size(); i++) {
            file << targets[i].id << ","
                << targets[i].name << ","
                << targets[i].x << ","
                << targets[i].y << ","
                << targets[i].z << ","
                << targets[i].priority << ","
                << targets[i].distance << "\n";
        }
        file.close();
    }
    void loadTargetsFromFile() {
        ifstream file(filename);
        if (!file.is_open()) {
            cout << "Не удалось открыть файл для чтения" << endl;
            return;
        }
        targets.clear();
        string line;
        while (getline(file, line)) {
            if (line.empty()) continue;
            for (int i = 0; i < (int)line.size(); i++) {
                if (line[i] == ',') line[i] = ' ';
            }
            stringstream ss(line);
            int id;
            string name;
            double x, y, z, priority, distance;
            if (ss >> id >> name >> x >> y >> z >> priority >> distance) {
                Target t(id, name, x, y, z, priority, distance);
                targets.push_back(t);
            }
        }
        file.close();
    }
    vector<Target> getHighPriorityTargets(double min_priority) {
        vector<Target> result;
        for (int i = 0; i < (int)targets.size(); i++) {
            if (targets[i].priority >= min_priority) {
                result.push_back(targets[i]);
            }
        }
        return result;
    }
    void sortByDistance() {
        int n = (int)targets.size();
        for (int i = 0; i < n - 1; i++) {
            for (int j = 0; j < n - 1 - i; j++) {
                if (targets[j].distance > targets[j + 1].distance) {
                    Target temp = targets[j];
                    targets[j] = targets[j + 1];
                    targets[j + 1] = temp;
                }
            }
        }
    }
};
int main() {
    setlocale(LC_ALL, "Russian");
    TargetManager manager("targets.txt");
    manager.loadTargetsFromFile();
    manager.addTarget(4, "Name4", 200.0, 100.0, 20.0, 0.7, 1800.0);
    manager.printTargets();
    manager.saveTargetsToFile();
    cout << endl;
    cout << "Цели с приоритетом >= 0.7:" << endl;
    vector<Target> high = manager.getHighPriorityTargets(0.7);
    for (int i = 0; i < (int)high.size(); i++) {
        high[i].print();
    }
    cout << endl;
    cout << "После сортировки по расстоянию:" << endl;
    manager.sortByDistance();
    manager.printTargets();
    cout << endl;
    if (manager.removeTarget(3)) {
        cout << "Цель с ID=3 удалена." << endl;
    }
    manager.printTargets();
    return 0;
}