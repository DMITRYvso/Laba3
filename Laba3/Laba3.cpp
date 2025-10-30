#include <iostream>
#include <vector>
#include <string>
#include <memory>
#include <stdexcept>
#include <algorithm>
#include <clocale>
#include <limits>
#include <windows.h>
#include <cctype>

using namespace std;

// Базовое исключение для аэропорта
class AirportException : public exception {
private:
    string message;
public:
    AirportException(const string& msg) : message(msg) {}
    const char* what() const noexcept override {
        return message.c_str();
    }
};

// Интерфейс стратегии скидок
class IDiscount {
public:
    virtual ~IDiscount() = default;
    virtual double apply(double price) const = 0;
    virtual string getDescription() const = 0;
};

// Конкретная стратегия - без скидки
class NoDiscount : public IDiscount {
public:
    double apply(double price) const override {
        if (price <= 0) {
            throw AirportException("Цена не может быть отрицательной или нулевой");
        }
        return price;
    }

    string getDescription() const override {
        return "Без скидки";
    }
};

// Конкретная стратегия - фиксированная скидка
class FixedDiscount : public IDiscount {
private:
    double discountAmount;

    void validateDiscount(double discount) const {
        if (discount <= 0) {
            throw AirportException("Скидка должна быть положительной");
        }
    }

public:
    FixedDiscount(double discount) : discountAmount(discount) {
        validateDiscount(discount);
    }

    double apply(double price) const override {
        if (price <= 0) {
            throw AirportException("Цена не может быть отрицательной или нулевой");
        }
        if (discountAmount >= price) {
            throw AirportException("Скидка не может превышать цену");
        }
        return price - discountAmount;
    }

    string getDescription() const override {
        return "Фиксированная скидка: " + to_string((int)discountAmount) + " руб.";
    }

    double getDiscountAmount() const {
        return discountAmount;
    }
};

// Класс тарифа
class Tariff {
private:
    string destination;
    double basePrice;
    unique_ptr<IDiscount> discountStrategy;

    void validatePrice(double price) const {
        if (price <= 0) {
            throw AirportException("Базовая цена должна быть положительной");
        }
        if (price > 1000000) {
            throw AirportException("Цена не может превышать 1 000 000 руб.");
        }
    }

    void validateDestination(const string& dest) const {
        if (dest.empty()) {
            throw AirportException("Название направления не может быть пустым");
        }

        // Проверяем, что строка не состоит только из пробелов
        bool onlySpaces = true;
        for (char c : dest) {
            if (!isspace(static_cast<unsigned char>(c))) {
                onlySpaces = false;
                break;
            }
        }
        if (onlySpaces) {
            throw AirportException("Название направления не может состоять только из пробелов");
        }

        // Проверяем, что в названии есть буквы
        bool hasLetters = false;
        for (char c : dest) {
            if (isalpha(static_cast<unsigned char>(c))) {
                hasLetters = true;
                break;
            }
        }
        if (!hasLetters) {
            throw AirportException("Название направления должно содержать буквы");
        }

        // Проверяем, что в названии нет цифр
        for (char c : dest) {
            if (isdigit(static_cast<unsigned char>(c))) {
                throw AirportException("Название направления не может содержать цифры");
            }
        }
    }

public:
    Tariff(const string& dest, double price, unique_ptr<IDiscount> strategy = make_unique<NoDiscount>())
        : destination(dest), basePrice(price), discountStrategy(move(strategy)) {
        validateDestination(dest);
        validatePrice(price);
    }

    // Запрещаем копирование
    Tariff(const Tariff&) = delete;
    Tariff& operator=(const Tariff&) = delete;

    // Разрешаем перемещение
    Tariff(Tariff&&) = default;
    Tariff& operator=(Tariff&&) = default;

    double getFinalPrice() const {
        return discountStrategy->apply(basePrice);
    }

    double getBasePrice() const {
        return basePrice;
    }

    string getDestination() const {
        return destination;
    }

    string getDiscountInfo() const {
        return discountStrategy->getDescription();
    }

    void setDiscountStrategy(unique_ptr<IDiscount> strategy) {
        discountStrategy = move(strategy);
    }

    void printInfo() const {
        cout << "Направление: " << destination << endl;
        cout << "Базовая цена: " << (int)basePrice << " руб." << endl;
        cout << "Скидка: " << getDiscountInfo() << endl;
        cout << "Итоговая цена: " << (int)getFinalPrice() << " руб." << endl;
        cout << "----------------------------------------" << endl;
    }
};

// Класс аэропорта
class Airport {
private:
    vector<Tariff> tariffs;

    void checkDuplicateDestination(const string& destination) const {
        for (const auto& tariff : tariffs) {
            if (tariff.getDestination() == destination) {
                throw AirportException("Направление '" + destination + "' уже существует");
            }
        }
    }

public:
    // Добавление нового тарифа
    void addTariff(const string& destination, double price, unique_ptr<IDiscount> discountStrategy = make_unique<NoDiscount>()) {
        checkDuplicateDestination(destination);
        tariffs.emplace_back(destination, price, move(discountStrategy));
    }

    // Поиск направления с максимальной стоимостью
    const Tariff* findMaxPrice() const {
        if (tariffs.empty()) {
            throw AirportException("Список тарифов пуст");
        }

        return &(*max_element(tariffs.begin(), tariffs.end(),
            [](const Tariff& a, const Tariff& b) {
                return a.getFinalPrice() < b.getFinalPrice();
            }));
    }

    // Поиск тарифа по направлению
    const Tariff* findTariffByDestination(const string& destination) const {
        for (const auto& tariff : tariffs) {
            if (tariff.getDestination() == destination) {
                return &tariff;
            }
        }
        return nullptr;
    }

    // Удаление тарифа по направлению
    bool removeTariff(const string& destination) {
        auto it = remove_if(tariffs.begin(), tariffs.end(),
            [&](const Tariff& tariff) {
                return tariff.getDestination() == destination;
            });

        if (it != tariffs.end()) {
            tariffs.erase(it, tariffs.end());
            return true;
        }
        return false;
    }

    // Вывод всех тарифов
    void printAllTariffs() const {
        if (tariffs.empty()) {
            cout << "Список тарифов пуст." << endl;
            return;
        }

        cout << "=== ВСЕ ТАРИФЫ АЭРОПОРТА ===" << endl;
        for (const auto& tariff : tariffs) {
            tariff.printInfo();
        }
    }

    // Получение количества тарифов
    size_t getTariffCount() const {
        return tariffs.size();
    }

    // Получение общей выручки
    double getTotalRevenue() const {
        double total = 0;
        for (const auto& tariff : tariffs) {
            total += tariff.getFinalPrice();
        }
        return total;
    }
};

// Функция для очистки буфера ввода
void clearInputBuffer() {
    cin.clear();
    while (cin.get() != '\n') {
        // Просто читаем символы до конца строки
    }
}

// Функция для проверки ввода целого числа
int getValidatedInt(const string& prompt = "") {
    string input;
    while (true) {
        if (!prompt.empty()) {
            cout << prompt;
        }
        getline(cin, input);

        try {
            size_t pos;
            int value = stoi(input, &pos);

            // Проверяем, что вся строка была обработана как число
            if (pos == input.length()) {
                return value;
            }
            else {
                cout << "Ошибка: введите целое число без букв и других символов: ";
            }
        }
        catch (const invalid_argument&) {
            cout << "Ошибка: введите целое число: ";
        }
        catch (const out_of_range&) {
            cout << "Ошибка: число слишком большое: ";
        }
    }
}

// Функция для проверки ввода дробного числа
double getValidatedDouble(const string& prompt = "") {
    string input;
    while (true) {
        if (!prompt.empty()) {
            cout << prompt;
        }
        getline(cin, input);

        try {
            size_t pos;
            double value = stod(input, &pos);

            // Проверяем, что вся строка была обработана как число
            if (pos == input.length()) {
                return value;
            }
            else {
                cout << "Ошибка: введите число без букв и других символов: ";
            }
        }
        catch (const invalid_argument&) {
            cout << "Ошибка: введите число: ";
        }
        catch (const out_of_range&) {
            cout << "Ошибка: число слишком большое: ";
        }
    }
}

// Функция для проверки ввода цены
double getValidatedPrice() {
    double price;
    while (true) {
        price = getValidatedDouble("Введите базовую цену (руб.): ");
        if (price <= 0) {
            cout << "Ошибка: цена не может быть отрицательной или нулевой. Попробуйте снова." << endl;
        }
        else if (price > 1000000) {
            cout << "Ошибка: цена не может превышать 1 000 000 руб. Попробуйте снова." << endl;
        }
        else {
            return price;
        }
    }
}

// Функция для проверки ввода скидки с учетом цены
double getValidatedDiscount(double basePrice) {
    double discount;
    while (true) {
        discount = getValidatedDouble("Введите размер скидки (руб.): ");
        if (discount <= 0) {
            cout << "Ошибка: скидка должна быть положительной. Попробуйте снова." << endl;
        }
        else if (discount >= basePrice) {
            cout << "Ошибка: скидка не может быть больше или равна цене. Попробуйте снова." << endl;
        }
        else {
            return discount;
        }
    }
}

// Функция для проверки валидности направления
bool isValidDestination(const string& destination) {
    if (destination.empty()) {
        return false;
    }

    // Проверяем, что строка не состоит только из пробелов
    bool onlySpaces = true;
    for (char c : destination) {
        if (!isspace(static_cast<unsigned char>(c))) {
            onlySpaces = false;
            break;
        }
    }
    if (onlySpaces) {
        return false;
    }

    // Проверяем, что в названии есть хотя бы одна буква
    bool hasLetters = false;
    for (char c : destination) {
        if (isalpha(static_cast<unsigned char>(c))) {
            hasLetters = true;
            break;
        }
    }
    if (!hasLetters) {
        return false;
    }

    // Проверяем, что в названии нет цифр
    for (char c : destination) {
        if (isdigit(static_cast<unsigned char>(c))) {
            return false;
        }
    }

    return true;
}

// Функция для проверки ввода направления
string getValidatedDestination() {
    string destination;
    while (true) {
        cout << "Введите направление: ";
        getline(cin, destination);

        if (!isValidDestination(destination)) {
            cout << "Ошибка: направление не может быть пустым, содержать цифры или не содержать букв. Попробуйте снова." << endl;
        }
        else {
            return destination;
        }
    }
}

// Функция для проверки выбора скидки
char getValidatedDiscountChoice() {
    string input;
    while (true) {
        getline(cin, input);
        if (input.length() == 1 && (input[0] == 'y' || input[0] == 'Y' || input[0] == 'n' || input[0] == 'N')) {
            return input[0];
        }
        else {
            cout << "Ошибка: введите 'y' для да или 'n' для нет: ";
        }
    }
}

// Функция для проверки ввода пункта меню
int getValidatedMenuChoice() {
    int choice;
    while (true) {
        choice = getValidatedInt("Выберите действие: ");
        if (choice < 0 || choice > 6) {
            cout << "Ошибка: введите число от 0 до 6: ";
        }
        else {
            return choice;
        }
    }
}

// Функции для работы с меню
void displayMenu() {
    cout << "\n=== СИСТЕМА УПРАВЛЕНИЯ ТАРИФАМИ АЭРОПОРТА ===" << endl;
    cout << "1. Показать все тарифы" << endl;
    cout << "2. Добавить новый тариф" << endl;
    cout << "3. Найти тариф с максимальной стоимостью" << endl;
    cout << "4. Найти тариф по направлению" << endl;
    cout << "5. Удалить тариф" << endl;
    cout << "6. Показать статистику" << endl;
    cout << "0. Выход" << endl;
}

void addTariffMenu(Airport& airport) {
    string destination;
    double price;
    char discountChoice;

    cout << "\n=== ДОБАВЛЕНИЕ НОВОГО ТАРИФА ===" << endl;

    destination = getValidatedDestination();

    price = getValidatedPrice();

    cout << "Добавить скидку? (y/n): ";
    discountChoice = getValidatedDiscountChoice();

    try {
        if (discountChoice == 'y' || discountChoice == 'Y') {
            double discount = getValidatedDiscount(price);
            airport.addTariff(destination, price, make_unique<FixedDiscount>(discount));
        }
        else {
            airport.addTariff(destination, price);
        }
        cout << "Тариф успешно добавлен!" << endl;
    }
    catch (const exception& e) {
        cout << "Ошибка: " << e.what() << endl;
    }
}

void findMaxPriceMenu(Airport& airport) {
    try {
        const Tariff* maxTariff = airport.findMaxPrice();
        cout << "\n=== ТАРИФ С МАКСИМАЛЬНОЙ СТОИМОСТЬЮ ===" << endl;
        maxTariff->printInfo();
    }
    catch (const exception& e) {
        cout << "Ошибка: " << e.what() << endl;
    }
}

void findTariffMenu(Airport& airport) {
    string destination;
    cout << "\n=== ПОИСК ТАРИФА ПО НАПРАВЛЕНИЮ ===" << endl;
    destination = getValidatedDestination();

    const Tariff* tariff = airport.findTariffByDestination(destination);
    if (tariff) {
        cout << "Тариф найден:" << endl;
        tariff->printInfo();
    }
    else {
        cout << "Тариф с направлением '" << destination << "' не найден." << endl;
    }
}

void removeTariffMenu(Airport& airport) {
    string destination;
    cout << "\n=== УДАЛЕНИЕ ТАРИФА ===" << endl;
    destination = getValidatedDestination();

    if (airport.removeTariff(destination)) {
        cout << "Тариф успешно удален!" << endl;
    }
    else {
        cout << "Тариф с направлением '" << destination << "' не найден." << endl;
    }
}

void showStatisticsMenu(Airport& airport) {
    cout << "\n=== СТАТИСТИКА АЭРОПОРТА ===" << endl;
    cout << "Количество тарифов: " << airport.getTariffCount() << endl;
    cout << "Общая выручка: " << (int)airport.getTotalRevenue() << " руб." << endl;

    if (airport.getTariffCount() > 0) {
        try {
            const Tariff* maxTariff = airport.findMaxPrice();
            cout << "Самое дорогое направление: " << maxTariff->getDestination()
                << " (" << (int)maxTariff->getFinalPrice() << " руб.)" << endl;
        }
        catch (const exception& e) {
            cout << "Ошибка при расчете статистики: " << e.what() << endl;
        }
    }
}

int main() {
    SetConsoleCP(1251);
    SetConsoleOutputCP(1251);
    setlocale(LC_ALL, "ru");

    Airport airport;
    int choice;

    // Добавляем несколько начальных тарифов для примера
    try {
        airport.addTariff("Москва", 5000.0);
        airport.addTariff("Санкт-Петербург", 4500.0, make_unique<FixedDiscount>(500.0));
        airport.addTariff("Сочи", 6000.0);
    }
    catch (const exception& e) {
        cout << "Ошибка при инициализации: " << e.what() << endl;
    }

    do {
        displayMenu();
        choice = getValidatedMenuChoice();

        switch (choice) {
        case 1:
            airport.printAllTariffs();
            break;
        case 2:
            addTariffMenu(airport);
            break;
        case 3:
            findMaxPriceMenu(airport);
            break;
        case 4:
            findTariffMenu(airport);
            break;
        case 5:
            removeTariffMenu(airport);
            break;
        case 6:
            showStatisticsMenu(airport);
            break;
        case 0:
            cout << "Выход из программы..." << endl;
            break;
        }
    } while (choice != 0);

    return 0;
}