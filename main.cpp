#include <cstdlib> // Required for system("cls") and system("pause")
#include "Security.h" // Includes Zenia.h -> Tasfia.h + Layered Security, Payment & Merchant modules
#include "Admin.h" // Administrator account and admin menu

struct PendingTransfer { string sender_id, recipient_id; double amount; long long send_time; };
vector<PendingTransfer> pending_transfers;
const string PENDING_DATA_FILE = "pending_data.txt";
const long long PENDING_HOLD_SECONDS = 72 * 3600;
void save_pending_to_file() {
    ofstream outFile(PENDING_DATA_FILE);
    if (!outFile) return;
    outFile << pending_transfers.size() << "\n";
    for (const auto& p : pending_transfers)
        outFile << p.sender_id << " " << p.recipient_id << " " << p.amount << " " << p.send_time << "\n";
}
void load_pending_from_file() {
    ifstream inFile(PENDING_DATA_FILE);
    size_t count = 0;
    if (!inFile || !(inFile >> count)) return;
    for (size_t i = 0; i < count; i++) {
        PendingTransfer p;
        inFile >> p.sender_id >> p.recipient_id >> p.amount >> p.send_time;
        pending_transfers.push_back(p);
    }
}
void process_pending_transfers() {
    bool changed = false;
    size_t i = 0;
    while (i < pending_transfers.size()) {
        PendingTransfer p = pending_transfers[i];
        int recipient_index = -1, sender_index = -1;
        for (int j = 0; j < (int)users.size(); j++) {
            if (users[j].id == p.recipient_id) recipient_index = j;
            if (users[j].id == p.sender_id) sender_index = j;
        }
        if (recipient_index != -1) {
            users[recipient_index].balance += p.amount;
            users[recipient_index].transaction_history.push_back("Received: +" + to_string(p.amount) + " from " + p.sender_id);
            log_security_event("INFO", "PENDING_CREDITED", p.sender_id, "Pending $" + to_string(p.amount) + " credited to " + p.recipient_id + " after registration.");
        } else if (time(nullptr) - p.send_time > PENDING_HOLD_SECONDS) {
            if (sender_index != -1) {
                users[sender_index].balance += p.amount;
                users[sender_index].transaction_history.push_back("Refund: +" + to_string(p.amount) + " (recipient did not register)");
            }
            log_security_event("INFO", "PENDING_REFUNDED", p.sender_id, "Pending $" + to_string(p.amount) + " refunded; recipient " + p.recipient_id + " did not register in 72 hours.");
        } else { i++; continue; }
        pending_transfers.erase(pending_transfers.begin() + i);
        changed = true;
    }
    if (changed) { save_users_to_file(); save_pending_to_file(); }
}

void cash_in()
{
    if (logged_in_user == -1) return;
    double amount;
    ui_title_box("CASH IN");
    ui_prompt("Enter amount to deposit: ");
    cin >> amount;
    string ignore;
    getline(cin, ignore);
    if (amount <= 0)
    {
        ui_message("Invalid amount.", 91);
        return;
    }
    users[logged_in_user].balance += amount;
    users[logged_in_user].transaction_history.push_back("Cash In: +" + to_string(amount));
    save_users_to_file();
    log_security_event("INFO", "CASH_IN", users[logged_in_user].id, "Deposited $" + to_string(amount));
    send_notification("Cash in successful!");
}

void cash_out()
{
    if (logged_in_user == -1) return;
    string recipient_id;
    double amount;
    ui_title_box("CASH OUT");
    ui_prompt("Enter recipient email/NID/phone: ");
    getline(cin, recipient_id);
    if (!is_valid_email(recipient_id) && !is_valid_nid_or_phone(recipient_id))
    {
        ui_message("Invalid recipient ID.", 91);
        return;
    }
    ui_prompt("Enter amount: ");
    cin >> amount;
    string ignore;
    getline(cin, ignore);
    if (amount <= 0 || amount > users[logged_in_user].balance)
    {
        ui_message("Invalid amount or insufficient balance.", 91);
        return;
    }
    if (!authorize_high_risk_action("CASH_OUT", amount)) return;
    users[logged_in_user].balance -= amount;
    session_spent_amount += amount;
    users[logged_in_user].transaction_history.push_back("Cash Out: -" + to_string(amount) + " to " + recipient_id);
    save_users_to_file();
    log_security_event("INFO", "CASH_OUT", users[logged_in_user].id, "Cashed out $" + to_string(amount) + " to " + recipient_id);
    send_notification("Cash out successful!");
}

void send_money()
{
    if (logged_in_user == -1) return;
    string recipient_id;
    double amount;
    ui_title_box("SEND MONEY");
    ui_prompt("Enter recipient email/NID/phone: ");
    getline(cin, recipient_id);
    if (!is_valid_email(recipient_id) && !is_valid_nid_or_phone(recipient_id)) { ui_message("Invalid recipient ID.", 91); return; }
    if (users[logged_in_user].id == recipient_id) { ui_message("Cannot send money to your own account.", 91); return; }
    int recipient_index = -1;
    for (int i = 0; i < (int)users.size(); i++)
        if (users[i].id == recipient_id) recipient_index = i;
    if (recipient_index == -1)
        ui_message("Recipient is not registered. Money will be held for 72 hours and refunded if they do not register.", 93);
    ui_prompt("Enter amount to send: ");
    cin >> amount;
    string ignore;
    getline(cin, ignore);
    if (amount <= 0 || amount > users[logged_in_user].balance) { ui_message("Invalid amount or insufficient balance.", 91); return; }
    if (!authorize_high_risk_action("SEND_MONEY", amount)) return;
    users[logged_in_user].balance -= amount;
    session_spent_amount += amount;
    if (recipient_index != -1) {
        users[logged_in_user].transaction_history.push_back("Sent: -" + to_string(amount) + " to " + recipient_id);
        users[recipient_index].balance += amount;
        users[recipient_index].transaction_history.push_back("Received: +" + to_string(amount) + " from " + users[logged_in_user].id);
        save_users_to_file();
        log_security_event("INFO", "SEND_MONEY", users[logged_in_user].id, "Sent $" + to_string(amount) + " to " + recipient_id);
        send_notification("Money sent successfully to " + users[recipient_index].name + "!");
    } else {
        pending_transfers.push_back({users[logged_in_user].id, recipient_id, amount, time(nullptr)});
        users[logged_in_user].transaction_history.push_back("Pending: -" + to_string(amount) + " to " + recipient_id + " (unregistered)");
        save_users_to_file();
        save_pending_to_file();
        log_security_event("INFO", "PENDING_SEND", users[logged_in_user].id, "Held $" + to_string(amount) + " for unregistered recipient " + recipient_id);
        send_notification("Money held for 72 hours. It will reach the recipient if they register, otherwise it will be refunded to you.");
    }
}

int main()
{
    ui_enable_color();
    load_users_from_file();
    load_merchants_from_file();
    create_admin_account();
    load_pending_from_file();
    process_pending_transfers();
    int choice = 0;

    while (true)
    {
        system("cls"); // Clears the screen before rendering each single menu

        if (logged_in_user == -1)
        {
            ui_header("PAYMAX", "DIGITAL WALLET & PAYMENT SYSTEM");
            ui_left_line(" WELCOME - YOUR MONEY, YOUR CONTROL", 93);
            ui_border();
            ui_option(1, "Create New Account");
            ui_option(2, "Login to Your Wallet");
            ui_option(3, "Administrator Login");
            ui_option(4, "Exit PAYMAX");
            ui_border();
            ui_prompt("Select an option: ");
            if (!(cin >> choice)) break;
            string ignore;
            getline(cin, ignore);

            system("cls"); // Clears menu so the selected action runs on a clean screen

            switch (choice)
            {
            case 1:
                register_user();
                process_pending_transfers();
                system("pause");
                break;
            case 2:
                secure_login_wrapper();
                system("pause");
                break;
            case 3:
                secure_login_wrapper();
                if (logged_in_user != -1 && users[logged_in_user].is_admin != 1)
                {
                    ui_message("This account is not an administrator.", 91);
                    logged_in_user = -1;
                }
                system("pause");
                break;
            case 4:
                save_users_to_file();
                save_merchants_to_file();
                return 0;
            default:
                ui_message("Invalid choice.", 91);
                system("pause");
            }
        }
        else
        {
            if (!verify_active_session())
            {
                system("pause");
                continue;
            }

            if (users[logged_in_user].is_admin == 1)
            {
                administrator_menu();
                logged_in_user = -1;
                system("pause");
                continue;
            }

            ui_header("PAYMAX DASHBOARD", "DIGITAL WALLET & PAYMENT SYSTEM");
            ui_left_line(" Logged in as: " + users[logged_in_user].name, 96);
            ui_left_line(" Balance: $" + ui_money(users[logged_in_user].balance), 92);
            ui_border();
            ui_option(1, "Send Money");
            ui_option(2, "Cash In");
            ui_option(3, "Cash Out");
            ui_option(4, "Balance Inquiry");
            ui_option(5, "Change PIN");
            ui_option(6, "View Transaction History");
            ui_option(7, "Make Payment");
            ui_option(8, "Merchant Portal");
            ui_option(9, "Logout");
            ui_border();
            ui_prompt("Select an option: ");
            if (!(cin >> choice)) break;
            string ignore;
            getline(cin, ignore);

            system("cls"); // Clears dashboard so the selected action runs on a clean screen

            switch (choice)
            {
            case 1:
                send_money();
                system("pause");
                break;
            case 2:
                cash_in();
                system("pause");
                break;
            case 3:
                cash_out();
                system("pause");
                break;
            case 4:
                balance_inquiry();
                system("pause");
                break;
            case 5:
                change_pin();
                system("pause");
                break;
            case 6:
                view_transaction_history();
                system("pause");
                break;
            case 7:
                make_payment();
                system("pause");
                break;
            case 8:
                merchant_menu();
                system("pause");
                break;
            case 9:
                log_security_event("INFO", "LOGOUT", users[logged_in_user].id, "User logged out manually.");
                logged_in_user = -1;
                ui_message("Logged out successfully.", 92);
                system("pause");
                break;
            default:
                ui_message("Invalid choice.", 91);
                system("pause");
            }
        }
    }
    return 0;
}
