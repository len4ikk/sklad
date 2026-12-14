#define _USE_MATH_DEFINES
#include <iostream>
#include <vector>
#include <cmath>
#include <algorithm>
#include <iomanip>
#include <fstream>
#include <string>
#include <sstream>
#include <stdexcept>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

using namespace std;

constexpr double MASS0 = 155000.0;
constexpr double S_WING = 300.0;
constexpr int    N_ENGINES = 4;
constexpr double H0 = 400.0;
constexpr double Hf = 6500.0;
constexpr double V0_kmh = 320.0;
constexpr double Vf_kmh = 800.0;
constexpr int    N_GRID = 15;
constexpr double G = 9.81;
constexpr double KG_TO_N = 9.80665;
const vector<double> POWER_SETTINGS = { 0.60, 0.70, 0.80, 0.90, 1.00, 1.10, 1.20 };

class CSVWriter {
private:
    ofstream file;
public:
    CSVWriter(const string& filename) {
        file.open(filename);
        if (!file.is_open())
            throw runtime_error("Cannot open file: " + filename);
    }
    ~CSVWriter() { if (file.is_open()) file.close(); }

    void writeHeader(const vector<string>& headers) {
        for (size_t i = 0; i < headers.size(); ++i) {
            file << headers[i];
            if (i < headers.size() - 1) file << ";";
        }
        file << "\n";
    }
    void writeRow(const vector<string>& row) {
        for (size_t i = 0; i < row.size(); ++i) {
            file << row[i];
            if (i < row.size() - 1) file << ";";
        }
        file << "\n";
    }
};

class Atmosphere {
private:
    vector<double> h_tab = { 0, 500, 1000, 2000, 3000, 4000, 5000, 6000, 7000, 8000, 9000, 10000, 11000 };
    vector<double> rho_tab = { 1.22500, 1.16727, 1.11166, 1.00655, 0.90925, 0.81935, 0.73643, 0.66011, 0.59002, 0.52678, 0.46706, 0.41351, 0.36480 };
    vector<double> a_tab = { 340.294, 338.370, 336.435, 332.532, 328.584, 324.589, 320.545, 316.452, 312.306, 308.105, 303.848, 299.532, 295.154 };

    double interp(double x, const vector<double>& xs, const vector<double>& ys) const {
        if (x <= xs.front()) return ys.front();
        if (x >= xs.back())  return ys.back();
        for (size_t i = 0; i < xs.size() - 1; ++i) {
            if (x >= xs[i] && x <= xs[i + 1]) {
                double t = (x - xs[i]) / (xs[i + 1] - xs[i]);
                return ys[i] + t * (ys[i + 1] - ys[i]);
            }
        }
        return ys.back();
    }
public:
    double rho(double H) const { return interp(H, h_tab, rho_tab); }
    double a(double H)   const { return interp(H, h_tab, a_tab); }
    double mach(double V, double H) const { return V / a(H); }
};

class Engine {
    int n_engines;
public:
    Engine(int n) : n_engines(n) {}

    double totalThrust(double H, double V_ms, const Atmosphere& atm) const {
        double M = atm.mach(V_ms, H);
        double P0 = 8550.0, P11 = 2750.0;
        double hf = min(1.0, (H / 1000.0) / 11.0);
        double P1_kgs = (P0 + hf * (P11 - P0)) * (1.0 + 0.10 * (M - 0.8));
        return P1_kgs * KG_TO_N * n_engines;
    }

    double fuelFlow(double H, double V_ms, const Atmosphere& atm, double thrust_mult = 1.0) const {
        double M = atm.mach(V_ms, H);
        double hf = min(1.0, (H / 1000.0) / 11.0);
        double cp = (0.473 + hf * (0.685 - 0.473)) * (1.0 + 0.10 * max(0.0, M - 0.5));
        double P_kgs = totalThrust(H, V_ms, atm) / KG_TO_N;

        double eff = (thrust_mult <= 0.7) ? 0.70 : (thrust_mult <= 0.8) ? 0.80 :
            (thrust_mult <= 0.9) ? 0.90 : (thrust_mult <= 1.0) ? 1.00 :
            (thrust_mult <= 1.1) ? 1.10 : 1.20;

        return P_kgs * cp * eff * thrust_mult / 3600.0;
    }
};

class Aerodynamics {
    double S, Cx0, K, Cy_alpha;
public:
    Aerodynamics(double area) : S(area), Cx0(0.018), K(0.040), Cy_alpha(5.5) {}

    double Cy(double alpha) const { return Cy_alpha * alpha; }
    double Cx(double alpha) const { double cy = Cy(alpha); return Cx0 + K * cy * cy; }
    double drag(double V, double rho, double alpha) const { return 0.5 * rho * V * V * S * Cx(alpha); }

    double alphaLevel(double V, double rho, double m) const {
        double q = 0.5 * rho * V * V;
        if (q * S < 1.0) return 0.0;
        return max(-0.05, min(0.30, (m * G / (q * S)) / Cy_alpha));
    }
};

struct TrajectoryPoint {
    int    n;
    double t, H, V_kmh, dt, dfuel, mass, thrust_mult, teta_deg, alfa_deg;
    string maneuver;
};

class Trajectory {
private:
    vector<TrajectoryPoint> points;
    double total_time = 0, total_fuel = 0;
public:
    void setTotals(double t, double f) { total_time = t; total_fuel = f; }
    void addPoint(const TrajectoryPoint& p) { points.push_back(p); }
    const vector<TrajectoryPoint>& getPoints() const { return points; }
    double getTotalTime() const { return total_time; }
    double getTotalFuel() const { return total_fuel; }

    static string fmt(double v, int prec = 2) {
        ostringstream ss;
        ss << fixed << setprecision(prec) << v;
        string s = ss.str();
        for (char& c : s) if (c == '.') c = ',';
        return s;
    }

    void saveToCSV(const string& filename) {
        CSVWriter csv(filename);
        csv.writeHeader({ "n", "t_s", "H_m", "V_kmh", "Maneuver", "dt_s", "dfuel_kg",
                          "mass_kg", "thrust_mult", "teta_deg", "alfa_deg" });
        for (const auto& p : points) {
            csv.writeRow({
                to_string(p.n), fmt(p.t), fmt(p.H), fmt(p.V_kmh), p.maneuver,
                fmt(p.dt), fmt(p.dfuel), fmt(p.mass), fmt(p.thrust_mult),
                fmt(p.teta_deg), fmt(p.alfa_deg)
                });
        }
        cout << "  Траектория сохранена: " << filename << "\n";
    }

    void printTable() const {
        cout << fixed << setprecision(1);
        cout << setw(3) << "N" << setw(8) << "t, s"
            << setw(9) << "H, m" << setw(10) << "V, km/h"
            << setw(14) << "Maneuver" << setw(8) << "dt, s"
            << setw(10) << "dF, kg" << setw(11) << "mass, kg"
            << setw(9) << "thrust" << setw(10) << "teta"
            << setw(10) << "alfa" << "\n";
        cout << string(110, '-') << "\n";

        for (const auto& p : points) {
            cout << setw(3) << p.n << setw(8) << p.t
                << setw(9) << p.H << setw(10) << p.V_kmh
                << setw(14) << p.maneuver << setw(8) << p.dt
                << setw(10) << p.dfuel << setw(11) << p.mass
                << setw(9) << p.thrust_mult << setw(10) << p.teta_deg
                << setw(10) << p.alfa_deg << "\n";
        }
        cout << string(110, '-') << "\n";
        cout << "\n  Итоговое время:       " << total_time << " с ("
            << total_time / 60.0 << " мин)\n";
        cout << "  Итоговый расход:      " << total_fuel << " кг\n";
        cout << "  Конечная масса:       " << MASS0 - total_fuel << " кг\n";
        cout << "  Средняя скороподъемн.: " << (Hf - H0) / total_time << " м/с\n";
    }
};

enum Maneuver { START, RAZGON, PODIEM, COMBINED };

struct Segment {
    double dt = 1e9, df = 1e9, teta_deg = 0.0, alfa_deg = 0.0, thrust_mult = 1.0;
    bool ok = false;
};

class DPSolver {
    const Engine& eng;
    const Aerodynamics& aero;
    const Atmosphere& atm;

    Segment calcRazgon(double H, double V1, double V2, double m, double ps) {
        Segment s;
        if (V2 <= V1) return s;
        double Vavg = 0.5 * (V1 + V2), rho = atm.rho(H);
        double al = aero.alphaLevel(Vavg, rho, m);
        double P = eng.totalThrust(H, Vavg, atm) * ps;
        double X = aero.drag(Vavg, rho, al);
        double dVdt = (P * cos(al) - X) / m;
        if (dVdt < 0.05) return s;
        s.dt = (V2 - V1) / dVdt;
        if (s.dt <= 0 || s.dt > 3000) return s;
        s.df = eng.fuelFlow(H, Vavg, atm, ps) * s.dt;
        s.ok = true; s.alfa_deg = al * 180.0 / M_PI; s.thrust_mult = ps;
        return s;
    }

    Segment calcPodiem(double H1, double H2, double V, double m, double vy_max, double ps) {
        Segment s;
        if (H2 <= H1) return s;
        double Havg = 0.5 * (H1 + H2), rho = atm.rho(Havg);
        double al = aero.alphaLevel(V, rho, m);
        double P = eng.totalThrust(Havg, V, atm) * ps;
        double X = aero.drag(V, rho, al);
        double excess = P * cos(al) - X;
        if (excess <= 0) return s;
        double sinth = min(excess / (m * G), sin(15.0 * M_PI / 180.0));
        double theta = asin(sinth);
        double Vy = min(V * sinth, vy_max);
        if (Vy < 0.5) return s;
        s.dt = (H2 - H1) / Vy;
        if (s.dt <= 0 || s.dt > 3000) return s;
        s.df = eng.fuelFlow(Havg, V, atm, ps) * s.dt;
        s.ok = true; s.teta_deg = theta * 180.0 / M_PI; s.alfa_deg = al * 180.0 / M_PI; s.thrust_mult = ps;
        return s;
    }

    Segment calcCombined(double H1, double H2, double V1, double V2, double m, double vy_max, double ps) {
        Segment s;
        double Havg = 0.5 * (H1 + H2), Vavg = 0.5 * (V1 + V2), rho = atm.rho(Havg);
        double al = aero.alphaLevel(Vavg, rho, m);
        double P = eng.totalThrust(Havg, Vavg, atm) * ps;
        double X = aero.drag(Vavg, rho, al);
        double excess = P * cos(al) - X;
        if (excess <= 0) return s;
        double sinth = min(excess / (m * G), sin(15.0 * M_PI / 180.0));
        double Vy = min(Vavg * sinth, vy_max);
        if (Vy < 0.3) return s;
        double dt_H = (H2 - H1) / Vy;
        double dVdt = (P * cos(al) - X) / m;
        if (dVdt < 0.05) return s;
        double dt_V = (V2 - V1) / dVdt;
        s.dt = max(dt_H, dt_V);
        if (s.dt <= 0 || s.dt > 3000) return s;
        s.df = eng.fuelFlow(Havg, Vavg, atm, ps) * s.dt;
        s.ok = true; s.teta_deg = asin(min(Vy / Vavg, 1.0)) * 180.0 / M_PI;
        s.alfa_deg = al * 180.0 / M_PI; s.thrust_mult = ps;
        return s;
    }

public:
    DPSolver(const Engine& e, const Aerodynamics& a, const Atmosphere& at)
        : eng(e), aero(a), atm(at) {}

    Trajectory solve(bool min_time) {
        Trajectory traj;
        double dH = (Hf - H0) / N_GRID;
        double dV = (Vf_kmh - V0_kmh) / 3.6 / N_GRID;

        vector<double> Hg(N_GRID + 1), Vg(N_GRID + 1);
        for (int i = 0; i <= N_GRID; ++i) {
            Hg[i] = H0 + i * dH;
            Vg[i] = V0_kmh / 3.6 + i * dV;
        }

        struct Cell {
            double cost = 1e18, T = 0, F = 0;
            int pi = -1, pj = -1;
            Maneuver man = START;
            double teta = 0, alfa = 0, ps = 1.0;
        };
        vector<vector<Cell>> grid(N_GRID + 1, vector<Cell>(N_GRID + 1));
        grid[0][0].cost = 0.0;
        double vy_max = 25.0;

        for (int i = 0; i <= N_GRID; ++i) {
            for (int j = 0; j <= N_GRID; ++j) {
                if (grid[i][j].cost >= 1e18) continue;
                double m = MASS0 - grid[i][j].F;

                if (j < N_GRID) {
                    for (double ps : POWER_SETTINGS) {
                        Segment s = calcRazgon(Hg[i], Vg[j], Vg[j + 1], m, ps);
                        if (!s.ok) continue;
                        double inc = min_time ? s.dt : s.df;
                        if (grid[i][j].cost + inc < grid[i][j + 1].cost) {
                            grid[i][j + 1] = { grid[i][j].cost + inc, grid[i][j].T + s.dt,
                                            grid[i][j].F + s.df, i, j, RAZGON, 0, s.alfa_deg, ps };
                        }
                    }
                }
                if (i < N_GRID) {
                    for (double ps : POWER_SETTINGS) {
                        Segment s = calcPodiem(Hg[i], Hg[i + 1], Vg[j], m, vy_max, ps);
                        if (!s.ok) continue;
                        double inc = min_time ? s.dt : s.df;
                        if (grid[i][j].cost + inc < grid[i + 1][j].cost) {
                            grid[i + 1][j] = { grid[i][j].cost + inc, grid[i][j].T + s.dt,
                                            grid[i][j].F + s.df, i, j, PODIEM, s.teta_deg, s.alfa_deg, ps };
                        }
                    }
                }
                if (i < N_GRID && j < N_GRID) {
                    for (double ps : POWER_SETTINGS) {
                        Segment s = calcCombined(Hg[i], Hg[i + 1], Vg[j], Vg[j + 1], m, vy_max, ps);
                        if (!s.ok) continue;
                        double inc = min_time ? s.dt : s.df;
                        if (grid[i][j].cost + inc < grid[i + 1][j + 1].cost) {
                            grid[i + 1][j + 1] = { grid[i][j].cost + inc, grid[i][j].T + s.dt,
                                              grid[i][j].F + s.df, i, j, COMBINED, s.teta_deg, s.alfa_deg, ps };
                        }
                    }
                }
            }
        }

        if (grid[N_GRID][N_GRID].cost >= 1e18) {
            cout << "ОШИБКА: путь не найден!\n";
            return traj;
        }

        vector<TrajectoryPoint> rev;
        int ci = N_GRID, cj = N_GRID;
        while (ci >= 0 && cj >= 0) {
            auto& cell = grid[ci][cj];
            TrajectoryPoint p;
            p.n = 0; p.H = Hg[ci]; p.V_kmh = Vg[cj] * 3.6;
            p.t = cell.T; p.mass = MASS0 - cell.F;
            p.teta_deg = cell.teta; p.alfa_deg = cell.alfa; p.thrust_mult = cell.ps;

            if (cell.pi < 0) {
                p.maneuver = "Start"; p.dt = 0; p.dfuel = 0; p.n = 1;
            }
            else {
                auto& prev = grid[cell.pi][cell.pj];
                p.dt = cell.T - prev.T;
                p.dfuel = cell.F - prev.F;
                p.maneuver = (cell.man == RAZGON) ? "Razgon" :
                    (cell.man == PODIEM) ? "Podiem" : "Combined";
            }
            rev.push_back(p);
            if (cell.pi < 0) break;
            int pi = cell.pi, pj = cell.pj;
            ci = pi; cj = pj;
        }

        for (int k = (int)rev.size() - 1; k >= 0; --k) {
            rev[k].n = (int)rev.size() - k;
            traj.addPoint(rev[k]);
        }

        traj.setTotals(grid[N_GRID][N_GRID].T, grid[N_GRID][N_GRID].F);
        return traj;
    }
};

int main() {
    setlocale(LC_ALL, "ru");
    cout << "Самолёт: ИЛ-76 (начальная масса " << MASS0 / 1000.0 << " т)\n";
    cout << "Двигатели: " << N_ENGINES << " x Д-30КП\n";
    cout << "Старт:  H = " << H0 << " м, V = " << V0_kmh << " км/ч\n";
    cout << "Финиш:  H = " << Hf << " м, V = " << Vf_kmh << " км/ч\n";
    cout << "Сетка ДП: " << N_GRID << " шагов\n";
    cout << "Доступные режимы тяги: ";
    for (double ps : POWER_SETTINGS) cout << (int)(ps * 100) << "% ";
    cout << "\n=================================================\n";

    Atmosphere   atm;
    Engine       eng(N_ENGINES);
    Aerodynamics aero(S_WING);
    DPSolver     solver(eng, aero, atm);

    cout << "Выберите критерий оптимизации (1 или 2):\n";
    cout << "  1 - Минимизация времени полёта\n";
    cout << "  2 - Минимизация расхода топлива\n";
    cout << "Ваш выбор: ";

    int choice;
    if (!(cin >> choice)) return 1;

    bool min_time = false;
    switch (choice) {
    case 1:
        min_time = true;
        cout << "\n>>> РЕЖИМ: Минимизация времени <<<\n\n";
        break;
    case 2:
        min_time = false;
        cout << "\n>>> РЕЖИМ: Минимизация топлива <<<\n\n";
        break;
    default:
        cout << "Ошибка ввода! Завершение программы.\n";
        return 1;
    }

    try {
        Trajectory traj = solver.solve(min_time);
        string csv_name = min_time ? "traj_min_time.csv" : "traj_min_fuel.csv";
        traj.saveToCSV(csv_name);
        traj.printTable();
    }
    catch (const exception& e) {
        cerr << "ОШИБКА: " << e.what() << "\n";
        return 1;
    }
    return 0;
}