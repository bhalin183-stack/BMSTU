#include <iostream>
#include <fstream>
#include <string>
#include <list>
#include <vector>
#include <set>
#include <unordered_set>
#include <algorithm>
#include <iterator>
#include <functional>
#include <cmath>

using namespace std;

// Класс "Банковский вклад" (Вариант 2)
class BankDeposit {
private:
    string name;     // Название вклада
    double amount;   // Сумма вклада
    string currency; // Тип валюты
    double rate;     // Ставка в % годовых

public:
    // Конструктор по умолчанию
    BankDeposit() : name(""), amount(0.0), currency("RUB"), rate(0.0) {}

    // Конструктор с параметрами
    BankDeposit(const string& name, double amount, const string& currency, double rate)
        : name(name), amount(amount), currency(currency), rate(rate) {}

    // Конструктор копирования и перемещения, а также операторы присваивания
    // явно не требуются (Rule of Zero), так как класс не владеет сырыми указателями,
    // а стандартные поля (string, double) корректно копируются и перемещаются компилятором.
    BankDeposit(const BankDeposit&) = default;
    BankDeposit(BankDeposit&&) noexcept = default;
    BankDeposit& operator=(const BankDeposit&) = default;
    BankDeposit& operator=(BankDeposit&&) noexcept = default;
    ~BankDeposit() = default;

    // Геттеры для хеш-функции и доступа к полям
    string getName() const { return name; }
    double getAmount() const { return amount; }
    string getCurrency() const { return currency; }
    double getRate() const { return rate; }

    // Перегрузка оператора < для сортировки по сумме вклада (нужен для list::sort() и std::set)
    bool operator<(const BankDeposit& other) const {
        if (abs(amount - other.amount) > 1e-9) {
            return amount < other.amount;
        }
        // Если суммы равны, сравниваем по названию, чтобы std::set не отбросил разные вклады с одной суммой
        if (name != other.name) {
            return name < other.name;
        }
        return currency < other.currency;
    }

    // Перегрузка оператора == (необходим для работы std::unordered_set)
    bool operator==(const BankDeposit& other) const {
        return name == other.name &&
               abs(amount - other.amount) < 1e-9 &&
               currency == other.currency &&
               abs(rate - other.rate) < 1e-9;
    }

    // Перегрузка оператора вставки в поток <<
    friend ostream& operator<<(ostream& out, const BankDeposit& dep) {
        out << "Вклад: \"" << dep.name << "\" | Сумма: " << dep.amount
            << " " << dep.currency << " | Ставка: " << dep.rate << "%";
        return out;
    }
};

// Пользовательский функтор хеширования для std::unordered_set (ЛР 5)
struct BankDepositHasher {
    size_t operator()(const BankDeposit& dep) const {
        size_t h1 = hash<string>{}(dep.getName());
        size_t h2 = hash<double>{}(dep.getAmount());
        size_t h3 = hash<string>{}(dep.getCurrency());
        size_t h4 = hash<double>{}(dep.getRate());
        return h1 ^ (h2 << 1) ^ (h3 << 2) ^ (h4 << 3);
    }
};

// Шаблонная функция для красивого вывода любого контейнера в поток
template <typename Container>
void printContainer(ostream& out, const string& title, const Container& container) {
    out << "=== " << title << " ===" << endl;
    for (const auto& item : container) {
        out << item << endl;
    }
    out << endl;
}

int main() {
    setlocale(LC_ALL, "Russian");

    ifstream fin("input.txt");
    if (!fin) {
        cerr << "Ошибка: не удалось открыть файл input.txt!" << endl;
        return 1;
    }

    // --- ЛАБОРАТОРНАЯ РАБОТА № 4 ---
    list<BankDeposit> depositList;
    string name, currency;
    double amount, rate;

    // Чтение данных из input.txt
    // Формат файла: каждая запись из 4 строк (Название, Сумма, Валюта, Ставка)
    while (getline(fin, name)) {
        if (name.empty()) continue; // Пропуск случайных пустых строк
        fin >> amount >> currency >> rate;
        fin.ignore(1000, '\n'); // Очищаем остаток строки после чтения числа
        depositList.emplace_back(name, amount, currency, rate);
    }
    fin.close();

    ofstream fout("output.txt");
    if (!fout) {
        cerr << "Ошибка: не удалось создать файл output.txt!" << endl;
        return 2;
    }

    // 1. Вывод исходного контейнера (list)
    printContainer(fout, "ЛР4: Исходный контейнер (std::list)", depositList);

    // 2. Копирование из list в vector с помощью std::copy
    vector<BankDeposit> depositVector;
    copy(depositList.begin(), depositList.end(), back_inserter(depositVector));

    // 3. Сортировка исходного контейнера list методом sort() без параметров
    depositList.sort();
    printContainer(fout, "ЛР4: Отсортированный контейнер (std::list по сумме вклада)", depositList);

    // 4. Вывод скопированного контейнера (vector)
    printContainer(fout, "ЛР4: Скопированный контейнер (std::vector)", depositVector);

    // --- ЛАБОРАТОРНАЯ РАБОТА № 5 ---
    // 5. Заполнение упорядоченного контейнера std::set (сортируется автоматически через operator<)
    set<BankDeposit> depositSet(depositList.begin(), depositList.end());
    printContainer(fout, "ЛР5: Упорядоченный контейнер (std::set)", depositSet);
    printContainer(cout, "ЛР5: Упорядоченный контейнер (std::set)", depositSet);

    // 6. Заполнение неупорядоченного контейнера std::unordered_set
    unordered_set<BankDeposit, BankDepositHasher> depositUnorderedSet(depositList.begin(), depositList.end());
    printContainer(fout, "ЛР5: Неупорядоченный контейнер (std::unordered_set)", depositUnorderedSet);
    printContainer(cout, "ЛР5: Неупорядоченный контейнер (std::unordered_set)", depositUnorderedSet);

    fout.close();
    cout << "Обработка завершена. Все результаты сохранены в output.txt" << endl;

    return 0;
}
