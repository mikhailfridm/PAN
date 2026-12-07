// Курсовое ДЗ "ПАН": построение оптимальной программной траектории ЛА
// Вариант 5: самолет МС-21, Max P = 100%, H0=300м/V0=300км/ч -> Hk=6000м/Vk=500км/ч
// Метод: динамическое программирование на сетке (V,H)
//
// Структура программы - по плану ДЗ из семинара 6:
//   Environment              - стандартная атмосфера (таблица ГОСТ 4401-81 из atmosphere.csv)
//   Aircraft                 - самолет: масса, аэродинамика, тяга (из aircraft_params.txt)
//   TrajectoryPoint          - точка траектории
//   Trajectory               - траектория и сохранение результатов в файлы
//   DynamicProgrammingSolver - метод динамического программирования
//
// Запуск из папки 04_solver: читает aircraft_params.txt и atmosphere.csv,
// пишет результаты в папку results/.

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <cmath>
#include <iomanip>
#include <limits>
#include <filesystem>
using namespace std;

const double G = 9.80665;          // ускорение свободного падения, м/с^2
const double R_AIR = 287.05287;    // газовая постоянная воздуха, Дж/(кг*К)
const double K_AIR = 1.4;          // показатель адиабаты воздуха

// ============================================================================
// Environment - параметры стандартной атмосферы
// ============================================================================
class Environment {
private:
    vector<double> altitudes;     // высота, м
    vector<double> temperatures;  // температура, К
    vector<double> pressures;     // давление, Па
    vector<double> densities;     // плотность, кг/м^3

    // линейная интерполяция по таблице; вне таблицы - крайнее значение
    double interpolate(double H, const vector<double> &y) const {
        if (H <= altitudes.front()) return y.front();
        if (H >= altitudes.back()) return y.back();
        for (size_t i = 0; i + 1 < altitudes.size(); i++) {
            if (H <= altitudes[i + 1]) {
                double t = (H - altitudes[i]) / (altitudes[i + 1] - altitudes[i]);
                return y[i] + t * (y[i + 1] - y[i]);
            }
        }
        return y.back();
    }

public:
    // Загрузка таблицы из CSV. Первая строка - заголовок; столбцы ищутся по имени,
    // поэтому их порядок в файле может быть любым.
    bool loadAtmosphereTable(const string &filename) {
        ifstream fin(filename);
        if (!fin.is_open()) {
            cerr << "Ошибка: не удалось открыть " << filename << endl;
            return false;
        }
        string line;
        getline(fin, line);
        map<string, int> col;
        {
            stringstream ss(line);
            string name;
            int idx = 0;
            while (getline(ss, name, ',')) {
                while (!name.empty() && (name.back() == '\r' || name.back() == ' ')) name.pop_back();
                col[name] = idx++;
            }
        }
        for (string need : {"altitude", "temperature", "pressure", "density"}) {
            if (col.find(need) == col.end()) {
                cerr << "Ошибка: в " << filename << " нет столбца " << need << endl;
                return false;
            }
        }

        altitudes.clear(); temperatures.clear(); pressures.clear(); densities.clear();
        while (getline(fin, line)) {
            if (line.empty() || line[0] == '#') continue;
            vector<double> v;
            stringstream ss(line);
            string cell;
            while (getline(ss, cell, ',')) v.push_back(stod(cell));
            altitudes.push_back(v[col["altitude"]]);
            temperatures.push_back(v[col["temperature"]]);
            pressures.push_back(v[col["pressure"]]);
            densities.push_back(v[col["density"]]);
        }
        if (altitudes.size() < 2) {
            cerr << "Ошибка: в таблице атмосферы меньше двух строк" << endl;
            return false;
        }
        cout << "Атмосфера: загружено " << altitudes.size() << " строк таблицы ГОСТ 4401-81 ("
             << altitudes.front() << ".." << altitudes.back() << " м)" << endl;
        return true;
    }

    double getDensity(double H) const { return interpolate(H, densities); }
    double getAtmosphericPressure(double H) const { return interpolate(H, pressures); }
    double getTemperature(double H) const { return interpolate(H, temperatures); }
    double getSoundSpeed(double H) const { return sqrt(K_AIR * R_AIR * getTemperature(H)); }
};

// ============================================================================
// Aircraft - самолет
// ============================================================================

// Силы и параметры в средней точке элементарного участка
struct Forces {
    bool ok;        // false - срыв потока (требуемый Cy больше допустимого)
    double P;       // тяга, Н
    double X;       // сила лобового сопротивления, Н
    double Y;       // подъемная сила, Н
    double Cy, Cx;
    double alpha;   // угол атаки, град
    double M;       // число Маха
};

class Aircraft {
public:
    string name;
    double mass0;        // взлетная (начальная) масса, кг
    double mass;         // текущая масса, кг
    double S;            // площадь крыла, м^2
    // аэродинамика
    double Cy0, CyAlpha, CyMax, alphaCrit;
    double CxMin, CyAtCxMin, A;
    // силовая установка: P(H,M) = P0 + dPdM*M на высотах 0, 5000, 10000 м, кгс
    double P0[3], dPdM[3];
    double thrustPercent;
    double Cp;           // удельный расход, кг/(кгс*ч)
    // текущее состояние
    double x, y, V, theta, alpha;

    Aircraft()
        : name("MC-21"), mass0(70000), mass(70000), S(113),
          Cy0(0.28), CyAlpha(0.11), CyMax(1.6), alphaCrit(14),
          CxMin(0.025), CyAtCxMin(0.2), A(0.06),
          P0{26000, 13667, 6200}, dPdM{-20000, -6667, -800},
          thrustPercent(100), Cp(0.555),
          x(0), y(0), V(0), theta(0), alpha(0) {}

    // Загрузка параметров из текстового файла "ключ=значение".
    // Строки, начинающиеся с #, - комментарии. Неизвестные ключи выводятся как предупреждение.
    bool loadFromFile(const string &filename) {
        ifstream fin(filename);
        if (!fin.is_open()) {
            cerr << "Ошибка: не удалось открыть " << filename << endl;
            return false;
        }
        map<string, double*> keys = {
            {"mass", &mass0}, {"wing_area", &S},
            {"Cy0", &Cy0}, {"Cy_alpha", &CyAlpha}, {"Cy_max", &CyMax}, {"alpha_crit", &alphaCrit},
            {"Cx_min", &CxMin}, {"Cy_at_Cx_min", &CyAtCxMin}, {"A_induced", &A},
            {"P0_H0", &P0[0]}, {"dPdM_H0", &dPdM[0]},
            {"P0_H5000", &P0[1]}, {"dPdM_H5000", &dPdM[1]},
            {"P0_H10000", &P0[2]}, {"dPdM_H10000", &dPdM[2]},
            {"max_thrust_percent", &thrustPercent}, {"specific_consumption", &Cp},
        };
        string line;
        int loaded = 0;
        while (getline(fin, line)) {
            while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
            if (line.empty() || line[0] == '#') continue;
            size_t eq = line.find('=');
            if (eq == string::npos) continue;
            string key = line.substr(0, eq);
            string value = line.substr(eq + 1);
            if (key == "name") { name = value; continue; }
            auto it = keys.find(key);
            if (it == keys.end()) {
                cerr << "Предупреждение: неизвестный параметр " << key << endl;
                continue;
            }
            *(it->second) = stod(value);
            loaded++;
        }
        mass = mass0;
        cout << "Самолет " << name << ": загружено " << loaded << " параметров из " << filename << endl;
        return true;
    }

    // тяга, Н: интерполяция по высоте между опорными кривыми Рис.6
    double getThrust(double H, double M) const {
        double Pk[3];
        for (int i = 0; i < 3; i++) Pk[i] = P0[i] + dPdM[i] * M;
        double P;
        if (H <= 5000.0) P = Pk[0] + (Pk[1] - Pk[0]) * (H / 5000.0);
        else P = Pk[1] + (Pk[2] - Pk[1]) * ((H - 5000.0) / 5000.0);
        return P * thrustPercent / 100.0 * G;
    }

    double getCx(double Cy) const {
        return CxMin + A * (Cy - CyAtCxMin) * (Cy - CyAtCxMin);
    }

    double getAngleOfAttack(double Cy) const {
        return (Cy - Cy0) / CyAlpha;
    }

    // Силы при скорости V, высоте H, угле наклона траектории theta и массе m.
    // Подъемная сила Y = m*g*cos(theta) (на элементарном участке dTheta/dt = 0).
    Forces computeForces(double V, double H, double theta, double m, const Environment &env) const {
        Forces f;
        double rho = env.getDensity(H);
        double q = 0.5 * rho * V * V;
        f.M = V / env.getSoundSpeed(H);
        f.P = getThrust(H, f.M);
        f.Y = m * G * cos(theta);
        f.Cy = f.Y / (q * S);
        f.Cx = getCx(f.Cy);
        f.X = f.Cx * q * S;
        f.alpha = getAngleOfAttack(f.Cy);
        f.ok = f.Cy <= CyMax && f.alpha <= alphaCrit;
        return f;
    }

    // расход топлива за время dt при тяге P (Н): dm/dt = -P*Cp/3600, P в кгс
    double consumeFuel(double dt, double P) {
        double dm = (P / G) * Cp / 3600.0 * dt;
        mass -= dm;
        return dm;
    }

    // обновление состояния после прохождения участка длительностью dt
    void updateState(double dt, double V2, double H2, double theta2, double alpha2) {
        x += 0.5 * (V + V2) * cos(theta2) * dt;
        V = V2;
        y = H2;
        theta = theta2;
        alpha = alpha2;
    }
};

// ============================================================================
// TrajectoryPoint, Trajectory
// ============================================================================
struct TrajectoryPoint {
    double time;     // время от начала маневра, с
    double x;        // дальность L, м
    double y;        // высота H, м
    double V;        // скорость, м/с
    double fuel;     // израсходованное топливо, кг
    double mass;     // масса, кг
    double theta;    // угол наклона траектории, град
    double alpha;    // угол атаки, град
    double mach;
    int mode;        // участок, которым пришли в точку: -1 старт, 0 разгон, 1 подъем, 2 подъем-разгон
};

class Trajectory {
public:
    vector<TrajectoryPoint> points;
    double totalTime;
    string criterion;

    Trajectory() : totalTime(0) {}

    void addPoint(const TrajectoryPoint &p) {
        points.push_back(p);
        totalTime = p.time;
    }

    const TrajectoryPoint &getFinalPoint() const { return points.back(); }

    bool saveToCSV(const string &filename) const {
        ofstream fout(filename);
        if (!fout.is_open()) {
            cerr << "Ошибка: не удалось создать " << filename << endl;
            return false;
        }
        fout << "time,velocity,altitude,distance,fuel,velocity_kmh,mass,alpha,theta,mach,mode\n";
        for (const auto &p : points) {
            fout << p.time << "," << p.V << "," << p.y << "," << p.x << "," << p.fuel << ","
                 << p.V * 3.6 << "," << p.mass << "," << p.alpha << "," << p.theta << ","
                 << p.mach << "," << p.mode << "\n";
        }
        return fout.good();
    }

    // Скрипт gnuplot: 4 графика по требованиям методички (H(V), alpha(L), H(L), топливо(L)).
    // Запуск: gnuplot -persist plot.gp (из папки, где лежит CSV).
    void generatePlotScript(const string &filename, const string &csvName) const {
        ofstream f(filename);
        f << "# Графики оптимальной траектории (" << criterion << ")\n";
        f << "set encoding utf8\n";
        f << "set datafile separator ','\n";
        f << "set key autotitle columnhead\n";
        f << "set grid\n";
        f << "set terminal pngcairo size 1200,900 font 'Arial,10'\n";
        f << "set output 'plot_" << csvName.substr(0, csvName.find('.')) << ".png'\n";
        f << "set multiplot layout 2,2 title 'Оптимальная траектория МС-21, " << criterion << "'\n";
        f << "set title 'Траектория в области V-H'\n";
        f << "set xlabel 'V, км/ч'; set ylabel 'H, м'\n";
        f << "plot '" << csvName << "' using 6:3 with linespoints lw 2 pt 7 ps 0.5 notitle\n";
        f << "set title 'Угол атаки'\n";
        f << "set xlabel 'L, км'; set ylabel 'alpha, град'\n";
        f << "plot '" << csvName << "' using ($4/1000):8 with linespoints lw 2 pt 7 ps 0.5 notitle\n";
        f << "set title 'Высота полета'\n";
        f << "set xlabel 'L, км'; set ylabel 'H, м'\n";
        f << "plot '" << csvName << "' using ($4/1000):3 with linespoints lw 2 pt 7 ps 0.5 notitle\n";
        f << "set title 'Расход топлива'\n";
        f << "set xlabel 'L, км'; set ylabel 'Gт, кг'\n";
        f << "plot '" << csvName << "' using ($4/1000):5 with linespoints lw 2 pt 7 ps 0.5 notitle\n";
        f << "unset multiplot\n";
    }

    void saveReport(const string &filename) const {
        ofstream f(filename);
        const TrajectoryPoint &end = getFinalPoint();
        double avgV = end.time > 0 ? end.x / end.time : 0;
        f << fixed << setprecision(1);
        f << "Criterion: " << criterion << "\n";
        f << "Total flight time: " << end.time << " s (" << setprecision(2) << end.time / 60.0 << " min)\n";
        f << setprecision(1);
        f << "Total fuel consumed: " << end.fuel << " kg\n";
        f << "Distance: " << end.x / 1000.0 << " km\n";
        f << "Average velocity: " << avgV << " m/s (" << avgV * 3.6 << " km/h)\n";
        f << "Final mass: " << end.mass << " kg\n";
        f << "Points: " << points.size() << "\n";
    }

    void print() const {
        string names[] = {"старт", "разгон", "подъем", "подъем-разгон"};
        cout << setw(9) << "V, км/ч" << setw(8) << "H, м" << setw(15) << "участок"
             << setw(9) << "alpha" << setw(8) << "Theta" << setw(10) << "t, с"
             << setw(13) << "топливо, кг" << setw(11) << "m, кг" << endl;
        for (const auto &p : points) {
            cout << setw(9) << p.V * 3.6 << setw(8) << p.y << setw(15) << names[p.mode + 1]
                 << setw(9) << p.alpha << setw(8) << p.theta << setw(10) << p.time
                 << setw(13) << p.fuel << setw(11) << p.mass << endl;
        }
    }
};

// ============================================================================
// DynamicProgrammingSolver - метод динамического программирования
// ============================================================================

// Элементарная траектория между соседними узлами сетки
struct Segment {
    bool feasible;
    double dt;        // время прохождения, с
    double dfuel;     // расход топлива, кг
    double sinTheta;  // синус угла наклона траектории
    double alpha;     // угол атаки в средней точке, град
    double mach;
};

class DynamicProgrammingSolver {
public:
    enum Criterion { MIN_FUEL, MIN_TIME };

private:
    Criterion criterion;
    int n;                    // число шагов сетки по V и по H
    double V0, Vk, H0, Hk;
    vector<double> V, H;      // узлы сетки
    // весовые функции элементарных траекторий (обозначения методички):
    // A - "разгон", B - "подъем", C - "подъем-разгон"
    vector<vector<Segment>> segA, segB, segC;
    // результат обратного прохода: минимальная стоимость пути из узла в Sк и направление
    vector<vector<double>> J;
    vector<vector<int>> dir;

    // Расчет элементарной траектории (параметры в средней точке участка).
    // type 0 "разгон"        (H = const, Theta = 0):    m*dV/dt = P - X
    // type 1 "подъем"        (V = const, dV/dt = 0):    sin(Theta) = (P-X)/(m*g)
    // type 2 "подъем-разгон" (Theta = const, dH/dV = K): sin(Theta) = K*(P-X)/(m*(V+K*g))
    // Theta входит в подъемную силу (Y = m*g*cos(Theta)), поэтому уточняется итерациями.
    Segment computeSegment(int type, double V1, double H1, double V2, double H2, double m,
                           const Aircraft &ac, const Environment &env) const {
        Segment seg = {false, 0, 0, 0, 0, 0};
        double Vm = (V1 + V2) / 2.0;
        double Hm = (H1 + H2) / 2.0;

        double sinTheta = 0.0;
        Forces f;
        for (int iter = 0; iter < (type == 0 ? 1 : 3); iter++) {
            f = ac.computeForces(Vm, Hm, asin(sinTheta), m, env);
            if (!f.ok) return seg;
            if (type == 1) {
                sinTheta = (f.P - f.X) / (m * G);
            } else if (type == 2) {
                double K = (H2 - H1) / (V2 - V1);
                sinTheta = K * (f.P - f.X) / (m * (Vm + K * G));
            }
            if (sinTheta < 0.0 || sinTheta >= 1.0) return seg;
        }

        if (type == 0) {
            if (f.P - f.X <= 0) return seg;
            seg.dt = m * (V2 - V1) / (f.P - f.X);
        } else if (type == 1) {
            if (sinTheta <= 0) return seg;
            seg.dt = (H2 - H1) / (Vm * sinTheta);
        } else {
            double excess = f.P - f.X - m * G * sinTheta;
            if (sinTheta <= 0 || excess <= 0) return seg;
            seg.dt = m * (V2 - V1) / excess;
        }
        seg.sinTheta = sinTheta;
        seg.dfuel = (f.P / G) * ac.Cp / 3600.0 * seg.dt;
        seg.alpha = f.alpha;
        seg.mach = f.M;
        seg.feasible = true;
        return seg;
    }

    double cost(const Segment &s) const {
        return criterion == MIN_FUEL ? s.dfuel : s.dt;
    }

    const Segment &segmentOf(int type, int i, int j) const {
        return type == 0 ? segA[i][j] : (type == 1 ? segB[i][j] : segC[i][j]);
    }

public:
    DynamicProgrammingSolver(Criterion c, double V0, double Vk, double H0, double Hk, int n)
        : criterion(c), n(n), V0(V0), Vk(Vk), H0(H0), Hk(Hk) {}

    string criterionName() const {
        return criterion == MIN_FUEL ? "минимум расхода топлива" : "минимум времени";
    }

    Trajectory computeOptimalTrajectory(Aircraft &ac, const Environment &env) {
        // 1. Сетка (V,H)
        V.assign(n + 1, 0);
        H.assign(n + 1, 0);
        for (int i = 0; i <= n; i++) V[i] = V0 + (Vk - V0) * i / n;
        for (int j = 0; j <= n; j++) H[j] = H0 + (Hk - H0) * j / n;

        // 2. Весовые функции элементарных траекторий во всех узлах (масса = взлетная)
        segA.assign(n + 1, vector<Segment>(n + 1));
        segB.assign(n + 1, vector<Segment>(n + 1));
        segC.assign(n + 1, vector<Segment>(n + 1));
        for (int i = 0; i <= n; i++) {
            for (int j = 0; j <= n; j++) {
                if (i < n) segA[i][j] = computeSegment(0, V[i], H[j], V[i + 1], H[j], ac.mass0, ac, env);
                if (j < n) segB[i][j] = computeSegment(1, V[i], H[j], V[i], H[j + 1], ac.mass0, ac, env);
                if (i < n && j < n) segC[i][j] = computeSegment(2, V[i], H[j], V[i + 1], H[j + 1], ac.mass0, ac, env);
            }
        }

        // 3. Обратный проход от Sк к S0 (принцип оптимальности Беллмана).
        // Узлы обходятся по убыванию i+j: к расчету узла (i,j) все узлы,
        // в которые из него можно попасть, уже обработаны.
        double INF = numeric_limits<double>::infinity();
        J.assign(n + 1, vector<double>(n + 1, INF));
        dir.assign(n + 1, vector<int>(n + 1, -1));
        J[n][n] = 0.0;
        for (int s = 2 * n - 1; s >= 0; s--) {
            for (int i = max(0, s - n); i <= min(n, s); i++) {
                int j = s - i;
                if (i < n && segA[i][j].feasible && cost(segA[i][j]) + J[i + 1][j] < J[i][j]) {
                    J[i][j] = cost(segA[i][j]) + J[i + 1][j];
                    dir[i][j] = 0;
                }
                if (j < n && segB[i][j].feasible && cost(segB[i][j]) + J[i][j + 1] < J[i][j]) {
                    J[i][j] = cost(segB[i][j]) + J[i][j + 1];
                    dir[i][j] = 1;
                }
                if (i < n && j < n && segC[i][j].feasible && cost(segC[i][j]) + J[i + 1][j + 1] < J[i][j]) {
                    J[i][j] = cost(segC[i][j]) + J[i + 1][j + 1];
                    dir[i][j] = 2;
                }
            }
        }

        if (J[0][0] == INF) {
            cerr << "Траектория не найдена: нет допустимого пути на сетке" << endl;
            return Trajectory();
        }
        return traceBack(ac, env);
    }

    // 4. Прямой проход от S0 к Sк по сохраненным направлениям.
    // Участки пересчитываются с текущей массой m = m0 - Gт.
    Trajectory traceBack(Aircraft &ac, const Environment &env) {
        Trajectory traj;
        traj.criterion = criterionName();
        ac.mass = ac.mass0;
        ac.x = 0; ac.y = H[0]; ac.V = V[0]; ac.theta = 0;

        const Segment &first = segmentOf(dir[0][0], 0, 0);
        ac.alpha = first.alpha;
        traj.addPoint({0, 0, H[0], V[0], 0, ac.mass, 0, first.alpha, first.mach, -1});

        int i = 0, j = 0;
        double t = 0, fuel = 0;
        while (i < n || j < n) {
            int type = dir[i][j];
            if (type < 0) {
                cerr << "Ошибка трассировки в узле (" << i << "," << j << ")" << endl;
                break;
            }
            int i2 = i + (type == 1 ? 0 : 1);
            int j2 = j + (type == 0 ? 0 : 1);
            Segment seg = computeSegment(type, V[i], H[j], V[i2], H[j2], ac.mass, ac, env);
            if (!seg.feasible) {
                cerr << "Участок стал недопустим при текущей массе" << endl;
                break;
            }
            double P = (seg.dfuel / seg.dt) * 3600.0 / ac.Cp * G;   // тяга на участке, Н
            fuel += ac.consumeFuel(seg.dt, P);
            t += seg.dt;
            double theta = asin(seg.sinTheta);
            ac.updateState(seg.dt, V[i2], H[j2], theta, seg.alpha);
            i = i2; j = j2;
            traj.addPoint({t, ac.x, ac.y, ac.V, fuel, ac.mass, theta * 180.0 / M_PI,
                           seg.alpha, seg.mach, type});
        }
        return traj;
    }

    // Служебная информация метода: параметры сетки, матрица минимальных стоимостей J
    // и матрица направлений (A - разгон, B - подъем, C - подъем-разгон).
    void saveOptimizationInfo(const string &filename) const {
        ofstream f(filename);
        f << "Критерий: " << criterionName() << "\n";
        f << "Сетка: " << n + 1 << " x " << n + 1 << " узлов, dV = " << (Vk - V0) / n * 3.6
          << " км/ч, dH = " << (Hk - H0) / n << " м\n";
        f << "Оценка функционала J(S0) при m = const: " << J[0][0]
          << (criterion == MIN_FUEL ? " кг" : " с") << "\n\n";

        int feasible = 0, total = 0;
        for (int i = 0; i <= n; i++)
            for (int j = 0; j <= n; j++) {
                if (i < n) { total++; feasible += segA[i][j].feasible; }
                if (j < n) { total++; feasible += segB[i][j].feasible; }
                if (i < n && j < n) { total++; feasible += segC[i][j].feasible; }
            }
        f << "Допустимых элементарных траекторий: " << feasible << " из " << total << "\n\n";

        f << "Матрица направлений (строки - H сверху вниз, столбцы - V слева направо):\n";
        const char sym[] = {'A', 'B', 'C'};
        for (int j = n; j >= 0; j--) {
            f << setw(6) << H[j] << " | ";
            for (int i = 0; i <= n; i++) {
                if (i == n && j == n) f << "K ";
                else if (dir[i][j] < 0) f << ". ";
                else f << sym[dir[i][j]] << " ";
            }
            f << "\n";
        }
        f << "\nМатрица J (минимальная стоимость пути из узла в Sк):\n";
        f << fixed << setprecision(1);
        for (int j = n; j >= 0; j--) {
            f << setw(6) << H[j] << " |";
            for (int i = 0; i <= n; i++) {
                if (J[i][j] == numeric_limits<double>::infinity()) f << setw(8) << "inf";
                else f << setw(8) << J[i][j];
            }
            f << "\n";
        }
    }
};

// ============================================================================
int main() {
    // 1. Загрузка параметров из файлов
    Aircraft ac;
    if (!ac.loadFromFile("aircraft_params.txt")) return 1;

    Environment env;
    if (!env.loadAtmosphereTable("atmosphere.csv")) return 1;

    // исходные данные варианта 5
    double V0 = 300.0 / 3.6, Vk = 500.0 / 3.6;
    double H0 = 300.0, Hk = 6000.0;
    int n = 20;

    filesystem::create_directories("results");

    // 2. Расчет оптимальной траектории по двум критериям и 3. сохранение результатов
    struct Run { DynamicProgrammingSolver::Criterion c; string tag; };
    for (Run run : {Run{DynamicProgrammingSolver::MIN_FUEL, "fuel"}, Run{DynamicProgrammingSolver::MIN_TIME, "time"}}) {
        DynamicProgrammingSolver solver(run.c, V0, Vk, H0, Hk, n);
        Trajectory traj = solver.computeOptimalTrajectory(ac, env);
        if (traj.points.empty()) return 1;

        cout << "\n=== Критерий: " << solver.criterionName() << " ===" << endl;
        traj.print();
        const TrajectoryPoint &end = traj.getFinalPoint();
        cout << "Итого: t = " << end.time << " с (" << end.time / 60.0 << " мин), топливо = "
             << end.fuel << " кг, L = " << end.x / 1000.0 << " км, m = " << end.mass << " кг" << endl;

        string csv = "trajectory_" + run.tag + ".csv";
        traj.saveToCSV("results/" + csv);
        traj.generatePlotScript("results/plot_" + run.tag + ".gp", csv);
        traj.saveReport("results/report_" + run.tag + ".txt");
        solver.saveOptimizationInfo("results/optimization_" + run.tag + ".txt");
    }
    cout << "\nРезультаты сохранены в папке results/" << endl;
    return 0;
}
