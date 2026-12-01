#include <iostream>
#include <fstream>
#include <limits>
#include <string>
#include <windows.h>
#include <bcrypt.h>
#include <cstdio>
#include <vector>
#include <sstream>
#include <iomanip>

using namespace std;


string toHex(const vector<unsigned char>& data) {

    stringstream result;

    for (size_t i = 0; i < data.size(); i++) {

        unsigned char byte = data[i];

        result << hex << setw(2)
               << setfill('0')
               << (int)byte;
    }

    return result.str();
}


bool generateSalt(vector<unsigned char>& salt) {

    salt.resize(16);

    NTSTATUS status = BCryptGenRandom(
        NULL,
        &salt[0],
        (ULONG)salt.size(),
        BCRYPT_USE_SYSTEM_PREFERRED_RNG
    );

    return status == 0;
}



bool hashPassword(
    const string& password,
    const vector<unsigned char>& salt,
    vector<unsigned char>& hash
) {

    if (password.empty() || salt.size() != 16) {
        return false;
    }

    const ULONG ITERATIONS = 600000;
    const ULONG HASH_SIZE = 32;

    hash.resize(HASH_SIZE);

    BCRYPT_ALG_HANDLE algorithm = NULL;

    NTSTATUS status = BCryptOpenAlgorithmProvider(
        &algorithm,
        BCRYPT_SHA256_ALGORITHM,
        NULL,
        BCRYPT_ALG_HANDLE_HMAC_FLAG
    );

    if (status != 0) {
        return false;
    }

    status = BCryptDeriveKeyPBKDF2(
        algorithm,
        (PUCHAR)password.data(),
        (ULONG)password.size(),
        (PUCHAR)&salt[0],
        (ULONG)salt.size(),
        ITERATIONS,
        &hash[0],
        HASH_SIZE,
        0
    );

    BCryptCloseAlgorithmProvider(algorithm, 0);

    return status == 0;
}


bool isValidUsername(const string& username) {

    if (username.length() < 3 || username.length() > 20) {
        return false;
    }

    for (size_t i = 0; i < username.length(); i++) {

        char c = username[i];

        if (!((c >= 'A' && c <= 'Z') ||
              (c >= 'a' && c <= 'z') ||
              (c >= '0' && c <= '9') ||
              c == '_')) {

            return false;
        }
    }

    return true;
}


bool isStrongPassword(const string& password) {

    bool hasUpper = false;
    bool hasLower = false;
    bool hasNumber = false;

    if (password.length() < 8) {
        return false;
    }

    for (size_t i = 0; i < password.length(); i++) {

        char c = password[i];

        if (c >= 'A' && c <= 'Z') {
            hasUpper = true;
        }
        else if (c >= 'a' && c <= 'z') {
            hasLower = true;
        }
        else if (c >= '0' && c <= '9') {
            hasNumber = true;
        }
    }

    return hasUpper && hasLower && hasNumber;
}


void registerUser() {

    string username;
    string password;

    string storedUsername;
    string storedSalt;
    string storedHash;

    bool usernameExists = false;

    cout << "\n===== REGISTRATION =====" << endl;

    cout << "Enter Username: ";
    cin >> username;

    if (!isValidUsername(username)) {
        cout << "Invalid username!" << endl;
        cout << "Use only letters, numbers, and underscores." << endl;
        return;
    }
    ifstream readFile("users.txt");

    if (!readFile.is_open()) {
        cout << "Error opening users.txt." << endl;
        return;
    }

    while (readFile >> storedUsername
                    >> storedSalt
                    >> storedHash) {

        if (username == storedUsername) {
         usernameExists = true;
            break;
        }
    }

    readFile.close();


    if (usernameExists) {
        cout << "Username already exists." << endl;
        return;
    }

    cout << "Enter Password: ";
    cin >> password;

    if (!isStrongPassword(password)) {
        cout << "Weak password!" << endl;
        cout << "Password must have at least 8 characters, one uppercase letter, one lowercase letter, and one number." << endl;
        return;
    }

    if (password.empty()) {
        cout << "Password cannot be empty." << endl;
        return;
    }

    vector<unsigned char> salt;
    vector<unsigned char> hash;

    if (!generateSalt(salt)) {
        cout << "Error generating salt." << endl;
        return;
    }

    if (!hashPassword(password, salt, hash)) {
        cout << "Error hashing password." << endl;
        return;
    }

    ofstream writeFile("users.txt", ios::app);

    if (!writeFile.is_open()) {
        cout << "Error saving account." << endl;
        return;
    }

    writeFile << username << " "
              << toHex(salt) << " "
              << toHex(hash) << endl;

    writeFile.close();

    cout << "\nRegistration successful!" << endl;
    cout << "Your password has been securely stored." << endl;
}





bool updateAttempts(string username, int attempts, int locked) {

    string storedUsername;
    int storedAttempts;
    int storedLocked;

    bool found = false;

    ifstream readFile("security_logs.txt");

    if (!readFile.is_open()) {
        cout << "Error opening security_logs.txt." << endl;
        return false;
    }

    ofstream tempFile("security_logs_temp.txt");

    if (!tempFile.is_open()) {
        cout << "Error creating temporary file." << endl;
        readFile.close();
        return false;
    }
    while (readFile >> storedUsername >> storedAttempts >> storedLocked) {
        if (storedUsername == username) {
            tempFile << username << " " << attempts << " " << locked << endl;
            found = true;
        }
        else {
            tempFile << storedUsername << " " << storedAttempts << " " << storedLocked << endl;
        }
    }
    readFile.close();
    tempFile.close();
    if (!tempFile) {
        cout << "Error writing security log." << endl;
        return false;
    }
    if (!found) {
        ofstream logsFile("security_logs_temp.txt", ios::app);
        if (!logsFile.is_open()) {
            return false;
        }
        logsFile << username << " " << attempts << " " << locked << endl;
        logsFile.close();
        if (!logsFile) {
            return false;
        }
    }

    remove("security_logs_backup.txt");

    if (rename("security_logs.txt",
               "security_logs_backup.txt") != 0) {
        cout << "Error backing up security logs." << endl;
        return false;
    }
    if (rename("security_logs_temp.txt",
               "security_logs.txt") != 0) {
        cout << "Error updating security logs." << endl;
        rename("security_logs_backup.txt",
               "security_logs.txt");
        return false;
    }
    remove("security_logs_backup.txt");
    return true;
}



void loginUser() {

    string username;
    string password;

    string storedUsername;
    string storedSalt;
    string storedHash;

    int attempts = 0;
    int locked = 0;

    const int MAX_ATTEMPTS = 3;

    cout << "\n===== LOGIN =====" << endl;
    cout << "Enter Username: ";
    cin >> username;

    // Read security logs
    ifstream logFile("security_logs.txt");
    if (!logFile.is_open()) {
        cout << "Error opening security_logs.txt." << endl;
        return;
    }

    string logUsername;
    int logAttempts, logLocked;

    if (logFile.is_open()) {

        while (logFile >> logUsername
                       >> logAttempts
                       >> logLocked) {

            if (logUsername == username) {

                if (logAttempts < 0 || logAttempts > MAX_ATTEMPTS ||
                    (logLocked != 0 && logLocked != 1)) {

                    cout << "Invalid security log data." << endl;
                    logFile.close();
                     return;
                }

                attempts = logAttempts;
                locked = logLocked;
                break;
            }
        }

        logFile.close();
    }

    // Check if username exists
    bool usernameExists = false;

    ifstream readFile("users.txt");

    if (!readFile.is_open()) {
        cout << "Error opening users.txt." << endl;
        return;
    }

    while (readFile >> storedUsername
                    >> storedSalt
                    >> storedHash) {

        if (username == storedUsername) {
            usernameExists = true;
            break;
        }
    }

    readFile.close();

    if (!usernameExists) {
        cout << "\nUsername not found!" << endl;
        return;
    }

    if (locked == 1) {
        cout << "\nACCOUNT LOCKED!" << endl;
        return;
    }

    // Login attempts
    while (attempts < MAX_ATTEMPTS) {

        cout << "Enter Password: ";
        cin >> password;

       
    // Validate stored password hash
    if (storedHash.length() != 64) {
        cout << "Invalid account security data." << endl;
        return;
    }

    for (size_t i = 0; i < storedHash.length(); i++) {
        char c = storedHash[i];

        if (!((c >= '0' && c <= '9') ||
             (c >= 'a' && c <= 'f') ||
            (c >= 'A' && c <= 'F'))) {

         cout << "Invalid account security data." << endl;
            return;
        }
    }
    if (storedSalt.length() != 32) {
        cout << "Invalid account security data." << endl;
        return;
    }
    
    vector<unsigned char> salt;

    for (size_t i = 0; i < storedSalt.length(); i += 2) {

        unsigned int byte;

        stringstream ss;
        ss << hex << storedSalt.substr(i, 2);

        if (!(ss >> byte) || !ss.eof() || byte > 255) {
            cout << "Invalid account security data." << endl;
            return;
        }

     salt.push_back((unsigned char)byte);
    }


        // Generate entered password hash
        vector<unsigned char> hash;

        if (!hashPassword(password, salt, hash)) {
            cout << "Error hashing password." << endl;
            return;
        }

        string enteredHash = toHex(hash);
        
    if (enteredHash == storedHash) {

        if (!updateAttempts(username, 0, 0)) {
            cout << "Error updating security records." << endl;
            return;
        }

        cout << "\nLogin successful!" << endl;
        cout << "Welcome back, " << username << "!" << endl;

        return;
    }

        else {

            attempts++;

            if (attempts >= MAX_ATTEMPTS) {

                locked = 1;

                if (!updateAttempts(username, attempts, locked)) {
                    cout << "Error saving account lock status." << endl;
                     return;
                }

                cout << "\nACCOUNT LOCKED!" << endl;
                cout << "Maximum login attempts reached." << endl;

                return;
            }

            if (!updateAttempts(username, attempts, 0)) {
                cout << "Error updating security records." << endl;
                return;
            }

            cout << "\nIncorrect password!" << endl;

            cout << "Attempts remaining: "
                 << MAX_ATTEMPTS - attempts << endl;
        }
    }
}
