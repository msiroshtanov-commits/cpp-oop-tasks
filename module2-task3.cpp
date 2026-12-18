// Модульний контроль №2. Завдання 3
// Сіроштанов Максим Володимирович, ІК-52
#include <iostream>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#endif
using namespace std;

// Пошук усіх елементів у включному діапазоні [low, high].
template <typename T>
vector<T> findInRange(const T arr[], int size, T low, T high) {
    vector<T> result;
    for (int i = 0; i < size; i++) {
        if (arr[i] >= low && arr[i] <= high) {
            result.push_back(arr[i]);
        }
    }
    return result;
}

template <typename T>
void printResult(const vector<T>& result) {
    if (result.empty()) {
        cout << "Елементів не знайдено";
    } else {
        for (const T& value : result) {
            cout << value << " ";
        }
    }
    cout << endl;
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    int numbers[] = { 2, 5, 10, 13, 20, 25 };
    double fractions[] = { 1.5, 2.5, 3.8, 4.5, 5.2 };
    char letters[] = { 'a', 'c', 'f', 'k', 'z' };

    cout << "Завдання 3. Шаблонна функція пошуку" << endl;
    cout << "\nТип int, діапазон [5; 20]: ";
    printResult(findInRange(numbers, 6, 5, 20));

    cout << "Тип double, діапазон [2.0; 4.5]: ";
    printResult(findInRange(fractions, 5, 2.0, 4.5));

    cout << "Тип char, діапазон [b; k]: ";
    printResult(findInRange(letters, 5, 'b', 'k'));

    cout << "Порожній результат, діапазон [30; 40]: ";
    printResult(findInRange(numbers, 6, 30, 40));
    return 0;
}
