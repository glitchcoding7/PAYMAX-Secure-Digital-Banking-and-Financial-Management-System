#ifndef TASFIA_H
#define TASFIA_H

#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <cctype>

using namespace std;

#include "Ui.h"

const string USER_DATA_FILE = "users_data.txt";

struct User
{
    string id;
    string name;
    string password;
    double balance = 0.0;
    string favorite_food;
    vector<string> transaction_history;
    int is_admin = 0;
};

vector<User> users;
int logged_in_user = -1;

void send_notification(const string& message)
{
    ui_message(message, 92);
}

bool has_uppercase(const string& str)
{
    for (char ch : str)
    {
        if (isupper(ch)) return true;
    }
    return false;
}

bool has_lowercase(const string& str)
{
    for (char ch : str)
    {
        if (islower(ch)) return true;
    }
    return false;
}

bool has_digit(const string& str)
{
    for (char ch : str)
    {
        if (isdigit(ch)) return true;
    }
    return false;
}

bool has_special_char(const string& str)
{
    for (char ch : str)
    {
        if (ispunct(ch)) return true;
    }
    return false;
}

bool is_valid_email(const string& email)
{
    bool at_found = false;
    bool dot_found = false;
    for (char ch : email)
    {
        if (ch == '@') at_found = true;
        if (ch == '.' && at_found) dot_found = true;
    }
    return at_found && dot_found;
}

bool is_valid_nid_or_phone(const string& num)
{
    if (num.length() == 10 || num.length() == 11)
    {
        for (char ch : num)
        {
            if (!isdigit(ch)) return false;
        }
        return true;
    }
    return false;
}

bool is_valid_password(const string& password)
{
    return has_uppercase(password) &&
           has_lowercase(password) &&
           has_digit(password) &&
           has_special_char(password);
}

void save_users_to_file()
{
    ofstream outFile(USER_DATA_FILE);
    if (!outFile) return;
    outFile << "PAYMAX_ENC" << "\n";
    outFile << encode_line(to_string(users.size())) << "\n";
    for (const auto& u : users)
    {
        outFile << encode_line(u.id) << "\n";
        outFile << encode_line(u.name) << "\n";
        outFile << encode_line(u.password) << "\n";
        outFile << encode_line(to_string(u.balance)) << "\n";
        outFile << encode_line(u.favorite_food) << "\n";
        outFile << encode_line(to_string(u.transaction_history.size())) << "\n";
        for (const auto& tx : u.transaction_history)
        {
            outFile << encode_line(tx) << "\n";
        }
        outFile << encode_line(to_string(u.is_admin)) << "\n";
    }
    outFile.close();
}

void load_plain_users_from_file()
{
    ifstream inFile(USER_DATA_FILE);
    if (!inFile) return;
    users.clear();
    size_t count = 0;
    if (!(inFile >> count)) return;
    string ignore;
    getline(inFile, ignore);
    for (size_t i = 0; i < count; ++i)
    {
        User u;
        getline(inFile, u.id);
        getline(inFile, u.name);
        getline(inFile, u.password);
        inFile >> u.balance;
        getline(inFile, ignore);
        getline(inFile, u.favorite_food);
        size_t tx_count = 0;
        inFile >> tx_count;
        getline(inFile, ignore);
        for (size_t j = 0; j < tx_count; ++j)
        {
            string tx;
            getline(inFile, tx);
            u.transaction_history.push_back(tx);
        }
        users.push_back(u);
    }
    inFile.close();
}

void load_users_from_file()
{
    ifstream inFile(USER_DATA_FILE);
    if (!inFile) return;
    string first = "";
    getline(inFile, first);
    if (first != "PAYMAX_ENC")
    {
        inFile.close();
        load_plain_users_from_file();
        save_users_to_file();
        return;
    }
    users.clear();
    string count_line = "";
    getline(inFile, count_line);
    size_t count = 0;
    stringstream count_stream(decode_line(count_line));
    count_stream >> count;
    for (size_t i = 0; i < count; ++i)
    {
        User u;
        string line = "";
        getline(inFile, line);
        u.id = decode_line(line);
        getline(inFile, line);
        u.name = decode_line(line);
        getline(inFile, line);
        u.password = decode_line(line);
        getline(inFile, line);
        stringstream balance_stream(decode_line(line));
        balance_stream >> u.balance;
        getline(inFile, line);
        u.favorite_food = decode_line(line);
        getline(inFile, line);
        size_t tx_count = 0;
        stringstream tx_stream(decode_line(line));
        tx_stream >> tx_count;
        for (size_t j = 0; j < tx_count; ++j)
        {
            getline(inFile, line);
            u.transaction_history.push_back(decode_line(line));
        }
        getline(inFile, line);
        stringstream admin_stream(decode_line(line));
        admin_stream >> u.is_admin;
        users.push_back(u);
    }
    inFile.close();
}

#endif // TASFIA_H
