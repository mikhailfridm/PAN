#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <iomanip>
#include <sstream>
using namespace std;

struct TelemetryData {
    double time;
    double altitude;
    double speed;
    double heading;
    double fuel;
};

class TelemetryLogger {
private:
    string prefix;            // начало имени файла: telemetry_001.bin, telemetry_002.bin ...
    int fileIndex;
    size_t maxRecordsPerFile; // после стольких записей начинается новый файл
    size_t recordsInFile;
    ofstream fout;
    vector<string> files;     // все созданные файлы

    string makeFilename(int index) const {
        ostringstream name;
        name << prefix << "_" << setw(3) << setfill('0') << index << ".bin";
        return name.str();
    }

    void openNewFile() {
        if (fout.is_open()) fout.close();
        fileIndex++;
        string name = makeFilename(fileIndex);
        fout.open(name, ios::out | ios::binary | ios::trunc);
        recordsInFile = 0;
        files.push_back(name);
    }

public:
    TelemetryLogger(const string& prefix = "telemetry", size_t maxRecords = 1000)
        : prefix(prefix), fileIndex(0), maxRecordsPerFile(maxRecords), recordsInFile(0) {
        openNewFile();
    }

    ~TelemetryLogger() {
        if (fout.is_open()) fout.close();
    }

    bool logData(double time, double altitude, double speed, double heading, double fuel) {
        rotateFileIfNeeded();
        TelemetryData d = {time, altitude, speed, heading, fuel};
        fout.write(reinterpret_cast<const char*>(&d), sizeof(TelemetryData));
        fout.flush();
        if (!fout.good()) {
            cerr << "Ошибка записи телеметрии" << endl;
            return false;
        }
        recordsInFile++;
        return true;
    }

    void rotateFileIfNeeded() {
        if (recordsInFile >= maxRecordsPerFile) {
            openNewFile();
        }
    }

    vector<TelemetryData> readLogFile(const string& filename) {
        vector<TelemetryData> data;
        ifstream fin(filename, ios::binary);
        if (!fin) {
            cerr << "Ошибка открытия файла " << filename << endl;
            return data;
        }
        fin.seekg(0, ios::end);
        streamsize size = fin.tellg();
        fin.seekg(0, ios::beg);
        size_t count = size / sizeof(TelemetryData);
        data.resize(count);
        fin.read(reinterpret_cast<char*>(data.data()), count * sizeof(TelemetryData));
        return data;
    }

    void printLogSummary() {
        cout << fixed << setprecision(1);
        for (const auto& name : files) {
            vector<TelemetryData> data = readLogFile(name);
            cout << "Файл " << name << ": " << data.size() << " записей ("
                 << data.size() * sizeof(TelemetryData) << " байт)" << endl;
            for (const auto& d : data) {
                cout << "  Time: " << d.time << ", Altitude: " << d.altitude << ", Speed: " << d.speed
                     << ", Heading: " << d.heading << ", Fuel: " << d.fuel << endl;
            }
            if (!data.empty()) {
                cout << "  Набор высоты: " << data.back().altitude - data.front().altitude
                     << " м, израсходовано топлива: " << data.front().fuel - data.back().fuel << endl;
            }
        }
    }
};

int main() {
    {
        TelemetryLogger logger("telemetry");
        logger.logData(0.0, 100.0, 25.0, 45.0, 80.0);
        logger.logData(1.0, 105.0, 27.0, 46.0, 79.5);
        logger.logData(2.0, 110.0, 29.0, 47.0, 79.0);
        cout << "=== Запись в один файл ===" << endl;
        logger.printLogSummary();
    }

    {
        // проверка ротации: не больше 2 записей в файле
        TelemetryLogger logger("telemetry_rot", 2);
        logger.logData(0.0, 100.0, 25.0, 45.0, 80.0);
        logger.logData(1.0, 105.0, 27.0, 46.0, 79.5);
        logger.logData(2.0, 110.0, 29.0, 47.0, 79.0);
        cout << "\n=== Ротация файлов (2 записи на файл) ===" << endl;
        logger.printLogSummary();
    }
    return 0;
}
