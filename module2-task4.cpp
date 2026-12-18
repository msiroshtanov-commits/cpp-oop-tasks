// Модульний контроль №2. Завдання 4
// Сіроштанов Максим Володимирович, ІК-52
#include <iostream>
#ifdef _WIN32
#include <windows.h>
#endif
using namespace std;

template <typename T1, typename T2>
class NumberPair {
private:
    T1 first;
    T2 second;
public:
    NumberPair(T1 a, T2 b) : first(a), second(b) {}

    T1 getFirst() const {
        return first;
    }
    T2 getSecond() const {
        return second;
    }

    void show() const {
        cout << "Перше число: " << first << endl;
        cout << "Друге число: " << second << endl;
    }
};

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    NumberPair<int, double> pair1(15, 3.14);
    NumberPair<double, int> pair2(7.5, 52);
    NumberPair<float, long> pair3(2.5f, 100000L);

    cout << "Завдання 4. Шаблон класу" << endl;
    cout << "\nПара int і double:" << endl;
    pair1.show();

    cout << "\nПара double і int:" << endl;
    pair2.show();

    cout << "\nПара float і long:" << endl;
    pair3.show();
    return 0;
}
