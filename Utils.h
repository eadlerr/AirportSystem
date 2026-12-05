#pragma once
#include <iostream>
#include <fstream>
#include <string>
#include <sstream>
#include <iomanip>
#include <cstring>
#include <cctype>
#include <cstdlib>
#include <limits>
#include <conio.h>
#include <windows.h>
#include "Exceptions.h"

namespace airport {

    static const char* const FILE_USERS = "users.txt";
    static const char* const FILE_FLIGHTS = "flights.txt";
    static const char* const FILE_TICKETS = "tickets.txt";
    static const char* const FILE_AIRCRAFT = "aircraft.txt";

    const int CLR_NORMAL = 7;
    const int CLR_TITLE = 13;
    const int CLR_SELECT = 0x5F;
    const int CLR_INPUT = 14;
    const int CLR_SUCCESS = 9;
    const int CLR_ERROR = 12;
    const int CLR_HINT = 8;
    const int CLR_INFO = 5;

    extern HANDLE hConsole;
    inline void setColor(int c) { SetConsoleTextAttribute(hConsole, c); }
    inline void cls() {
        CONSOLE_SCREEN_BUFFER_INFO csbi; DWORD cc, wr; COORD home = { 0, 0 };
        GetConsoleScreenBufferInfo(hConsole, &csbi);
        cc = csbi.dwSize.X * csbi.dwSize.Y;
        FillConsoleOutputCharacter(hConsole, ' ', cc, home, &wr);
        FillConsoleOutputAttribute(hConsole, csbi.wAttributes, cc, home, &wr);
        SetConsoleCursorPosition(hConsole, home);
    }
    inline void printLine(int w = 62, char ch = '-') {
        for (int i = 0; i < w; i++) std::cout << ch;
        std::cout << "\n";
    }
    inline void waitKey() {
        setColor(CLR_HINT); std::cout << "\n  Нажмите любую клавишу..."; setColor(CLR_NORMAL); _getch();
    }
    inline std::string inputPassword() {
        std::string pass; int ch;
        while (true) {
            ch = _getch();
            if (ch == 13) break;
            if (ch == 8) { if (!pass.empty()) { pass.pop_back(); std::cout << "\b \b"; std::cout.flush(); } }
            else if (ch >= 32 && ch < 127) { pass += (char)ch; std::cout << '*'; std::cout.flush(); }
        }
        std::cout << "\n"; return pass;
    }

    inline std::string fmtCol(const std::string& s, size_t w) {
        if (s.size() > w) {
            if (w <= 3) return std::string(w, '.');
            return s.substr(0, w - 3) + "...";
        }
        return s;
    }

    inline int navigateMenu(const char* title, const char* items[], int count, const char* subtitle = nullptr) {
        int selected = 0;
        cls();
        setColor(CLR_TITLE);
        std::cout << "\n"; printLine(62, '='); std::cout << "  " << title << "\n"; printLine(62, '=');
        setColor(CLR_NORMAL);
        if (subtitle) { setColor(CLR_HINT); std::cout << "  " << subtitle << "\n"; setColor(CLR_NORMAL); }
        std::cout << "\n";

        CONSOLE_SCREEN_BUFFER_INFO csbi;
        GetConsoleScreenBufferInfo(hConsole, &csbi);
        COORD startPos = csbi.dwCursorPosition;

        while (true) {
            SetConsoleCursorPosition(hConsole, startPos);
            for (int i = 0; i < count; i++) {
                if (i == selected) {
                    setColor(CLR_SELECT); std::cout << "  > " << items[i] << "   \n"; setColor(CLR_NORMAL);
                }
                else {
                    std::cout << "    " << items[i] << "   \n";
                }
            }
            setColor(CLR_HINT); std::cout << "\n  [Стрелки — выбор, Enter — подтверждение]   \n"; setColor(CLR_NORMAL);
            int key = _getch();
            if (key == 224 || key == 0) {
                key = _getch();
                if (key == 72) selected = (selected - 1 + count) % count;
                if (key == 80) selected = (selected + 1) % count;
            }
            else if (key == 13) return selected;
            else if (key == 27) return count - 1;
        }
    }

    inline std::string toLowerStr(const std::string& s) {
        std::string r = s;
        for (char& c : r) c = (char)std::tolower((unsigned char)c);
        return r;
    }

    inline bool sameLogin(const std::string& a, const std::string& b) {
        return toLowerStr(a) == toLowerStr(b);
    }

    inline std::string hashPassword(const std::string& pwd) {
        const unsigned long long N = 1000000007ULL, base = 31ULL;
        unsigned long long k = 0;
        for (size_t i = 0; i < pwd.size(); i++)
            k = (k * base + (unsigned char)pwd[i]) % N;
        std::ostringstream ss; ss << std::hex << std::setfill('0') << std::setw(16) << k;
        return ss.str();
    }

    inline bool isNameChar(unsigned char c) {
        if (isalpha(c)) return true;
        if (c >= 0xC0) return true;
        if (c == 0xA8 || c == 0xB8) return true;
        if (c == ' ' || c == '-') return true;
        return false;
    }

    inline bool isValidLogin(const std::string& s) {
        if (s.empty()) return false;
        for (size_t i = 0; i < s.size(); i++) {
            unsigned char c = (unsigned char)s[i];
            if (!(isalnum(c) || c == '_')) return false;
        }
        return true;
    }

    inline bool isValidFlightNumber(const std::string& s) {
        if (s.length() < 5 || s.length() > 6) return false;
        if (!isalpha((unsigned char)s[0]) || !isalpha((unsigned char)s[1])) return false;
        for (size_t i = 2; i < s.length(); i++) {
            if (!isdigit((unsigned char)s[i])) return false;
        }
        return true;
    }

    inline bool isValidDateTime(const std::string& s) {
        if (s.length() != 16) return false;
        if (s[4] != '-' || s[7] != '-' || s[10] != ' ' || s[13] != ':') return false;
        int parts[] = { 0,1,2,3,5,6,8,9,11,12,14,15 };
        for (int i : parts) if (!isdigit((unsigned char)s[i])) return false;

        int year = std::stoi(s.substr(0, 4));
        int month = std::stoi(s.substr(5, 2));
        int day = std::stoi(s.substr(8, 2));
        int hour = std::stoi(s.substr(11, 2));
        int minute = std::stoi(s.substr(14, 2));

        if (month < 1 || month > 12) return false;
        if (hour < 0 || hour > 23) return false;
        if (minute < 0 || minute > 59) return false;

        int daysInMonth[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
        if (year % 4 == 0 && (year % 100 != 0 || year % 400 == 0)) daysInMonth[1] = 29;
        if (day < 1 || day > daysInMonth[month - 1]) return false;
        return true;
    }

    // Правильное сравнение дат и времени (dt1 > dt2)
    inline bool isDateTimeLater(const std::string& dt1, const std::string& dt2) {
        if (!isValidDateTime(dt1) || !isValidDateTime(dt2)) return false;
        // Строковое сравнение отлично работает для формата YYYY-MM-DD HH:MM
        return dt1 > dt2;
    }

    template <typename T>
    T safeInput(const char* prompt, T lo, T hi) {
        while (true) {
            setColor(CLR_INPUT); std::cout << "  " << prompt << ": "; setColor(CLR_NORMAL);
            std::string s;
            if (!std::getline(std::cin, s)) {
                if (std::cin.bad()) throw ValidationException("сбой потока cin");
                std::cin.clear();
                continue;
            }
            if (std::cin.fail() && !std::cin.eof()) {
                std::cin.clear();
                std::cin.ignore((std::numeric_limits<std::streamsize>::max)(), '\n');
            }
            if (s.empty()) { setColor(CLR_ERROR); std::cout << "  Поле не может быть пустым.\n"; setColor(CLR_NORMAL); continue; }
            std::istringstream iss(s); T v; char leftover;
            if (!(iss >> v) || (iss >> leftover)) {
                setColor(CLR_ERROR); std::cout << "  Введите корректное число.\n"; setColor(CLR_NORMAL); continue;
            }
            if (v < lo || v > hi) {
                setColor(CLR_ERROR); std::cout << "  Значение вне диапазона [" << lo << "; " << hi << "].\n"; setColor(CLR_NORMAL); continue;
            }
            return v;
        }
    }

    inline std::string inputStr(const char* prompt) {
        setColor(CLR_INPUT); std::cout << "  " << prompt << ": "; setColor(CLR_NORMAL);
        std::string s;
        if (!std::getline(std::cin, s)) {
            if (std::cin.bad()) throw ValidationException("сбой потока cin");
            std::cin.clear();
        }
        if (std::cin.fail() && !std::cin.eof()) {
            std::cin.clear();
            std::cin.ignore((std::numeric_limits<std::streamsize>::max)(), '\n');
        }
        return s;
    }

    inline std::string inputFlightNumber() {
        while (true) {
            std::string s = inputStr("Номер рейса (2 буквы + 3 цифры, напр. FL001)");
            for (char& c : s) c = (char)toupper((unsigned char)c);
            if (!isValidFlightNumber(s)) {
                setColor(CLR_ERROR); std::cout << "  Неверный формат! Ожидается 2 латинские буквы и 3 цифры.\n"; setColor(CLR_NORMAL);
                continue;
            }
            return s;
        }
    }

    inline std::string inputDateTime(const char* prompt) {
        while (true) {
            std::string s = inputStr(prompt);
            if (!isValidDateTime(s)) {
                setColor(CLR_ERROR); std::cout << "  Неверный формат! Ожидается YYYY-MM-DD HH:MM.\n"; setColor(CLR_NORMAL);
                continue;
            }
            return s;
        }
    }

    inline std::string inputOnlyLetters(const char* prompt) {
        while (true) {
            std::string s = inputStr(prompt);
            if (s.empty()) { setColor(CLR_ERROR); std::cout << "  Поле не может быть пустым.\n"; setColor(CLR_NORMAL); continue; }
            bool ok = true;
            for (size_t i = 0; i < s.size(); i++) if (!isNameChar((unsigned char)s[i])) { ok = false; break; }
            if (!ok) { setColor(CLR_ERROR); std::cout << "  Только буквы, пробел и дефис.\n"; setColor(CLR_NORMAL); continue; }
            return s;
        }
    }

    inline std::string inputPhone(const char* prompt) {
        while (true) {
            std::string s = inputStr(prompt);
            if (s.empty()) { setColor(CLR_ERROR); std::cout << "  Поле не может быть пустым.\n"; setColor(CLR_NORMAL); continue; }
            bool ok = true;
            for (size_t i = 0; i < s.size(); i++) {
                unsigned char c = (unsigned char)s[i];
                if (i == 0 && c == '+') continue;
                if (!isdigit(c)) { ok = false; break; }
            }
            if (!ok) { setColor(CLR_ERROR); std::cout << "  Только цифры и '+' в начале.\n"; setColor(CLR_NORMAL); continue; }
            return s;
        }
    }

    inline std::string inputEmail(const char* prompt) {
        while (true) {
            std::string s = inputStr(prompt);
            if (s.empty()) { setColor(CLR_ERROR); std::cout << "  Поле не может быть пустым.\n"; setColor(CLR_NORMAL); continue; }
            if (s.find('@') == std::string::npos) { setColor(CLR_ERROR); std::cout << "  Email должен содержать '@'.\n"; setColor(CLR_NORMAL); continue; }
            return s;
        }
    }

    inline const char* getGenderName(int g) { return g == 1 ? "Мужской" : "Женский"; }
    inline const char* getEducationName(int e) { return e == 1 ? "Среднее" : "Высшее"; }
    inline const char* getRoleName(int role) {
        switch (role) {
        case 0: return "Клиент"; case 1: return "Пилот"; case 2: return "Стюардесса";
        case 3: return "Авиадиспетчер"; case 4: return "Администратор"; default: return "?";
        }
    }
    inline const char* getFlightStatusName(int s) {
        switch (s) {
        case 0: return "Запланирован"; case 1: return "Посадка"; case 2: return "Вылетел";
        case 3: return "Прибыл"; case 4: return "Отменён"; default: return "?";
        }
    }
    inline const char* getTicketStatusName(int s) {
        switch (s) {
        case 0: return "Ожидает оплаты"; // Больше не используется для админа
        case 1: return "Оплачен";
        case 2: return "Отменён";
        case 3: return "Использован";
        default: return "?";
        }
    }
    inline const char* getTrainingStatusName(int s) {
        switch (s) {
        case 0: return "Не требуется"; case 1: return "Ожидает рассмотрения";
        case 2: return "Одобрена"; case 3: return "Отклонена"; default: return "?";
        }
    }

    class Card {
    public:
        std::string number, cvv, expiry;
        Card(std::string n = "", std::string c = "", std::string e = "") : number(n), cvv(c), expiry(e) {}
    };

    inline bool isValidCardNumber(const std::string& s) {
        if (s.length() != 16) return false;
        for (char c : s) if (!isdigit(c)) return false;
        return true;
    }
    inline bool isValidCVV(const std::string& s) {
        if (s.length() != 3) return false;
        for (char c : s) if (!isdigit(c)) return false;
        return true;
    }
    inline bool isValidExpiry(const std::string& s) {
        if (s.length() != 5) return false;
        if (s[2] != '/') return false;
        if (!isdigit(s[0]) || !isdigit(s[1]) || !isdigit(s[3]) || !isdigit(s[4])) return false;
        int m = std::stoi(s.substr(0, 2));
        if (m < 1 || m > 12) return false;
        return true;
    }

    inline Card inputCard() {
        std::string num, cvv, exp;
        while (true) {
            num = inputStr("Номер карты (16 цифр)");
            if (isValidCardNumber(num)) break;
            setColor(CLR_ERROR); std::cout << "  Ошибка: номер карты должен содержать 16 цифр.\n"; setColor(CLR_NORMAL);
        }
        while (true) {
            cvv = inputStr("CVV (3 цифры на обороте)");
            if (isValidCVV(cvv)) break;
            setColor(CLR_ERROR); std::cout << "  Ошибка: CVV должен содержать 3 цифры.\n"; setColor(CLR_NORMAL);
        }
        while (true) {
            exp = inputStr("Срок действия (ММ/ГГ, например 12/25)");
            if (isValidExpiry(exp)) break;
            setColor(CLR_ERROR); std::cout << "  Ошибка: формат ММ/ГГ.\n"; setColor(CLR_NORMAL);
        }
        return Card(num, cvv, exp);
    }

} // namespace airport
