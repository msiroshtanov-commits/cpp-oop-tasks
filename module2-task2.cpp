// Модульний контроль №2. Завдання 2
// Сіроштанов Максим Володимирович, ІК-52
#include <iostream>
#include <cmath>
#include <string>
#include <iomanip>
#ifdef _WIN32
#include <windows.h>
#endif
using namespace std;

class RotationFigure {
protected:
    string name;
    double radius;
public:
    RotationFigure(string n, double r) : name(n), radius(r) {}

    virtual void show() const {
        cout << "Фігура: " << name << endl;
        cout << "Радіус: " << radius << endl;
    }

    virtual ~RotationFigure() = default;
};

class Cone : public RotationFigure {
private:
    double height;
public:
    Cone(double r, double h)
        : RotationFigure("Конус", r), height(h) {}

    double volume() const {
        const double pi = 3.141592653589793;
        return pi * radius * radius * height / 3.0;
    }

    double surfaceArea() const {
        const double pi = 3.141592653589793;
        double slant = sqrt(radius * radius + height * height);
        return pi * radius * (radius + slant);
    }

    void show() const override {
        RotationFigure::show();
        cout << "Висота: " << height << endl;
        cout << "Об'єм: " << volume() << endl;
        cout << "Площа повної поверхні: " << surfaceArea() << endl;
    }
};

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    RotationFigure figure("Фігура обертання", 4);
    Cone cone1(3, 4);
    Cone cone2(2, 6);

    RotationFigure* objects[] = { &figure, &cone1, &cone2 };

    cout << "Завдання 2. Фігури обертання - Конус" << endl;
    cout << fixed << setprecision(2);
    for (int i = 0; i < 3; i++) {
        cout << "\nОб'єкт " << i + 1 << ":" << endl;
        objects[i]->show();
    }
    return 0;
}
