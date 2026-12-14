#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
using namespace std;
class DataValidator {
private:
    vector<string> messages;  
    int totalChecks;           
    int validChecks;          
    string filename;           
public:
    DataValidator(string file = "validation_report.txt") {
        filename = file;
        totalChecks = 0;
        validChecks = 0;
    }
    bool validateCoordinates(double x, double y, double z) {
        totalChecks++;
        if (z > 5000.0) {
            stringstream ss;
            ss << "Координаты: ОШИБКА - высота " << z
                << " превышает максимум " << 5000.0;
            messages.push_back(ss.str());
            return false;
        }
        messages.push_back("Координаты: OK");
        validChecks++;
        return true;
    }
    bool validateSpeed(double speed) {
        totalChecks++;
        if (speed > 300.0) {
            stringstream ss;
            ss << "Скорость: ОШИБКА - скорость " << speed
                << " превышает максимум " << 300.0;
            messages.push_back(ss.str());
            return false;
        }
        messages.push_back("Скорость: OK");
        validChecks++;
        return true;
    }
    bool validateAcceleration(double accel) {
        totalChecks++;
        if (accel > 20.0) {
            stringstream ss;
            ss << "Ускорение: ОШИБКА - ускорение " << accel
                << " превышает максимум " << 20.0;
            messages.push_back(ss.str());
            return false;
        }
        messages.push_back("Ускорение: OK");
        validChecks++;
        return true;
    }
    void printReport() {
        cout << "Отчет валидации:" << endl;
        for (int i = 0; i < (int)messages.size(); i++) {
            cout << messages[i] << endl;
        }
        int percent = 0;
        if (totalChecks > 0) {
            percent = validChecks * 100 / totalChecks;
        }
        cout << "Общий результат: " << percent << "% данных валидны" << endl;
    }
    bool saveReport() {
        ofstream file(filename);
        if (!file.is_open()) {
            cout << "Не удалось открыть файл для записи: " << filename << endl;
            return false;
        }
        file << "Отчет валидации:" << endl;
        for (int i = 0; i < (int)messages.size(); i++) {
            file << messages[i] << endl;
        }
        int percent = 0;
        if (totalChecks > 0) {
            percent = validChecks * 100 / totalChecks;
        }
        file << "Общий результат: " << percent << "% данных валидны" << endl;

        file.close();
        return true;
    }
};
int main() {
    setlocale(LC_ALL, "Russian");
    DataValidator validator("validation_report.txt");
    double x = 5000.5;
    double y = 3000.2;
    double z = 10000.0;  
    double speed = 350.0; 
    double accel = 25.0;  
    validator.validateCoordinates(x, y, z);
    validator.validateSpeed(speed);
    validator.validateAcceleration(accel);
    validator.printReport();
    validator.saveReport();
    return 0;
}