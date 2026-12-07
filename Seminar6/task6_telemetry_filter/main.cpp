#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
using namespace std;

class TelemetryFilter {
private:
    vector<string> header;
    vector<vector<string>> data;
    size_t loadedCount;
    size_t removedCount;

    static string trim(const string& s) {
        size_t b = s.find_first_not_of(" \t\r");
        size_t e = s.find_last_not_of(" \t\r");
        if (b == string::npos) return "";
        return s.substr(b, e - b + 1);
    }

    static vector<string> split(const string& line) {
        vector<string> cells;
        stringstream ss(line);
        string cell;
        while (getline(ss, cell, ',')) cells.push_back(trim(cell));
        return cells;
    }

public:
    TelemetryFilter() : loadedCount(0), removedCount(0) {}

    bool loadFromCSV(const string& filename) {
        ifstream fin(filename);
        if (!fin.is_open()) {
            cerr << "Ошибка открытия файла " << filename << endl;
            return false;
        }
        string line;
        getline(fin, line);
        header = split(line);
        data.clear();
        while (getline(fin, line)) {
            size_t comment = line.find("//");          // отбрасываем комментарии в строке
            if (comment != string::npos) line = line.substr(0, comment);
            line = trim(line);
            if (line.empty()) continue;
            data.push_back(split(line));
        }
        loadedCount = data.size();
        return true;
    }

    void filterData() {
        auto isValidAltitude = [](double alt) { return alt >= 0 && alt <= 20000; };
        auto isValidSpeed = [](double speed) { return speed >= 0 && speed <= 500; };

        // столбцы: time,altitude,speed,heading,fuel
        auto isInvalidRow = [&](const vector<string>& row) {
            if (row.size() < 5) return true;
            try {
                double alt = stod(row[1]);
                double speed = stod(row[2]);
                if (!isValidAltitude(alt)) {
                    cout << "Удалена запись t=" << row[0] << ": некорректная высота " << alt << endl;
                    return true;
                }
                if (!isValidSpeed(speed)) {
                    cout << "Удалена запись t=" << row[0] << ": некорректная скорость " << speed << endl;
                    return true;
                }
            } catch (const exception&) {
                cout << "Удалена запись t=" << row[0] << ": нечисловые данные" << endl;
                return true;
            }
            return false;
        };

        size_t before = data.size();
        data.erase(remove_if(data.begin(), data.end(), isInvalidRow), data.end());
        removedCount = before - data.size();
    }

    bool saveToCSV(const string& filename) {
        ofstream fout(filename);
        if (!fout.is_open()) return false;
        for (size_t i = 0; i < header.size(); i++) fout << header[i] << (i + 1 < header.size() ? "," : "\n");
        for (const auto& row : data) {
            for (size_t i = 0; i < row.size(); i++) fout << row[i] << (i + 1 < row.size() ? "," : "\n");
        }
        return fout.good();
    }

    void printFilteredStats() {
        cout << "Загружено записей: " << loadedCount << endl;
        cout << "Удалено некорректных: " << removedCount << endl;
        cout << "Осталось корректных: " << data.size() << endl;
    }
};

int main() {
    TelemetryFilter filter;
    if (!filter.loadFromCSV("telemetry.csv")) return 1;
    filter.filterData();
    filter.printFilteredStats();
    if (filter.saveToCSV("telemetry_filtered.csv")) {
        cout << "Отфильтрованные данные записаны в telemetry_filtered.csv" << endl;
    }
    return 0;
}
