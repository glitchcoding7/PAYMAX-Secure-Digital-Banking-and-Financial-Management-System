#ifndef ZENIA_H
#define ZENIA_H

#include "Tasfia.h"

bool is_already_registered(const string& id)
{
    for (const auto& user : users)
    {
        if (user.id == id) return true;
    }
    return false;
}

void register_user()
{
    User new_user;
    ui_title_box("CREATE NEW ACCOUNT");
    ui_prompt("Enter your name: ");
    getline(cin, new_user.name);
    ui_prompt("Enter email / NID / phone number: ");
    getline(cin, new_user.id);
    if (!(is_valid_email(new_user.id) || is_valid_nid_or_phone(new_user.id)))
    {
        ui_message("Invalid email/NID/phone format.", 91);
        return;
    }
    if (is_already_registered(new_user.id))
    {
        ui_message("This ID is already registered.", 91);
        return;
    }
    ui_prompt("Enter password: ");
    getline(cin, new_user.password);
    if (!is_valid_password(new_user.password))
    {
        ui_message("Password must include uppercase, lowercase, digit, and special char.", 91);
        return;
    }
    ui_prompt("What is your favorite food (for password recovery)? ");
    getline(cin, new_user.favorite_food);
    new_user.balance = 0.0;
    users.push_back(new_user);
    save_users_to_file();
    send_notification("Registration successful!");
}

void reset_password(const string& id)
{
    for (auto& u : users)
    {
        if (u.id == id)
        {
            string answer;
            ui_title_box("RESET PASSWORD");
            ui_prompt("What is your favorite food? ");
            getline(cin, answer);
            if (answer == u.favorite_food)
            {
                string new_pass;
                ui_prompt("Enter new password: ");
                getline(cin, new_pass);
                if (!is_valid_password(new_pass))
                {
                    ui_message("Invalid password format.", 91);
                    return;
                }
                u.password = new_pass;
                save_users_to_file();
                ui_message("Password reset successful!", 92);
                return;
            }
            else
            {
                ui_message("Incorrect answer to security question.", 91);
                return;
            }
        }
    }
    ui_message("ID not found.", 91);
}

bool login_user()
{
    string id, password;
    ui_title_box("LOGIN TO YOUR WALLET");
    ui_prompt("Enter email / NID / phone number: ");
    getline(cin, id);
    ui_prompt("Enter password: ");
    getline(cin, password);
    for (size_t i = 0; i < users.size(); ++i)
    {
        if (users[i].id == id && users[i].password == password)
        {
            logged_in_user = static_cast<int>(i);
            send_notification("Login successful!");
            return true;
        }
    }
    ui_message("Incorrect ID or password.", 91);
    ui_border();
    ui_center_line("FORGOT PASSWORD?", 93);
    ui_border();
    ui_option(1, "Reset password");
    ui_left_line(" Any other key: Skip", 97);
    ui_border();
    ui_prompt("Select an option: ");
    int choice = 0;
    cin >> choice;
    string ignore;
    getline(cin, ignore);
    if (choice == 1)
    {
        reset_password(id);
    }
    return false;
}

void balance_inquiry()
{
    if (logged_in_user == -1) return;
    ui_title_box("BALANCE INQUIRY");
    ui_box_text("Current balance: $" + ui_money(users[logged_in_user].balance), 92);
    ui_border();
    send_notification("Balance inquiry successful.");
}

void change_pin()
{
    if (logged_in_user == -1) return;
    string new_password;
    ui_title_box("CHANGE PIN");
    ui_prompt("Enter new password: ");
    getline(cin, new_password);
    if (is_valid_password(new_password))
    {
        users[logged_in_user].password = new_password;
        save_users_to_file();
        send_notification("Password changed successfully!");
    }
    else
    {
        ui_message("Password must contain uppercase, lowercase, digit, and special char.", 91);
    }
}

void view_transaction_history()
{
    if (logged_in_user == -1) return;
    ui_title_box("TRANSACTION HISTORY");
    if (users[logged_in_user].transaction_history.empty())
    {
        ui_box_text("No transactions recorded yet.", 93);
        ui_border();
        return;
    }
    for (const auto& record : users[logged_in_user].transaction_history)
    {
        ui_box_text(record, 97);
    }
    ui_border();
}

#endif // ZENIA_H
