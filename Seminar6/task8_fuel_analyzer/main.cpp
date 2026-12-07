#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
#include <numeric>
#include <iomanip>
using namespace std;

class FuelAnalyzer {
private:
    vector<double> time_data;
    vector<double> fuel_data;
    vector<double> rpm_data;
    vector<size_t> anomalies;   // индексы аномальных записей
    double threshold;
    double baseline;            // опорный расход, от которого считается порог

public:
    FuelAnalyzer(double threshold = 1.5) : threshold(threshold), baseline(0.0) {}

    bool loadData(const string& filename) {
        ifstream fin(filename);
        if (!fin.is_open()) {
            cerr << "Ошибка открытия файла " << filename << endl;
            return false;
        }
        string line;
        getline(fin, line);  // заголовок
        while (getline(fin, line)) {
            size_t comment = line.find("//");
            if (comment != string::npos) line = line.substr(0, comment);
            if (line.find_first_not_of(" \t\r") == string::npos) continue;
            stringstream ss(line);
            string val;
            getline(ss, val, ','); time_data.push_back(stod(val));
            getline(ss, val, ','); fuel_data.push_back(stod(val));
            getline(ss, val, ','); rpm_data.push_back(stod(val));
        }
        return !fuel_data.empty();
    }

    double calculateAverageConsumption() {
        if (fuel_data.empty()) return 0.0;
        return accumulate(fuel_data.begin(), fuel_data.end(), 0.0) / fuel_data.size();
    }

    // Опорный уровень - медиана расхода. Среднее сам выброс завышает:
    // для этих данных среднее 138.2, порог 1.5*138.2 = 207.3, и выброс 200 не находится.
    // Медиана (127) от одиночных выбросов почти не зависит: порог 190.5.
    void detectAnomalies() {
        vector<double> sorted = fuel_data;
        sort(sorted.begin(), sorted.end());
        size_t n = sorted.size();
        baseline = (n % 2 == 1) ? sorted[n / 2] : (sorted[n / 2 - 1] + sorted[n / 2]) / 2.0;

        auto isAnomaly = [avg = baseline, threshold = threshold](double consumption) {
            return consumption > avg * threshold;
        };

        anomalies.clear();
        for (size_t i = 0; i < fuel_data.size(); i++) {
            if (isAnomaly(fuel_data[i])) anomalies.push_back(i);
        }
    }

    void generateReport(const string& filename) {
        ofstream fout(filename);
        if (!fout.is_open()) {
            cerr << "Ошибка открытия файла " << filename << endl;
            return;
        }
        double sumNormal = 0.0;
        size_t countNormal = 0;
        for (size_t i = 0; i < fuel_data.size(); i++) {
            if (find(anomalies.begin(), anomalies.end(), i) == anomalies.end()) {
                sumNormal += fuel_data[i];
                countNormal++;
            }
        }

        fout << fixed << setprecision(1);
        fout << "Отчет по расходу топлива\n";
        fout << "Записей: " << fuel_data.size() << "\n";
        fout << "Средний расход (все записи): " << calculateAverageConsumption() << "\n";
        if (countNormal > 0) fout << "Средний расход без аномалий: " << sumNormal / countNormal << "\n";
        fout << "Опорный расход (медиана): " << baseline << ", порог аномалии: "
             << baseline * threshold << "\n";
        fout << "Аномалий: " << anomalies.size() << "\n";
        for (size_t i : anomalies) {
            fout << "  t=" << time_data[i] << ": расход " << fuel_data[i] << " при " << rpm_data[i]
                 << " об/мин (в " << fuel_data[i] / baseline << " раза выше опорного)\n";
        }
    }
};

int main() {
    FuelAnalyzer analyzer;
    if (!analyzer.loadData("fuel_data.csv")) return 1;
    analyzer.detectAnomalies();
    analyzer.generateReport("fuel_report.txt");

    ifstream fin("fuel_report.txt");
    string line;
    while (getline(fin, line)) cout << line << endl;
    return 0;
}
