#ifndef UI_H
#define UI_H

#include <iostream>
#include <string>
#include <iomanip>
#include <sstream>
#ifdef _WIN32
#include <windows.h>
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif
#endif

using namespace std;

const int UI_WIDTH = 56;

void ui_set_color(int color) { cout << "\033[" << color << "m"; }
void ui_reset_color() { cout << "\033[0m"; }
void ui_enable_color() {
#ifdef _WIN32
    HANDLE handle = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (GetConsoleMode(handle, &mode)) SetConsoleMode(handle, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
#endif
}
void ui_border() {
    ui_set_color(36);
    cout << "+";
    for (int i = 0; i < UI_WIDTH; i++) cout << "-";
    cout << "+\n";
    ui_reset_color();
}
void ui_center_line(const string& text, int color) {
    int left = (UI_WIDTH - (int)text.length()) / 2;
    if (left < 0) left = 0;
    int right = UI_WIDTH - left - (int)text.length();
    if (right < 0) right = 0;
    ui_set_color(36); cout << "|"; ui_reset_color();
    for (int i = 0; i < left; i++) cout << " ";
    ui_set_color(color); cout << text; ui_reset_color();
    for (int i = 0; i < right; i++) cout << " ";
    ui_set_color(36); cout << "|\n"; ui_reset_color();
}
void ui_left_line(const string& text, int color) {
    ui_set_color(36); cout << "|"; ui_reset_color();
    ui_set_color(color); cout << text; ui_reset_color();
    int spaces = UI_WIDTH - (int)text.length();
    for (int i = 0; i < spaces; i++) cout << " ";
    ui_set_color(36); cout << "|\n"; ui_reset_color();
}
void ui_box_text(const string& text, int color) {
    string rest = text;
    while ((int)rest.length() > UI_WIDTH - 2) {
        int cut = UI_WIDTH - 2;
        while (cut > 0 && rest[cut] != ' ') cut--;
        if (cut == 0) cut = UI_WIDTH - 2;
        ui_left_line(" " + rest.substr(0, cut), color);
        rest = rest.substr(cut);
        if (rest.length() > 0 && rest[0] == ' ') rest = rest.substr(1);
    }
    ui_left_line(" " + rest, color);
}
void ui_header(const string& title, const string& subtitle) {
    ui_border();
    ui_center_line(title, 96);
    ui_center_line(subtitle, 97);
    ui_border();
}
void ui_title_box(const string& title) {
    ui_border();
    ui_center_line(title, 96);
    ui_border();
}
void ui_option(int number, const string& text) {
    ui_left_line(" " + to_string(number) + ". " + text, 97);
}
void ui_prompt(const string& text) {
    ui_set_color(93); cout << text; ui_reset_color();
}
void ui_message(const string& text, int color) {
    ui_border();
    ui_box_text(text, color);
    ui_border();
}
string ui_money(double amount) {
    ostringstream out;
    out << fixed << setprecision(2) << amount;
    return out.str();
}

#endif
