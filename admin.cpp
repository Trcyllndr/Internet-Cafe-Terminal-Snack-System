
#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <limits>
#include <iomanip>
#include <cstdlib>

#include "admin.h"

using namespace std;

// ============================================================
// MEMBER 3 - ADMIN DASHBOARD
// INTERNET CAFE & TERMINAL SNACK SYSTEM
// ============================================================

// PC structure
struct PC
{
    int pcID;
    string pcName;
    string status;
};

// Store registered PCs
vector<PC> pcList;

// File used to save PC information
const string STATIONS_FILE = "stations.txt";

// ============================================================
// FUNCTION DECLARATIONS
// ============================================================

int getAdminChoice(int minChoice, int maxChoice);
int getPCIndex(int pcID);

void loadPCs();
void savePCs();

void displayAdminDashboard(const string& username);
void displayAdminMenu();

void addPC();
void viewPCs();
void updatePCStatus();

void viewSecurityLogs();
void unlockAccounts();
void modifyUserRoles();
void managePCConfigurations();
void calculateCafeRevenue();
void testAdminFunctions();


// ============================================================
// LOAD PCs FROM FILE
// ============================================================


void loadPCs()
{
    pcList.clear();

   std::ifstream file("stations.txt");

    if (!file.is_open())
    {
        // Create the file if it does not exist
  		 std::ofstream createFile("stations.txt");

        if (!createFile.is_open())
        {
            cout << "Error: Cannot create stations.txt\n";
            return;
        }

        createFile.close();
        return;
    }

    string line;

    while (getline(file, line))
    {
        if (line.empty())
            continue;

        PC pc;

        size_t firstComma = line.find(',');
        size_t secondComma = line.find(',', firstComma + 1);

        if (firstComma == string::npos ||
            secondComma == string::npos)
        {
            continue;
        }

        // Convert PC ID without using stoi
        try
        {
            pc.pcID = atoi(line.substr(0, firstComma).c_str());
        }
        catch (...)
        {
            continue;
        }

        pc.pcName = line.substr(
            firstComma + 1,
            secondComma - firstComma - 1
        );

        pc.status = line.substr(secondComma + 1);

        // Accept only supported statuses
        if (pc.status != "Available" &&
            pc.status != "Occupied" &&
            pc.status != "Under Maintenance")
        {
            continue;
        }

        // Avoid duplicate PC IDs
        if (getPCIndex(pc.pcID) == -1)
        {
            pcList.push_back(pc);
        }
    }

    file.close();
}



// ============================================================
// SAVE PCs TO FILE
// ============================================================


void savePCs()
{
    ofstream file("stations.txt");

    if (!file.is_open())
    {
        cout << "Error: Unable to save PC records.\n";
        return;
    }

    for (int i = 0; i < pcList.size(); i++)
    {
        file << pcList[i].pcID << ","
             << pcList[i].pcName << ","
             << pcList[i].status << "\n";
    }

    file.close();

    cout << "PC records saved successfully.\n";
}




// ============================================================
// ADMIN DASHBOARD
// ============================================================

void adminDashboard(const string& username)
{
    int choice;

    // Load saved PCs when admin logs in
    loadPCs();

    do
    {
        displayAdminDashboard(username);
        displayAdminMenu();

        choice = getAdminChoice(1, 10);

        switch (choice)
        {
            case 1:
                addPC();
                break;

            case 2:
                viewPCs();
                break;

            case 3:
                updatePCStatus();
                break;

            case 4:
                viewSecurityLogs();
                break;

            case 5:
                unlockAccounts();
                break;

            case 6:
                modifyUserRoles();
                break;

            case 7:
                managePCConfigurations();
                break;

            case 8:
                calculateCafeRevenue();
                break;

            case 9:
                testAdminFunctions();
                break;

            case 10:
                cout << "\nLogging out from Admin Dashboard...\n";
                cout << "Returning to main menu.\n";
                break;
        }

        if (choice != 10)
        {
            cout << "\nPress Enter to continue...";
            cin.get();
        }

    } while (choice != 10);
}


// ============================================================
// DISPLAY ADMIN DASHBOARD
// ============================================================

void displayAdminDashboard(const string& username)
{
    cout << "\n";
    cout << "============================================\n";
    cout << "       INTERNET CAFE ADMIN DASHBOARD\n";
    cout << "============================================\n";
    cout << "Admin: " << username << "\n";
    cout << "Total PCs: " << pcList.size() << "\n";
    cout << "============================================\n";
}


// ============================================================
// ADMIN MENU
// ============================================================

void displayAdminMenu()
{
    cout << "\n--------------- ADMIN MENU -----------------\n";
    cout << "[1] Add New PC\n";
    cout << "[2] View All PCs\n";
    cout << "[3] Update PC Status\n";
    cout << "[4] View Security Logs\n";
    cout << "[5] Unlock Accounts\n";
    cout << "[6] Modify User Roles\n";
    cout << "[7] Manage PC Configurations\n";
    cout << "[8] Calculate Total Cafe Revenue\n";
    cout << "[9] Test Admin Functions\n";
    cout << "[10] Logout\n";
    cout << "-------------------------------------------\n";
}


// ============================================================
// INPUT VALIDATION
// ============================================================

int getAdminChoice(int minChoice, int maxChoice)
{
    int choice;

    while (true)
    {
        cout << "\nEnter your choice: ";

        if (cin >> choice &&
            choice >= minChoice &&
            choice <= maxChoice)
        {
            cin.ignore(
                numeric_limits<streamsize>::max(),
                '\n'
            );

            return choice;
        }

        cout << "Invalid input. Enter a number from "
             << minChoice << " to " << maxChoice << ".\n";

        cin.clear();

        cin.ignore(
            numeric_limits<streamsize>::max(),
            '\n'
        );
    }
}


// ============================================================
// FIND PC BY ID
// ============================================================

int getPCIndex(int pcID)
{
    for (int i = 0; i < static_cast<int>(pcList.size()); i++)
    {
        if (pcList[i].pcID == pcID)
        {
            return i;
        }
    }

    return -1;
}


// ============================================================
// ADD NEW PC
// ============================================================

void addPC()
{
    PC newPC;

    cout << "\n============== ADD NEW PC ==============\n";

    cout << "Enter PC ID: ";

    if (!(cin >> newPC.pcID) || newPC.pcID <= 0)
    {
        cout << "Invalid PC ID.\n";

        cin.clear();

        cin.ignore(
            numeric_limits<streamsize>::max(),
            '\n'
        );

        return;
    }

    cin.ignore(
        numeric_limits<streamsize>::max(),
        '\n'
    );

    // Check for duplicate PC ID
    if (getPCIndex(newPC.pcID) != -1)
    {
        cout << "Error: PC ID already exists.\n";
        return;
    }

    cout << "Enter PC Name: ";
    getline(cin, newPC.pcName);

    if (newPC.pcName.empty() ||
        newPC.pcName.find(',') != string::npos)
    {
        cout << "Invalid PC name. Do not use commas.\n";
        return;
    }

    // Newly registered PCs are available by default
    newPC.status = "Available";

    pcList.push_back(newPC);

    savePCs();

    cout << "\nPC successfully added!\n";
    cout << "PC ID: " << newPC.pcID << "\n";
    cout << "PC Name: " << newPC.pcName << "\n";
    cout << "Status: " << newPC.status << "\n";
}


// ============================================================
// VIEW ALL PCs
// ============================================================

void viewPCs()
{
    cout << "\n============== PC LIST ==============\n";

    if (pcList.empty())
    {
        cout << "No PCs have been registered yet.\n";
        return;
    }

    cout << left
         << setw(10) << "PC ID"
         << setw(20) << "PC Name"
         << setw(25) << "Status"
         << "\n";

    cout << "-------------------------------------------------------\n";

   for (int i = 0; i < static_cast<int>(pcList.size()); i++)
{
    cout << left
         << setw(10) << pcList[i].pcID
         << setw(20) << pcList[i].pcName
         << setw(25) << pcList[i].status
         << "\n";
}

    cout << "-------------------------------------------------------\n";
}


// ============================================================
// UPDATE PC STATUS
// ============================================================

void updatePCStatus()
{
    int pcID;

    cout << "\n========== UPDATE PC STATUS ==========\n";

    if (pcList.empty())
    {
        cout << "No PCs available to update.\n";
        return;
    }

    viewPCs();

    cout << "\nEnter PC ID to update: ";

    if (!(cin >> pcID))
    {
        cout << "Invalid PC ID.\n";

        cin.clear();

        cin.ignore(
            numeric_limits<streamsize>::max(),
            '\n'
        );

        return;
    }

    cin.ignore(
        numeric_limits<streamsize>::max(),
        '\n'
    );

    int index = getPCIndex(pcID);

    if (index == -1)
    {
        cout << "PC ID not found.\n";
        return;
    }

    cout << "\nSelect New Status:\n";
    cout << "[1] Available\n";
    cout << "[2] Occupied\n";
    cout << "[3] Under Maintenance\n";

    int statusChoice = getAdminChoice(1, 3);

    switch (statusChoice)
    {
        case 1:
            pcList[index].status = "Available";
            break;

        case 2:
            pcList[index].status = "Occupied";
            break;

        case 3:
            pcList[index].status = "Under Maintenance";
            break;
    }

    savePCs();

    cout << "\nPC status successfully updated!\n";
    cout << "PC Name: " << pcList[index].pcName << "\n";
    cout << "New Status: " << pcList[index].status << "\n";
}


// ============================================================
// VIEW SECURITY LOGS
// ============================================================

void viewSecurityLogs()
{
    ifstream file("security_logs.txt");

    cout << "\n========== SECURITY LOGS ==========\n";

    if (!file.is_open())
    {
        cout << "Unable to open security_logs.txt.\n";
        return;
    }

    string line;
    bool hasLogs = false;

    while (getline(file, line))
    {
        cout << line << "\n";
        hasLogs = true;
    }

    if (!hasLogs)
    {
        cout << "No security logs available.\n";
    }

    file.close();
}


// ============================================================
// UNLOCK ACCOUNTS
// ============================================================

void unlockAccounts()
{
    cout << "\n========== UNLOCK ACCOUNTS ==========\n";
    cout << "Account unlocking is not yet connected.\n";
    cout << "This function needs to be integrated with security.cpp.\n";
}


// ============================================================
// MODIFY USER ROLES
// ============================================================

void modifyUserRoles()
{
    cout << "\n========== MODIFY USER ROLES ==========\n";
    cout << "Role modification is not yet connected.\n";
    cout << "This function needs to be integrated with security.cpp.\n";
}


// ============================================================
// MANAGE PC CONFIGURATIONS
// ============================================================

void managePCConfigurations()
{
    cout << "\n========== PC CONFIGURATIONS ==========\n";
    cout << "PC configuration management is not yet connected.\n";
}


// ============================================================
// CALCULATE TOTAL CAFE REVENUE
// ============================================================

void calculateCafeRevenue()
{
    cout << "\n========== CAFE REVENUE ==========\n";
    cout << "Revenue calculation is not yet connected.\n";
    cout << "This function needs to be integrated with seller.cpp.\n";
}


// ============================================================
// TEST ADMIN FUNCTIONS
// ============================================================

void testAdminFunctions()
{
    cout << "\n========== ADMIN FUNCTION TEST ==========\n";

    cout << "PC Management: Available\n";
    cout << "PC File Storage: Available\n";
    cout << "Security Logs: Available\n";
    cout << "Account Unlocking: Pending Integration\n";
    cout << "User Role Management: Pending Integration\n";
    cout << "Revenue Calculation: Pending Integration\n";
}

