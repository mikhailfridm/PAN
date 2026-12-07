#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <map>
#include <iomanip>
#include <sstream>
using namespace std;

struct Rule {
    double min;
    double max;
};

class DataValidator {
private:
    map<string, Rule> rules;
    vector<string> reportLines;  // строки отчета по каждой проверке
    int checksTotal;
    int checksPassed;

    // проверка одного значения по правилу; текст ошибки пишется в msg
    bool checkValue(const string& field, const string& title, double value, string& msg) {
        auto it = rules.find(field);
        if (it == rules.end()) return true;  // правила нет - значение не ограничено
        ostringstream s;
        s << fixed << setprecision(1);
        if (value > it->second.max) {
            s << title << " " << value << " превышает максимум " << it->second.max;
            msg = s.str();
            return false;
        }
        if (value < it->second.min) {
            s << title << " " << value << " меньше минимума " << it->second.min;
            msg = s.str();
            return false;
        }
        return true;
    }

    void addResult(const string& name, bool ok, const string& msg) {
        checksTotal++;
        if (ok) {
            checksPassed++;
            reportLines.push_back(name + ": OK");
        } else {
            reportLines.push_back(name + ": ОШИБКА - " + msg);
        }
    }

public:
    DataValidator() : checksTotal(0), checksPassed(0) {}

    void addValidationRule(const string& field, double min, double max) {
        rules[field] = {min, max};
    }

    bool validateCoordinates(double x, double y, double z) {
        string msg;
        bool ok = checkValue("x", "координата x", x, msg) &&
                  checkValue("y", "координата y", y, msg) &&
                  checkValue("z", "высота", z, msg);
        addResult("Координаты", ok, msg);
        return ok;
    }

    bool validateSpeed(double speed) {
        string msg;
        bool ok = checkValue("speed", "скорость", speed, msg);
        addResult("Скорость", ok, msg);
        return ok;
    }

    bool validateAcceleration(double acceleration) {
        string msg;
        bool ok = checkValue("acceleration", "ускорение", acceleration, msg);
        addResult("Ускорение", ok, msg);
        return ok;
    }

    double getValidationScore() {
        if (checksTotal == 0) return 100.0;
        return 100.0 * checksPassed / checksTotal;
    }

    void generateValidationReport() {
        ofstream fout("validation_report.txt");
        if (!fout.is_open()) {
            cerr << "Ошибка открытия validation_report.txt" << endl;
            return;
        }
        fout << "Отчет валидации:\n";
        for (const auto& line : reportLines) fout << line << "\n";
        fout << "Общий результат: " << getValidationScore() << "% данных валидны\n";
    }
};

int main() {
    DataValidator validator;
    validator.addValidationRule("x", -10000.0, 10000.0);
    validator.addValidationRule("y", -10000.0, 10000.0);
    validator.addValidationRule("z", 0.0, 5000.0);
    validator.addValidationRule("speed", 0.0, 300.0);
    validator.addValidationRule("acceleration", -20.0, 20.0);

    validator.validateCoordinates(5000.5, 3000.2, 10000.0);
    validator.validateSpeed(350.0);
    validator.validateAcceleration(25.0);
    validator.generateValidationReport();

    ifstream fin("validation_report.txt");
    string line;
    while (getline(fin, line)) cout << line << endl;
    return 0;
}
