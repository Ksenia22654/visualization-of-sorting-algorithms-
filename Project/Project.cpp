#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <ctime>
#include <cstdlib>
#include <iomanip>
#include <memory>
#include <map>
#include <limits>
#include <thread>
#include <chrono>
#include <Windows.h> 

using namespace std;


enum class UserRole {
    GUEST,
    USER,
    ADMIN
};

string userRoleToString(UserRole role) {
    switch (role) {
    case UserRole::GUEST: return "Гость";
    case UserRole::USER: return "Пользователь";
    case UserRole::ADMIN: return "Администратор";
    default: return "Неизвестно";
    }
}

class User {
protected:
    string username;
    string password;
    UserRole role;

public:
    User(const string& username, const string& password, UserRole role = UserRole::USER)
        : username(username), password(password), role(role) {
    }

    virtual ~User() = default;

    string getUsername() const { return username; }
    UserRole getRole() const { return role; }
    string getPassword() const { return password; }

    bool checkPassword(const string& pwd) const {
        return password == pwd;
    }

    virtual void displayInfo() const {
        cout << "Пользователь: " << username << " | Роль: " << userRoleToString(role) << endl;
    }
};

class Admin : public User {
public:
    Admin(const string& username, const string& password)
        : User(username, password, UserRole::ADMIN) {
    }

    void displayInfo() const override {
        cout << "Администратор: " << username << " (полные права доступа)" << endl;
    }
};

class RegularUser : public User {
public:
    RegularUser(const string& username, const string& password)
        : User(username, password, UserRole::USER) {
    }

    void displayInfo() const override {
        cout << "Пользователь: " << username << " (ограниченные права доступа)" << endl;
    }
};

class UserManager {
private:
    vector<shared_ptr<User>> users;
    shared_ptr<User> currentUser;
    const string userFile = "users.dat";

public:
    UserManager() {
        loadUsersFromFile();
        if (users.empty()) {
            auto admin = make_shared<Admin>("admin", "admin123");
            users.push_back(admin);
            saveUsersToFile();
        }
        currentUser = nullptr;
    }

    bool login(const string& username, const string& password) {
        for (const auto& user : users) {
            if (user->getUsername() == username && user->checkPassword(password)) {
                currentUser = user;
                cout << "Успешный вход! ";
                user->displayInfo();
                return true;
            }
        }
        cout << "Неверное имя пользователя или пароль!" << endl;
        return false;
    }

    void logout() {
        if (currentUser) {
            cout << "Пользователь " << currentUser->getUsername() << " вышел из системы." << endl;
            currentUser = nullptr;
        }
    }

    bool registerUser(const string& username, const string& password, UserRole role = UserRole::USER) {
        for (const auto& user : users) {
            if (user->getUsername() == username) {
                cout << "Пользователь с таким именем уже существует!" << endl;
                return false;
            }
        }

        shared_ptr<User> newUser;
        if (role == UserRole::ADMIN) {
            newUser = make_shared<Admin>(username, password);
        }
        else {
            newUser = make_shared<RegularUser>(username, password);
        }

        users.push_back(newUser);
        saveUsersToFile();
        cout << "Пользователь " << username << " успешно зарегистрирован!" << endl;
        return true;
    }

    bool deleteUser(const string& username) {
        if (currentUser && currentUser->getUsername() == username) {
            cout << "Нельзя удалить текущего пользователя!" << endl;
            return false;
        }

        for (auto it = users.begin(); it != users.end(); ++it) {
            if ((*it)->getUsername() == username) {
                users.erase(it);
                saveUsersToFile();
                cout << "Пользователь " << username << " удален!" << endl;
                return true;
            }
        }

        cout << "Пользователь " << username << " не найден!" << endl;
        return false;
    }

    void displayAllUsers() const {
        cout << "\n===== Список пользователей =====" << endl;
        for (const auto& user : users) {
            user->displayInfo();
        }
        cout << "================================\n" << endl;
    }

    shared_ptr<User> getCurrentUser() const {
        return currentUser;
    }

    bool isAdmin() const {
        return currentUser && currentUser->getRole() == UserRole::ADMIN;
    }

    bool isLoggedIn() const {
        return currentUser != nullptr;
    }

private:
    void saveUsersToFile() {
        ofstream file(userFile);
        if (!file.is_open()) {
            cout << "Ошибка при сохранении пользователей!" << endl;
            return;
        }

        for (const auto& user : users) {
            file << user->getUsername() << ","
                << static_cast<int>(user->getRole()) << ","
                << user->getPassword() << endl;
        }

        file.close();
    }

    void loadUsersFromFile() {
        ifstream file(userFile);
        if (!file.is_open()) {
            cout << "Файл пользователей не найден. Будет создан новый." << endl;
            return;
        }

        users.clear();
        string line;
        while (getline(file, line)) {
            stringstream ss(line);
            string username, roleStr, password;

            if (getline(ss, username, ',') &&
                getline(ss, roleStr, ',') &&
                getline(ss, password)) {

                int roleInt = stoi(roleStr);
                UserRole role = static_cast<UserRole>(roleInt);

                if (role == UserRole::ADMIN) {
                    users.push_back(make_shared<Admin>(username, password));
                }
                else {
                    users.push_back(make_shared<RegularUser>(username, password));
                }
            }
        }

        file.close();
    }
};


struct DataItem {
    int id;
    string name;
    int value;
    string category;
    time_t createdAt;

    DataItem(int id = 0, string name = "", int value = 0, string category = "")
        : id(id), name(name), value(value), category(category) {
        createdAt = time(nullptr);
    }

    void display() const {
        tm timeinfo;
        localtime_s(&timeinfo, &createdAt);
        char timeStr[26];
        asctime_s(timeStr, sizeof(timeStr), &timeinfo);
        timeStr[24] = '\0'; 

        cout << "ID: " << id
            << " | Название: " << name
            << " | Значение: " << value
            << " | Категория: " << category
            << " | Создан: " << timeStr << endl;
    }

    string toString() const {
        stringstream ss;
        ss << id << "," << name << "," << value << "," << category << "," << createdAt;
        return ss.str();
    }

    static DataItem fromString(const string& str) {
        stringstream ss(str);
        string idStr, name, valueStr, category, createdAtStr;

        DataItem item;
        if (getline(ss, idStr, ',') &&
            getline(ss, name, ',') &&
            getline(ss, valueStr, ',') &&
            getline(ss, category, ',') &&
            getline(ss, createdAtStr)) {

            item.id = stoi(idStr);
            item.name = name;
            item.value = stoi(valueStr);
            item.category = category;
            item.createdAt = stol(createdAtStr);
        }

        return item;
    }
};

class DataManager {
private:
    vector<DataItem> data;
    const string dataFile = "data.dat";
    int nextId;

public:
    DataManager() : nextId(1) {
        loadFromFile();
    }

    void addItem(const string& name, int value, const string& category) {
        DataItem item(nextId++, name, value, category);
        data.push_back(item);
        cout << "Элемент добавлен!" << endl;
        item.display();
    }

    bool editItem(int id, const string& name, int value, const string& category) {
        for (auto& item : data) {
            if (item.id == id) {
                item.name = name;
                item.value = value;
                item.category = category;
                cout << "Элемент отредактирован!" << endl;
                item.display();
                return true;
            }
        }

        cout << "Элемент с ID " << id << " не найден!" << endl;
        return false;
    }

    bool deleteItem(int id) {
        for (auto it = data.begin(); it != data.end(); ++it) {
            if (it->id == id) {
                cout << "Удален элемент: ";
                it->display();
                data.erase(it);
                return true;
            }
        }

        cout << "Элемент с ID " << id << " не найден!" << endl;
        return false;
    }

    DataItem* findById(int id) {
        for (auto& item : data) {
            if (item.id == id) {
                return &item;
            }
        }
        return nullptr;
    }

    vector<DataItem> findByName(const string& name) {
        vector<DataItem> result;
        for (auto& item : data) {
            if (item.name.find(name) != string::npos) {
                result.push_back(item);
            }
        }
        return result;
    }

    vector<DataItem> filterByCategory(const string& category) {
        vector<DataItem> result;
        for (auto& item : data) {
            if (item.category == category) {
                result.push_back(item);
            }
        }
        return result;
    }

    vector<DataItem> filterByValueRange(int minVal, int maxVal) {
        vector<DataItem> result;
        for (auto& item : data) {
            if (item.value >= minVal && item.value <= maxVal) {
                result.push_back(item);
            }
        }
        return result;
    }

    void reportByCategory() {
        cout << "\n===== Отчет по категориям =====" << endl;

        map<string, pair<int, int>> categoryStats;

        for (const auto& item : data) {
            categoryStats[item.category].first++;
            categoryStats[item.category].second += item.value;
        }

        for (const auto& stat : categoryStats) {
            cout << "Категория: " << stat.first
                << " | Количество: " << stat.second.first
                << " | Сумма значений: " << stat.second.second
                << " | Среднее значение: "
                << (stat.second.first > 0 ? static_cast<double>(stat.second.second) / stat.second.first : 0)
                << endl;
        }

        if (categoryStats.empty()) {
            cout << "Нет данных для отчета." << endl;
        }

        cout << "===============================\n" << endl;
    }

    void reportTopN(int n) {
        cout << "\n===== Топ " << n << " элементов по значению =====" << endl;

        if (data.empty()) {
            cout << "Нет данных для отчета." << endl;
            cout << "==========================================\n" << endl;
            return;
        }

        vector<DataItem> sortedData = data;
        sort(sortedData.begin(), sortedData.end(),
            [](const DataItem& a, const DataItem& b) { return a.value > b.value; });

        int limit = (n < static_cast<int>(sortedData.size())) ? n : static_cast<int>(sortedData.size());
        for (int i = 0; i < limit; i++) {
            cout << i + 1 << ". ";
            sortedData[i].display();
        }

        cout << "==========================================\n" << endl;
    }

    void reportByTimePeriod(int days = 7) {
        cout << "\n===== Отчет по последним " << days << " дням =====" << endl;

        time_t now = time(nullptr);
        time_t cutoff = now - (days * 24 * 60 * 60);

        int count = 0;
        int sum = 0;

        for (const auto& item : data) {
            if (item.createdAt >= cutoff) {
                count++;
                sum += item.value;
            }
        }

        cout << "Элементов создано за последние " << days << " дней: " << count << endl;
        if (count > 0) {
            cout << "Сумма значений: " << sum << endl;
            cout << "Среднее значение: " << static_cast<double>(sum) / count << endl;
        }

        cout << "========================================\n" << endl;
    }

    void displayAll() const {
        cout << "\n===== Все элементы данных =====" << endl;
        if (data.empty()) {
            cout << "Нет данных для отображения." << endl;
        }
        else {
            for (const auto& item : data) {
                item.display();
            }
        }
        cout << "===============================\n" << endl;
    }

    void saveToFile() {
        ofstream file(dataFile);
        if (!file.is_open()) {
            cout << "Ошибка при сохранении данных!" << endl;
            return;
        }

        for (const auto& item : data) {
            file << item.toString() << endl;
        }

        file.close();
        cout << "Данные сохранены в файл!" << endl;
    }

    void loadFromFile() {
        ifstream file(dataFile);
        if (!file.is_open()) {
            cout << "Файл данных не найден. Будет создан новый." << endl;
            return;
        }

        data.clear();
        nextId = 1;

        string line;
        while (getline(file, line)) {
            DataItem item = DataItem::fromString(line);
            data.push_back(item);
            if (item.id >= nextId) {
                nextId = item.id + 1;
            }
        }

        file.close();
        cout << "Данные загружены из файла!" << endl;
    }

    vector<int> getValuesForVisualization() const {
        vector<int> values;
        for (const auto& item : data) {
            values.push_back(item.value);
        }
        return values;
    }

    int getCount() const {
        return static_cast<int>(data.size());
    }
};

class SortingAlgorithm {
protected:
    string name;
    int stepDelay;

public:
    SortingAlgorithm(const string& name, int stepDelay = 100)
        : name(name), stepDelay(stepDelay) {
    }

    virtual ~SortingAlgorithm() = default;

    string getName() const { return name; }

    virtual void sort(vector<int>& arr) = 0;

    void visualize(const vector<int>& arr, int highlight1 = -1, int highlight2 = -1) {
        if (arr.empty()) return;

        cout << "\nТекущее состояние массива:" << endl;

        int maxVal = *max_element(arr.begin(), arr.end());
        if (maxVal == 0) maxVal = 1;

        const int barWidth = 50;

        for (int i = 0; i < static_cast<int>(arr.size()); i++) {
            int barLength = (arr[i] * barWidth) / maxVal;
            if (barLength == 0 && arr[i] > 0) barLength = 1;

            if (i == highlight1 || i == highlight2) {
                cout << "> ";
            }
            else {
                cout << "  ";
            }

            cout << "[" << i << "]: " << setw(4) << arr[i] << " |";

            for (int j = 0; j < barLength; j++) {
                cout << "#";
            }

            for (int j = barLength; j < barWidth; j++) {
                cout << " ";
            }

            cout << "|" << endl;
        }

        this_thread::sleep_for(chrono::milliseconds(stepDelay));
    }
};

class BubbleSort : public SortingAlgorithm {
public:
    BubbleSort(int stepDelay = 200) : SortingAlgorithm("Сортировка пузырьком", stepDelay) {}

    void sort(vector<int>& arr) override {
        if (arr.empty()) return;

        cout << "\nНачинаем сортировку пузырьком..." << endl;
        int n = static_cast<int>(arr.size());
        for (int i = 0; i < n - 1; i++) {
            for (int j = 0; j < n - i - 1; j++) {
                visualize(arr, j, j + 1);

                if (arr[j] > arr[j + 1]) {
                    swap(arr[j], arr[j + 1]);
                    cout << "  Перемещаем элементы на позициях " << j << " и " << j + 1 << endl;
                }
            }
        }
        visualize(arr);
        cout << "Сортировка пузырьком завершена!" << endl;
    }
};

class QuickSort : public SortingAlgorithm {
public:
    QuickSort(int stepDelay = 300) : SortingAlgorithm("Быстрая сортировка", stepDelay) {}

    void sort(vector<int>& arr) override {
        if (arr.empty()) return;

        cout << "\nНачинаем быструю сортировку..." << endl;
        quickSort(arr, 0, static_cast<int>(arr.size()) - 1);
        visualize(arr);
        cout << "Быстрая сортировка завершена!" << endl;
    }

private:
    void quickSort(vector<int>& arr, int low, int high) {
        if (low < high) {
            int pi = partition(arr, low, high);
            quickSort(arr, low, pi - 1);
            quickSort(arr, pi + 1, high);
        }
    }

    int partition(vector<int>& arr, int low, int high) {
        int pivot = arr[high];
        int i = low - 1;

        for (int j = low; j < high; j++) {
            visualize(arr, j, high);
            if (arr[j] <= pivot) {
                i++;
                swap(arr[i], arr[j]);
            }
        }

        swap(arr[i + 1], arr[high]);
        return i + 1;
    }
};

class SelectionSort : public SortingAlgorithm {
public:
    SelectionSort(int stepDelay = 250) : SortingAlgorithm("Сортировка выбором", stepDelay) {}

    void sort(vector<int>& arr) override {
        if (arr.empty()) return;

        cout << "\nНачинаем сортировку выбором..." << endl;
        int n = static_cast<int>(arr.size());

        for (int i = 0; i < n - 1; i++) {
            int minIdx = i;
            for (int j = i + 1; j < n; j++) {
                visualize(arr, minIdx, j);
                if (arr[j] < arr[minIdx]) {
                    minIdx = j;
                }
            }

            if (minIdx != i) {
                swap(arr[i], arr[minIdx]);
            }
        }

        visualize(arr);
        cout << "Сортировка выбором завершена!" << endl;
    }
};

class SortingVisualizer {
private:
    vector<shared_ptr<SortingAlgorithm>> algorithms;
    vector<int> data;

public:
    SortingVisualizer() {
        algorithms.push_back(make_shared<BubbleSort>());
        algorithms.push_back(make_shared<SelectionSort>());
        algorithms.push_back(make_shared<QuickSort>());
    }

    void setData(const vector<int>& newData) {
        data = newData;
    }

    void visualizeAll() {
        if (data.empty()) {
            cout << "Нет данных для визуализации!" << endl;
            return;
        }

        for (size_t idx = 0; idx < algorithms.size(); idx++) {
            const auto& algorithm = algorithms[idx];
            vector<int> dataCopy = data;

            cout << "\n=========================================" << endl;
            cout << "Алгоритм: " << algorithm->getName() << endl;
            cout << "Исходный массив: ";
            size_t showCount = min(dataCopy.size(), static_cast<size_t>(10));
            for (size_t i = 0; i < showCount; i++) {
                cout << dataCopy[i] << " ";
            }
            if (dataCopy.size() > 10) cout << "...";
            cout << endl;

            algorithm->sort(dataCopy);

            cout << "Отсортированный массив: ";
            showCount = min(dataCopy.size(), static_cast<size_t>(10));
            for (size_t i = 0; i < showCount; i++) {
                cout << dataCopy[i] << " ";
            }
            if (dataCopy.size() > 10) cout << "...";
            cout << endl;

            if (idx < algorithms.size() - 1) {
                cout << "\nНажмите Enter для продолжения...";
                cin.ignore();
            }
        }
    }

    void visualizeSingle(int choice) {
        if (data.empty()) {
            cout << "Нет данных для визуализации!" << endl;
            return;
        }

        if (choice < 1 || choice > static_cast<int>(algorithms.size())) {
            cout << "Неверный выбор алгоритма!" << endl;
            return;
        }

        vector<int> dataCopy = data;

        cout << "\n=========================================" << endl;
        cout << "Алгоритм: " << algorithms[choice - 1]->getName() << endl;
        cout << "Исходный массив: ";
        size_t showCount = min(dataCopy.size(), static_cast<size_t>(10));
        for (size_t i = 0; i < showCount; i++) {
            cout << dataCopy[i] << " ";
        }
        if (dataCopy.size() > 10) cout << "...";
        cout << endl;

        algorithms[choice - 1]->sort(dataCopy);

        cout << "Отсортированный массив: ";
        showCount = min(dataCopy.size(), static_cast<size_t>(10));
        for (size_t i = 0; i < showCount; i++) {
            cout << dataCopy[i] << " ";
        }
        if (dataCopy.size() > 10) cout << "...";
        cout << endl;
    }

    void displayAlgorithms() const {
        cout << "\n===== Доступные алгоритмы сортировки =====" << endl;
        for (size_t i = 0; i < algorithms.size(); i++) {
            cout << static_cast<int>(i) + 1 << ". " << algorithms[i]->getName() << endl;
        }
        cout << "=========================================\n" << endl;
    }
};


class SortingApp {
private:
    UserManager userManager;
    DataManager dataManager;
    SortingVisualizer visualizer;

public:
    void run() {
        SetConsoleOutputCP(1251);
        SetConsoleCP(1251);

        cout << "=========================================" << endl;
        cout << "  Визуализатор алгоритмов сортировки" << endl;
        cout << "=========================================\n" << endl;

        while (true) {
            if (!userManager.isLoggedIn()) {
                showLoginMenu();
            }
            else {
                showMainMenu();
            }
        }
    }

private:
    void showLoginMenu() {
        cout << "\n===== Меню входа =====" << endl;
        cout << "1. Вход" << endl;
        cout << "2. Регистрация" << endl;
        cout << "3. Выход из приложения" << endl;
        cout << "Выберите действие: ";

        int choice;
        cin >> choice;
        cin.ignore();

        switch (choice) {
        case 1: {
            string username, password;
            cout << "Введите имя пользователя: ";
            getline(cin, username);
            cout << "Введите пароль: ";
            getline(cin, password);
            userManager.login(username, password);
            break;
        }
        case 2: {
            string username, password;
            cout << "Введите имя пользователя: ";
            getline(cin, username);
            cout << "Введите пароль: ";
            getline(cin, password);
            userManager.registerUser(username, password);
            break;
        }
        case 3:
            cout << "Выход из приложения. До свидания!" << endl;
            exit(0);
        default:
            cout << "Неверный выбор! Попробуйте снова." << endl;
        }
    }

    void showMainMenu() {
        cout << "\n===== Главное меню =====" << endl;
        if (auto user = userManager.getCurrentUser()) {
            cout << "Текущий пользователь: " << user->getUsername();
            if (userManager.isAdmin()) {
                cout << " (Администратор)";
            }
            cout << endl;
        }

        cout << "1. Управление данными" << endl;
        cout << "2. Визуализация сортировки" << endl;
        cout << "3. Отчеты" << endl;

        if (userManager.isAdmin()) {
            cout << "4. Управление пользователями (Админ)" << endl;
        }

        cout << "5. Сохранить данные" << endl;
        cout << "6. Загрузить данные" << endl;
        cout << "7. Выйти из системы" << endl;
        cout << "8. Выход из приложения" << endl;
        cout << "Выберите действие: ";

        int choice;
        cin >> choice;
        cin.ignore();

        switch (choice) {
        case 1:
            showDataManagementMenu();
            break;
        case 2:
            showSortingMenu();
            break;
        case 3:
            showReportsMenu();
            break;
        case 4:
            if (userManager.isAdmin()) {
                showUserManagementMenu();
            }
            else {
                cout << "Доступ запрещен! Требуются права администратора." << endl;
            }
            break;
        case 5:
            dataManager.saveToFile();
            break;
        case 6:
            dataManager.loadFromFile();
            break;
        case 7:
            userManager.logout();
            break;
        case 8:
            cout << "Выход из приложения. До свидания!" << endl;
            exit(0);
        default:
            cout << "Неверный выбор! Попробуйте снова." << endl;
        }
    }

    void showDataManagementMenu() {
        while (true) {
            cout << "\n===== Управление данными =====" << endl;
            cout << "1. Добавить элемент" << endl;
            cout << "2. Редактировать элемент" << endl;
            cout << "3. Удалить элемент" << endl;
            cout << "4. Поиск по ID" << endl;
            cout << "5. Поиск по имени" << endl;
            cout << "6. Фильтрация по категории" << endl;
            cout << "7. Фильтрация по диапазону значений" << endl;
            cout << "8. Показать все элементы" << endl;
            cout << "9. Назад в главное меню" << endl;
            cout << "Выберите действие: ";

            int choice;
            cin >> choice;
            cin.ignore();

            if (choice == 9) break;

            switch (choice) {
            case 1: {
                string name, category;
                int value;

                cout << "Введите название: ";
                getline(cin, name);
                cout << "Введите значение (целое число): ";
                cin >> value;
                cin.ignore();
                cout << "Введите категорию: ";
                getline(cin, category);

                dataManager.addItem(name, value, category);
                break;
            }
            case 2: {
                int id, value;
                string name, category;

                cout << "Введите ID элемента для редактирования: ";
                cin >> id;
                cin.ignore();

                cout << "Введите новое название: ";
                getline(cin, name);
                cout << "Введите новое значение: ";
                cin >> value;
                cin.ignore();
                cout << "Введите новую категорию: ";
                getline(cin, category);

                dataManager.editItem(id, name, value, category);
                break;
            }
            case 3: {
                int id;
                cout << "Введите ID элемента для удаления: ";
                cin >> id;
                cin.ignore();

                dataManager.deleteItem(id);
                break;
            }
            case 4: {
                int id;
                cout << "Введите ID для поиска: ";
                cin >> id;
                cin.ignore();

                DataItem* item = dataManager.findById(id);
                if (item) {
                    cout << "Найден элемент:" << endl;
                    item->display();
                }
                else {
                    cout << "Элемент с ID " << id << " не найден!" << endl;
                }
                break;
            }
            case 5: {
                string name;
                cout << "Введите имя для поиска: ";
                getline(cin, name);

                vector<DataItem> results = dataManager.findByName(name);
                if (!results.empty()) {
                    cout << "Найдено " << results.size() << " элементов:" << endl;
                    for (auto& item : results) {
                        item.display();
                    }
                }
                else {
                    cout << "Элементы не найдены!" << endl;
                }
                break;
            }
            case 6: {
                string category;
                cout << "Введите категорию для фильтрации: ";
                getline(cin, category);

                vector<DataItem> results = dataManager.filterByCategory(category);
                if (!results.empty()) {
                    cout << "Найдено " << results.size() << " элементов в категории '" << category << "':" << endl;
                    for (auto& item : results) {
                        item.display();
                    }
                }
                else {
                    cout << "Элементы не найдены!" << endl;
                }
                break;
            }
            case 7: {
                int minVal, maxVal;
                cout << "Введите минимальное значение: ";
                cin >> minVal;
                cout << "Введите максимальное значение: ";
                cin >> maxVal;
                cin.ignore();

                vector<DataItem> results = dataManager.filterByValueRange(minVal, maxVal);
                if (!results.empty()) {
                    cout << "Найдено " << results.size() << " элементов в диапазоне ["
                        << minVal << ", " << maxVal << "]:" << endl;
                    for (auto& item : results) {
                        item.display();
                    }
                }
                else {
                    cout << "Элементы не найдены!" << endl;
                }
                break;
            }
            case 8:
                dataManager.displayAll();
                break;
            default:
                cout << "Неверный выбор! Попробуйте снова." << endl;
            }
        }
    }

    void showSortingMenu() {
        vector<int> values = dataManager.getValuesForVisualization();

        if (values.empty()) {
            cout << "Нет данных для визуализации! Добавьте данные в меню управления данными." << endl;
            return;
        }

        visualizer.setData(values);

        while (true) {
            cout << "\n===== Визуализация сортировки =====" << endl;
            cout << "Количество элементов: " << values.size() << endl;
            cout << "1. Показать все алгоритмы" << endl;
            cout << "2. Выбрать алгоритм" << endl;
            cout << "3. Назад в главное меню" << endl;
            cout << "Выберите действие: ";

            int choice;
            cin >> choice;
            cin.ignore();

            if (choice == 3) break;

            switch (choice) {
            case 1:
                visualizer.visualizeAll();
                break;
            case 2:
                visualizer.displayAlgorithms();
                cout << "Выберите алгоритм (1-" << 3 << "): ";
                int algChoice;
                cin >> algChoice;
                cin.ignore();
                visualizer.visualizeSingle(algChoice);
                break;
            default:
                cout << "Неверный выбор! Попробуйте снова." << endl;
            }
        }
    }

    void showReportsMenu() {
        while (true) {
            cout << "\n===== Отчеты =====" << endl;
            cout << "1. Отчет по категориям" << endl;
            cout << "2. Топ N элементов по значению" << endl;
            cout << "3. Отчет по времени создания" << endl;
            cout << "4. Назад в главное меню" << endl;
            cout << "Выберите действие: ";

            int choice;
            cin >> choice;
            cin.ignore();

            if (choice == 4) break;

            switch (choice) {
            case 1:
                dataManager.reportByCategory();
                break;
            case 2: {
                int n;
                cout << "Введите N (сколько элементов показать): ";
                cin >> n;
                cin.ignore();
                dataManager.reportTopN(n);
                break;
            }
            case 3: {
                int days;
                cout << "Введите количество дней для отчета: ";
                cin >> days;
                cin.ignore();
                dataManager.reportByTimePeriod(days);
                break;
            }
            default:
                cout << "Неверный выбор! Попробуйте снова." << endl;
            }
        }
    }

    void showUserManagementMenu() {
        while (true) {
            cout << "\n===== Управление пользователями (Админ) =====" << endl;
            cout << "1. Показать всех пользователей" << endl;
            cout << "2. Добавить пользователя" << endl;
            cout << "3. Удалить пользователя" << endl;
            cout << "4. Добавить администратора" << endl;
            cout << "5. Назад в главное меню" << endl;
            cout << "Выберите действие: ";

            int choice;
            cin >> choice;
            cin.ignore();

            if (choice == 5) break;

            switch (choice) {
            case 1:
                userManager.displayAllUsers();
                break;
            case 2: {
                string username, password;
                cout << "Введите имя пользователя: ";
                getline(cin, username);
                cout << "Введите пароль: ";
                getline(cin, password);
                userManager.registerUser(username, password, UserRole::USER);
                break;
            }
            case 3: {
                string username;
                cout << "Введите имя пользователя для удаления: ";
                getline(cin, username);
                userManager.deleteUser(username);
                break;
            }
            case 4: {
                string username, password;
                cout << "Введите имя администратора: ";
                getline(cin, username);
                cout << "Введите пароль: ";
                getline(cin, password);
                userManager.registerUser(username, password, UserRole::ADMIN);
                break;
            }
            default:
                cout << "Неверный выбор! Попробуйте снова." << endl;
            }
        }
    }
};


int main() {
    SetConsoleOutputCP(1251);
    SetConsoleCP(1251);

    SortingApp app;
    app.run();

    return 0;
}