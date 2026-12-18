#ifndef ADMIN_H
#define ADMIN_H

#include "Security.h"

void create_admin_account()
{
    for (const auto& u : users)
    {
        if (u.is_admin == 1) return;
    }
    User admin;
    admin.id = "admin@paymax.local";
    admin.name = "Administrator";
    admin.password = "Admin@123";
    admin.balance = 0.0;
    admin.favorite_food = "paymax";
    admin.is_admin = 1;
    users.push_back(admin);
    save_users_to_file();
}

void administrator_menu()
{
    if (logged_in_user == -1) return;
    if (users[logged_in_user].is_admin != 1) return;
    while (true)
    {
        system("cls");
        ui_header("ADMINISTRATOR", "PAYMAX SYSTEM ADMINISTRATION");
        ui_left_line(" Logged in as: Administrator", 96);
        ui_border();
        ui_option(1, "View Verified Merchants");
        ui_option(2, "Register New Merchant Account");
        ui_option(3, "Review System Records and Audit Log");
        ui_option(4, "Manage User Access");
        ui_option(5, "Maintain Data Files");
        ui_option(6, "Logout");
        ui_border();
        ui_prompt("Select an option: ");
        int choice = 0;
        if (!(cin >> choice)) return;
        string ignore;
        getline(cin, ignore);
        system("cls");
        if (choice == 1)
        {
            view_merchants_and_settlement();
            system("pause");
        }
        else if (choice == 2)
        {
            register_merchant();
            system("pause");
        }
        else if (choice == 3)
        {
            ui_title_box("SYSTEM RECORDS AND AUDIT LOG");
            ifstream logFile(AUDIT_LOG_FILE);
            if (!logFile)
            {
                ui_message("No audit log found.", 91);
            }
            else
            {
                vector<string> lines;
                string line = "";
                while (getline(logFile, line))
                {
                    lines.push_back(line);
                }
                if (lines.empty())
                {
                    ui_box_text("Audit log is empty.", 93);
                }
                else
                {
                    size_t start = 0;
                    if (lines.size() > 10) start = lines.size() - 10;
                    for (size_t i = start; i < lines.size(); ++i)
                    {
                        ui_box_text(lines[i], 97);
                    }
                }
                ui_border();
            }
            system("pause");
        }
        else if (choice == 4)
        {
            ui_title_box("MANAGE USER ACCESS");
            for (const auto& u : users)
            {
                string role = "User";
                if (u.is_admin == 1) role = "Administrator";
                ui_box_text(u.id + " | " + u.name + " | " + role + " | Balance: $" + ui_money(u.balance), 97);
            }
            ui_border();
            ui_prompt("Enter user ID to remove (0 to cancel): ");
            string target = "";
            getline(cin, target);
            if (target != "0" && target != "")
            {
                bool found = false;
                for (size_t i = 0; i < users.size(); ++i)
                {
                    if (users[i].id == target)
                    {
                        found = true;
                        if (users[i].is_admin == 1)
                        {
                            ui_message("Administrator account cannot be removed.", 91);
                        }
                        else
                        {
                            string removed = users[i].id;
                            users.erase(users.begin() + i);
                            save_users_to_file();
                            log_security_event("INFO", "USER_REMOVED", users[logged_in_user].id, "Removed user " + removed);
                            send_notification("User removed.");
                        }
                        break;
                    }
                }
                if (!found)
                {
                    ui_message("User ID not found.", 91);
                }
            }
            system("pause");
        }
        else if (choice == 5)
        {
            save_users_to_file();
            save_merchants_to_file();
            log_security_event("INFO", "DATA_MAINTENANCE", users[logged_in_user].id, "Administrator saved the data files.");
            ui_message("Data files saved. users_data.txt is stored encrypted.", 92);
            system("pause");
        }
        else if (choice == 6)
        {
            log_security_event("INFO", "ADMIN_LOGOUT", users[logged_in_user].id, "Administrator logged out.");
            ui_message("Administrator logged out.", 92);
            system("pause");
            return;
        }
        else
        {
            ui_message("Invalid choice.", 91);
            system("pause");
        }
    }
}

#endif // ADMIN_H
