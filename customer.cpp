// Theme D: Internet Cafe & Terminal Snack System
// ---------------------------------------------------------------
// This file contains:
//   [SHARED]   hashing, file handling, registration, login + lock
//   [CUSTOMER] the full User (Gamer / Customer) role  <-- your part
//   [STUB]     Admin and Seller menus (for your groupmates to fill in)
//
// Files used (all pipe-delimited .txt):
//   users.txt     username|hash|role|status|failedAttempts|hoursBalance
//   inventory.txt id|name|price|stock
//   rates.txt     PC rate per hour (single number, Seller edits this)
//   sales.txt     timestamp|username|type|amount   (Admin reads this for revenue)
//
// Compile: g++ -std=c++11 cafe_system.cpp -o cafe

#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <iomanip>
#include <ctime>
#include <limits>

#include "customer.h"
using namespace std;

const string USERS_FILE     = "users.txt";
const string INVENTORY_FILE = "inventory.txt";
const string RATE_FILE      = "rates.txt";
const string SALES_FILE     = "sales.txt";
const int MAX_ATTEMPTS      = 3;
const int TOTAL_PCS         = 10;

struct User {
    string username, hash, role, status;
    int failed;
    double hours;   // remaining PC usage hours
};

struct Item {
    int id;
    string name;
    double price;
    int stock;
};

// ===================== UTILITIES =====================

vector<string> split(const string& line, char delim) {
    vector<string> parts;
    string tok;
    stringstream ss(line);
    while (getline(ss, tok, delim)) parts.push_back(tok);
    return parts;
}

string readLine(const string& prompt) {
    cout << prompt;
    string s;
    getline(cin, s);
    return s;
}

int readInt(const string& prompt, int lo, int hi) {
    while (true) {
        string s = readLine(prompt);
        try {
            size_t pos;
            int v = stoi(s, &pos);
            if (pos == s.size() && v >= lo && v <= hi) return v;
        } catch (...) {}
        cout << "  Invalid input. Enter a number from " << lo << " to " << hi << ".\n";
    }
}

double readDouble(const string& prompt, double lo, double hi) {
    while (true) {
        string s = readLine(prompt);
        try {
            size_t pos;
            double v = stod(s, &pos);
            if (pos == s.size() && v >= lo && v <= hi) return v;
        } catch (...) {}
        cout << "  Invalid input. Enter a value from " << lo << " to " << hi << ".\n";
    }
}

string nowString() {
    time_t t = time(nullptr);
    char buf[32];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", localtime(&t));
    return string(buf);
}

string formatHours(double hours) {
    int totalMin = (int)(hours * 60 + 0.5);
    return to_string(totalMin / 60) + "h " + to_string(totalMin % 60) + "m";
}

// ===================== PASSWORD HASHING =====================
// djb2 hash. Good enough for the class requirement; NOT production-grade
// (real systems use bcrypt/argon2 with a salt).

string hashPassword(const string& password) {
    unsigned long long h = 5381;
    for (size_t i = 0; i < password.size(); i++)
        h = ((h << 5) + h) + (unsigned char)password[i];
    stringstream ss;
    ss << hex << setw(16) << setfill('0') << h;
    return ss.str();
}

// ===================== FILE HANDLING =====================

vector<User> loadUsers() {
    vector<User> users;
    ifstream in(USERS_FILE.c_str());
    string line;
    while (getline(in, line)) {
        vector<string> p = split(line, '|');
        if (p.size() < 6) continue;
        User u;
        u.username = p[0]; u.hash = p[1]; u.role = p[2]; u.status = p[3];
        u.failed = atoi(p[4].c_str());
        u.hours  = atof(p[5].c_str());
        users.push_back(u);
    }
    return users;
}

void saveUsers(const vector<User>& users) {
    ofstream out(USERS_FILE.c_str());
    for (size_t i = 0; i < users.size(); i++) {
        const User& u = users[i];
        out << u.username << '|' << u.hash << '|' << u.role << '|' << u.status
            << '|' << u.failed << '|' << fixed << setprecision(2) << u.hours << '\n';
    }
}

int findUser(const vector<User>& users, const string& name) {
    for (size_t i = 0; i < users.size(); i++)
        if (users[i].username == name) return (int)i;
    return -1;
}

vector<Item> loadInventory() {
    vector<Item> items;
    ifstream in(INVENTORY_FILE.c_str());
    string line;
    while (getline(in, line)) {
        vector<string> p = split(line, '|');
        if (p.size() < 4) continue;
        Item it;
        it.id = atoi(p[0].c_str()); it.name = p[1];
        it.price = atof(p[2].c_str()); it.stock = atoi(p[3].c_str());
        items.push_back(it);
    }
    return items;
}

void saveInventory(const vector<Item>& items) {
    ofstream out(INVENTORY_FILE.c_str());
    for (size_t i = 0; i < items.size(); i++)
        out << items[i].id << '|' << items[i].name << '|'
            << fixed << setprecision(2) << items[i].price << '|' << items[i].stock << '\n';
}

double loadRate() {
    ifstream in(RATE_FILE.c_str());
    double r;
    if (in >> r && r > 0) return r;
    return 20.00;   // default rate per hour
}

void logSale(const string& username, const string& type, double amount) {
    ofstream out(SALES_FILE.c_str(), ios::app);
    out << nowString() << '|' << username << '|' << type << '|'
        << fixed << setprecision(2) << amount << '\n';
}

// Creates starter files on first run so the program works out of the box.
void initFiles() {
    {
        ifstream t(INVENTORY_FILE.c_str());
        if (!t.good()) {
            ofstream out(INVENTORY_FILE.c_str());
            out << "1|Chips|25.00|30\n2|Instant Noodles|35.00|20\n"
                << "3|Iced Tea|30.00|25\n4|Burger|55.00|15\n5|Bottled Water|15.00|40\n";
        }
    }
    {
        ifstream t(RATE_FILE.c_str());
        if (!t.good()) { ofstream out(RATE_FILE.c_str()); out << "20.00\n"; }
    }
    {
        ifstream t(USERS_FILE.c_str());
        if (!t.good() || t.peek() == ifstream::traits_type::eof()) {
            vector<User> users;
            User a = { "admin", hashPassword("admin123"), "Admin", "ACTIVE", 0, 0.0 };
            User s = { "seller", hashPassword("seller123"), "Seller", "ACTIVE", 0, 0.0 };
            users.push_back(a);
            users.push_back(s);
            saveUsers(users);
        }
    }
}

// ===================== REGISTRATION =====================

void registerAccount() {
    cout << "\n--- REGISTER (Customer account) ---\n";
    string name = readLine("Username: ");
    if (name.empty() || name.find('|') != string::npos || name.find(' ') != string::npos) {
        cout << "Invalid username (no spaces or '|', cannot be empty).\n";
        return;
    }
    vector<User> users = loadUsers();
    if (findUser(users, name) != -1) {
        cout << "Username already exists. Choose another.\n";
        return;
    }
    string pass = readLine("Password: ");
    if (pass.size() < 4) { cout << "Password must be at least 4 characters.\n"; return; }

    User u;
    u.username = name;
    u.hash     = hashPassword(pass);   // plain text is never stored
    u.role     = "User";
    u.status   = "ACTIVE";
    u.failed   = 0;
    u.hours    = 0.0;
    users.push_back(u);
    saveUsers(users);

    cout << "Registration successful!\n";
    cout << "Your password hash: " << u.hash << "\n";
}

// ===================== AUTHENTICATION =====================
// Returns the user's index on success, -1 otherwise.

int login(vector<User>& users) {
    cout << "\n--- LOGIN ---\n";
    string name = readLine("Username: ");
    string pass = readLine("Password: ");

    int idx = findUser(users, name);
    if (idx == -1) { cout << "Invalid username or password.\n"; return -1; }

    User& u = users[idx];
    if (u.status == "LOCKED") {
        cout << "This account is LOCKED. Ask an Admin to unlock it.\n";
        return -1;
    }

    if (hashPassword(pass) == u.hash) {
        u.failed = 0;
        saveUsers(users);
        cout << "Welcome, " << u.username << "! (" << u.role << ")\n";
        return idx;
    }

    u.failed++;
    if (u.failed >= MAX_ATTEMPTS) {
        u.status = "LOCKED";
        cout << "Too many failed attempts. Account LOCKED.\n";
    } else {
        cout << "Wrong password. Attempts left: " << (MAX_ATTEMPTS - u.failed) << "\n";
    }
    saveUsers(users);   // lock/attempts persist across restarts
    return -1;
}

// ===================== CUSTOMER (GAMER) ROLE =====================

void showBalance(const User& u) {
    cout << "\n--- ACCOUNT BALANCE ---\n";
    cout << "User            : " << u.username << "\n";
    cout << "Remaining time  : " << formatHours(u.hours)
         << " (" << fixed << setprecision(2) << u.hours << " hrs)\n";
}

void topUpHours(User& u) {
    double rate = loadRate();
    cout << "\n--- TOP UP PC HOURS ---\n";
    cout << "Current rate: PHP " << fixed << setprecision(2) << rate << " per hour\n";
    double hrs = readDouble("Hours to buy (0.5 - 24, 0 to cancel): ", 0, 24);
    if (hrs == 0) { cout << "Cancelled.\n"; return; }
    if (hrs < 0.5) { cout << "Minimum top-up is 0.5 hour.\n"; return; }

    double cost = hrs * rate;
    cout << "Total to pay: PHP " << cost << "\n";
    if (readLine("Confirm payment? (y/n): ") != "y") { cout << "Cancelled.\n"; return; }

    u.hours += hrs;
    logSale(u.username, "TOPUP", cost);

    cout << "\n===== TOP-UP RECEIPT =====\n";
    cout << "User       : " << u.username << "\n";
    cout << "Hours added: " << hrs << "\n";
    cout << "Amount paid: PHP " << cost << "\n";
    cout << "New balance: " << formatHours(u.hours) << "\n";
    cout << "==========================\n";
}

void showMenu(const vector<Item>& items) {
    cout << "\n=========== SNACK MENU ===========\n";
    cout << left << setw(5) << "ID" << setw(20) << "Item"
         << right << setw(10) << "Price" << setw(8) << "Stock" << "\n";
    cout << "----------------------------------------\n";
    for (size_t i = 0; i < items.size(); i++) {
        cout << left << setw(5) << items[i].id << setw(20) << items[i].name
             << right << setw(10) << fixed << setprecision(2) << items[i].price
             << setw(8) << (items[i].stock > 0 ? to_string(items[i].stock) : "SOLD OUT") << "\n";
    }
    cout << "========================================\n";
}

int findItem(const vector<Item>& items, int id) {
    for (size_t i = 0; i < items.size(); i++)
        if (items[i].id == id) return (int)i;
    return -1;
}

void orderSnacks(const User& u, int pcNumber) {
    vector<Item> items = loadInventory();
    if (items.empty()) { cout << "No snacks available right now.\n"; return; }

    vector<int> cartIdx, cartQty;   // parallel arrays: item index + quantity
    while (true) {
        showMenu(items);
        int id = readInt("Enter item ID to add (0 = checkout, -1 = cancel): ", -1, 100000);
        if (id == -1) { cout << "Order cancelled.\n"; return; }
        if (id == 0) break;

        int idx = findItem(items, id);
        if (idx == -1) { cout << "  Item not found.\n"; continue; }

        int already = 0, pos = -1;
        for (size_t i = 0; i < cartIdx.size(); i++)
            if (cartIdx[i] == idx) { already = cartQty[i]; pos = (int)i; }

        int available = items[idx].stock - already;
        if (available <= 0) { cout << "  Sorry, no more " << items[idx].name << " in stock.\n"; continue; }

        int qty = readInt("Quantity (max " + to_string(available) + "): ", 1, 1000);
        if (qty > available) {                       // stock validation
            cout << "  Only " << available << " available.\n";
            continue;
        }
        if (pos == -1) { cartIdx.push_back(idx); cartQty.push_back(qty); }
        else cartQty[pos] += qty;
        cout << "  Added " << qty << " x " << items[idx].name << "\n";
    }

    if (cartIdx.empty()) { cout << "Cart is empty.\n"; return; }

    double total = 0;
    cout << "\n--- ORDER SUMMARY ---\n";
    for (size_t i = 0; i < cartIdx.size(); i++) {
        double line = items[cartIdx[i]].price * cartQty[i];
        total += line;
        cout << cartQty[i] << " x " << items[cartIdx[i]].name << "  PHP " << fixed << setprecision(2) << line << "\n";
    }
    cout << "TOTAL: PHP " << total << "  (pay upon delivery to PC " << pcNumber << ")\n";
    if (readLine("Place order? (y/n): ") != "y") { cout << "Order cancelled.\n"; return; }

    // Re-load to make sure stock didn't change, then deduct and save.
    items = loadInventory();
    for (size_t i = 0; i < cartIdx.size(); i++) {
        if (cartIdx[i] >= (int)items.size() || items[cartIdx[i]].stock < cartQty[i]) {
            cout << "Stock changed while ordering. Please try again.\n";
            return;
        }
    }
    for (size_t i = 0; i < cartIdx.size(); i++) items[cartIdx[i]].stock -= cartQty[i];
    saveInventory(items);
    logSale(u.username, "SNACK", total);

    cout << "\n=========== RECEIPT ===========\n";
    cout << "Date    : " << nowString() << "\n";
    cout << "Customer: " << u.username << "\n";
    cout << "Deliver to: PC Terminal #" << pcNumber << "\n";
    cout << "-------------------------------\n";
    for (size_t i = 0; i < cartIdx.size(); i++) {
        cout << left << setw(4) << cartQty[i] << setw(18) << items[cartIdx[i]].name
             << right << setw(9) << fixed << setprecision(2) << items[cartIdx[i]].price * cartQty[i] << "\n";
    }
    cout << "-------------------------------\n";
    cout << left << setw(22) << "TOTAL (pay on delivery)" << right << setw(9) << total << "\n";
    cout << "===============================\n";
    cout << "Thank you! Your snacks are on the way.\n";
}

void customerMenu(vector<User>& users, int userIdx) {
    cout << "\n(Session start) ";
    int pc = readInt("Enter your assigned PC number (1-" + to_string(TOTAL_PCS) + "): ", 1, TOTAL_PCS);

    while (true) {
        User& u = users[userIdx];
        cout << "\n====== CUSTOMER MENU | " << u.username << " | PC " << pc << " ======\n";
        cout << "1. View remaining balance\n";
        cout << "2. Top up PC hours\n";
        cout << "3. View snack menu\n";
        cout << "4. Order snacks (deliver to my PC)\n";
        cout << "5. Logout\n";
        int choice = readInt("Choose: ", 1, 5);

        switch (choice) {
            case 1: showBalance(u); break;
            case 2: topUpHours(u); saveUsers(users); break;
            case 3: { vector<Item> items = loadInventory(); showMenu(items); break; }
            case 4: orderSnacks(u, pc); break;
            case 5: saveUsers(users); cout << "Logged out.\n"; return;
        }
    }
}

// ===================== ADMIN / SELLER (STUBS) =====================

void adminMenu()  { cout << "\n[Admin menu - to be implemented by teammate]\n"; }
void sellerMenu() { cout << "\n[Seller menu - to be implemented by teammate]\n"; }

// ===================== MAIN =====================

int main() {
    initFiles();
    while (true) {
        cout << "\n===== INTERNET CAFE SYSTEM =====\n";
        cout << "1. Login\n2. Register\n3. Exit\n";
        int c = readInt("Choose: ", 1, 3);

        if (c == 1) {
            vector<User> users = loadUsers();
            int idx = login(users);
            if (idx != -1) {
                if (users[idx].role == "Admin")       adminMenu();
                else if (users[idx].role == "Seller") sellerMenu();
                else                                  customerMenu(users, idx);
            }
        } else if (c == 2) {
            registerAccount();
        } else {
            cout << "Goodbye!\n";
            break;
        }
    }
    return 0;
}
