#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
using namespace std;
class TelemetryFilter {
private:
    vector<vector<string>> data;
    string header;
    int removedCount;
public:
    TelemetryFilter() {
        removedCount = 0;
    }
    bool loadFromCSV(const string& filename) {
        ifstream file(filename);
        getline(file, header);
        string line;
        while (getline(file, line)) {
            vector<string> row;
            string cell = "";
            for (int i = 0; i < (int)line.size(); i++) {
                if (line[i] == ',') {
                    row.push_back(cell);
                    cell = "";
                }
                else {
                    cell = cell + line[i];
                }
            }
            row.push_back(cell);
            data.push_back(row);
        }
        file.close();
        return true;
    }
    void filterData() {
        auto isValidAltitude = [](double alt) { return alt >= 0 && alt <= 20000; };
        auto isValidSpeed = [](double speed) { return speed >= 0 && speed <= 500; };
        vector<vector<string>> good;
        for (int i = 0; i < (int)data.size(); i++) {
            double alt = atof(data[i][1].c_str());
            double spd = atof(data[i][2].c_str());

            if (isValidAltitude(alt) && isValidSpeed(spd)) {
                good.push_back(data[i]);
            }
            else {
                removedCount++;
            }
        }
        data = good;
    }
    bool saveToCSV(const string& filename) {
        ofstream file(filename);
        file << header << endl;

        for (int i = 0; i < (int)data.size(); i++) {
            for (int j = 0; j < (int)data[i].size(); j++) {
                file << data[i][j];
                if (j + 1 < (int)data[i].size()) file << ",";
            }
            file << endl;
        }
        file.close();
        return true;
    }
    void printFilteredStats() {
        cout << "Осталось строк: " << data.size() << endl;
        cout << "Удалено строк: " << removedCount << endl;
    }
};
int main() {
    setlocale(LC_ALL, "Russian");
    TelemetryFilter filter;
    filter.loadFromCSV("telemetry.csv");
    filter.filterData();
    filter.saveToCSV("telemetry_filtered.csv");
    filter.printFilteredStats();
    return 0;
}