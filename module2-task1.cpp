// Модульний контроль №2. Завдання 1
// Сіроштанов Максим Володимирович, ІК-52
#include <iostream>
#include <string>
#ifdef _WIN32
#include <windows.h>
#endif
using namespace std;

class University {
protected:
    string universityName;
public:
    University(string name) : universityName(name) {}

    virtual void show() const {
        cout << "Університет: " << universityName << endl;
    }
    virtual ~University() = default;
};

class Faculty : public University {
protected:
    string facultyName;
public:
    Faculty(string university, string faculty)
        : University(university), facultyName(faculty) {}

    void show() const override {
        University::show();
        cout << "Факультет: " << facultyName << endl;
    }
};

class Department : public Faculty {
private:
    string departmentName;
public:
    Department(string university, string faculty, string department)
        : Faculty(university, faculty), departmentName(department) {}

    void show() const override {
        Faculty::show();
        cout << "Кафедра: " << departmentName << endl;
    }
};

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    University university("МНТУ");
    Faculty faculty("МНТУ", "Інформаційних технологій");
    Department department("МНТУ", "Інформаційних технологій",
                          "Програмної інженерії");

    University* objects[] = { &university, &faculty, &department };

    cout << "Завдання 1. Ієрархія класів" << endl;
    for (int i = 0; i < 3; i++) {
        cout << "\nОб'єкт " << i + 1 << ":" << endl;
        objects[i]->show();
    }
    return 0;
}
