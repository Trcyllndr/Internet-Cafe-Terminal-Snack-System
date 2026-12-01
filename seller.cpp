
#include <iostream>
#include <fstream>
#include <iomanip>
#include <string>
#include <sstream>
#include <limits>
#include <ctime>
#include <cstdlib>

#include "seller.h"

using namespace std;

// ==========================================
// SNACK STRUCTURE
// ==========================================

struct Snack {
    int id;
    string name;
    double price;
    int stock;
};

// ==========================================
// FILE NAMES
// ==========================================

const string SNACK_FILE = "snacks.txt";
const string SALES_FILE = "sales.txt";
const string RATE_FILE = "pc_rates.txt";

// ==========================================
// INPUT FUNCTION
// ==========================================

void clearInput() {
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

int getInteger(string message) {
    int value;

    while (true) {
        cout << message;

        if (cin >> value) {
            clearInput();
            return value;
        }

        cout << "Invalid input. Please enter a number.\n";
        clearInput();
    }
}

double getDouble(string message) {
    double value;

    while (true) {
        cout << message;

        if (cin >> value && value >= 0) {
            clearInput();
            return value;
        }

        cout << "Invalid amount. Please try again.\n";
        clearInput();
    }
}

// ==========================================
// DATE AND TIME
// ==========================================

string getDateTime() {
    time_t now = time(0);
    tm *localTime = localtime(&now);

    char buffer[30];

    strftime(buffer, sizeof(buffer),
             "%Y-%m-%d %H:%M:%S", localTime);

    return string(buffer);
}

// ==========================================
// LOAD SNACK INVENTORY
// ==========================================

void loadSnacks(Snack snacks[], int &count) {

    count = 0;

    ifstream file(SNACK_FILE.c_str());

    string line;

    while (getline(file, line) && count < 100) {

        stringstream ss(line);

        string id, name, price, stock;

        getline(ss, id, '|');
        getline(ss, name, '|');
        getline(ss, price, '|');
        getline(ss, stock, '|');

        if (id.empty() || name.empty() ||
            price.empty() || stock.empty()) {
            continue;
        }

        snacks[count].id = atoi(id.c_str());
        snacks[count].name = name;
        snacks[count].price = atof(price.c_str());
        snacks[count].stock = atoi(stock.c_str());

        count++;
    }

    file.close();
}

// ==========================================
// SAVE SNACK INVENTORY
// ==========================================

void saveSnacks(Snack snacks[], int count) {

    ofstream file(SNACK_FILE.c_str());

    for (int i = 0; i < count; i++) {

        file << snacks[i].id << "|"
             << snacks[i].name << "|"
             << snacks[i].price << "|"
             << snacks[i].stock << endl;
    }

    file.close();
}

// ==========================================
// ADD NEW SNACKS
// ==========================================

void addSnack() {

    Snack snacks[100];
    int count;

    loadSnacks(snacks, count);

    if (count >= 100) {
        cout << "\nInventory is full!\n";
        return;
    }

    Snack newSnack;

    int highestID = 0;

    for (int i = 0; i < count; i++) {
        if (snacks[i].id > highestID) {
            highestID = snacks[i].id;
        }
    }

    newSnack.id = highestID + 1;

    cout << "\n========== ADD NEW SNACK ==========\n";

    cout << "Snack Name: ";
    getline(cin, newSnack.name);

    if (newSnack.name.empty() ||
        newSnack.name.find('|') != string::npos) {
        cout << "Invalid snack name.\n";
        return;
    }

    newSnack.price = getDouble("Snack Price: ");
    newSnack.stock = getInteger("Initial Stock: ");

    if (newSnack.stock < 0) {
        cout << "Stock cannot be negative.\n";
        return;
    }

    snacks[count] = newSnack;
    count++;

    saveSnacks(snacks, count);

    cout << "\nSnack successfully added!\n";
}

// ==========================================
// DISPLAY SNACK INVENTORY
// ==========================================

void displayInventory() {

    Snack snacks[100];
    int count;

    loadSnacks(snacks, count);

    cout << "\n================ SNACK INVENTORY ================\n";

    cout << left
         << setw(8) << "ID"
         << setw(25) << "Snack Name"
         << setw(15) << "Price"
         << setw(10) << "Stock" << endl;

    cout << "-------------------------------------------------\n";

    if (count == 0) {
        cout << "No snacks available.\n";
    }

    for (int i = 0; i < count; i++) {

        cout << left
             << setw(8) << snacks[i].id
             << setw(25) << snacks[i].name
             << "PHP " << setw(10) << fixed
             << setprecision(2) << snacks[i].price
             << setw(10) << snacks[i].stock
             << endl;
    }

    cout << "=================================================\n";
}

// ==========================================
// UPDATE SNACK PRICE
// ==========================================

void updateSnackPrice() {

    Snack snacks[100];
    int count;

    loadSnacks(snacks, count);

    displayInventory();

    if (count == 0) return;

    int id = getInteger("\nEnter Snack ID: ");

    for (int i = 0; i < count; i++) {

        if (snacks[i].id == id) {

            cout << "Snack: " << snacks[i].name << endl;
            cout << "Current Price: PHP "
                 << snacks[i].price << endl;

            double newPrice = getDouble("New Price: ");

            snacks[i].price = newPrice;

            saveSnacks(snacks, count);

            cout << "\nSnack price updated successfully!\n";
            return;
        }
    }

    cout << "\nSnack ID not found.\n";
}

// ==========================================
// UPDATE STOCK QUANTITY
// ==========================================

void updateSnackStock() {

    Snack snacks[100];
    int count;

    loadSnacks(snacks, count);

    displayInventory();

    if (count == 0) return;

    int id = getInteger("\nEnter Snack ID: ");

    for (int i = 0; i < count; i++) {

        if (snacks[i].id == id) {

            cout << "\nSnack: " << snacks[i].name << endl;
            cout << "Current Stock: "
                 << snacks[i].stock << endl;

            cout << "\n1. Add Stock\n";
            cout << "2. Reduce Stock\n";

            int choice = getInteger("Choose: ");

            int quantity = getInteger("Enter Quantity: ");

            if (quantity <= 0) {
                cout << "Invalid quantity.\n";
                return;
            }

            if (choice == 1) {

                snacks[i].stock += quantity;

            } else if (choice == 2) {

                if (quantity > snacks[i].stock) {
                    cout << "Insufficient stock!\n";
                    return;
                }

                snacks[i].stock -= quantity;

            } else {
                cout << "Invalid choice.\n";
                return;
            }

            saveSnacks(snacks, count);

            cout << "\nStock updated successfully!\n";
            return;
        }
    }

    cout << "\nSnack ID not found.\n";
}

// ==========================================
// RECORD SALES
// ==========================================

void recordSale(string type, string description,
                int quantity, double amount,
                string username) {

    ofstream file(SALES_FILE.c_str(), ios::app);

    file << type << "|"
         << description << "|"
         << quantity << "|"
         << fixed << setprecision(2) << amount << "|"
         << username << "|"
         << getDateTime() << endl;

    file.close();
}

// ==========================================
// SELL SNACKS
// ==========================================

void sellSnack(string username) {

    Snack snacks[100];
    int count;

    loadSnacks(snacks, count);

    displayInventory();

    if (count == 0) return;

    int id = getInteger("\nEnter Snack ID to Sell: ");

    for (int i = 0; i < count; i++) {

        if (snacks[i].id == id) {

            int quantity = getInteger("Quantity: ");

            if (quantity <= 0 ||
                quantity > snacks[i].stock) {

                cout << "Invalid quantity or insufficient stock.\n";
                return;
            }

            double total = snacks[i].price * quantity;

            snacks[i].stock -= quantity;

            saveSnacks(snacks, count);

            recordSale("Snack",
                       snacks[i].name,
                       quantity,
                       total,
                       username);

            cout << "\n========== SALES RECEIPT ==========\n";
            cout << "Snack: " << snacks[i].name << endl;
            cout << "Quantity: " << quantity << endl;
            cout << "Price: PHP " << snacks[i].price << endl;
            cout << "Total: PHP " << total << endl;
            cout << "===================================\n";

            return;
        }
    }

    cout << "\nSnack ID not found.\n";
}

// ==========================================
// PC RENTAL RATE MANAGEMENT
// ==========================================

double loadPCRate() {

    ifstream file(RATE_FILE.c_str());

    double rate = 20.00;

    if (file >> rate) {
        file.close();
        return rate;
    }

    file.close();

    return rate;
}

void savePCRate(double rate) {

    ofstream file(RATE_FILE.c_str());

    file << fixed << setprecision(2) << rate;

    file.close();
}

void managePCRates() {

    double rate = loadPCRate();

    cout << "\n========== PC RENTAL RATES ==========\n";

    cout << "Current Rate: PHP "
         << fixed << setprecision(2)
         << rate << " per hour\n";

    cout << "\n1. Update PC Rental Rate\n";
    cout << "2. Return\n";

    int choice = getInteger("Choose: ");

    if (choice == 1) {

        double newRate = getDouble("Enter New Hourly Rate: ");

        if (newRate <= 0) {
            cout << "Rate must be greater than zero.\n";
            return;
        }

        savePCRate(newRate);

        cout << "\nPC rental rate updated successfully!\n";
    }
}

// ==========================================
// RECORD PC RENTAL PAYMENT
// ==========================================

void recordPCRental(string username) {

    double rate = loadPCRate();

    cout << "\n========== PC RENTAL PAYMENT ==========\n";

    cout << "Hourly Rate: PHP " << rate << endl;

    int hours = getInteger("Enter Rental Hours: ");

    if (hours <= 0) {
        cout << "Invalid rental hours.\n";
        return;
    }

    double total = rate * hours;

    recordSale("PC Rental",
               "Computer Rental",
               hours,
               total,
               username);

    cout << "\n========== RENTAL RECEIPT ==========\n";
    cout << "Rental Hours: " << hours << endl;
    cout << "Hourly Rate: PHP " << rate << endl;
    cout << "Total Payment: PHP " << total << endl;
    cout << "====================================\n";
}

// ==========================================
// VIEW SALES AND EARNINGS
// ==========================================

void viewSales() {

    ifstream file(SALES_FILE.c_str());

    string line;

    double totalEarnings = 0;
    double snackEarnings = 0;
    double pcEarnings = 0;

    cout << "\n================ SALES REPORT ================\n";

    cout << left
         << setw(15) << "Type"
         << setw(25) << "Description"
         << setw(10) << "Qty/Hrs"
         << setw(15) << "Amount"
         << endl;

    cout << "---------------------------------------------------------------\n";

    bool hasSales = false;

    while (getline(file, line)) {

        stringstream ss(line);

        string type, description, quantity;
        string amount, seller, date;

        getline(ss, type, '|');
        getline(ss, description, '|');
        getline(ss, quantity, '|');
        getline(ss, amount, '|');
        getline(ss, seller, '|');
        getline(ss, date, '|');

        if (type.empty() || amount.empty()) {
            continue;
        }

        double value = atof(amount.c_str());

        totalEarnings += value;

        if (type == "Snack") {
            snackEarnings += value;
        } else if (type == "PC Rental") {
            pcEarnings += value;
        }

        hasSales = true;

        cout << left
             << setw(15) << type
             << setw(25) << description
             << setw(10) << quantity
             << "PHP " << fixed << setprecision(2)
             << value << endl;
    }

    file.close();

    if (!hasSales) {
        cout << "No sales records available.\n";
    }

    cout << "\n=============== EARNINGS SUMMARY ===============\n";

    cout << "Snack Earnings: PHP "
         << snackEarnings << endl;

    cout << "PC Rental Earnings: PHP "
         << pcEarnings << endl;

    cout << "Total Earnings: PHP "
         << totalEarnings << endl;

    cout << "================================================\n";
}

// ==========================================
// SELLER DASHBOARD
// ==========================================

void sellerDashboard(const string& username) {

    int choice;

    do {

        cout << "\n========================================\n";
        cout << "          SELLER DASHBOARD              \n";
        cout << "========================================\n";

        cout << "Welcome, " << username << "!\n";

        cout << "\n1. Add New Snacks\n";
        cout << "2. Display Snack Inventory\n";
        cout << "3. Update Snack Prices\n";
        cout << "4. Update Snack Stock\n";
        cout << "5. Manage PC Rental Rates\n";
        cout << "6. Sell Snacks\n";
        cout << "7. Record PC Rental Payment\n";
        cout << "8. View Sales and Earnings\n";
        cout << "9. Logout\n";

        cout << "\n========================================\n";

        choice = getInteger("Enter your choice: ");

        switch (choice) {

            case 1:
                addSnack();
                break;

            case 2:
                displayInventory();
                break;

            case 3:
                updateSnackPrice();
                break;

            case 4:
                updateSnackStock();
                break;

            case 5:
                managePCRates();
                break;

            case 6:
                sellSnack(username);
                break;

            case 7:
                recordPCRental(username);
                break;

            case 8:
                viewSales();
                break;

            case 9:
                cout << "\nLogging out...\n";
                break;

            default:
                cout << "\nInvalid choice. Try again.\n";
        }

    } while (choice != 9);
}

