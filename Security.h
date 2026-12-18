#ifndef SECURITY_H
#define SECURITY_H
#include <string>
std::string encode_line(const std::string& text) {
    const std::string key = "PAYMAX";
    const std::string hex = "0123456789ABCDEF";
    std::string coded = "";
    for (size_t i = 0; i < text.size(); ++i) {
        unsigned char value = (unsigned char)text[i] ^ (unsigned char)key[i % key.size()];
        coded += hex[value / 16];
        coded += hex[value % 16];
    }
    return coded; }
std::string decode_line(const std::string& text) {
    const std::string key = "PAYMAX";
    const std::string hex = "0123456789ABCDEF";
    std::string plain = "";
    for (size_t i = 0; i + 1 < text.size(); i += 2) {
        int high = 0;
        int low = 0;
        for (int j = 0; j < 16; ++j) {
            if (text[i] == hex[j]) high = j;
            if (text[i + 1] == hex[j]) low = j;
        }
        unsigned char value = (unsigned char)(high * 16 + low);
        plain += (char)(value ^ (unsigned char)key[plain.size() % key.size()]);
    }
    return plain; }
#include "Zenia.h"
#include <ctime>
#include <cstdlib>
#include <iomanip>
#include <sstream>
// Security settings for Paymax
const string MERCHANT_DATA_FILE = "merchants_data.txt";
const string AUDIT_LOG_FILE = "security_audit.log";
const int MAX_LOGIN_ATTEMPTS = 3, SESSION_TIMEOUT_SECONDS = 300;
const double SINGLE_TX_LIMIT = 25000.0, DAILY_TX_LIMIT = 50000.0;
const int OTP_VALIDITY_SECONDS = 120, OTP_MAX_ATTEMPTS = 3;
struct Merchant {
    string merchant_id, business_name, category, owner_user_id;
    double merchant_balance = 0.0; bool is_verified = true;
};
vector<Merchant> merchants;
int failed_login_counter = 0; string last_attempted_id = "";
time_t session_start_time = 0, otp_time = 0;
double session_spent_amount = 0.0; string current_otp = "";
// Simple checksum for log and receipt
string compute_checksum(const string& data) {
    unsigned long hash = 5381; for (char c : data) hash = hash * 33 + c;
    return to_string(hash); }
void log_security_event(const string& severity, const string& event_type, const string& actor, const string& details) {
    ofstream logFile(AUDIT_LOG_FILE, ios::app); if (!logFile) return;
    time_t now = time(nullptr); char time_buf[64];
    strftime(time_buf, sizeof(time_buf), "%Y-%m-%d %H:%M:%S", localtime(&now));
    string raw = string(time_buf) + "|" + severity + "|" + event_type + "|" + actor + "|" + details;
    logFile << "[" << time_buf << "] [" << severity << "] [" << event_type << "] Actor: " << actor << " | " << details << " | SIG:" << compute_checksum(raw) << "\n"; }
bool read_safe_double(double& value) {
    string line; getline(cin, line);
    stringstream ss(line); char extra;
    if (ss >> value && !(ss >> extra)) return true;
    return false; }
bool has_bad_char(const string& text) { for (char c : text) if (c == '\n' || c == '\r' || c == '\0') return true; return false; }
// OTP functions
string make_otp() {
    static bool seeded = false;
    if (!seeded) { srand(time(nullptr)); seeded = true; }
    int number = 100000 + rand() % 900000;
    return to_string(number); }
void send_otp(const string& user_id) {
    current_otp = make_otp(); otp_time = time(nullptr);
    ui_title_box("OTP VERIFICATION");
    ui_message("Code sent to " + user_id + ". Demo code: " + current_otp + " (valid for 120 seconds)", 93);
    log_security_event("INFO", "OTP_SENT", user_id, "OTP sent for verification.");
}
bool verify_otp(const string& user_id) {
    if (user_id == "") return false;
    send_otp(user_id);
    for (int attempt = 1; attempt <= OTP_MAX_ATTEMPTS; attempt++) {
        if (time(nullptr) - otp_time > OTP_VALIDITY_SECONDS) { ui_message("OTP code expired.", 91); log_security_event("WARN", "OTP_EXPIRED", user_id, "OTP expired."); current_otp = ""; return false; }
        string entered; ui_prompt("Enter OTP: ");
        getline(cin, entered);
        if (entered == current_otp) { ui_message("OTP verification successful.", 92); log_security_event("INFO", "OTP_VERIFIED", user_id, "OTP verified."); current_otp = ""; return true; }
        ui_message("Wrong OTP code. Attempts left: " + to_string(OTP_MAX_ATTEMPTS - attempt), 91);
        log_security_event("WARN", "OTP_FAILED", user_id, "Wrong OTP entered.");
    }
    ui_message("OTP verification failed.", 91);
    current_otp = ""; return false; }
// Login and session functions
void start_secure_session() {
    session_start_time = time(nullptr); session_spent_amount = 0.0;
    if (logged_in_user != -1) log_security_event("INFO", "SESSION_START", users[logged_in_user].id, "Session started.");
}
bool verify_active_session() {
    if (logged_in_user == -1) return false;
    time_t now = time(nullptr);
    if (now - session_start_time > SESSION_TIMEOUT_SECONDS) {
        log_security_event("WARN", "SESSION_TIMEOUT", users[logged_in_user].id, "Session expired.");
        ui_message("Session timed out. Please log in again.", 91); logged_in_user = -1; return false; }
    session_start_time = now;
    return true; }
bool secure_login_wrapper() {
    if (failed_login_counter >= MAX_LOGIN_ATTEMPTS) { ui_message("Too many failed login attempts.", 91); log_security_event("CRITICAL", "BRUTE_FORCE_LOCKOUT", last_attempted_id, "Login blocked."); return false; }
    if (login_user() && logged_in_user != -1) {
        if (!verify_otp(users[logged_in_user].id)) { logged_in_user = -1; failed_login_counter++; return false; }
        failed_login_counter = 0;
        start_secure_session();
        return true; }
    failed_login_counter++;
    int remaining = MAX_LOGIN_ATTEMPTS - failed_login_counter;
    log_security_event("WARN", "LOGIN_FAILED", "UNKNOWN", "Failed login attempt. Remaining tries: " + to_string(remaining));
    if (remaining > 0) ui_message(to_string(remaining) + " login attempt(s) remaining before lockout.", 93);
    return false; }
bool authorize_high_risk_action(const string& action_name, double amount) {
    if (!verify_active_session()) return false;
    if (amount > SINGLE_TX_LIMIT) {
        ui_message("Transaction exceeds single limit of $" + ui_money(SINGLE_TX_LIMIT) + ".", 91);
        log_security_event("WARN", "LIMIT_EXCEEDED", users[logged_in_user].id, action_name + " blocked: exceeds single limit."); return false; }
    if (session_spent_amount + amount > DAILY_TX_LIMIT) {
        ui_message("Cumulative session spend exceeds limit of $" + ui_money(DAILY_TX_LIMIT) + ".", 91);
        log_security_event("WARN", "DAILY_LIMIT_EXCEEDED", users[logged_in_user].id, action_name + " blocked: exceeds daily limit."); return false; }
    string password;
    ui_title_box("SECURITY VERIFICATION"); ui_prompt("Re-enter password to authorize $" + ui_money(amount) + ": ");
    getline(cin, password);
    if (password != users[logged_in_user].password) {
        ui_message("Step-up authentication failed. Transaction aborted.", 91); log_security_event("HIGH", "STEP_UP_AUTH_FAILED", users[logged_in_user].id, "Invalid PIN during " + action_name); return false; }
    return verify_otp(users[logged_in_user].id); }
// Merchant file functions
void save_merchants_to_file() {
    ofstream outFile(MERCHANT_DATA_FILE);
    if (!outFile) return;
    outFile << merchants.size() << "\n";
    for (const auto& m : merchants) outFile << m.merchant_id << "\n" << m.business_name << "\n" << m.category << "\n" << m.owner_user_id << "\n" << m.merchant_balance << "\n" << (m.is_verified ? 1 : 0) << "\n";
}
void load_merchants_from_file() {
    ifstream inFile(MERCHANT_DATA_FILE);
    if (!inFile) {
        merchants.push_back({"MCH-1001", "Swapno Super Shop", "Groceries & Retail", "01958108372", 0.0, true});
        merchants.push_back({"MCH-1002", "DESCO Electricity Bill", "Utility", "01745660906", 0.0, true});
        merchants.push_back({"MCH-1003", "Star Tech & Engineering", "Electronics", "01959108393", 0.0, true});
        save_merchants_to_file(); return;
    }
    merchants.clear();
    size_t count = 0;
    if (!(inFile >> count)) return;
    string ignore; getline(inFile, ignore);
    for (size_t i = 0; i < count; i++) {
        Merchant m; int verified_flag = 0;
        getline(inFile, m.merchant_id); getline(inFile, m.business_name);
        getline(inFile, m.category); getline(inFile, m.owner_user_id);
        inFile >> m.merchant_balance; inFile >> verified_flag; getline(inFile, ignore);
        m.is_verified = (verified_flag == 1); merchants.push_back(m);
    }
}
// Merchant portal functions
void register_merchant() {
    if (!verify_active_session()) return;
    Merchant m;
    ui_title_box("REGISTER MERCHANT ACCOUNT"); ui_prompt("Enter Merchant ID (e.g., MCH-1004): ");
    getline(cin, m.merchant_id);
    if (m.merchant_id == "" || has_bad_char(m.merchant_id)) { ui_message("Invalid Merchant ID.", 91); return; }
    for (const auto& e : merchants) if (e.merchant_id == m.merchant_id) { ui_message("Merchant ID already exists.", 91); return; }
    ui_prompt("Enter Business Name: "); getline(cin, m.business_name);
    ui_prompt("Enter Business Category (Retail/Food/Utility/Services): "); getline(cin, m.category);
    m.owner_user_id = users[logged_in_user].id; m.merchant_balance = 0.0; m.is_verified = true;
    merchants.push_back(m); save_merchants_to_file();
    log_security_event("INFO", "MERCHANT_REGISTERED", users[logged_in_user].id, "Registered merchant " + m.merchant_id + " (" + m.business_name + ")");
    send_notification("Merchant '" + m.business_name + "' registered successfully!");
}
void view_merchants_and_settlement() {
    if (!verify_active_session()) return;
    ui_title_box("VERIFIED MERCHANTS DIRECTORY");
    if (merchants.empty()) { ui_box_text("No merchants registered.", 93); ui_border(); return; }
    for (const auto& m : merchants) {
        string line = "ID: " + m.merchant_id + " | Name: " + m.business_name + " | Category: " + m.category + " | Status: " + (m.is_verified ? "Verified" : "Pending");
        if (m.owner_user_id == users[logged_in_user].id) line += " | Merchant Vault Balance: $" + ui_money(m.merchant_balance);
        ui_box_text(line, 97);
    }
    ui_border(); ui_center_line("SETTLE MERCHANT BALANCE?", 93); ui_border(); ui_option(1, "Yes"); ui_option(0, "No"); ui_border(); ui_prompt("Select an option: ");
    double opt = 0; if (!read_safe_double(opt) || (int)opt != 1) return;
    string target_id; ui_prompt("Enter your Merchant ID to settle: "); getline(cin, target_id);
    for (auto& m : merchants) if (m.merchant_id == target_id && m.owner_user_id == users[logged_in_user].id) {
        if (m.merchant_balance <= 0) { ui_message("No funds available in merchant vault to settle.", 91); return; }
        double settled = m.merchant_balance; m.merchant_balance = 0.0; users[logged_in_user].balance += settled;
        users[logged_in_user].transaction_history.push_back("Merchant Settlement (" + m.merchant_id + "): +" + to_string(settled));
        save_merchants_to_file(); save_users_to_file();
        log_security_event("INFO", "MERCHANT_SETTLEMENT", users[logged_in_user].id, "Settled $" + to_string(settled) + " from " + m.merchant_id);
        send_notification("Settled $" + to_string(settled) + " into your personal balance!"); return;
    }
    ui_message("Merchant ID not found or you are not the authorized owner.", 91);
}
void merchant_menu() {
    if (!verify_active_session()) return;
    ui_header("MERCHANT PORTAL", "PAYMAX BUSINESS SERVICES"); ui_option(1, "View Verified Merchants & Settle Merchant Vault"); ui_option(2, "Register New Merchant Account"); ui_option(3, "Back to Dashboard"); ui_border(); ui_prompt("Select an option: ");
    double choice = 0; if (!read_safe_double(choice)) { ui_message("Invalid input.", 91); return; }
    if ((int)choice == 1) view_merchants_and_settlement();
    else if ((int)choice == 2) register_merchant();
}
// Payment function
void make_payment() {
    if (!verify_active_session()) return;
    ui_title_box("MAKE MERCHANT / BILL PAYMENT"); ui_box_text("Available Verified Merchants:", 96);
    for (const auto& m : merchants) if (m.is_verified) ui_box_text("[" + m.merchant_id + "] " + m.business_name + " (" + m.category + ")", 97);
    ui_border(); string target_id; ui_prompt("Enter Merchant ID: "); getline(cin, target_id);
    Merchant* selected = nullptr;
    for (auto& m : merchants) if (m.merchant_id == target_id && m.is_verified) { selected = &m; break; }
    if (selected == nullptr) {
        ui_message("Invalid or unverified Merchant ID.", 91);
        log_security_event("WARN", "INVALID_MERCHANT_PAY", users[logged_in_user].id, "Attempted payment to unknown ID: " + target_id); return;
    }
    string reference; ui_prompt("Enter Invoice / Reference Number: "); getline(cin, reference);
    if (reference == "" || has_bad_char(reference)) { ui_message("Invalid reference number.", 91); return; }
    double amount = 0.0; ui_prompt("Enter Payment Amount: ");
    if (!read_safe_double(amount) || amount <= 0.0) { ui_message("Invalid numeric amount.", 91); return; }
    if (amount > users[logged_in_user].balance) { ui_message("Insufficient balance for this payment.", 91); return; }
    if (!authorize_high_risk_action("MERCHANT_PAYMENT", amount)) return;
    users[logged_in_user].balance -= amount; selected->merchant_balance += amount; session_spent_amount += amount;
    string receipt = compute_checksum(users[logged_in_user].id + selected->merchant_id + reference + to_string(amount));
    users[logged_in_user].transaction_history.push_back("Payment to " + selected->business_name + " [" + selected->merchant_id + "] Ref:" + reference + " | -" + to_string(amount) + " | Receipt:" + receipt);
    save_users_to_file(); save_merchants_to_file();
    log_security_event("INFO", "PAYMENT_SUCCESS", users[logged_in_user].id, "Paid $" + to_string(amount) + " to " + selected->merchant_id + " | Receipt:" + receipt);
    ui_title_box("PAYMENT RECEIPT"); ui_box_text("Merchant : " + selected->business_name + " (" + selected->merchant_id + ")", 97);
    ui_box_text("Reference: " + reference, 97); ui_box_text("Amount   : $" + ui_money(amount), 92); ui_box_text("Receipt #: " + receipt, 93); ui_border();
    send_notification("Payment completed successfully!");
}
#endif // SECURITY_H
