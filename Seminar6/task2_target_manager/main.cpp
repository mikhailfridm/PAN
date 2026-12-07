#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
#include <iomanip>
using namespace std;

struct Target {
    int id;
    string name;
    double x, y, z;
    double priority;
    double distance;
};

class TargetManager {
private:
    vector<Target> targets;
    string filename;

public:
    TargetManager(const string& filename = "targets.txt") : filename(filename) {}

    void setFilename(const string& name) {
        filename = name;
    }

    void addTarget(int id, const string& name, double x, double y, double z,
                   double priority, double distance) {
        targets.push_back({id, name, x, y, z, priority, distance});
    }

    bool removeTarget(int target_id) {
        auto it = find_if(targets.begin(), targets.end(),
                          [target_id](const Target& t) { return t.id == target_id; });
        if (it == targets.end()) return false;
        targets.erase(it);
        return true;
    }

    void saveTargetsToFile() {
        ofstream fout(filename);
        if (!fout.is_open()) {
            cerr << "Ошибка открытия файла " << filename << endl;
            return;
        }
        fout << fixed << setprecision(1);
        for (const auto& t : targets) {
            fout << t.id << "," << t.name << "," << t.x << "," << t.y << "," << t.z << ","
                 << t.priority << "," << t.distance << "\n";
        }
    }

    void loadTargetsFromFile() {
        ifstream fin(filename);
        if (!fin.is_open()) {
            cerr << "Ошибка открытия файла " << filename << endl;
            return;
        }
        targets.clear();
        string line;
        while (getline(fin, line)) {
            if (line.empty()) continue;
            stringstream ss(line);
            string val;
            Target t;
            getline(ss, val, ','); t.id = stoi(val);
            getline(ss, t.name, ',');
            getline(ss, val, ','); t.x = stod(val);
            getline(ss, val, ','); t.y = stod(val);
            getline(ss, val, ','); t.z = stod(val);
            getline(ss, val, ','); t.priority = stod(val);
            getline(ss, val, ','); t.distance = stod(val);
            targets.push_back(t);
        }
    }

    vector<Target> getHighPriorityTargets(double min_priority) {
        vector<Target> result;
        copy_if(targets.begin(), targets.end(), back_inserter(result),
                [min_priority](const Target& t) { return t.priority >= min_priority; });
        return result;
    }

    void sortByDistance() {
        sort(targets.begin(), targets.end(),
             [](const Target& a, const Target& b) { return a.distance < b.distance; });
    }

    static void print(const vector<Target>& list) {
        cout << fixed << setprecision(1);
        for (const auto& t : list) {
            cout << "ID: " << t.id << ", " << t.name << ", Position: (" << t.x << ", " << t.y
                 << ", " << t.z << "), Priority: " << t.priority << ", Distance: " << t.distance << endl;
        }
    }

    void printTargets() {
        print(targets);
    }
};

int main() {
    TargetManager manager("targets.txt");
    manager.loadTargetsFromFile();
    manager.addTarget(4, "Name4", 200.0, 100.0, 20.0, 0.7, 1800.0);

    cout << "Цели в системе:" << endl;
    manager.printTargets();

    cout << "\nЦели с приоритетом >= 0.7:" << endl;
    TargetManager::print(manager.getHighPriorityTargets(0.7));

    manager.sortByDistance();
    cout << "\nЦели по возрастанию дальности:" << endl;
    manager.printTargets();

    manager.removeTarget(3);
    cout << "\nПосле удаления цели ID 3:" << endl;
    manager.printTargets();

    // результат сохраняем в отдельный файл, чтобы не портить входные данные
    manager.setFilename("targets_out.txt");
    manager.saveTargetsToFile();
    cout << "\nСписок целей сохранен в targets_out.txt" << endl;
    return 0;
}
