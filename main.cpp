#include <iostream>
#include <string>
#include <limits>
using namespace std;

// ======================================
// ACCOUNT INFORMATION
// ======================================

struct Account {
    string username;
    string role;
};

// ======================================
// FUNCTION DECLARATIONS
// These functions will be provided by
// the other members of the group.
// ======================================

// Member 2 - Registration and Login
void registerUser();
bool loginUser(Account &account);

// Admin dashboard
void adminDashboard(const Account &account);

// Seller dashboard
void sellerDashboard(const Account &account);

// User dashboard
void userDashboard(const Account &account);

// ======================================
// WELCOME SCREEN
// ======================================

void welcomeScreen() {
    cout << "\n========================================\n";
    cout << "       INTERNET CAFE SYSTEM\n";
    cout << "       AND TERMINAL SNACK SYSTEM\n";
    cout << "========================================\n";
    cout << " Welcome to our Internet Cafe!\n";
    cout << "========================================\n";
}

// ======================================
// MAIN MENU
// ======================================

void mainMenu() {
    cout << "\n========== MAIN MENU ==========\n";
    cout << "[1] Register\n";
    cout << "[2] Login\n";
    cout << "[3] Exit\n";
    cout << "===============================\n";
    cout << "Enter your choice: ";
}

// ======================================
// ROLE-BASED DASHBOARD NAVIGATION
// ======================================

void dashboardNavigation(const Account &account) {

    cout << "\nLogin successful!\n";
    cout << "Welcome, " << account.username << "!\n";

    if (account.role == "Admin" || account.role == "ADMIN") {

        cout << "\nAccessing Admin Dashboard...\n";
        adminDashboard(account);

    }
    else if (account.role == "Seller" || account.role == "SELLER") {

        cout << "\nAccessing Seller Dashboard...\n";
        sellerDashboard(account);

    }
    else if (account.role == "User" || account.role == "USER") {

        cout << "\nAccessing User Dashboard...\n";
        userDashboard(account);

    }
    else {

        cout << "\nInvalid account role!\n";
    }

    cout << "\nYou have returned to the Main Menu.\n";
}

// ======================================
// MAIN PROGRAM
// ======================================

int main() {

    int choice;
    bool running = true;

    welcomeScreen();

    while (running) {

        mainMenu();

        if (!(cin >> choice)) {
            cout << "\nInvalid input! Please enter a number.\n";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            continue;
        }

        switch (choice) {

            // REGISTER
            case 1:
                cout << "\n========== REGISTRATION ==========\n";

                registerUser();

                cout << "\nReturning to Main Menu...\n";
                break;

            // LOGIN
            case 2: {
                cout << "\n========== LOGIN ==========\n";

                Account currentAccount;

                if (loginUser(currentAccount)) {

                    dashboardNavigation(currentAccount);

                }
                else {

                    cout << "\nLogin failed!\n";
                    cout << "Please check your username and password.\n";
                }

                break;
            }

            // EXIT
            case 3:
                cout << "\n====================================\n";
                cout << "       Thank you for using our system!\n";
                cout << "       Program Terminated.\n";
                cout << "====================================\n";
                running = false;
                break;

            // INVALID CHOICE
            default:
                cout << "\nInvalid choice!\n";
                cout << "Please select 1, 2, or 3.\n";
                break;
        }
    }

    return 0;
}