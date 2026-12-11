#include <iostream>
#include <string>
#include <fstream>
#include <vector>
#include <limits>

using namespace std;

// Структура "Подразделение организации" (Вариант 2)
struct Department {
    string name;             // Название подразделения
    string headFullName;     // ФИО начальника
    int totalEmployees;      // Число сотрудников
    int employeesOnVacation; // Число сотрудников в отпуске
};

// Функция вывода списка подразделений в поток (на экран)
void printDepartments(ostream& out, const vector<Department>& deps) {
    for (size_t i = 0; i < deps.size(); ++i) {
        out << "Подразделение №" << (i + 1) << ": "
            << deps[i].name << " | Начальник: " << deps[i].headFullName
            << " | Всего сотрудников: " << deps[i].totalEmployees
            << " | В отпуске: " << deps[i].employeesOnVacation << endl;
    }
}

// Функция записи данных в файл (текстовый или двоичный режим)
bool writeToFile(const string& fileName, const string& openMode, const vector<Department>& deps) {
    int n = static_cast<int>(deps.size());

    if (openMode == "text") {
        ofstream fout(fileName);
        if (!fout) return false;

        fout << n << endl;
        for (const auto& dep : deps) {
            fout << dep.name << endl
                 << dep.headFullName << endl
                 << dep.totalEmployees << ' ' << dep.employeesOnVacation << endl;
        }
        fout.close();
        return true;
    } 
    else if (openMode == "binary") {
        ofstream fout(fileName, ios::binary);
        if (!fout) return false;

        fout.write(reinterpret_cast<const char*>(&n), sizeof(n));
        for (const auto& dep : deps) {
            // Записываем строки с нуль-терминатором '\0' в конце
            fout << dep.name << '\0' << dep.headFullName << '\0';
            fout.write(reinterpret_cast<const char*>(&dep.totalEmployees), sizeof(dep.totalEmployees));
            fout.write(reinterpret_cast<const char*>(&dep.employeesOnVacation), sizeof(dep.employeesOnVacation));
        }
        fout.close();
        return true;
    }
    return false;
}

// Функция чтения данных из файла (текстовый или двоичный режим)
bool readFromFile(const string& fileName, const string& openMode, vector<Department>& deps) {
    int n = 0;

    if (openMode == "text") {
        ifstream fin(fileName);
        if (!fin) return false;

        fin >> n;
        fin.ignore(numeric_limits<streamsize>::max(), '\n'); // Очищаем буфер до конца строки
        deps.resize(n);

        for (auto& dep : deps) {
            getline(fin, dep.name);
            getline(fin, dep.headFullName);
            fin >> dep.totalEmployees >> dep.employeesOnVacation;
            fin.ignore(numeric_limits<streamsize>::max(), '\n');
        }
        fin.close();
        return true;
    } 
    else if (openMode == "binary") {
        ifstream fin(fileName, ios::binary);
        if (!fin) return false;

        fin.read(reinterpret_cast<char*>(&n), sizeof(n));
        deps.resize(n);

        for (auto& dep : deps) {
            getline(fin, dep.name, '\0');
            getline(fin, dep.headFullName, '\0');
            fin.read(reinterpret_cast<char*>(&dep.totalEmployees), sizeof(dep.totalEmployees));
            fin.read(reinterpret_cast<char*>(&dep.employeesOnVacation), sizeof(dep.employeesOnVacation));
        }
        fin.close();
        return true;
    }
    return false;
}

int main(int argc, const char* argv[]) {
    // Настройка кодировки для корректного отображения кириллицы в Windows
    setlocale(LC_ALL, "Russian");

    // Проверка количества параметров командной строки
    if (argc != 4) {
        cerr << "Ошибка: необходимо передать 3 параметра командной строки." << endl;
        cerr << "Пример: program.exe write text data.txt" << endl;
        return 1;
    }

    const string mode = argv[1];     // "write" или "read"
    const string openMode = argv[2]; // "text" или "binary"
    const string fileName = argv[3]; // Имя файла

    if (openMode != "text" && openMode != "binary") {
        cerr << "Ошибка: второй параметр должен быть 'text' или 'binary'." << endl;
        return 2;
    }

    vector<Department> departments;

    if (mode == "write") {
        int n;
        cout << "Введите количество подразделений (n): ";
        cin >> n;
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        departments.resize(n);
        for (int i = 0; i < n; ++i) {
            cout << "\n--- Подразделение №" << (i + 1) << " ---" << endl;
            cout << "Название подразделения: ";
            getline(cin, departments[i].name);

            cout << "ФИО начальника: ";
            getline(cin, departments[i].headFullName);

            cout << "Число сотрудников: ";
            cin >> departments[i].totalEmployees;

            cout << "Число сотрудников в отпуске: ";
            cin >> departments[i].employeesOnVacation;
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
        }

        if (writeToFile(fileName, openMode, departments)) {
            cout << "\nДанные успешно записаны в файл " << fileName << endl;
        } else {
            cerr << "\nОшибка при открытии файла для записи!" << endl;
            return 3;
        }
    } 
    else if (mode == "read") {
        if (readFromFile(fileName, openMode, departments)) {
            cout << "\nДанные, прочитанные из файла " << fileName << ":\n" << endl;
            printDepartments(cout, departments);
        } else {
            cerr << "\nОшибка: файл не найден или не удалось открыть!" << endl;
            return 4;
        }
    } 
    else {
        cerr << "Ошибка: первый параметр должен быть 'write' или 'read'." << endl;
        return 5;
    }

    return 0;
}
