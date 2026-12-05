#define _CRT_SECURE_NO_WARNINGS
#include "User.h"
#include "AirportSystem.h"

using namespace std;

namespace airport {

    int User::nextId_ = 0;

    ostream& operator<<(ostream& os, const User& u) {
        os << "[" << u.id_ << "] " << u.fio_ << " | " << u.login_ << " | " << getRoleName(u.role_);
        return os;
    }

    istream& operator>>(istream& is, User& u) {
        is >> u.login_ >> u.fio_ >> u.email_; return is;
    }

    User::User() : id_(++nextId_), age_(0), active_(true), approved_(false), role_(0) {}

    Client::Client() : gender_(1) { role_ = 0; }

    void Client::displayInfo() const {
        cout << "\n";
        setColor(CLR_INFO); cout << "  ФИО:        "; setColor(CLR_NORMAL); cout << fio_ << "\n";
        setColor(CLR_INFO); cout << "  Логин:      "; setColor(CLR_NORMAL); cout << login_ << "\n";
        setColor(CLR_INFO); cout << "  Email:      "; setColor(CLR_NORMAL); cout << email_ << "\n";
        setColor(CLR_INFO); cout << "  Телефон:    "; setColor(CLR_NORMAL); cout << phone_ << "\n";
        setColor(CLR_INFO); cout << "  Возраст:    "; setColor(CLR_NORMAL); cout << age_ << "\n";
        setColor(CLR_INFO); cout << "  Пол:        "; setColor(CLR_NORMAL); cout << getGenderName(gender_) << "\n";
    }

    void Client::editProfile() {
        cls(); setColor(CLR_TITLE); cout << "\n  РЕДАКТИРОВАНИЕ ПРОФИЛЯ КЛИЕНТА\n"; printLine(62, '-');
        setColor(CLR_HINT); cout << "  (Enter — оставить текущее)\n\n"; setColor(CLR_NORMAL);
        string v;

        setColor(CLR_INPUT); cout << "  ФИО [" << fio_ << "]: "; setColor(CLR_NORMAL); getline(cin, v);
        if (v.empty()) { setColor(CLR_HINT); cout << "  (Сохранено без изменений)\n"; }
        else {
            bool ok = true; for (char c : v) if (!isNameChar((unsigned char)c)) { ok = false; break; }
            if (ok) { fio_ = v; setColor(CLR_SUCCESS); cout << "  (ФИО изменено)\n"; }
            else { setColor(CLR_ERROR); cout << "  (Ошибка, не изменено)\n"; }
        }
        setColor(CLR_NORMAL);

        setColor(CLR_INPUT); cout << "  Email [" << email_ << "]: "; setColor(CLR_NORMAL); getline(cin, v);
        if (v.empty()) { setColor(CLR_HINT); cout << "  (Сохранено без изменений)\n"; }
        else {
            if (v.find('@') != string::npos) { email_ = v; setColor(CLR_SUCCESS); cout << "  (Email изменён)\n"; }
            else { setColor(CLR_ERROR); cout << "  (Ошибка, не изменено)\n"; }
        }
        setColor(CLR_NORMAL);

        setColor(CLR_INPUT); cout << "  Телефон [" << phone_ << "]: "; setColor(CLR_NORMAL); getline(cin, v);
        if (v.empty()) { setColor(CLR_HINT); cout << "  (Сохранено без изменений)\n"; }
        else {
            bool ok = true;
            for (size_t i = 0; i < v.size(); i++) { unsigned char c = (unsigned char)v[i]; if (i == 0 && c == '+') continue; if (!isdigit(c)) { ok = false; break; } }
            if (ok) { phone_ = v; setColor(CLR_SUCCESS); cout << "  (Телефон изменён)\n"; }
            else { setColor(CLR_ERROR); cout << "  (Ошибка, не изменено)\n"; }
        }
        setColor(CLR_NORMAL);

        setColor(CLR_INPUT); cout << "  Возраст [" << age_ << "]: "; setColor(CLR_NORMAL); getline(cin, v);
        if (v.empty()) { setColor(CLR_HINT); cout << "  (Сохранено без изменений)\n"; }
        else {
            istringstream iss(v); int nv; char l;
            if ((iss >> nv) && !(iss >> l) && nv >= 18 && nv <= 120) { age_ = nv; setColor(CLR_SUCCESS); cout << "  (Возраст изменён)\n"; }
            else { setColor(CLR_ERROR); cout << "  (Ошибка, не изменено)\n"; }
        }
        setColor(CLR_NORMAL);

        setColor(CLR_INPUT); cout << "  Пол (1-муж, 2-жен) [" << gender_ << "]: "; setColor(CLR_NORMAL); getline(cin, v);
        if (v.empty()) { setColor(CLR_HINT); cout << "  (Сохранено без изменений)\n"; }
        else {
            istringstream iss(v); int nv; char l;
            if ((iss >> nv) && !(iss >> l) && (nv == 1 || nv == 2)) { gender_ = nv; setColor(CLR_SUCCESS); cout << "  (Пол изменён)\n"; }
            else { setColor(CLR_ERROR); cout << "  (Ошибка, не изменено)\n"; }
        }
        setColor(CLR_NORMAL);

        cout << "\n"; waitKey();
    }

    void Client::showMenu(AirportSystem& sys) { sys.clientMenu(this); }

    Employee::Employee() : experience_(0) {}

    void Employee::displayEmployeePart() const {
        setColor(CLR_INFO); cout << "  Стаж:       "; setColor(CLR_NORMAL); cout << experience_ << " лет\n";
        if (!about_.empty()) {
            setColor(CLR_INFO); cout << "  О себе:     "; setColor(CLR_NORMAL); cout << about_ << "\n";
        }
        if (!approved_) { setColor(CLR_HINT); cout << "  Статус:     Ожидает подтверждения\n"; setColor(CLR_NORMAL); }
    }

    Pilot::Pilot() : education_(1) { role_ = 1; }

    void Pilot::displayInfo() const {
        cout << "\n";
        setColor(CLR_INFO); cout << "  ФИО:        "; setColor(CLR_NORMAL); cout << fio_ << "\n";
        setColor(CLR_INFO); cout << "  Логин:      "; setColor(CLR_NORMAL); cout << login_ << "\n";
        setColor(CLR_INFO); cout << "  Email:      "; setColor(CLR_NORMAL); cout << email_ << "\n";
        setColor(CLR_INFO); cout << "  Телефон:    "; setColor(CLR_NORMAL); cout << phone_ << "\n";
        setColor(CLR_INFO); cout << "  Возраст:    "; setColor(CLR_NORMAL); cout << age_ << "\n";
        setColor(CLR_INFO); cout << "  Образование:"; setColor(CLR_NORMAL); cout << " " << getEducationName(education_) << "\n";
        displayEmployeePart();
    }

    void Pilot::editProfile() {
        cls(); setColor(CLR_TITLE); cout << "\n  РЕДАКТИРОВАНИЕ ПРОФИЛЯ ПИЛОТА\n"; printLine(62, '-');
        setColor(CLR_HINT); cout << "  (Enter — оставить текущее)\n\n"; setColor(CLR_NORMAL);
        string v;

        setColor(CLR_INPUT); cout << "  ФИО [" << fio_ << "]: "; setColor(CLR_NORMAL); getline(cin, v);
        if (v.empty()) { setColor(CLR_HINT); cout << "  (Сохранено без изменений)\n"; }
        else {
            bool ok = true; for (char c : v) if (!isNameChar((unsigned char)c)) { ok = false; break; }
            if (ok) { fio_ = v; setColor(CLR_SUCCESS); cout << "  (ФИО изменено)\n"; }
            else { setColor(CLR_ERROR); cout << "  (Ошибка, не изменено)\n"; }
        }
        setColor(CLR_NORMAL);

        setColor(CLR_INPUT); cout << "  Телефон [" << phone_ << "]: "; setColor(CLR_NORMAL); getline(cin, v);
        if (v.empty()) { setColor(CLR_HINT); cout << "  (Сохранено без изменений)\n"; }
        else { phone_ = v; setColor(CLR_SUCCESS); cout << "  (Телефон изменён)\n"; }
        setColor(CLR_NORMAL);

        setColor(CLR_INPUT); cout << "  Email [" << email_ << "]: "; setColor(CLR_NORMAL); getline(cin, v);
        if (v.empty()) { setColor(CLR_HINT); cout << "  (Сохранено без изменений)\n"; }
        else {
            if (v.find('@') != string::npos) { email_ = v; setColor(CLR_SUCCESS); cout << "  (Email изменён)\n"; }
            else { setColor(CLR_ERROR); cout << "  (Ошибка, не изменено)\n"; }
        }
        setColor(CLR_NORMAL);

        setColor(CLR_INPUT); cout << "  Возраст [" << age_ << "]: "; setColor(CLR_NORMAL); getline(cin, v);
        if (v.empty()) { setColor(CLR_HINT); cout << "  (Сохранено без изменений)\n"; }
        else {
            istringstream iss(v); int nv; char l;
            if ((iss >> nv) && !(iss >> l) && nv >= 18 && nv <= 120) { age_ = nv; setColor(CLR_SUCCESS); cout << "  (Возраст изменён)\n"; }
            else { setColor(CLR_ERROR); cout << "  (Ошибка, не изменено)\n"; }
        }
        setColor(CLR_NORMAL);

        setColor(CLR_INPUT); cout << "  Стаж [" << experience_ << "]: "; setColor(CLR_NORMAL); getline(cin, v);
        if (v.empty()) { setColor(CLR_HINT); cout << "  (Сохранено без изменений)\n"; }
        else {
            istringstream iss(v); int nv; char l;
            if ((iss >> nv) && !(iss >> l) && nv >= 0 && nv <= 60) { experience_ = nv; setColor(CLR_SUCCESS); cout << "  (Стаж изменён)\n"; }
            else { setColor(CLR_ERROR); cout << "  (Ошибка, не изменено)\n"; }
        }
        setColor(CLR_NORMAL);

        setColor(CLR_INPUT); cout << "  Образование (1-сред, 2-высш) [" << education_ << "]: "; setColor(CLR_NORMAL); getline(cin, v);
        if (v.empty()) { setColor(CLR_HINT); cout << "  (Сохранено без изменений)\n"; }
        else {
            istringstream iss(v); int nv; char l;
            if ((iss >> nv) && !(iss >> l) && nv >= 1 && nv <= 2) { education_ = nv; setColor(CLR_SUCCESS); cout << "  (Образование изменено)\n"; }
            else { setColor(CLR_ERROR); cout << "  (Ошибка, не изменено)\n"; }
        }
        setColor(CLR_NORMAL);

        cout << "\n"; waitKey();
    }

    void Pilot::showMenu(AirportSystem& sys) { sys.pilotMenu(this); }

    Stewardess::Stewardess() : trainingStatus_(0) { role_ = 2; }

    void Stewardess::displayInfo() const {
        cout << "\n";
        setColor(CLR_INFO); cout << "  ФИО:        "; setColor(CLR_NORMAL); cout << fio_ << "\n";
        setColor(CLR_INFO); cout << "  Логин:      "; setColor(CLR_NORMAL); cout << login_ << "\n";
        setColor(CLR_INFO); cout << "  Email:      "; setColor(CLR_NORMAL); cout << email_ << "\n";
        setColor(CLR_INFO); cout << "  Телефон:    "; setColor(CLR_NORMAL); cout << phone_ << "\n";
        setColor(CLR_INFO); cout << "  Возраст:    "; setColor(CLR_NORMAL); cout << age_ << "\n";
        displayEmployeePart();
        if (experience_ == 0) {
            setColor(CLR_HINT);
            cout << "  Заявка на обучение: " << getTrainingStatusName(trainingStatus_) << "\n";
            setColor(CLR_NORMAL);
            if (trainingStatus_ == 2) {
                setColor(CLR_SUCCESS);
                cout << "\n  *** ПОЗДРАВЛЯЕМ! Заявка одобрена!\n";
                cout << "  Тел.: +375 (29) 123-45-67 (учебный центр)\n";
                setColor(CLR_NORMAL);
            }
        }
    }

    void Stewardess::editProfile() {
        cls(); setColor(CLR_TITLE); cout << "\n  РЕДАКТИРОВАНИЕ ПРОФИЛЯ СТЮАРДЕССЫ\n"; printLine(62, '-');
        setColor(CLR_HINT); cout << "  (Enter — оставить текущее)\n\n"; setColor(CLR_NORMAL);
        string v;

        setColor(CLR_INPUT); cout << "  ФИО [" << fio_ << "]: "; setColor(CLR_NORMAL); getline(cin, v);
        if (v.empty()) { setColor(CLR_HINT); cout << "  (Сохранено без изменений)\n"; }
        else {
            bool ok = true; for (char c : v) if (!isNameChar((unsigned char)c)) { ok = false; break; }
            if (ok) { fio_ = v; setColor(CLR_SUCCESS); cout << "  (ФИО изменено)\n"; }
            else { setColor(CLR_ERROR); cout << "  (Ошибка, не изменено)\n"; }
        }
        setColor(CLR_NORMAL);

        setColor(CLR_INPUT); cout << "  Телефон [" << phone_ << "]: "; setColor(CLR_NORMAL); getline(cin, v);
        if (v.empty()) { setColor(CLR_HINT); cout << "  (Сохранено без изменений)\n"; }
        else { phone_ = v; setColor(CLR_SUCCESS); cout << "  (Телефон изменён)\n"; }
        setColor(CLR_NORMAL);

        setColor(CLR_INPUT); cout << "  Email [" << email_ << "]: "; setColor(CLR_NORMAL); getline(cin, v);
        if (v.empty()) { setColor(CLR_HINT); cout << "  (Сохранено без изменений)\n"; }
        else {
            if (v.find('@') != string::npos) { email_ = v; setColor(CLR_SUCCESS); cout << "  (Email изменён)\n"; }
            else { setColor(CLR_ERROR); cout << "  (Ошибка, не изменено)\n"; }
        }
        setColor(CLR_NORMAL);

        setColor(CLR_INPUT); cout << "  Возраст [" << age_ << "]: "; setColor(CLR_NORMAL); getline(cin, v);
        if (v.empty()) { setColor(CLR_HINT); cout << "  (Сохранено без изменений)\n"; }
        else {
            istringstream iss(v); int nv; char l;
            if ((iss >> nv) && !(iss >> l) && nv >= 18 && nv <= 120) { age_ = nv; setColor(CLR_SUCCESS); cout << "  (Возраст изменён)\n"; }
            else { setColor(CLR_ERROR); cout << "  (Ошибка, не изменено)\n"; }
        }
        setColor(CLR_NORMAL);

        setColor(CLR_INPUT); cout << "  Стаж [" << experience_ << "]: "; setColor(CLR_NORMAL); getline(cin, v);
        if (v.empty()) { setColor(CLR_HINT); cout << "  (Сохранено без изменений)\n"; }
        else {
            istringstream iss(v); int nv; char l;
            if ((iss >> nv) && !(iss >> l) && nv >= 0 && nv <= 60) { experience_ = nv; setColor(CLR_SUCCESS); cout << "  (Стаж изменён)\n"; }
            else { setColor(CLR_ERROR); cout << "  (Ошибка, не изменено)\n"; }
        }
        setColor(CLR_NORMAL);

        cout << "\n"; waitKey();
    }

    void Stewardess::showMenu(AirportSystem& sys) { sys.stewardessMenu(this); }

    Dispatcher::Dispatcher() : education_(1) { role_ = 3; }

    void Dispatcher::displayInfo() const {
        cout << "\n";
        setColor(CLR_INFO); cout << "  ФИО:        "; setColor(CLR_NORMAL); cout << fio_ << "\n";
        setColor(CLR_INFO); cout << "  Логин:      "; setColor(CLR_NORMAL); cout << login_ << "\n";
        setColor(CLR_INFO); cout << "  Email:      "; setColor(CLR_NORMAL); cout << email_ << "\n";
        setColor(CLR_INFO); cout << "  Телефон:    "; setColor(CLR_NORMAL); cout << phone_ << "\n";
        setColor(CLR_INFO); cout << "  Возраст:    "; setColor(CLR_NORMAL); cout << age_ << "\n";
        setColor(CLR_INFO); cout << "  Образование:"; setColor(CLR_NORMAL); cout << " " << getEducationName(education_) << "\n";
        displayEmployeePart();
    }

    void Dispatcher::editProfile() {
        cls(); setColor(CLR_TITLE); cout << "\n  РЕДАКТИРОВАНИЕ ПРОФИЛЯ ДИСПЕТЧЕРА\n"; printLine(62, '-');
        setColor(CLR_HINT); cout << "  (Enter — оставить текущее)\n\n"; setColor(CLR_NORMAL);
        string v;

        setColor(CLR_INPUT); cout << "  ФИО [" << fio_ << "]: "; setColor(CLR_NORMAL); getline(cin, v);
        if (v.empty()) { setColor(CLR_HINT); cout << "  (Сохранено без изменений)\n"; }
        else {
            bool ok = true; for (char c : v) if (!isNameChar((unsigned char)c)) { ok = false; break; }
            if (ok) { fio_ = v; setColor(CLR_SUCCESS); cout << "  (ФИО изменено)\n"; }
            else { setColor(CLR_ERROR); cout << "  (Ошибка, не изменено)\n"; }
        }
        setColor(CLR_NORMAL);

        setColor(CLR_INPUT); cout << "  Телефон [" << phone_ << "]: "; setColor(CLR_NORMAL); getline(cin, v);
        if (v.empty()) { setColor(CLR_HINT); cout << "  (Сохранено без изменений)\n"; }
        else { phone_ = v; setColor(CLR_SUCCESS); cout << "  (Телефон изменён)\n"; }
        setColor(CLR_NORMAL);

        setColor(CLR_INPUT); cout << "  Email [" << email_ << "]: "; setColor(CLR_NORMAL); getline(cin, v);
        if (v.empty()) { setColor(CLR_HINT); cout << "  (Сохранено без изменений)\n"; }
        else {
            if (v.find('@') != string::npos) { email_ = v; setColor(CLR_SUCCESS); cout << "  (Email изменён)\n"; }
            else { setColor(CLR_ERROR); cout << "  (Ошибка, не изменено)\n"; }
        }
        setColor(CLR_NORMAL);

        setColor(CLR_INPUT); cout << "  Возраст [" << age_ << "]: "; setColor(CLR_NORMAL); getline(cin, v);
        if (v.empty()) { setColor(CLR_HINT); cout << "  (Сохранено без изменений)\n"; }
        else {
            istringstream iss(v); int nv; char l;
            if ((iss >> nv) && !(iss >> l) && nv >= 18 && nv <= 120) { age_ = nv; setColor(CLR_SUCCESS); cout << "  (Возраст изменён)\n"; }
            else { setColor(CLR_ERROR); cout << "  (Ошибка, не изменено)\n"; }
        }
        setColor(CLR_NORMAL);

        setColor(CLR_INPUT); cout << "  Стаж [" << experience_ << "]: "; setColor(CLR_NORMAL); getline(cin, v);
        if (v.empty()) { setColor(CLR_HINT); cout << "  (Сохранено без изменений)\n"; }
        else {
            istringstream iss(v); int nv; char l;
            if ((iss >> nv) && !(iss >> l) && nv >= 0 && nv <= 60) { experience_ = nv; setColor(CLR_SUCCESS); cout << "  (Стаж изменён)\n"; }
            else { setColor(CLR_ERROR); cout << "  (Ошибка, не изменено)\n"; }
        }
        setColor(CLR_NORMAL);

        setColor(CLR_INPUT); cout << "  Образование (1-сред, 2-высш) [" << education_ << "]: "; setColor(CLR_NORMAL); getline(cin, v);
        if (v.empty()) { setColor(CLR_HINT); cout << "  (Сохранено без изменений)\n"; }
        else {
            istringstream iss(v); int nv; char l;
            if ((iss >> nv) && !(iss >> l) && nv >= 1 && nv <= 2) { education_ = nv; setColor(CLR_SUCCESS); cout << "  (Образование изменено)\n"; }
            else { setColor(CLR_ERROR); cout << "  (Ошибка, не изменено)\n"; }
        }
        setColor(CLR_NORMAL);

        cout << "\n"; waitKey();
    }

    void Dispatcher::showMenu(AirportSystem& sys) { sys.dispatcherMenu(this); }

    Admin::Admin() : education_(2), mainAdmin_(false) { role_ = 4; }

    void Admin::displayInfo() const {
        cout << "\n";
        setColor(CLR_INFO); cout << "  ФИО:        "; setColor(CLR_NORMAL); cout << fio_ << "\n";
        setColor(CLR_INFO); cout << "  Логин:      "; setColor(CLR_NORMAL); cout << login_ << "\n";
        setColor(CLR_INFO); cout << "  Email:      "; setColor(CLR_NORMAL); cout << email_ << "\n";
        setColor(CLR_INFO); cout << "  Телефон:    "; setColor(CLR_NORMAL); cout << phone_ << "\n";
        setColor(CLR_INFO); cout << "  Должность:  "; setColor(CLR_NORMAL); cout << position_ << "\n";
        setColor(CLR_INFO); cout << "  Образование:"; setColor(CLR_NORMAL); cout << " " << getEducationName(education_) << "\n";
        displayEmployeePart();
        if (mainAdmin_) { setColor(CLR_SUCCESS); cout << "  * Главный администратор\n"; setColor(CLR_NORMAL); }
    }

    void Admin::editProfile() {
        cls(); setColor(CLR_TITLE); cout << "\n  РЕДАКТИРОВАНИЕ ПРОФИЛЯ АДМИНА\n"; printLine(62, '-');
        setColor(CLR_HINT); cout << "  (Enter — оставить текущее)\n\n"; setColor(CLR_NORMAL);
        string v;

        setColor(CLR_INPUT); cout << "  ФИО [" << fio_ << "]: "; setColor(CLR_NORMAL); getline(cin, v);
        if (v.empty()) { setColor(CLR_HINT); cout << "  (Сохранено без изменений)\n"; }
        else {
            bool ok = true; for (char c : v) if (!isNameChar((unsigned char)c)) { ok = false; break; }
            if (ok) { fio_ = v; setColor(CLR_SUCCESS); cout << "  (ФИО изменено)\n"; }
            else { setColor(CLR_ERROR); cout << "  (Ошибка, не изменено)\n"; }
        }
        setColor(CLR_NORMAL);

        setColor(CLR_INPUT); cout << "  Телефон [" << phone_ << "]: "; setColor(CLR_NORMAL); getline(cin, v);
        if (v.empty()) { setColor(CLR_HINT); cout << "  (Сохранено без изменений)\n"; }
        else { phone_ = v; setColor(CLR_SUCCESS); cout << "  (Телефон изменён)\n"; }
        setColor(CLR_NORMAL);

        setColor(CLR_INPUT); cout << "  Email [" << email_ << "]: "; setColor(CLR_NORMAL); getline(cin, v);
        if (v.empty()) { setColor(CLR_HINT); cout << "  (Сохранено без изменений)\n"; }
        else {
            if (v.find('@') != string::npos) { email_ = v; setColor(CLR_SUCCESS); cout << "  (Email изменён)\n"; }
            else { setColor(CLR_ERROR); cout << "  (Ошибка, не изменено)\n"; }
        }
        setColor(CLR_NORMAL);

        setColor(CLR_INPUT); cout << "  Возраст [" << age_ << "]: "; setColor(CLR_NORMAL); getline(cin, v);
        if (v.empty()) { setColor(CLR_HINT); cout << "  (Сохранено без изменений)\n"; }
        else {
            istringstream iss(v); int nv; char l;
            if ((iss >> nv) && !(iss >> l) && nv >= 18 && nv <= 120) { age_ = nv; setColor(CLR_SUCCESS); cout << "  (Возраст изменён)\n"; }
            else { setColor(CLR_ERROR); cout << "  (Ошибка, не изменено)\n"; }
        }
        setColor(CLR_NORMAL);

        setColor(CLR_INPUT); cout << "  Должность [" << position_ << "]: "; setColor(CLR_NORMAL); getline(cin, v);
        if (v.empty()) { setColor(CLR_HINT); cout << "  (Сохранено без изменений)\n"; }
        else { position_ = v; setColor(CLR_SUCCESS); cout << "  (Должность изменена)\n"; }
        setColor(CLR_NORMAL);

        setColor(CLR_INPUT); cout << "  Образование (1-сред, 2-высш) [" << education_ << "]: "; setColor(CLR_NORMAL); getline(cin, v);
        if (v.empty()) { setColor(CLR_HINT); cout << "  (Сохранено без изменений)\n"; }
        else {
            istringstream iss(v); int nv; char l;
            if ((iss >> nv) && !(iss >> l) && nv >= 1 && nv <= 2) { education_ = nv; setColor(CLR_SUCCESS); cout << "  (Образование изменено)\n"; }
            else { setColor(CLR_ERROR); cout << "  (Ошибка, не изменено)\n"; }
        }
        setColor(CLR_NORMAL);

        cout << "\n"; waitKey();
    }

    void Admin::showMenu(AirportSystem& sys) { sys.adminMenu(this); }

    unique_ptr<User> UserFactory::create(int role) {
        switch (role) {
        case 0: return make_unique<Client>();
        case 1: return make_unique<Pilot>();
        case 2: return make_unique<Stewardess>();
        case 3: return make_unique<Dispatcher>();
        case 4: return make_unique<Admin>();
        default: throw ValidationException("неизвестная роль " + to_string(role));
        }
    }

} // namespace airport