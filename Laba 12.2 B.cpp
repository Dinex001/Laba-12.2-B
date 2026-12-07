#define NOMINMAX                    

#include <iostream>
#include <fstream>                  // ifstream, ofstream
#include <iomanip>                  // setw, left, right
#include <string>
#include <limits>
#include <cstdlib>                  // exit
#include <Windows.h>                

using namespace std;

// перелік спеціальностей
enum Speciality { KOMP_NAUKY, INFORMATYKA, MAT_EKONOMIKA, FIZ_INFORMATYKA, TRUD_NAVCHANNYA };

const int SPECIALITY_COUNT = 5;     // кількість спеціальностей у переліку

// назви спеціальностей для виведення (індекс = значення переліку)
const string specialityStr[] = {
    "Комп'ютерні науки",
    "Інформатика",
    "Математика та економіка",
    "Фізика та інформатика",
    "Трудове навчання"
};

const int SURNAME_LEN = 30;         // розмір масиву для прізвища

// інформація про студента; у бінарний файл можна записувати лише структуру з даними
// фіксованого розміру, тому прізвище - масив char, а не string
struct Student
{
    char        surname[SURNAME_LEN];   // прізвище
    int         course;                 // курс
    Speciality  speciality;             // спеціальність
    int         physics;                // оцінка з фізики
    int         math;                   // оцінка з математики
    union                               // третя оцінка залежить від спеціальності:
    {
        int programming;                // "Комп'ютерні науки" - програмування
        int numMethods;                 // "Інформатика" - чисельні методи
        int pedagogy;                   // решта спеціальностей - педагогіка
    };
};

// --- введення даних -------------------------------------------------------
int        ReadInt(const string& prompt, const int minValue, const int maxValue);
void       ReadString(const string& prompt, char* dest, const int size);
Speciality ReadSpeciality(const string& prompt);
Student    ReadStudent();
bool       AskContinue(const string& prompt);

// --- опрацювання файлу ----------------------------------------------------
bool CreateBIN(const char* fname);
void PrintHeader();
void PrintRow(const int number, const Student& s);
void PrintFooter();
void PrintBIN(const char* fname);
bool CountExcellent(const char* fname,
    int& physics, int& math, int& programming, int& numMethods, int& pedagogy);
int  CountExcellentPhysMath(const char* fname);

// ---------------------------------------------------------------------------
int main()
{                                   // забезпечення відображення кирилиці:
    SetConsoleCP(1251);             // встановлення сторінки win-cp1251 в потік вводу
    SetConsoleOutputCP(1251);       // встановлення сторінки win-cp1251 в потік виводу

    char fname[100];                // ім'я файлу
    cout << "Введіть ім'я файлу: ";
    cin.getline(fname, sizeof(fname));

    if (!CreateBIN(fname))          // формуємо файл структур
    {
        cerr << "Помилка створення файлу '" << fname << "'" << endl;
        return 1;
    }
    PrintBIN(fname);                // виводимо файл у вигляді таблиці

    // завдання 1: кількість оцінок "відмінно" з кожного предмету
    int physics, math, programming, numMethods, pedagogy;
    if (!CountExcellent(fname, physics, math, programming, numMethods, pedagogy))
    {
        cerr << "Помилка відкриття файлу '" << fname << "'" << endl;
        return 1;
    }
    cout << "Кількість оцінок «відмінно»:" << endl;
    cout << left;
    cout << "     " << setw(22) << "з фізики:" << physics << endl;
    cout << "     " << setw(22) << "з математики:" << math << endl;
    cout << "     " << setw(22) << "з програмування:" << programming << endl;
    cout << "     " << setw(22) << "з чисельних методів:" << numMethods << endl;
    cout << "     " << setw(22) << "з педагогіки:" << pedagogy << endl << endl;

    // завдання 2: кількість студентів з оцінками "5" з фізики і математики
    int k = CountExcellentPhysMath(fname);
    if (k < 0)
    {
        cerr << "Помилка відкриття файлу '" << fname << "'" << endl;
        return 1;
    }
    cout << "Кількість студентів, які отримали «5» з фізики і математики: " << k << endl;
    return 0;
}

// ---------------------------------------------------------------------------
// вводить ціле число, поки воно не потрапить у діапазон [minValue; maxValue]
int ReadInt(const string& prompt, const int minValue, const int maxValue)
{
    int value;
    while (true)
    {
        cout << prompt;
        if (cin >> value && value >= minValue && value <= maxValue)
        {
            cin.ignore((numeric_limits<streamsize>::max)(), '\n');   // видаляємо решту рядка
            return value;
        }
        if (cin.eof())                                      // кінець введення
            exit(1);
        cout << "Помилка введення! Введіть ціле число від "
            << minValue << " до " << maxValue << "." << endl;
        cin.clear();                                        // скидаємо стан помилки потоку
        cin.ignore((numeric_limits<streamsize>::max)(), '\n');// видаляємо некоректні символи
    }
}

// вводить непорожній рядок у масив dest розміром size
void ReadString(const string& prompt, char* dest, const int size)
{
    while (true)
    {
        cout << prompt;
        cin.getline(dest, size);
        if (cin.eof() && dest[0] == '\0')                   // кінець введення
            exit(1);
        if (cin.fail())                                     // рядок довший, ніж size - 1 символів
        {
            cin.clear();
            cin.ignore((numeric_limits<streamsize>::max)(), '\n');
        }
        if (dest[0] != '\0')
            return;
        cout << "Помилка введення! Рядок не може бути порожнім." << endl;
    }
}

// виводить перелік спеціальностей і вводить вибрану
Speciality ReadSpeciality(const string& prompt)
{
    cout << "     спеціальності:" << endl;
    for (int k = 0; k < SPECIALITY_COUNT; k++)
        cout << "          " << k << " - " << specialityStr[k] << endl;
    return (Speciality)ReadInt(prompt, 0, SPECIALITY_COUNT - 1);
}

// вводить дані одного студента з клавіатури
Student ReadStudent()
{
    Student s = {};                 // обнулили структуру, щоб у файл не потрапив "сміттєвий" вміст

    ReadString("     прізвище: ", s.surname, SURNAME_LEN);
    s.course = ReadInt("     курс (1-6): ", 1, 6);
    s.speciality = ReadSpeciality("     спеціальність: ");
    s.physics = ReadInt("     оцінка з фізики (2-5): ", 2, 5);
    s.math = ReadInt("     оцінка з математики (2-5): ", 2, 5);

    // третя оцінка - залежно від спеціальності
    switch (s.speciality)
    {
    case KOMP_NAUKY:
        s.programming = ReadInt("     оцінка з програмування (2-5): ", 2, 5);
        break;
    case INFORMATYKA:
        s.numMethods = ReadInt("     оцінка з чисельних методів (2-5): ", 2, 5);
        break;
    default:                                                // решта спеціальностей
        s.pedagogy = ReadInt("     оцінка з педагогіки (2-5): ", 2, 5);
        break;
    }
    return s;
}

// запитує, чи продовжувати введення
bool AskContinue(const string& prompt)
{
    string line;
    while (true)
    {
        cout << prompt;
        if (!getline(cin, line))
            exit(1);
        if (!line.empty() && (line[0] == 'y' || line[0] == 'Y'))
            return true;
        if (!line.empty() && (line[0] == 'n' || line[0] == 'N'))
            return false;
        cout << "Помилка введення! Введіть y або n." << endl;
    }
}

// ---------------------------------------------------------------------------
// формує бінарний файл структур із даних, введених з клавіатури;
// повертає true, якщо файл створено, або false, якщо його не вдалося відкрити
bool CreateBIN(const char* fname)
{
    ofstream fout(fname, ios::binary);          // відкрили файл для запису (двійковий режим)
    if (!fout)
        return false;
    int number = 1;                             // номер студента
    do
    {
        cout << "Студент № " << number << ":" << endl;
        Student s = ReadStudent();              // ввели дані студента
        fout.write((char*)&s, sizeof(Student)); // записали одну компоненту (структуру) у файл
        cout << endl;
        number++;
    } while (AskContinue("Додати ще одного студента? (y/n): "));
    return true;
}

const int LINE = 118;               // довжина горизонтальної лінії таблиці

void PrintHeader()
{
    cout << endl << "Список студентів" << endl;
    cout << string(LINE, '=') << endl;
    cout << "| " << setw(3) << left << "№"
        << "| " << setw(14) << left << "Прізвище"
        << "| " << setw(4) << right << "Курс"
        << "| " << setw(24) << left << "Спеціальність"
        << "| " << setw(6) << right << "Фізика"
        << "| " << setw(10) << right << "Математика"
        << "| " << setw(13) << right << "Програмування"
        << "| " << setw(15) << right << "Чисельні методи"
        << "| " << setw(10) << right << "Педагогіка"
        << "|" << endl;
    cout << string(LINE, '-') << endl;
}

void PrintRow(const int number, const Student& s)
{
    cout << "| " << setw(3) << right << number
        << "| " << setw(14) << left << s.surname
        << "| " << setw(4) << right << s.course
        << "| " << setw(24) << left << specialityStr[s.speciality]
        << "| " << setw(6) << right << s.physics
        << "| " << setw(10) << right << s.math;

    // заповнена лише та клітинка, яка відповідає спеціальності студента
    switch (s.speciality)
    {
    case KOMP_NAUKY:
        cout << "| " << setw(13) << right << s.programming
            << "| " << setw(15) << ""
            << "| " << setw(10) << "";
        break;
    case INFORMATYKA:
        cout << "| " << setw(13) << ""
            << "| " << setw(15) << right << s.numMethods
            << "| " << setw(10) << "";
        break;
    default:
        cout << "| " << setw(13) << ""
            << "| " << setw(15) << ""
            << "| " << setw(10) << right << s.pedagogy;
        break;
    }
    cout << "|" << endl;
}

void PrintFooter()
{
    cout << string(LINE, '=') << endl << endl;
}

// виводить бінарний файл структур на екран у вигляді таблиці
void PrintBIN(const char* fname)
{
    ifstream fin(fname, ios::binary);           // відкрили файл для зчитування
    if (!fin)
    {
        cout << "Помилка відкриття файлу '" << fname << "'" << endl;
        return;
    }
    PrintHeader();
    Student s;                                  // прочитана компонента
    int number = 0;                             // номер студента
    while (fin.read((char*)&s, sizeof(Student)))    // поки вдається прочитати компоненту
        PrintRow(++number, s);
    PrintFooter();
}

// обчислює кількість оцінок "відмінно" (5) з кожного предмету;
// повертає true, або false, якщо файл не вдалося відкрити
bool CountExcellent(const char* fname,
    int& physics, int& math, int& programming, int& numMethods, int& pedagogy)
{
    ifstream fin(fname, ios::binary);           // відкрили файл для зчитування
    if (!fin)
        return false;

    physics = 0;                                // лічильники оцінок "відмінно"
    math = 0;
    programming = 0;
    numMethods = 0;
    pedagogy = 0;

    Student s;                                  // прочитана компонента
    while (fin.read((char*)&s, sizeof(Student)))    // послідовний пошук у файлі
    {
        if (s.physics == 5)
            physics++;
        if (s.math == 5)
            math++;

        // третя оцінка - залежно від спеціальності (поля об'єднання)
        switch (s.speciality)
        {
        case KOMP_NAUKY:
            if (s.programming == 5)
                programming++;
            break;
        case INFORMATYKA:
            if (s.numMethods == 5)
                numMethods++;
            break;
        default:
            if (s.pedagogy == 5)
                pedagogy++;
            break;
        }
    }
    return true;
}

// обчислює кількість студентів, які отримали оцінку "5" і з фізики, і з математики;
// повертає кількість або -1, якщо файл не вдалося відкрити
int CountExcellentPhysMath(const char* fname)
{
    ifstream fin(fname, ios::binary);           // відкрили файл для зчитування
    if (!fin)
        return -1;
    int k = 0;                                  // кількість студентів
    Student s;                                  // прочитана компонента
    while (fin.read((char*)&s, sizeof(Student)))
        if (s.physics == 5 && s.math == 5)
            k++;
    return k;
}