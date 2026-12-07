// Задача 10. Запись результатов траектории в файлы.
// Здесь - отдельный пример на данных со слайда. В программе семестрового ДЗ
// (Kursovaya/04_solver/main.cpp) те же методы сохраняют рассчитанную оптимальную
// траекторию, а DynamicProgrammingSolver::saveOptimizationInfo() - матрицы метода ДП.
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <iomanip>
#include <filesystem>
using namespace std;

struct TrajectoryPoint {
    double time;      // с
    double velocity;  // м/с
    double altitude;  // м
    double distance;  // м
    double fuel;      // кг
};

class Trajectory {
private:
    vector<TrajectoryPoint> points;

public:
    void addPoint(const TrajectoryPoint& p) {
        points.push_back(p);
    }

    bool saveToCSV(const string& filename) {
        ofstream fout(filename);
        if (!fout.is_open()) {
            cerr << "Ошибка: не удалось создать " << filename << endl;
            return false;
        }
        fout << "time,velocity,altitude,distance,fuel\n";
        for (const auto& p : points) {
            fout << p.time << "," << p.velocity << "," << p.altitude << "," << p.distance << "," << p.fuel << "\n";
        }
        return fout.good();
    }

    // Скрипт gnuplot строит H(t), V(t), H(L) и расход топлива по CSV-файлу.
    // Запуск: gnuplot -persist plot.gp (из папки results)
    void generatePlotScript(const string& filename, const string& csvName = "trajectory.csv") {
        ofstream f(filename);
        f << "set encoding utf8\n";
        f << "set datafile separator ','\n";
        f << "set grid\n";
        f << "set multiplot layout 2,2 title 'Траектория ЛА'\n";
        f << "set title 'Высота от времени'; set xlabel 't, c'; set ylabel 'H, м'\n";
        f << "plot '" << csvName << "' using 1:3 with linespoints lw 2 notitle\n";
        f << "set title 'Скорость от времени'; set xlabel 't, c'; set ylabel 'V, м/с'\n";
        f << "plot '" << csvName << "' using 1:2 with linespoints lw 2 notitle\n";
        f << "set title 'Высота от дальности'; set xlabel 'L, м'; set ylabel 'H, м'\n";
        f << "plot '" << csvName << "' using 4:3 with linespoints lw 2 notitle\n";
        f << "set title 'Расход топлива'; set xlabel 't, c'; set ylabel 'Gт, кг'\n";
        f << "plot '" << csvName << "' using 1:5 with linespoints lw 2 notitle\n";
        f << "unset multiplot\n";
    }

    // Средняя скорость = пройденная дальность / время полета
    void saveReport(const string& filename) {
        ofstream f(filename);
        if (points.empty()) return;
        const TrajectoryPoint& first = points.front();
        const TrajectoryPoint& last = points.back();
        double time = last.time - first.time;
        double avgV = time > 0 ? (last.distance - first.distance) / time : 0.0;
        f << fixed << setprecision(1);
        f << "Total flight time: " << time << " s\n";
        f << "Total fuel consumed: " << setprecision(2) << last.fuel - first.fuel << " kg\n";
        f << "Average velocity: " << setprecision(1) << avgV << " m/s\n";
    }
};

void printFile(const string& name) {
    cout << "--- " << name << " ---" << endl;
    ifstream fin(name);
    string line;
    while (getline(fin, line)) cout << line << endl;
}

int main() {
    Trajectory traj;
    traj.addPoint({0.0, 250.0, 1000.0, 0.0, 0.0});
    traj.addPoint({1.0, 255.3, 1050.2, 252.5, 2.47});
    traj.addPoint({2.0, 260.7, 1101.8, 508.3, 4.92});

    filesystem::create_directories("results");
    traj.saveToCSV("results/trajectory.csv");
    traj.generatePlotScript("results/plot.gp");
    traj.saveReport("results/report.txt");

    printFile("results/trajectory.csv");
    printFile("results/report.txt");
    printFile("results/plot.gp");
    return 0;
}
