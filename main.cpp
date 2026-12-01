
#include <iostream>
#include <fstream>
<<<<<<< HEAD
#include <vector>
#include <string>
#include <limits>
#include <iomanip>
#include <cstdlib>

=======
#include <limits>
#include <string>
#include <cstdio>
>>>>>>> 38c309d42f8a7fb4a248f2a09877a4e4af2d845a
#include "security.h"   // MEMBER 2: Account registration, login, and security
#include "admin.h"      // MEMBER 3: Admin dashboard and management functions
#include "seller.h"     // MEMBER 4: Seller dashboard and sales functions
#include "customer.h"   // MEMBER 5: Customer dashboard and computer rental functions

using namespace std;


// ============================================================
// MEMBER 1 - PROJECT LEADER / SYSTEM INTEGRATION
// RESPONSIBILITY: Main program, navigation, and integration.
//
// Tasks:
// 1. Create the welcome screen.
// 2. Create the main menu.
// 3. Connect registration and login functions.
// 4. Identify the account role after successful login.
// 5. Redirect users to their respective dashboards.
// 6. Ensure users can return to the main menu after logout.
// 7. Test the entire program and fix integration errors.
// ============================================================


// Function declarations
void displayWelcomeScreen();
void displayMainMenu();
void handleRegistration();
void handleLogin();
void navigateToDashboard(const string& username, const string& role);
int getMenuChoice(int minChoice, int maxChoice);


// ============================================================
// MAIN FUNCTION
// MEMBER 1: Responsible for the overall program execution.
// ============================================================

int main()
{
    int choice;

    do
    {
        displayWelcomeScreen();
        displayMainMenu();

        choice = getMenuChoice(1, 3);

        switch (choice)
        {
            case 1:
                handleRegistration();
                break;

            case 2:
                handleLogin();
                break;

            case 3:
                cout << "\nThank you for using CyberCafe Management System!\n";
                cout << "Exiting program...\n";
                break;
        }

        if (choice != 3)
        {
            cout << "\nPress Enter to continue...";
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cin.get();
        }

    } while (choice != 3);

    return 0;
}


// ============================================================
// WELCOME SCREEN
// MEMBER 1
//
// Task:
// Design and display the system title and welcome message.
// ============================================================

void displayWelcomeScreen()
{
    cout << "\n";
    cout << "============================================\n";
    cout << "       CYBERCAFE MANAGEMENT SYSTEM\n";
    cout << "============================================\n";
    cout << "       Computer Rental and Snack System\n";
    cout << "============================================\n";
}


// ============================================================
// MAIN MENU
// MEMBER 1
//
// Task:
// Display the available options:
// 1. Register Account
// 2. Login
// 3. Exit
// ============================================================

void displayMainMenu()
{
    cout << "\n--------------- MAIN MENU -----------------\n";
    cout << "[1] Register Account\n";
    cout << "[2] Login\n";
    cout << "[3] Exit\n";
    cout << "--------------------------------------------\n";
}


// ============================================================
// REGISTRATION HANDLER
// MEMBER 1: Calls Member 2's registration function.
//
// MEMBER 2 - SECURITY AND ACCOUNT MANAGEMENT
// Must implement registerAccount() in security.cpp.
//
// Member 2's responsibilities:
// 1. Ask for a username and password.
// 2. Validate registration information.
// 3. Hash the password before saving it.
// 4. Prevent duplicate usernames.
// 5. Assign the appropriate default role.
// 6. Save the account in users.txt.
// ============================================================

void handleRegistration()
{
    cout << "\n============= ACCOUNT REGISTRATION =============\n";

    registerAccount();
}


// ============================================================
// LOGIN HANDLER
// MEMBER 1: Calls Member 2's login function.
//
// MEMBER 2 must implement loginAccount() in security.cpp.
//
// Member 2's responsibilities:
// 1. Ask for username and password.
// 2. Check the credentials against users.txt.
// 3. Verify the password hash.
// 4. Check account status.
// 5. Handle failed login attempts.
// 6. Record security events in security_logs.txt.
// 7. Return the username and account role if successful.
// ============================================================

void handleLogin()
{
    string username;
    string role;

    cout << "\n================ ACCOUNT LOGIN =================\n";

    if (loginAccount(username, role))
    {
        cout << "\nLogin successful!\n";
        cout << "Welcome, " << username << "!\n";
        cout << "Account Role: " << role << "\n";

        navigateToDashboard(username, role);
    }
    else
    {
        cout << "\nLogin failed. Invalid username or password.\n";
    }
}


// ============================================================
// DASHBOARD NAVIGATION
// MEMBER 1: Responsible for connecting all dashboards.
//
// MEMBER 3 - ADMIN
// Must implement adminDashboard() in admin.cpp.
//
// MEMBER 4 - SELLER
// Must implement sellerDashboard() in seller.cpp.
//
// MEMBER 5 - CUSTOMER
// Must implement customerDashboard() in customer.cpp.
//
// Each member must ensure their dashboard has a logout option.
// When logout is selected, their dashboard function should end
// and return control to this main program.
// ============================================================

void navigateToDashboard(const string& username, const string& role)
{
    if (role == "Admin")
    {
        adminDashboard(username);
    }
    else if (role == "Seller")
    {
        sellerDashboard(username);
    }
    else if (role == "Customer")
    {
        customerDashboard(username);
    }
    else
    {
        cout << "\nError: Unknown account role.\n";
    }
}


// ============================================================
// INPUT VALIDATION
// MEMBER 1
//
// Task:
// Validate menu input to prevent invalid choices.
// Accept only numbers within the specified range.
// Handle letters and other invalid inputs safely.
// ============================================================

int getMenuChoice(int minChoice, int maxChoice)
{
    int choice;

    while (true)
    {
        cout << "\nEnter your choice: ";

        if (cin >> choice && choice >= minChoice && choice <= maxChoice)
        {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return choice;
        }

        cout << "Invalid input. Please enter a number from "
             << minChoice << " to " << maxChoice << ".\n";

        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}
<<<<<<< HEAD


=======
>>>>>>> 38c309d42f8a7fb4a248f2a09877a4e4af2d845a
