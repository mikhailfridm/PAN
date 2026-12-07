// Задача 9. Загрузка параметров ЛА и атмосферы из конфигурационных файлов.
// Здесь - отдельный пример на данных со слайда. Те же методы встроены в программу
// семестрового ДЗ: Kursovaya/04_solver/main.cpp (классы Aircraft и Environment).
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <iomanip>
using namespace std;

class Aircraft {
public:
    double mass;
    double wingArea;
    double Cx, Cy;
    double maxThrust;            // кгс
    double specificConsumption;  // кг/(кгс*ч)

    Aircraft() : mass(0), wingArea(0), Cx(0), Cy(0), maxThrust(0), specificConsumption(0) {}

    // Формат файла: ключ=значение, строки с # - комментарии
    bool loadFromFile(const string& filename) {
        ifstream fin(filename);
        if (!fin.is_open()) {
            cerr << "Ошибка: не удалось открыть " << filename << endl;
            return false;
        }
        map<string, double*> keys = {
            {"mass", &mass}, {"wing_area", &wingArea}, {"Cx", &Cx}, {"Cy", &Cy},
            {"max_thrust", &maxThrust}, {"specific_consumption", &specificConsumption},
        };
        string line;
        int lineNo = 0;
        while (getline(fin, line)) {
            lineNo++;
            while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
            if (line.empty() || line[0] == '#') continue;
            size_t eq = line.find('=');
            if (eq == string::npos) {
                cerr << "Строка " << lineNo << ": нет знака '='" << endl;
                continue;
            }
            string key = line.substr(0, eq);
            auto it = keys.find(key);
            if (it == keys.end()) {
                cerr << "Строка " << lineNo << ": неизвестный параметр " << key << endl;
                continue;
            }
            try {
                *(it->second) = stod(line.substr(eq + 1));
            } catch (const exception&) {
                cerr << "Строка " << lineNo << ": неверное значение параметра " << key << endl;
            }
        }
        return true;
    }

    void print() const {
        cout << "Масса: " << mass << " кг" << endl;
        cout << "Площадь крыла: " << wingArea << " м^2" << endl;
        cout << "Cx = " << Cx << ", Cy = " << Cy << endl;
        cout << "Максимальная тяга: " << maxThrust << " кгс" << endl;
        cout << "Удельный расход: " << specificConsumption << " кг/(кгс*ч)" << endl;
    }
};

class Environment {
private:
    vector<double> altitudes, densities, pressures;

    double interpolate(double h, const vector<double>& y) const {
        if (h <= altitudes.front()) return y.front();
        if (h >= altitudes.back()) return y.back();
        for (size_t i = 0; i + 1 < altitudes.size(); i++) {
            if (h <= altitudes[i + 1]) {
                double t = (h - altitudes[i]) / (altitudes[i + 1] - altitudes[i]);
                return y[i] + t * (y[i + 1] - y[i]);
            }
        }
        return y.back();
    }

public:
    // CSV с заголовком altitude,density,pressure
    bool loadAtmosphereTable(const string& filename) {
        ifstream fin(filename);
        if (!fin.is_open()) {
            cerr << "Ошибка: не удалось открыть " << filename << endl;
            return false;
        }
        string line;
        getline(fin, line);  // заголовок
        altitudes.clear(); densities.clear(); pressures.clear();
        while (getline(fin, line)) {
            if (line.empty()) continue;
            stringstream ss(line);
            string val;
            getline(ss, val, ','); altitudes.push_back(stod(val));
            getline(ss, val, ','); densities.push_back(stod(val));
            getline(ss, val, ','); pressures.push_back(stod(val));
        }
        return altitudes.size() >= 2;
    }

    double getDensity(double altitude) const { return interpolate(altitude, densities); }
    double getPressure(double altitude) const { return interpolate(altitude, pressures); }
    size_t size() const { return altitudes.size(); }
};

int main() {
    Aircraft ac;
    if (!ac.loadFromFile("aircraft_params.txt")) return 1;
    cout << "=== Параметры ЛА из aircraft_params.txt ===" << endl;
    ac.print();

    Environment env;
    if (!env.loadAtmosphereTable("atmosphere.csv")) return 1;
    cout << "\n=== Атмосфера из atmosphere.csv (" << env.size() << " строки) ===" << endl;
    cout << fixed << setprecision(4);
    for (double h : {0.0, 500.0, 1000.0, 1500.0, 2000.0}) {
        cout << "H = " << setw(6) << setprecision(0) << h << " м: rho = " << setprecision(4)
             << env.getDensity(h) << " кг/м^3, p = " << setprecision(0) << env.getPressure(h) << " Па" << endl;
    }

    return 0;
}
