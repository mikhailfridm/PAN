#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <cmath>
#include <iomanip>
using namespace std;

struct Waypoint {
    int id;
    double x, y, z;
    double speed;
    string desc;
};

class WaypointManager {
private:
    vector<Waypoint> route;
    string filename;
    size_t currentIndex;     // точка, к которой ЛА сейчас привязан
    double reachRadius;      // радиус достижения точки, м

    static double distance(const Waypoint& a, double x, double y, double z) {
        return sqrt((a.x - x) * (a.x - x) + (a.y - y) * (a.y - y) + (a.z - z) * (a.z - z));
    }

public:
    WaypointManager(const string& filename = "waypoints.txt", double reachRadius = 5.0)
        : filename(filename), currentIndex(0), reachRadius(reachRadius) {}

    void addWaypoint(int id, double x, double y, double z, double speed, const string& desc) {
        route.push_back({id, x, y, z, speed, desc});
    }

    bool saveRoute() {
        ofstream fout(filename);
        if (!fout.is_open()) return false;
        fout << fixed << setprecision(1);
        for (const auto& w : route) {
            fout << w.id << "," << w.x << "," << w.y << "," << w.z << "," << w.speed << "," << w.desc << "\n";
        }
        return fout.good();
    }

    bool loadRoute() {
        ifstream fin(filename);
        if (!fin.is_open()) {
            cerr << "Ошибка открытия файла " << filename << endl;
            return false;
        }
        route.clear();
        currentIndex = 0;
        string line;
        while (getline(fin, line)) {
            if (line.empty()) continue;
            stringstream ss(line);
            string val;
            Waypoint w;
            getline(ss, val, ','); w.id = stoi(val);
            getline(ss, val, ','); w.x = stod(val);
            getline(ss, val, ','); w.y = stod(val);
            getline(ss, val, ','); w.z = stod(val);
            getline(ss, val, ','); w.speed = stod(val);
            getline(ss, w.desc);
            if (!w.desc.empty() && w.desc.back() == '\r') w.desc.pop_back();
            route.push_back(w);
        }
        return true;
    }

    double calculateTotalDistance() {
        double total = 0.0;
        for (size_t i = 1; i < route.size(); i++) {
            total += distance(route[i], route[i - 1].x, route[i - 1].y, route[i - 1].z);
        }
        return total;
    }

    size_t size() const { return route.size(); }

    Waypoint getCurrentWaypoint() {
        return route[currentIndex];
    }

    Waypoint getNextWaypoint() {
        if (currentIndex + 1 < route.size()) return route[currentIndex + 1];
        return route.back();
    }

    // если ЛА в радиусе reachRadius от следующей точки - переходим к ней
    bool checkWaypointReached(double x, double y, double z) {
        if (currentIndex + 1 >= route.size()) return false;
        if (distance(route[currentIndex + 1], x, y, z) <= reachRadius) {
            currentIndex++;
            return true;
        }
        return false;
    }
};

void printPoint(const string& title, const Waypoint& w) {
    cout << title << w.desc << " (" << w.x << ", " << w.y << ", " << w.z << ")" << endl;
}

int main() {
    WaypointManager manager("waypoints.txt");
    if (!manager.loadRoute()) return 1;

    cout << fixed << setprecision(1);
    cout << "Маршрут загружен: " << manager.size() << " точек" << endl;
    // На слайде указано 273.8 м, но для этих трех точек сумма отрезков
    // 2 * sqrt(100^2 + 50^2 + 50^2) = 244.9 м.
    cout << "Общее расстояние: " << manager.calculateTotalDistance() << " метров" << endl;
    printPoint("Текущая точка: ", manager.getCurrentWaypoint());
    printPoint("Следующая точка: ", manager.getNextWaypoint());

    cout << "\nЛА в точке (99.0, 49.0, 148.0)" << endl;
    if (manager.checkWaypointReached(99.0, 49.0, 148.0)) {
        cout << "Точка достигнута" << endl;
    }
    printPoint("Текущая точка: ", manager.getCurrentWaypoint());
    printPoint("Следующая точка: ", manager.getNextWaypoint());
    return 0;
}
