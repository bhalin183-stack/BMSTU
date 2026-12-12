#include <iostream>
#include <utility> // для std::forward и std::move
#include <string>

using namespace std;

// ============================================================================
// Пользовательский класс для демонстрации (из методички + доп. методы)
// ============================================================================
class MyPoint {
private:
    int x, y;
    string label;

public:
    MyPoint(int x, int y, string label = "Point") : x(x), y(y), label(move(label)) {
        cout << "[Конструктор MyPoint]: " << this->label << "(" << x << ", " << y << ")\n";
    }

    ~MyPoint() {
        cout << "[Деструктор MyPoint]: " << label << "(" << x << ", " << y << ")\n";
    }

    void print() const {
        cout << label << " -> x = " << x << ", y = " << y << "\n";
    }

    void moveBy(int dx, int dy) {
        x += dx;
        y += dy;
    }
};

// ============================================================================
// ЧАСТЬ 1: Аналог std::unique_ptr — шаблон класса MyUnique
// ============================================================================
template<class T>
class MyUnique {
private:
    T* p = nullptr;

public:
    // Конструктор от «сырого» указателя
    explicit MyUnique(T* p = nullptr) : p(p) {}

    // Деструктор освобождает память
    ~MyUnique() {
        delete p;
    }

    // Запрещаем копирование (конструктор и оператор присваивания)
    MyUnique(const MyUnique&) = delete;
    MyUnique& operator=(const MyUnique&) = delete;

    // Конструктор перемещения
    MyUnique(MyUnique&& other) noexcept : p(other.p) {
        other.p = nullptr;
    }

    // Оператор присваивания с перемещением
    MyUnique& operator=(MyUnique&& other) noexcept {
        if (this != &other) {
            delete p;          // Освобождаем текущие ресурсы
            p = other.p;       // Забираем указатель
            other.p = nullptr; // Обнуляем источник
        }
        return *this;
    }

    // Возврат «сырого» указателя
    T* get() const {
        return p;
    }

    // Перегрузка разыменования и доступа к членам класса
    T& operator*() const {
        return *p;
    }

    T* operator->() const {
        return p;
    }

    // Проверка на пустоту (удобно для проверок после std::move)
    explicit operator bool() const {
        return p != nullptr;
    }
};

// Глобальная шаблонная функция создания MyUnique с perfect forwarding
template<typename T, typename... Args>
MyUnique<T> Make_MyUnique(Args&&... args) {
    return MyUnique<T>(new T(forward<Args>(args)...));
}

// ============================================================================
// ЧАСТЬ 2: Аналог std::shared_ptr — шаблон класса MyShared
// ============================================================================
template<class T>
class MyShared {
private:
    T* p = nullptr;
    size_t* ref_count = nullptr; // Счётчик владельцев

    // Вспомогательный метод для уменьшения счётчика и очистки памяти
    void release() {
        if (ref_count) {
            (*ref_count)--;
            if (*ref_count == 0) {
                delete p;
                delete ref_count;
            }
        }
        p = nullptr;
        ref_count = nullptr;
    }

public:
    // Конструктор от «сырого» указателя
    explicit MyShared(T* p = nullptr) : p(p) {
        if (p != nullptr) {
            ref_count = new size_t(1);
        }
    }

    // Деструктор
    ~MyShared() {
        release();
    }

    // Конструктор копирования (разрешён: увеличиваем счётчик)
    MyShared(const MyShared& other) : p(other.p), ref_count(other.ref_count) {
        if (ref_count) {
            (*ref_count)++;
        }
    }

    // Оператор присваивания с копированием
    MyShared& operator=(const MyShared& other) {
        if (this != &other) {
            release(); // Освобождаем текущее владение
            p = other.p;
            ref_count = other.ref_count;
            if (ref_count) {
                (*ref_count)++;
            }
        }
        return *this;
    }

    // Конструктор перемещения (передаём владение без изменения счётчика)
    MyShared(MyShared&& other) noexcept : p(other.p), ref_count(other.ref_count) {
        other.p = nullptr;
        other.ref_count = nullptr;
    }

    // Оператор присваивания с перемещением
    MyShared& operator=(MyShared&& other) noexcept {
        if (this != &other) {
            release();
            p = other.p;
            ref_count = other.ref_count;
            other.p = nullptr;
            other.ref_count = nullptr;
        }
        return *this;
    }

    // Возврат «сырого» указателя
    T* get() const {
        return p;
    }

    // Перегрузка операций * и ->
    T& operator*() const {
        return *p;
    }

    T* operator->() const {
        return p;
    }

    // Дополнительный метод для демонстрации работы счётчика ссылок
    size_t use_count() const {
        return ref_count ? *ref_count : 0;
    }

    explicit operator bool() const {
        return p != nullptr;
    }
};

// Глобальная шаблонная функция создания MyShared с perfect forwarding
template<typename T, typename... Args>
MyShared<T> Make_MyShared(Args&&... args) {
    return MyShared<T>(new T(forward<Args>(args)...));
}

// ============================================================================
// Демонстрация работы в main()
// ============================================================================
int main() {
    setlocale(LC_ALL, "Russian");

    cout << "=== ЧАСТЬ 1: Демонстрация MyUnique ===\n";
    {
        // Создание через Make_MyUnique с передачей параметров конструктора MyPoint
        MyUnique<MyPoint> uPtr1 = Make_MyUnique<MyPoint>(10, 20, "UniqueA");

        // Использование оператора -> и метода get()
        uPtr1->print();
        cout << "Сырой указатель uPtr1.get(): " << uPtr1.get() << "\n";

        // Использование оператора *
        (*uPtr1).moveBy(5, -5);
        uPtr1->print();

        // Попытка копирования вызовет ошибку компиляции (как и требуется по заданию):
        // MyUnique<MyPoint> uPtrCopy = uPtr1; // ОШИБКА: конструктор копирования удалён

        // Перемещение владения (конструктор перемещения)
        MyUnique<MyPoint> uPtr2 = move(uPtr1);
        cout << "После move: uPtr1.get() = " << uPtr1.get()
             << ", uPtr2.get() = " << uPtr2.get() << "\n";

        // Перемещающее присваивание
        MyUnique<MyPoint> uPtr3 = Make_MyUnique<MyPoint>(1, 2, "UniqueB");
        uPtr3 = move(uPtr2); // UniqueB уничтожится здесь, uPtr3 станет владеть UniqueA
        uPtr3->print();
    } // Здесь UniqueA автоматически удалится деструктором uPtr3

    cout << "\n=== ЧАСТЬ 2: Демонстрация MyShared ===\n";
    {
        MyShared<MyPoint> sPtr1 = Make_MyShared<MyPoint>(100, 200, "SharedPoint");
        cout << "Счётчик ссылок sPtr1: " << sPtr1.use_count() << "\n";

        {
            // Копирование (конструктор копирования)
            MyShared<MyPoint> sPtr2 = sPtr1;
            cout << "После копирования в sPtr2, счётчик: " << sPtr1.use_count() << "\n";

            // Присваивание с копированием
            MyShared<MyPoint> sPtr3;
            sPtr3 = sPtr2;
            cout << "После присваивания в sPtr3, счётчик: " << sPtr1.use_count() << "\n";

            // Изменяем объект через один указатель, проверяем через другой
            sPtr2->moveBy(50, 50);
            (*sPtr3).print();
            cout << "Сырой адрес совпадает: " << sPtr1.get() << " == " << sPtr3.get() << "\n";
        } // sPtr2 и sPtr3 выходят из области видимости, объект НЕ удаляется

        cout << "После выхода sPtr2 и sPtr3 из блока, счётчик sPtr1: " << sPtr1.use_count() << "\n";

        // Перемещение в MyShared
        MyShared<MyPoint> sPtr4 = move(sPtr1);
        cout << "После перемещения в sPtr4: sPtr1.get() = " << sPtr1.get()
             << ", счётчик sPtr4 = " << sPtr4.use_count() << "\n";
    } // Счётчик становится 0 — память под SharedPoint освобождается

    return 0;
}
