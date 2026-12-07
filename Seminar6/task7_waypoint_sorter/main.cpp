#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <cmath>
#include <algorithm>
#include <iomanip>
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
        ifstream fin(filename);
        if (!fin.is_open()) {
            cerr << "Ошибка открытия файла " << filename << endl;
            return false;
        }
        waypoints.clear();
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
            getline(ss, w.name);
            while (!w.name.empty() && (w.name.back() == ' ' || w.name.back() == '\r')) w.name.pop_back();
            w.distance = 0.0;
            waypoints.push_back(w);
        }
        return true;
    }

    void calculateDistances(double current_x, double current_y, double current_z) {
        for (auto& w : waypoints) {
            double dx = w.x - current_x;
            double dy = w.y - current_y;
            double dz = w.z - current_z;
            w.distance = sqrt(dx * dx + dy * dy + dz * dz);
        }
    }

    void sortByDistance() {
        auto compareByDistance = [](const Waypoint& a, const Waypoint& b) {
            return a.distance < b.distance;
        };
        sort(waypoints.begin(), waypoints.end(), compareByDistance);
    }

    void saveSortedWaypoints(const string& filename) {
        ofstream fout(filename);
        if (!fout.is_open()) {
            cerr << "Ошибка открытия файла " << filename << endl;
            return;
        }
        fout << fixed << setprecision(1);
        fout << "id,x,y,z,name,distance\n";
        for (const auto& w : waypoints) {
            fout << w.id << "," << w.x << "," << w.y << "," << w.z << "," << w.name << "," << w.distance << "\n";
        }
    }

    void print() const {
        cout << fixed << setprecision(1);
        for (const auto& w : waypoints) {
            cout << w.id << ". " << w.name << " (" << w.x << ", " << w.y << ", " << w.z
                 << ") - " << w.distance << " м" << endl;
        }
    }
};

int main() {
    WaypointSorter sorter;
    if (!sorter.loadWaypoints("waypoints.txt")) return 1;

    sorter.calculateDistances(800, 600, 1800);
    sorter.sortByDistance();

    cout << "Точки маршрута по удалению от ЛА (800, 600, 1800):" << endl;
    sorter.print();
    sorter.saveSortedWaypoints("waypoints_sorted.csv");
    cout << "Результат записан в waypoints_sorted.csv" << endl;
    return 0;
}
