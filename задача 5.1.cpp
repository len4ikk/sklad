#include <iostream>
#include <iomanip>
#include <cmath>
using namespace std;


class Engine {
private:
    double thrust;    
    double fuelFlow;  
    double fuel;     

public:
    Engine(double thrust, double fuelFlow, double fuel)
        : thrust(thrust), fuelFlow(fuelFlow), fuel(fuel) {}

    bool hasFuel() {
        return fuel > 0;
    }

    double getThrust() {
        return hasFuel() ? thrust : 0;
    }

    void burn(double dt) {
        if (hasFuel()) {
            fuel -= fuelFlow * dt;
            if (fuel < 0) {
                fuel = 0;
            }
        }
    }
    double getFuel()  {
        return fuel;
    }
};
class Aerodynamics {
private:
    double dragCoefficient; // коэффициент сопротивления (Cd)
    double airDensity;     // плотность воздуха (rho)
    double wingArea;       // площадь крыла (S)

public:

    Aerodynamics(double dragCoefficient, double airDensity, double wingArea)
        : dragCoefficient(dragCoefficient), airDensity(airDensity), wingArea(wingArea) {}

    // D = 0.5 * Cd * rho * S * v^2
    double computeDrag(double velocity) {
        return 0.5 * dragCoefficient * airDensity * wingArea * velocity * velocity;
    }
};


class FlightSystem {
private:
    Engine engine;
    Aerodynamics aero;
    double altitude; 
    double velocity; 
    double mass;     
    double time;     

public:
    FlightSystem(Engine engine, Aerodynamics aero, double mass)
        : engine(engine), aero(aero), altitude(0.0), velocity(0.0), mass(mass), time(0.0) {}

    void simulate(double dt, double totalTime) {
         cout <<  fixed <<  setprecision(2);
         cout << "--- Начало симуляции полета ---" << endl;
         cout << "Время (с) | Высота (м) | Скорость (м/с) | Топливо (кг)" << endl;
         cout << "--------------------------------------------------------" << endl;
         for(time =0; time <= totalTime; time+=dt) {

             cout << setw(9) << time << " | "
                 << setw(10) << altitude << " | "
                 << setw(14) << velocity << " | "
                 << setw(12) << engine.getFuel() << endl;

            if (engine.hasFuel()) {
                engine.burn(dt);
            }
            double T = engine.getThrust();
            double D = aero.computeDrag(velocity);
            double g = 9.81;
            double acceleration = ((T - D) / mass) - g;
            velocity += acceleration * dt;
            altitude += velocity * dt;

            if (altitude < 0.0) {
                altitude = 0;
                cout << "Cамолет упал" << endl;
                break;
                
            }
            
        }
    }

    void printSummary(){
        cout << "--- Итоговые данные полета ---" << endl;
                 cout << "Финальное время: " << time << " с" << endl;
                 cout << "Финальная высота: " << altitude << " м" << endl;
                 cout << "Финальная скорость: " << velocity << " м/с" << endl;
                 cout << "Оставшееся топливо: " << engine.getFuel() << " кг" << endl;
    }
};

int main() {
    setlocale(LC_ALL, "Russian");
    Engine myEngine(20000, 2.5, 50);
    Aerodynamics myAero(0.03, 1.225, 30);
    FlightSystem plane(myEngine, myAero, 1500);
    plane.simulate(1, 30);
    plane.printSummary();

    return 0;
}