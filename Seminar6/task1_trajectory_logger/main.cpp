#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <cmath>
#include <iomanip>
using namespace std;

struct TrajectoryPoint {
    double x, y, z;
    double speed;
    double time;
};

class TrajectoryLogger {
private:
    string filename;
    vector<TrajectoryPoint> points;

public:
    TrajectoryLogger(const string& filename) : filename(filename) {}

    void addPoint(double x, double y, double z, double speed, double time) {
        points.push_back({x, y, z, speed, time});
    }

    bool saveToCSV() {
        ofstream fout(filename);
        if (!fout.is_open()) {
            cerr << "Ошибка открытия файла " << filename << " для записи" << endl;
            return false;
        }
        fout << fixed << setprecision(1);
        fout << "time,x,y,z,speed\n";
        for (const auto& p : points) {
            fout << p.time << "," << p.x << "," << p.y << "," << p.z << "," << p.speed << "\n";
        }
        return fout.good();
    }

    bool loadFromCSV() {
        ifstream fin(filename);
        if (!fin.is_open()) {
            cerr << "Ошибка открытия файла " << filename << " для чтения" << endl;
            return false;
        }
        points.clear();
        string line;
        getline(fin, line);  // заголовок
        while (getline(fin, line)) {
            if (line.empty()) continue;
            stringstream ss(line);
            string val;
            TrajectoryPoint p;
            getline(ss, val, ','); p.time = stod(val);
            getline(ss, val, ','); p.x = stod(val);
            getline(ss, val, ','); p.y = stod(val);
            getline(ss, val, ','); p.z = stod(val);
            getline(ss, val, ','); p.speed = stod(val);
            points.push_back(p);
        }
        return true;
    }

    double calculateTotalDistance() {
        double total = 0.0;
        for (size_t i = 1; i < points.size(); i++) {
            double dx = points[i].x - points[i - 1].x;
            double dy = points[i].y - points[i - 1].y;
            double dz = points[i].z - points[i - 1].z;
            total += sqrt(dx * dx + dy * dy + dz * dz);
        }
        return total;
    }

    double findMaxSpeed() {
        double maxSpeed = 0.0;
        for (const auto& p : points) {
            if (p.speed > maxSpeed) maxSpeed = p.speed;
        }
        return maxSpeed;
    }

    void printStatistics() {
        cout << fixed << setprecision(2);
        cout << "Точек траектории: " << points.size() << endl;
        if (points.empty()) return;
        cout << "Время полета: " << points.back().time - points.front().time << " с" << endl;
        cout << "Пройденное расстояние: " << calculateTotalDistance() << " м" << endl;
        cout << "Максимальная скорость: " << findMaxSpeed() << " м/с" << endl;
    }
};

int main() {
    TrajectoryLogger logger("trajectory.csv");
    logger.addPoint(10.5, 20.3, 100.0, 25.0, 0.0);
    logger.addPoint(15.2, 25.1, 105.0, 27.5, 1.5);
    logger.addPoint(20.8, 30.7, 110.0, 30.0, 3.0);

    if (logger.saveToCSV()) {
        cout << "Траектория записана в trajectory.csv" << endl;
    }

    // проверка: читаем файл заново в новый объект
    TrajectoryLogger reader("trajectory.csv");
    if (reader.loadFromCSV()) {
        cout << "Траектория прочитана из trajectory.csv" << endl;
        reader.printStatistics();
    }
    return 0;
}
