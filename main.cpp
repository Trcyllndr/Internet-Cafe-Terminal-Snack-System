// INTERNET CAFE & TERMINAL SNACK SYSTEM

#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <iomanip>
#include <limits>
#include <ctime>
#include <cmath>
#include <windows.h>
#include <bcrypt.h>

using namespace std;

// ------------------------------------------------------------
// DATA STRUCTURES
// ------------------------------------------------------------

struct User {
    string username, passwordHash, role, status;
    string legacyPasswordSalt;
    int failedAttempts = 0;
};

struct Snack {
    string id, name;
    double price = 0;
    int stock = 0;
};

struct Station {
    string pcNumber, status;
};

struct RentalPackage {
    string duration;
    int minutes = 0;
    double price = 0;
};

struct Balance {
    string username;
    double amount = 0;
};

struct Session {
    string username, pcNumber;
    int minutes = 0;
    long long endTimeEpoch = 0;
};

// ------------------------------------------------------------
// FILE NAMES
// ------------------------------------------------------------

string executableFile(const string& filename) {
    char executablePath[MAX_PATH] = {};
    DWORD length = GetModuleFileNameA(nullptr, executablePath, MAX_PATH);
    if (length == 0 || length >= MAX_PATH) return filename;

    string fullPath(executablePath, length);
    size_t separator = fullPath.find_last_of("\\/");
    if (separator == string::npos) return filename;
    return fullPath.substr(0, separator + 1) + filename;
}

const string USERS_FILE = executableFile("users.txt");
const string INVENTORY_FILE = executableFile("inventory.txt");
const string STATIONS_FILE = executableFile("stations.txt");
const string SALES_FILE = executableFile("sales.txt");
const string LOGS_FILE = executableFile("security_logs.txt");
const string BALANCES_FILE = executableFile("balances.txt");
const string SESSIONS_FILE = executableFile("sessions.txt");
const string PESO_SIGN = "₱";

const RentalPackage RENTAL_PACKAGES[] = {
    {"30 minutes", 30, 10},
    {"1 hour", 60, 20},
    {"2 hours", 120, 30},
    {"3 hours", 180, 50},
    {"3 hours 30 minutes", 210, 60},
    {"6 hours", 360, 100}
};

// ------------------------------------------------------------
// GENERAL HELPER FUNCTIONS
// ------------------------------------------------------------

string trim(const string& text) {
    size_t first = text.find_first_not_of(" \t\r\n");
    if (first == string::npos) return "";
    size_t last = text.find_last_not_of(" \t\r\n");
    return text.substr(first, last - first + 1);
}

vector<string> splitLine(const string& line) {
    vector<string> fields;
    string field;
    stringstream ss(line);

    while (getline(ss, field, '|')) {
        fields.push_back(trim(field));
    }
    return fields;
}

bool writeFileAtomically(const string& filename, const string& contents) {
    const string temporaryFilename = filename + ".tmp";
    ofstream file(temporaryFilename, ios::binary | ios::trunc);
    if (!file) return false;

    file.write(contents.data(), static_cast<streamsize>(contents.size()));
    file.flush();
    if (!file) {
        file.close();
        DeleteFileA(temporaryFilename.c_str());
        return false;
    }

    file.close();
    if (!file ||
        !MoveFileExA(temporaryFilename.c_str(), filename.c_str(),
                     MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        DeleteFileA(temporaryFilename.c_str());
        return false;
    }
    return true;
}

void clearInput() {
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

int getInt(const string& prompt, int minValue, int maxValue) {
    while (true) {
        cout << prompt;
        string line;
        getline(cin, line);
        line = trim(line);
        if (!line.empty()) {
            try {
                size_t consumed = 0;
                int value = stoi(line, &consumed);
                if (consumed == line.length() &&
                    value >= minValue && value <= maxValue) {
                    return value;
                }
            } catch (...) {}
        }
        cout << "Invalid input. Please enter a number from "
             << minValue << " to " << maxValue << ".\n";
    }
}

double getDouble(const string& prompt, double minValue) {
    while (true) {
        cout << prompt;
        string line;
        getline(cin, line);
        line = trim(line);
        if (!line.empty()) {
            try {
                size_t consumed = 0;
                double value = stod(line, &consumed);
                if (consumed == line.length() &&
                    isfinite(value) && value >= minValue) {
                    return value;
                }
            } catch (...) {}
        }
        cout << "Invalid amount. Please try again.\n";
    }
}

string getText(const string& prompt) {
    string value;
    cout << prompt;
    getline(cin, value);
    return trim(value);
}

string currentTimestamp() {
    time_t now = time(nullptr);
    tm* local = localtime(&now);
    stringstream ss;
    ss << put_time(local, "%Y-%m-%d_%H:%M:%S");
    return ss.str();
}

string makeTransactionID() {
    stringstream ss;
    ss << "T" << currentTimestamp();
    return ss.str();
}

void pauseScreen() {
    cout << "\nPress Enter to continue...";
    string ignored;
    getline(cin, ignored);
}

void printHeader(const string& title) {
    cout << "\n====================================================\n";
    cout << "       INTERNET CAFE & TERMINAL SNACK SYSTEM\n";
    cout << "                      " << title << "\n";
    cout << "====================================================\n";
}

// ------------------------------------------------------------
// PASSWORD HASHING AND SECURITY
// ------------------------------------------------------------

string legacyHashPassword(const string& password) {
    unsigned long long hash = 14695981039346656037ULL;
    for (unsigned char c : password) {
        hash ^= c;
        hash *= 1099511628211ULL;
    }

    stringstream ss;
    ss << hex << hash;
    return ss.str();
}

string toHex(const vector<unsigned char>& data) {
    stringstream ss;
    ss << hex << setfill('0');
    for (unsigned char byte : data) {
        ss << setw(2) << static_cast<unsigned int>(byte);
    }
    return ss.str();
}

bool hexToBytes(const string& text, vector<unsigned char>& bytes) {
    if (text.empty() || text.length() % 2 != 0) return false;
    bytes.clear();
    for (size_t i = 0; i < text.length(); i += 2) {
        unsigned int value = 0;
        stringstream ss;
        ss << hex << text.substr(i, 2);
        if (!(ss >> value) || !ss.eof() || value > 255) return false;
        bytes.push_back(static_cast<unsigned char>(value));
    }
    return true;
}

bool hashPassword(const string& password, string& passwordHash) {
    if (password.empty() ||
        password.size() > numeric_limits<ULONG>::max()) {
        return false;
    }

    ULONG objectSize = 0;
    ULONG resultSize = 0;
    BCRYPT_ALG_HANDLE algorithm = nullptr;
    NTSTATUS status = BCryptOpenAlgorithmProvider(
        &algorithm,
        BCRYPT_SHA256_ALGORITHM,
        nullptr,
        0
    );
    if (status != 0) return false;

    status = BCryptGetProperty(
        algorithm,
        BCRYPT_OBJECT_LENGTH,
        reinterpret_cast<PUCHAR>(&objectSize),
        sizeof(objectSize),
        &resultSize,
        0
    );
    if (status != 0 || objectSize == 0) {
        BCryptCloseAlgorithmProvider(algorithm, 0);
        return false;
    }

    vector<unsigned char> hashObject(objectSize);
    vector<unsigned char> digest(32);
    BCRYPT_HASH_HANDLE hashHandle = nullptr;
    status = BCryptCreateHash(
        algorithm,
        &hashHandle,
        &hashObject[0],
        objectSize,
        nullptr,
        0,
        0
    );
    if (status == 0) {
        status = BCryptHashData(
            hashHandle,
            reinterpret_cast<PUCHAR>(
                const_cast<char*>(password.data())),
            static_cast<ULONG>(password.size()),
            0
        );
    }
    if (status == 0) {
        status = BCryptFinishHash(
            hashHandle,
            &digest[0],
            static_cast<ULONG>(digest.size()),
            0
        );
    }

    if (hashHandle != nullptr) BCryptDestroyHash(hashHandle);

    BCryptCloseAlgorithmProvider(algorithm, 0);
    if (status != 0) return false;
    passwordHash = toHex(digest);
    return true;
}

bool verifyLegacySaltedPassword(const string& password,
                                const string& saltHex,
                                const string& hashHex) {
    vector<unsigned char> salt, expectedHash;
    if (!hexToBytes(saltHex, salt) || salt.size() != 16 ||
        !hexToBytes(hashHex, expectedHash) || expectedHash.size() != 32) {
        return false;
    }

    const ULONG ITERATIONS = 600000;
    vector<unsigned char> actualHash(32);
    BCRYPT_ALG_HANDLE algorithm = nullptr;
    NTSTATUS status = BCryptOpenAlgorithmProvider(
        &algorithm,
        BCRYPT_SHA256_ALGORITHM,
        nullptr,
        BCRYPT_ALG_HANDLE_HMAC_FLAG
    );
    if (status != 0) return false;

    status = BCryptDeriveKeyPBKDF2(
        algorithm,
        reinterpret_cast<PUCHAR>(const_cast<char*>(password.data())),
        static_cast<ULONG>(password.size()),
        &salt[0],
        static_cast<ULONG>(salt.size()),
        ITERATIONS,
        &actualHash[0],
        static_cast<ULONG>(actualHash.size()),
        0
    );

    BCryptCloseAlgorithmProvider(algorithm, 0);
    return status == 0 && toHex(actualHash) == hashHex;
}

bool isValidUsername(const string& username) {
    if (username.length() < 3 || username.length() > 20) return false;
    for (unsigned char c : username) {
        if (!((c >= 'A' && c <= 'Z') ||
              (c >= 'a' && c <= 'z') ||
              (c >= '0' && c <= '9') || c == '_')) {
            return false;
        }
    }
    return true;
}

bool isStrongPassword(const string& password) {
    if (password.length() < 8) return false;
    bool hasUpper = false, hasLower = false, hasNumber = false;
    for (unsigned char c : password) {
        if (c >= 'A' && c <= 'Z') hasUpper = true;
        else if (c >= 'a' && c <= 'z') hasLower = true;
        else if (c >= '0' && c <= '9') hasNumber = true;
    }
    return hasUpper && hasLower && hasNumber;
}

bool getConfirmedPassword(string& password) {
    password = getText("Create password: ");
    if (!isStrongPassword(password)) {
        cout << "Password must contain 8+ characters, uppercase, lowercase, and number.\n";
        return false;
    }

    string confirmation = getText("Confirm password: ");
    if (password != confirmation) {
        cout << "Passwords do not match.\n";
        return false;
    }
    return true;
}

void writeSecurityLog(const string& username, const string& event) {
    ofstream file(LOGS_FILE, ios::app);
    if (!file) {
        cerr << "Error: unable to open security log.\n";
        return;
    }

    file << username << " | " << event << " | "
         << currentTimestamp() << "\n";
    file.flush();
    if (!file) cerr << "Error: unable to write security log.\n";
}

// ------------------------------------------------------------
// USER FILE HANDLING
// Format: username | passwordHash | role | status | failedAttempts
// ------------------------------------------------------------

vector<User> loadUsers() {
    vector<User> users;
    ifstream file(USERS_FILE);
    string line;

    while (getline(file, line)) {
        vector<string> f = splitLine(line);
        if (f.size() == 6) {
            // Read old salted records so existing accounts can migrate on login.
            User u;
            u.username = f[0];
            u.passwordHash = f[1];
            u.legacyPasswordSalt = f[2];
            u.role = f[3];
            u.status = f[4];
            try { u.failedAttempts = stoi(f[5]); }
            catch (...) { u.failedAttempts = 0; }
            users.push_back(u);
        } else if (f.size() == 5) {
            // Unsalted records include current SHA-256 and older FNV hashes.
            User u;
            u.username = f[0];
            u.passwordHash = f[1];
            u.legacyPasswordSalt = "";
            u.role = f[2];
            u.status = f[3];
            try { u.failedAttempts = stoi(f[4]); }
            catch (...) { u.failedAttempts = 0; }
            users.push_back(u);
        }
    }
    return users;
}

bool saveUsers(const vector<User>& users) {
    ostringstream contents;
    for (const User& u : users) {
        contents << u.username << " | " << u.passwordHash << " | ";
        if (!u.legacyPasswordSalt.empty()) {
            contents << u.legacyPasswordSalt << " | ";
        }
        contents << u.role << " | " << u.status << " | "
                 << u.failedAttempts << "\n";
    }
    return writeFileAtomically(USERS_FILE, contents.str());
}

int findUserIndex(const vector<User>& users, const string& username) {
    for (int i = 0; i < (int)users.size(); i++) {
        if (users[i].username == username) return i;
    }
    return -1;
}

vector<Balance> loadBalances();
bool saveBalances(const vector<Balance>& balances);

bool setupInitialAccounts() {
    vector<User> users = loadUsers();
    bool hasAdmin = false;
    bool hasSeller = false;

    for (const User& user : users) {
        if (user.role == "Admin") hasAdmin = true;
        if (user.role == "Seller") hasSeller = true;
    }

    if (hasAdmin && hasSeller) return true;

    printHeader("INITIAL ACCOUNT SETUP");
    cout << "Create the initial staff accounts. This setup runs only once.\n";

    const string roles[] = {"Admin", "Seller"};
    for (const string& role : roles) {
        if ((role == "Admin" && hasAdmin) ||
            (role == "Seller" && hasSeller)) {
            continue;
        }

        cout << "\nCreate " << role << " account\n";
        string username;
        while (true) {
            username = getText("Username: ");
            if (!isValidUsername(username)) {
                cout << "Invalid username. Use 3-20 letters, numbers, or underscores.\n";
            }
            else if (findUserIndex(users, username) != -1) {
                cout << "Username already exists. Choose another username.\n";
            }
            else {
                break;
            }
        }

        string password;
        while (!getConfirmedPassword(password)) {}

        string passwordHash;
        if (!hashPassword(password, passwordHash)) {
            cerr << "Error: unable to hash the initial account password.\n";
            return false;
        }

        User newUser;
        newUser.username = username;
        newUser.passwordHash = passwordHash;
        newUser.legacyPasswordSalt = "";
        newUser.role = role;
        newUser.status = "ACTIVE";
        newUser.failedAttempts = 0;
        users.push_back(newUser);

        if (!saveUsers(users)) {
            cerr << "Error: unable to save the initial accounts to "
                 << USERS_FILE << ".\n";
            return false;
        }

        cout << role << " account created successfully.\n";
        cout << "Hashed password: " << newUser.passwordHash << "\n";
    }

    return true;
}

void registerUser() {
    printHeader("REGISTRATION");

    vector<User> users = loadUsers();
    string username = getText("Create username: ");

    if (!isValidUsername(username)) {
        cout << "Invalid username. Use 3-20 letters, numbers, or underscores.\n";
        pauseScreen();
        return;
    }

    if (findUserIndex(users, username) != -1) {
        cout << "Username already exists. Choose another username.\n";
        pauseScreen();
        return;
    }

    string password;
    if (!getConfirmedPassword(password)) {
        pauseScreen();
        return;
    }

    string passwordHash;
    if (!hashPassword(password, passwordHash)) {
        cout << "\nRegistration failed: unable to hash password.\n";
        pauseScreen();
        return;
    }

    User newUser;
    newUser.username = username;
    newUser.passwordHash = passwordHash;
    newUser.legacyPasswordSalt = "";
    newUser.role = "User";
    newUser.status = "ACTIVE";
    newUser.failedAttempts = 0;

    users.push_back(newUser);
    if (!saveUsers(users)) {
        cout << "\nRegistration failed: unable to save account data.\n";
        pauseScreen();
        return;
    }

    vector<Balance> balances = loadBalances();
    balances.push_back({username, 0.0});
    if (!saveBalances(balances)) {
        users.pop_back();
        if (!saveUsers(users)) {
            cerr << "\nCritical: account rollback failed after balance save error.\n";
        }
        cout << "\nRegistration failed: unable to initialize account balance.\n";
        pauseScreen();
        return;
    }

    cout << "\nRegistration successful!\n";
    cout << "Your account role is User.\n";
    cout << "Hashed password: " << newUser.passwordHash << "\n";
    pauseScreen();
}

// ------------------------------------------------------------
// BALANCE FILE HANDLING
// Format: username | balance
// ------------------------------------------------------------

vector<Balance> loadBalances() {
    vector<Balance> balances;
    ifstream file(BALANCES_FILE);
    string line;

    while (getline(file, line)) {
        vector<string> f = splitLine(line);
        if (f.size() >= 2) {
            Balance b;
            b.username = f[0];
            try {
                double amount = stod(f[1]);
                b.amount = isfinite(amount) ? amount : 0.0;
            }
            catch (...) { b.amount = 0; }
            balances.push_back(b);
        }
    }
    return balances;
}

bool saveBalances(const vector<Balance>& balances) {
    ostringstream contents;
    for (const Balance& b : balances) {
        contents << b.username << " | " << fixed << setprecision(2)
                 << b.amount << "\n";
    }
    return writeFileAtomically(BALANCES_FILE, contents.str());
}

int findBalanceIndex(const vector<Balance>& balances, const string& username) {
    for (int i = 0; i < (int)balances.size(); i++) {
        if (balances[i].username == username) return i;
    }
    return -1;
}

double getBalance(const string& username) {
    vector<Balance> balances = loadBalances();
    int index = findBalanceIndex(balances, username);
    return index == -1 ? 0.0 : balances[index].amount;
}

bool changeBalance(const string& username, double amount) {
    vector<Balance> balances = loadBalances();
    int index = findBalanceIndex(balances, username);

    if (index == -1) {
        if (amount < 0) return false;
        balances.push_back({username, amount});
    } else {
        if (balances[index].amount + amount < -0.001) return false;
        balances[index].amount += amount;
    }

    return saveBalances(balances);
}

// ------------------------------------------------------------
// LOGIN
// Maximum of three failed attempts; locked accounts cannot log in.
// ------------------------------------------------------------

bool login(string& loggedInUsername, string& loggedInRole) {
    printHeader("LOGIN");

    string username = getText("Username: ");
    string password = getText("Password: ");

    vector<User> users = loadUsers();
    int index = findUserIndex(users, username);

    if (index == -1) {
        cout << "Account not found.\n";
        writeSecurityLog(username, "LOGIN FAILED - UNKNOWN USER");
        pauseScreen();
        return false;
    }

    if (users[index].status == "LOCKED") {
        cout << "This account is locked. Contact an administrator.\n";
        writeSecurityLog(username, "LOGIN BLOCKED - ACCOUNT LOCKED");
        pauseScreen();
        return false;
    }

    bool passwordMatches = false;
    bool needsMigration = false;
    if (users[index].legacyPasswordSalt.empty()) {
        string passwordHash;
        if (!hashPassword(password, passwordHash)) {
            cout << "Unable to verify password.\n";
            pauseScreen();
            return false;
        }
        passwordMatches = users[index].passwordHash == passwordHash ||
                          users[index].passwordHash ==
                              legacyHashPassword(password);
        needsMigration = passwordMatches &&
                         users[index].passwordHash != passwordHash;
    } else {
        vector<unsigned char> salt, hash;
        if (!hexToBytes(users[index].legacyPasswordSalt, salt) ||
            salt.size() != 16 ||
            !hexToBytes(users[index].passwordHash, hash) ||
            hash.size() != 32) {
            cout << "Invalid account security data.\n";
            pauseScreen();
            return false;
        }
        passwordMatches = verifyLegacySaltedPassword(
            password,
            users[index].legacyPasswordSalt,
            users[index].passwordHash
        );
        needsMigration = passwordMatches;
    }

    if (passwordMatches) {
        users[index].failedAttempts = 0;
        if (needsMigration) {
            string passwordHash;
            if (!hashPassword(password, passwordHash)) {
                cout << "Unable to update the account password hash.\n";
                pauseScreen();
                return false;
            }
            users[index].passwordHash = passwordHash;
            users[index].legacyPasswordSalt.clear();
        }
        if (!saveUsers(users)) {
            cout << "Unable to save account data. Login cancelled.\n";
            pauseScreen();
            return false;
        }

        loggedInUsername = users[index].username;
        loggedInRole = users[index].role;

        writeSecurityLog(username, "LOGIN SUCCESS");
        cout << "\nLogin successful. Welcome, " << username << "!\n";
        return true;
    }

    users[index].failedAttempts++;

    if (users[index].failedAttempts >= 3) {
        users[index].status = "LOCKED";
        cout << "\nIncorrect password. Your account is now LOCKED.\n";
        writeSecurityLog(username, "ACCOUNT LOCKED AFTER 3 FAILED ATTEMPTS");
    } else {
        cout << "\nIncorrect password. Attempts remaining: "
             << 3 - users[index].failedAttempts << "\n";
        writeSecurityLog(username, "LOGIN FAILED");
    }

    if (!saveUsers(users)) {
        cerr << "Error: unable to save failed login attempt.\n";
        pauseScreen();
        return false;
    }
    pauseScreen();
    return false;
}

// ------------------------------------------------------------
// INVENTORY FILE HANDLING
// Format: itemID | itemName | price | stock
// ------------------------------------------------------------

vector<Snack> loadInventory() {
    vector<Snack> items;
    ifstream file(INVENTORY_FILE);
    string line;

    while (getline(file, line)) {
        vector<string> f = splitLine(line);
        if (f.size() >= 4) {
            Snack s;
            s.id = f[0];
            s.name = f[1];
            try {
                double price = stod(f[2]);
                s.price = isfinite(price) && price >= 0 ? price : 0;
            } catch (...) { s.price = 0; }
            try {
                int stock = stoi(f[3]);
                s.stock = stock >= 0 ? stock : 0;
            } catch (...) { s.stock = 0; }
            items.push_back(s);
        }
    }
    return items;
}

bool saveInventory(const vector<Snack>& items) {
    ostringstream contents;
    for (const Snack& s : items) {
        contents << s.id << " | " << s.name << " | "
                 << fixed << setprecision(2) << s.price << " | "
                 << s.stock << "\n";
    }
    return writeFileAtomically(INVENTORY_FILE, contents.str());
}

void displayInventory() {
    vector<Snack> items = loadInventory();

    cout << "\n---------------- SNACK INVENTORY ----------------\n";
    cout << left << setw(10) << "Item ID"
         << setw(22) << "Item Name"
         << setw(12) << "Price"
         << "Stock\n";
    cout << "-------------------------------------------------\n";

    for (const Snack& s : items) {
        cout << left << setw(10) << s.id
             << setw(22) << s.name
             << PESO_SIGN << setw(11) << fixed << setprecision(2) << s.price
             << s.stock << "\n";
    }

    if (items.empty()) cout << "No inventory records found.\n";
}

void addSnack() {
    vector<Snack> items = loadInventory();

    Snack s;
    s.id = getText("New item ID: ");

    for (const Snack& item : items) {
        if (item.id == s.id) {
            cout << "That item ID already exists.\n";
            return;
        }
    }

    s.name = getText("Item name: ");
    if (s.id.empty() || s.name.empty() ||
        s.id.find('|') != string::npos ||
        s.name.find('|') != string::npos) {
        cout << "Invalid item information.\n";
        return;
    }

    s.price = getDouble("Price: " + PESO_SIGN, 0.01);
    s.stock = getInt("Initial stock: ", 0, 1000000);

    items.push_back(s);
    if (!saveInventory(items)) {
        cout << "Error: unable to save snack inventory.\n";
        return;
    }
    cout << "Snack added successfully.\n";
}

void updateSnackPrice() {
    vector<Snack> items = loadInventory();
    string id = getText("Enter item ID: ");

    for (Snack& s : items) {
        if (s.id == id) {
            s.price = getDouble("New price: " + PESO_SIGN, 0.01);
            if (!saveInventory(items)) {
                cout << "Error: unable to save snack price.\n";
                return;
            }
            cout << "Price updated successfully.\n";
            return;
        }
    }
    cout << "Item not found.\n";
}

void updateSnackStock() {
    vector<Snack> items = loadInventory();
    string id = getText("Enter item ID: ");

    for (Snack& s : items) {
        if (s.id == id) {
            s.stock = getInt("New stock quantity: ", 0, 1000000);
            if (!saveInventory(items)) {
                cout << "Error: unable to save snack stock.\n";
                return;
            }
            cout << "Stock updated successfully.\n";
            return;
        }
    }
    cout << "Item not found.\n";
}

// ------------------------------------------------------------
// STATION FILE HANDLING
// Format: pcNumber | status
// ------------------------------------------------------------

vector<Station> loadStations() {
    vector<Station> stations;
    ifstream file(STATIONS_FILE);
    string line;

    while (getline(file, line)) {
        vector<string> f = splitLine(line);
        if (f.size() >= 2) {
            Station s;
            s.pcNumber = f[0];
            s.status = f[1];
            stations.push_back(s);
        }
    }
    return stations;
}

bool saveStations(const vector<Station>& stations) {
    ostringstream contents;
    for (const Station& s : stations) {
        contents << s.pcNumber << " | " << s.status << "\n";
    }
    return writeFileAtomically(STATIONS_FILE, contents.str());
}

void displayStations(bool availableOnly = false) {
    vector<Station> stations = loadStations();

    cout << "\n---------------- PC STATIONS ----------------\n";
    cout << left << setw(15) << "PC Number"
         << "Status\n";
    cout << "----------------------------------------------\n";

    if (stations.empty()) {
        cout << "No PC stations have been added yet.\n";
        return;
    }

    for (const Station& s : stations) {
        if (!availableOnly || s.status == "AVAILABLE") {
            cout << left << setw(15) << s.pcNumber
                 << s.status << "\n";
        }
    }
}

void addStation() {
    vector<Station> stations = loadStations();
    string pcNumber = getText("New PC number: ");

    if (pcNumber.empty() || pcNumber.find('|') != string::npos) {
        cout << "Invalid PC number.\n";
        return;
    }

    for (const Station& station : stations) {
        if (station.pcNumber == pcNumber) {
            cout << "That PC number already exists.\n";
            return;
        }
    }

    Station station;
    station.pcNumber = pcNumber;
    station.status = "AVAILABLE";
    stations.push_back(station);

    if (!saveStations(stations)) {
        cout << "Error: unable to save the PC station.\n";
        return;
    }

    cout << "PC station added successfully and is available for rental.\n";
}

void manageStations() {
    vector<Station> stations = loadStations();
    displayStations();

    string pc = getText("\nEnter PC number to configure: ");
    for (Station& s : stations) {
        if (s.pcNumber == pc) {
            cout << "[1] Set AVAILABLE\n";
            cout << "[2] Set MAINTENANCE\n";
            cout << "[0] Cancel\n";

            int choice = getInt("Choose: ", 0, 2);
            if (choice == 1) s.status = "AVAILABLE";
            else if (choice == 2) s.status = "MAINTENANCE";
            else return;

            if (!saveStations(stations)) {
                cout << "Error: unable to save station configuration.\n";
                return;
            }
            cout << "Station updated successfully.\n";
            return;
        }
    }
    cout << "Station not found.\n";
}

// ------------------------------------------------------------
// SALES FILE HANDLING
// Format: transID | username | itemCode | qty | totalPrice | timestamp
// ------------------------------------------------------------

bool recordSale(const string& username, const string& itemCode,
                double quantity, double total) {
    if (!isfinite(quantity) || !isfinite(total) ||
        username.empty() || itemCode.empty() ||
        quantity <= 0 || total <= 0) return false;

    ofstream file(SALES_FILE, ios::app);
    if (!file) return false;

    file << makeTransactionID() << " | " << username << " | "
         << itemCode << " | " << fixed << setprecision(2) << quantity
         << " | " << fixed << setprecision(2) << total << " | "
         << currentTimestamp() << "\n";
    file.flush();
    return file.good();
}

double calculateRevenue() {
    ifstream file(SALES_FILE);
    string line;
    double total = 0;

    while (getline(file, line)) {
        vector<string> f = splitLine(line);
        if (f.size() >= 6) {
            try {
                double sale = stod(f[4]);
                if (isfinite(sale) && sale >= 0) total += sale;
            } catch (...) {}
        }
    }
    if (!isfinite(total)) total = 0;
    return total;
}

void viewSales() {
    ifstream file(SALES_FILE);
    string line;

    cout << "\n---------------- SALES RECORDS ----------------\n";
    cout << "Transaction | Username | Item | Qty | Total | Timestamp\n";
    cout << "---------------------------------------------------------\n";

    bool found = false;
    while (getline(file, line)) {
        cout << line << "\n";
        found = true;
    }
    if (!found) cout << "No sales records found.\n";

    cout << "\nTotal recorded revenue: " << PESO_SIGN
         << fixed << setprecision(2) << calculateRevenue() << "\n";
}

// ------------------------------------------------------------
// SESSION FILE HANDLING
// Format: username | pcNumber | remainingMinutes | endTimeEpoch
// ------------------------------------------------------------

vector<Session> loadSessions() {
    vector<Session> sessions;
    ifstream file(SESSIONS_FILE);
    string line;

    while (getline(file, line)) {
        vector<string> f = splitLine(line);
        if (f.size() >= 3) {
            Session s;
            s.username = f[0];
            s.pcNumber = f[1];
            try {
                int minutes = stoi(f[2]);
                s.minutes = minutes >= 0 ? minutes : 0;
            } catch (...) { s.minutes = 0; }
            s.endTimeEpoch = 0;
            if (f.size() >= 4) {
                try { s.endTimeEpoch = stoll(f[3]); }
                catch (...) { s.endTimeEpoch = 0; }
            }
            if (s.endTimeEpoch == 0 && s.minutes > 0) {
                s.endTimeEpoch = static_cast<long long>(time(nullptr))
                               + static_cast<long long>(s.minutes) * 60;
            }
            sessions.push_back(s);
        }
    }
    return sessions;
}

bool saveSessions(const vector<Session>& sessions) {
    ostringstream contents;
    for (const Session& s : sessions) {
        contents << s.username << " | " << s.pcNumber
                 << " | " << s.minutes << " | " << s.endTimeEpoch << "\n";
    }
    return writeFileAtomically(SESSIONS_FILE, contents.str());
}

int findSessionIndex(const vector<Session>& sessions,
                     const string& username) {
    for (int i = 0; i < (int)sessions.size(); i++) {
        if (sessions[i].username == username) return i;
    }
    return -1;
}

long long getRemainingSessionSeconds(const Session& session) {
    long long remaining = session.endTimeEpoch
                        - static_cast<long long>(time(nullptr));
    return remaining > 0 ? remaining : 0;
}

string formatRemainingTime(long long seconds) {
    if (seconds < 0) seconds = 0;
    const long long hours = seconds / 3600;
    const long long minutes = (seconds % 3600) / 60;
    const long long secs = seconds % 60;

    ostringstream formatted;
    formatted << setfill('0') << setw(2) << hours << ":"
              << setw(2) << minutes << ":" << setw(2) << secs;
    return formatted.str();
}

bool refreshExpiredSessions() {
    vector<Session> sessions = loadSessions();
    vector<Session> activeSessions;
    vector<Station> stations = loadStations();
    bool changed = false;

    for (Session& session : sessions) {
        if (getRemainingSessionSeconds(session) == 0) {
            for (Station& station : stations) {
                if (station.pcNumber == session.pcNumber &&
                    station.status == "OCCUPIED") {
                    station.status = "AVAILABLE";
                }
            }
            writeSecurityLog(session.username, "PC SESSION EXPIRED");
            changed = true;
        } else {
            activeSessions.push_back(session);
        }
    }

    if (!changed) return true;

    bool sessionsSaved = saveSessions(activeSessions);
    bool stationsSaved = saveStations(stations);
    return sessionsSaved && stationsSaved;
}

// ------------------------------------------------------------
// ADMIN DASHBOARD
// ------------------------------------------------------------

void displayAllUsers() {
    vector<User> users = loadUsers();

    cout << "\n---------------- REGISTERED ACCOUNTS ----------------\n";
    cout << left << setw(20) << "Username"
         << setw(15) << "Role"
         << setw(15) << "Status"
         << "Failed Attempts\n";
    cout << "------------------------------------------------------\n";

    for (const User& u : users) {
        cout << left << setw(20) << u.username
             << setw(15) << u.role
             << setw(15) << u.status
             << u.failedAttempts << "\n";
    }
    if (users.empty()) cout << "No accounts found.\n";
}

void unlockAccount() {
    vector<User> users = loadUsers();
    string username = getText("Username to unlock: ");

    int index = findUserIndex(users, username);
    if (index == -1) {
        cout << "Account not found.\n";
        return;
    }

    if (users[index].status != "LOCKED") {
        cout << "This account is already active; no changes were made.\n";
        return;
    }

    users[index].status = "ACTIVE";
    users[index].failedAttempts = 0;
    if (!saveUsers(users)) {
        cout << "Error: unable to save account changes.\n";
        return;
    }

    writeSecurityLog(username, "ACCOUNT UNLOCKED BY ADMIN");
    cout << "Account unlocked successfully.\n";
}

void changeUserRole() {
    vector<User> users = loadUsers();
    string username = getText("Username: ");

    int index = findUserIndex(users, username);
    if (index == -1) {
        cout << "Account not found.\n";
        return;
    }

    cout << "1. Admin\n2. Seller\n3. User\n";
    cout << "Current role: " << users[index].role << "\n";
    int choice = getInt("New role: ", 1, 3);

    const string newRole = choice == 1 ? "Admin"
                         : choice == 2 ? "Seller"
                         : "User";
    if (users[index].role == newRole) {
        cout << "The account already has the " << newRole
             << " role; no changes were made.\n";
        return;
    }

    const string oldRole = users[index].role;
    users[index].role = newRole;

    if (!saveUsers(users)) {
        cout << "Error: unable to save account role.\n";
        return;
    }
    writeSecurityLog(username, "USER ROLE CHANGED FROM " + oldRole +
                               " TO " + newRole + " BY ADMIN");
    cout << "User role updated successfully.\n";
}

void viewSecurityLogs() {
    ifstream file(LOGS_FILE);
    string line;

    cout << "\n---------------- SECURITY LOGS ----------------\n";
    bool found = false;
    while (getline(file, line)) {
        cout << line << "\n";
        found = true;
    }
    if (!found) cout << "No security logs found.\n";
}

void adminDashboard(const string& username) {
    while (true) {
        printHeader("ADMIN DASHBOARD");
        cout << "Logged in as: " << username << "\n\n";
        cout << "[1] Display all accounts\n";
        cout << "[2] View security logs\n";
        cout << "[3] Unlock an account\n";
        cout << "[4] Change user role\n";
        cout << "[5] Manage PC station configurations\n";
        cout << "[6] Add PC for rental\n";
        cout << "[7] View total cafe revenue\n";
        cout << "[0] Logout\n";

        int choice = getInt("\nChoose an option: ", 0, 7);

        switch (choice) {
            case 1: displayAllUsers(); pauseScreen(); break;
            case 2: viewSecurityLogs(); pauseScreen(); break;
            case 3: unlockAccount(); pauseScreen(); break;
            case 4: changeUserRole(); pauseScreen(); break;
            case 5: manageStations(); pauseScreen(); break;
            case 6: addStation(); pauseScreen(); break;
            case 7:
                cout << "\nTotal cafe revenue: " << PESO_SIGN
                     << fixed << setprecision(2)
                     << calculateRevenue() << "\n";
                pauseScreen();
                break;
            case 0:
                writeSecurityLog(username, "ADMIN LOGOUT");
                return;
        }
    }
}

// ------------------------------------------------------------
// SELLER DASHBOARD
// ------------------------------------------------------------

void sellerDashboard(const string& username) {
    while (true) {
        printHeader("SELLER DASHBOARD");
        cout << "Logged in as: " << username << "\n\n";
        cout << "[1] Display snack inventory\n";
        cout << "[2] Add new snack\n";
        cout << "[3] Update snack price\n";
        cout << "[4] Update snack stock\n";
        cout << "[5] View sales and earnings\n";
        cout << "[0] Logout\n";

        int choice = getInt("\nChoose an option: ", 0, 5);

        switch (choice) {
            case 1: displayInventory(); pauseScreen(); break;
            case 2: addSnack(); pauseScreen(); break;
            case 3: updateSnackPrice(); pauseScreen(); break;
            case 4: updateSnackStock(); pauseScreen(); break;
            case 5: viewSales(); pauseScreen(); break;
            case 0:
                writeSecurityLog(username, "SELLER LOGOUT");
                return;
        }
    }
}

// ------------------------------------------------------------
// CUSTOMER DASHBOARD
// ------------------------------------------------------------

void topUpBalance(const string& username) {
    double amount = getDouble("Amount to add: " + PESO_SIGN, 0.01);
    if (changeBalance(username, amount)) {
        cout << "Top-up successful. New balance: " << PESO_SIGN
             << fixed << setprecision(2) << getBalance(username) << "\n";
    } else {
        cout << "Unable to update balance.\n";
    }
}

void rentPC(const string& username) {
    refreshExpiredSessions();
    vector<Station> stations = loadStations();
    vector<Session> sessions = loadSessions();

    if (findSessionIndex(sessions, username) != -1) {
        cout << "You already have an active PC session.\n";
        return;
    }

    displayStations(true);
    string pc = getText("\nChoose an available PC: ");

    int stationIndex = -1;
    for (int i = 0; i < (int)stations.size(); i++) {
        if (stations[i].pcNumber == pc &&
            stations[i].status == "AVAILABLE") {
            stationIndex = i;
            break;
        }
    }

    if (stationIndex == -1) {
        cout << "That PC is not available.\n";
        return;
    }

    cout << "\n--------------- RENTAL PACKAGES ---------------\n";
    for (int i = 0; i < (int)(sizeof(RENTAL_PACKAGES) / sizeof(RENTAL_PACKAGES[0])); i++) {
        cout << "[" << i + 1 << "] " << left << setw(20)
             << RENTAL_PACKAGES[i].duration
             << PESO_SIGN << fixed << setprecision(2)
             << RENTAL_PACKAGES[i].price << "\n";
    }

    int packageIndex = getInt("Choose a rental package: ", 1,
        (int)(sizeof(RENTAL_PACKAGES) / sizeof(RENTAL_PACKAGES[0]))) - 1;
    const RentalPackage& package = RENTAL_PACKAGES[packageIndex];
    double total = package.price;

    cout << "Rental cost: " << PESO_SIGN << fixed << setprecision(2) << total << "\n";
    cout << "Current balance: " << PESO_SIGN << getBalance(username) << "\n";

    if (getBalance(username) < total) {
        cout << "Insufficient balance. Please top up first.\n";
        return;
    }

    const vector<Station> originalStations = stations;
    stations[stationIndex].status = "OCCUPIED";
    if (!saveStations(stations)) {
        cout << "Rental failed: unable to save PC station status.\n";
        return;
    }

    const vector<Session> originalSessions = sessions;
    const long long endTimeEpoch = static_cast<long long>(time(nullptr))
                                 + static_cast<long long>(package.minutes) * 60;
    sessions.push_back({username, pc, package.minutes, endTimeEpoch});
    if (!saveSessions(sessions)) {
        if (!saveStations(originalStations)) {
            cerr << "Critical: unable to restore PC station status after rental failure.\n";
        }
        cout << "Rental failed: unable to save PC session.\n";
        return;
    }

    if (!changeBalance(username, -total)) {
        const bool sessionsRestored = saveSessions(originalSessions);
        const bool stationsRestored = saveStations(originalStations);
        if (!sessionsRestored || !stationsRestored) {
            cerr << "Critical: unable to fully roll back rental records.\n";
        }
        cout << "Rental failed: unable to charge the account balance.\n";
        return;
    }

    if (!recordSale(username, pc, package.minutes / 60.0, total)) {
        const bool balanceRestored = changeBalance(username, total);
        const bool sessionsRestored = saveSessions(originalSessions);
        const bool stationsRestored = saveStations(originalStations);
        if (!balanceRestored || !sessionsRestored || !stationsRestored) {
            cerr << "Critical: unable to fully roll back rental after sales record failure.\n";
        }
        cout << "Rental failed: unable to record the sale.\n";
        return;
    }

    cout << "\nPC rental successful!\n";
    cout << "Assigned station: " << pc << "\n";
    cout << "Purchased time: " << package.duration << "\n";
    cout << "Remaining balance: " << PESO_SIGN
         << fixed << setprecision(2) << getBalance(username) << "\n";
}

void orderSnacks(const string& username) {
    refreshExpiredSessions();
    // Snack orders are allowed only while the customer has an assigned PC.
    vector<Session> activeSessions = loadSessions();
    if (findSessionIndex(activeSessions, username) == -1) {
        cout << "Rent a PC first before ordering snacks to a terminal.\n";
        return;
    }

    vector<Snack> items = loadInventory();
    if (items.empty()) {
        cout << "There are no snacks available.\n";
        return;
    }

    cout << "\n---------------- SNACK MENU ----------------\n";
    cout << left << setw(10) << "Item ID"
         << setw(22) << "Item Name"
         << setw(12) << "Price" << "Stock\n";

    for (const Snack& s : items) {
        cout << left << setw(10) << s.id
             << setw(22) << s.name
             << PESO_SIGN << setw(11) << fixed << setprecision(2)
             << s.price << s.stock << "\n";
    }

    string id = getText("\nEnter item ID to order: ");
    int index = -1;

    for (int i = 0; i < (int)items.size(); i++) {
        if (items[i].id == id) {
            index = i;
            break;
        }
    }

    if (index == -1) {
        cout << "Item not found.\n";
        return;
    }

    int quantity = getInt("Quantity: ", 1, 1000000);

    if (items[index].stock < quantity) {
        cout << "Not enough stock available.\n";
        return;
    }

    double total = items[index].price * quantity;

    if (getBalance(username) < total) {
        cout << "Insufficient balance. Please top up first.\n";
        return;
    }

    const vector<Snack> originalItems = items;
    items[index].stock -= quantity;
    if (!saveInventory(items)) {
        cout << "Order failed: unable to save snack inventory.\n";
        return;
    }

    if (!changeBalance(username, -total)) {
        if (!saveInventory(originalItems)) {
            cerr << "Critical: unable to restore snack inventory after order failure.\n";
        }
        cout << "Order failed: unable to charge the account balance.\n";
        return;
    }

    if (!recordSale(username, items[index].id, quantity, total)) {
        const bool balanceRestored = changeBalance(username, total);
        const bool inventoryRestored = saveInventory(originalItems);
        if (!balanceRestored || !inventoryRestored) {
            cerr << "Critical: unable to fully roll back snack order after sales record failure.\n";
        }
        cout << "Order failed: unable to record the sale.\n";
        return;
    }

    cout << "\n=============== CUSTOMER RECEIPT ===============\n";
    cout << "Customer: " << username << "\n";
    cout << "Item: " << items[index].name << "\n";
    cout << "Quantity: " << quantity << "\n";
    cout << "Unit price: " << PESO_SIGN << fixed << setprecision(2)
         << items[index].price << "\n";
    cout << "Total: " << PESO_SIGN << total << "\n";
    cout << "Remaining balance: " << PESO_SIGN << getBalance(username) << "\n";
    cout << "Date: " << currentTimestamp() << "\n";
    cout << "================================================\n";
}

void viewCustomerStatus(const string& username) {
    refreshExpiredSessions();

    cout << "\nCurrent balance: " << PESO_SIGN
         << fixed << setprecision(2) << getBalance(username) << "\n";

    vector<Session> sessions = loadSessions();
    int index = findSessionIndex(sessions, username);

    if (index == -1) {
        cout << "PC session: None\n";
    } else {
        cout << "Assigned PC: " << sessions[index].pcNumber << "\n";
        cout << "Remaining time: "
             << formatRemainingTime(
                    getRemainingSessionSeconds(sessions[index]))
             << " (HH:MM:SS)\n";
    }
}

void endPCSession(const string& username) {
    refreshExpiredSessions();
    vector<Session> sessions = loadSessions();
    int index = findSessionIndex(sessions, username);

    if (index == -1) {
        cout << "You do not have an active PC session.\n";
        return;
    }

    string pc = sessions[index].pcNumber;
    const vector<Session> originalSessions = sessions;
    const vector<Station> originalStations = loadStations();
    sessions.erase(sessions.begin() + index);
    if (!saveSessions(sessions)) {
        cout << "Error: unable to save the ended PC session.\n";
        return;
    }

    vector<Station> stations = originalStations;
    for (Station& s : stations) {
        if (s.pcNumber == pc) {
            s.status = "AVAILABLE";
            break;
        }
    }
    if (!saveStations(stations)) {
        if (!saveSessions(originalSessions)) {
            cerr << "Critical: unable to restore PC session after session-end failure.\n";
        }
        cout << "Error: unable to save PC station status.\n";
        return;
    }

    cout << "Session ended. " << pc << " is now available.\n";
}

void customerDashboard(const string& username) {
    while (true) {
        refreshExpiredSessions();
        printHeader("CUSTOMER DASHBOARD");
        cout << "Logged in as: " << username << "\n";
        cout << "Balance: " << PESO_SIGN << fixed << setprecision(2)
             << getBalance(username) << "\n\n";

        vector<Session> sessions = loadSessions();
        int sessionIndex = findSessionIndex(sessions, username);
        if (sessionIndex == -1) {
            cout << "PC Session: None\n\n";
        } else {
            cout << "PC Session: " << sessions[sessionIndex].pcNumber << "\n";
            cout << "Remaining Time: "
                 << formatRemainingTime(
                        getRemainingSessionSeconds(sessions[sessionIndex]))
                 << " (HH:MM:SS)\n\n";
        }

        cout << "[1] Top up balance\n";
        cout << "[2] View available PC stations\n";
        cout << "[3] Rent a PC\n";
        cout << "[4] Order snacks\n";
        cout << "[5] View balance and remaining PC time\n";
        cout << "[6] End PC session\n";
        cout << "[0] Logout\n";

        int choice = getInt("\nChoose an option: ", 0, 6);

        switch (choice) {
            case 1: topUpBalance(username); pauseScreen(); break;
            case 2: displayStations(true); pauseScreen(); break;
            case 3: rentPC(username); pauseScreen(); break;
            case 4: orderSnacks(username); pauseScreen(); break;
            case 5: viewCustomerStatus(username); pauseScreen(); break;
            case 6: endPCSession(username); pauseScreen(); break;
            case 0:
                writeSecurityLog(username, "CUSTOMER LOGOUT");
                return;
        }
    }
}

// ------------------------------------------------------------
// INITIALIZATION
// Creates empty data files if they do not exist.
// It does not overwrite existing records.
// ------------------------------------------------------------

bool initializeFiles() {
    const string filenames[] = {
        USERS_FILE, INVENTORY_FILE, STATIONS_FILE,
        SALES_FILE, LOGS_FILE, BALANCES_FILE, SESSIONS_FILE
    };

    for (const string& filename : filenames) {
        ifstream check(filename);
        if (!check.good()) {
            ofstream create(filename);
            if (!create) {
                cerr << "Error: unable to initialize " << filename << ".\n";
                return false;
            }
        }
    }
    return true;
}

// ------------------------------------------------------------
// MAIN PROGRAM
// ------------------------------------------------------------

int main() {
    if (!initializeFiles()) return 1;
    if (!setupInitialAccounts()) return 1;
    if (!refreshExpiredSessions()) {
        cerr << "Warning: unable to refresh expired PC sessions.\n";
    }

    while (true) {
        printHeader("WELCOME");
        cout << "[1] Register\n";
        cout << "[2] Login\n";
        cout << "[0] Exit\n";

        int choice = getInt("\nChoose an option: ", 0, 2);

        if (choice == 1) {
            registerUser();
        }
        else if (choice == 2) {
            string username, role;

            if (login(username, role)) {
                if (role == "Admin") {
                    adminDashboard(username);
                }
                else if (role == "Seller") {
                    sellerDashboard(username);
                }
                else if (role == "User") {
                    customerDashboard(username);
                }
                else {
                    cout << "Unknown account role. Contact an administrator.\n";
                    pauseScreen();
                }
            }
        }
        else {
            printHeader("GOODBYE");
            cout << "Thank you for using the Internet Cafe System!\n";
            break;
        }
    }

    return 0;
}