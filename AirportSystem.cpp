#define _CRT_SECURE_NO_WARNINGS
#include "AirportSystem.h"
#include "Utils.h"
#include "Exceptions.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <iostream>
#include <windows.h>
#include <ctime>

using namespace std;

namespace {
    inline string nowDateTime() {
        time_t t = time(nullptr);
        tm* lt = localtime(&t);
        char buf[32];
        strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M", lt);
        return buf;
    }
}

namespace airport {

    AirportSystem& AirportSystem::getInstance() {
        static AirportSystem instance;
        return instance;
    }

    AirportSystem::AirportSystem() {
        initDefaultFiles();
        loadData();
        ensureDemoData();
    }

    void AirportSystem::splitByPipe(const string& line, vector<string>& parts) const {
        parts.clear(); size_t start = 0;
        while (true) {
            size_t pos = line.find('|', start);
            if (pos == string::npos) { parts.push_back(line.substr(start)); break; }
            parts.push_back(line.substr(start, pos - start)); start = pos + 1;
        }
    }

    bool AirportSystem::fileEmpty(const char* name) {
        ifstream f(name); if (!f.good()) return true;
        string line; if (!getline(f, line)) return true;
        return line.empty();
    }

    int AirportSystem::safeStoi(const string& s, int def) {
        if (s.empty()) return def;
        try { return stoi(s); }
        catch (...) { return def; }
    }

    double AirportSystem::safeStod(const string& s, double def) {
        if (s.empty()) return def;
        try { return stod(s); }
        catch (...) { return def; }
    }

    int AirportSystem::getAircraftCapacity(const string& model) const {
        for (size_t i = 0; i < aircrafts_.size(); i++)
            if (aircrafts_.at(i)->getModel() == model) return aircrafts_.at(i)->getCapacity();
        return 200;
    }

    int AirportSystem::getOccupiedSeats(const string& fn) const {
        int c = 0;
        tickets_.forEach([&](const Ticket& t) {
            if (t.isActive() && t.getFlightNumber() == fn && (t.getStatus() == 0 || t.getStatus() == 1)) c++;
            });
        return c;
    }

    User* AirportSystem::findUser(const string& login) {
        const string key = toLowerStr(login);
        return users_.find([&](const User& u) { return toLowerStr(u.getLogin()) == key && u.isActive(); });
    }

    Flight* AirportSystem::findFlight(const string& fn) {
        return flights_.find([&](const Flight& f) { return f.getFlightNumber() == fn; });
    }

    Ticket* AirportSystem::findTicket(int id) {
        return tickets_.find([&](const Ticket& t) { return t.getId() == id && t.isActive(); });
    }

    bool AirportSystem::loginExists(const string& lg) {
        string lgLow = toLowerStr(lg);
        return users_.find([&](const User& u) {
            return toLowerStr(u.getLogin()) == lgLow && u.isActive();
            }) != nullptr;
    }

    bool AirportSystem::isCrewBusyAt(const string& login, const string& flightNumber,
        const string& dep, const string& arr) const {
        bool busy = false;
        flights_.forEach([&](const Flight& other) {
            if (other.getFlightNumber() == flightNumber) return;
            if (!(other.getDepartureTime() < arr && dep < other.getArrivalTime())) return;
            if (other.hasCrew(login)) busy = true;
            });
        return busy;
    }

    bool AirportSystem::isAircraftBusyAt(const string& model, const string& flightNumber,
        const string& dep, const string& arr) const {
        bool busy = false;
        flights_.forEach([&](const Flight& other) {
            if (other.getFlightNumber() == flightNumber) return;
            if (other.getAircraftModel() != model) return;
            if (!(other.getDepartureTime() < arr && dep < other.getArrivalTime())) return;
            busy = true;
            });
        return busy;
    }

    void AirportSystem::saveUsers() {
        ofstream fu(FILE_USERS);
        if (!fu) throw FileException("не удалось открыть users.txt");
        users_.forEach([&](const User& u) {
            if (!u.isActive()) return;
            fu << u.getRole() << "|" << u.getLogin() << "|" << u.getPasswordHash() << "|"
                << u.getFio() << "|" << u.getEmail() << "|" << u.getPhone() << "|"
                << u.getAge() << "|" << (u.isActive() ? 1 : 0) << "|" << (u.isApproved() ? 1 : 0)
                << "|" << u.getAboutInfo();
            if (u.getRole() == 0) {
                const Client* c = dynamic_cast<const Client*>(&u);
                string cards;
                if (c) for (size_t i = 0; i < c->getCards().size(); ++i) {
                    if (i) cards += ";";
                    cards += c->getCards()[i].number + "~" + c->getCards()[i].cvv + "~" + c->getCards()[i].expiry;
                }
                fu << "|" << (c ? c->getGender() : 1) << "|" << cards;
            }
            else if (u.getRole() == 1) {
                const Pilot* p = dynamic_cast<const Pilot*>(&u);
                fu << "|" << (p ? p->getEducation() : 1) << "|" << (p ? p->getExperience() : 0);
            }
            else if (u.getRole() == 2) {
                const Stewardess* st = dynamic_cast<const Stewardess*>(&u);
                fu << "|" << (st ? st->getExperience() : 0) << "|" << (st ? st->getTrainingStatus() : 0);
            }
            else if (u.getRole() == 3) {
                const Dispatcher* d = dynamic_cast<const Dispatcher*>(&u);
                fu << "|" << (d ? d->getEducation() : 1) << "|" << (d ? d->getExperience() : 0);
            }
            else if (u.getRole() == 4) {
                const Admin* ad = dynamic_cast<const Admin*>(&u);
                fu << "|" << (ad ? ad->getEducation() : 2) << "|"
                    << (ad ? ad->getPosition() : "") << "|" << (ad && ad->isMainAdmin() ? 1 : 0);
            }
            fu << "\n";
            });
        if (fu.bad()) throw FileException("сбой записи users.txt");
    }

    void AirportSystem::saveFlights() {
        ofstream ff(FILE_FLIGHTS);
        if (!ff) throw FileException("не удалось открыть flights.txt");
        flights_.forEach([&](const Flight& f) {
            ff << f.getFlightNumber() << "|" << f.getOrigin() << "|" << f.getDestination() << "|"
                << f.getDepartureTime() << "|" << f.getArrivalTime() << "|" << f.getAircraftModel() << "|"
                << f.getStatus() << "|" << fixed << setprecision(2) << f.getBasePrice() << "|"
                << (f.isApproved() ? 1 : 0) << "|";
            const vector<string>& crew = f.getCrew();
            for (size_t i = 0; i < crew.size(); i++) { if (i > 0) ff << ","; ff << crew[i]; }
            ff << "|" << f.getNotes() << "|" << f.getBusinessSeats() << "|" << f.getEconomySeats() << "\n";
            });
        if (ff.bad()) throw FileException("сбой записи flights.txt");
    }

    void AirportSystem::saveTickets() {
        ofstream ft(FILE_TICKETS);
        if (!ft) throw FileException("не удалось открыть tickets.txt");
        tickets_.forEach([&](const Ticket& t) {
            ft << t.getId() << "|" << t.getClientLogin() << "|" << t.getFlightNumber() << "|"
                << t.getSeat() << "|" << fixed << setprecision(2) << t.getPrice() << "|"
                << t.getStatus() << "|" << (t.isActive() ? 1 : 0) << "|"
                << t.getCancellationReason() << "|" << (t.isCancellationNoticeShown() ? 1 : 0) << "|"
                << t.getServiceClass() << "|" << t.getMealType() << "|" << t.getBaggageType() << "|"
                << fixed << setprecision(2) << t.getFarePrice() << "|" << t.getMealPrice() << "|" << t.getBaggagePrice() << "\n";
            });
        if (ft.bad()) throw FileException("сбой записи tickets.txt");
    }

    void AirportSystem::saveAircraft() {
        ofstream fa(FILE_AIRCRAFT);
        if (!fa) throw FileException("не удалось открыть aircraft.txt");
        aircrafts_.forEach([&](const Aircraft& a) {
            fa << a.getModel() << "|" << a.getCapacity() << "|" << a.getTailNumber() << "|" << (a.isAvailable() ? 1 : 0)
                << "|" << a.getBusinessSeats() << "|" << a.getEconomySeats() << "\n";
            });
        if (fa.bad()) throw FileException("сбой записи aircraft.txt");
    }

    void AirportSystem::saveData() {
        try { saveUsers(); saveFlights(); saveTickets(); saveAircraft(); }
        catch (const FileException& e) {
            setColor(CLR_ERROR); cout << "\n  " << e.what() << "\n"; setColor(CLR_NORMAL);
        }
    }

    void AirportSystem::loadData() {
        users_.clear(); flights_.clear(); tickets_.clear(); aircrafts_.clear();
        nextTicketId_ = 1;

        try {
            ifstream fu(FILE_USERS);
            if (fu.is_open()) {
                string line;
                while (getline(fu, line)) {
                    if (line.empty()) continue;
                    vector<string> p; splitByPipe(line, p);
                    if (p.size() < 9) continue;
                    int role = safeStoi(p[0]);
                    auto u = UserFactory::create(role);
                    u->setLogin(p[1]); u->setPasswordHash(p[2]); u->setFio(p[3]);
                    u->setEmail(p[4]); u->setPhone(p[5]); u->setAge(safeStoi(p[6]));
                    u->setActive(p[7] == "1"); u->setApproved(p[8] == "1");
                    if (p.size() > 9) u->setAboutInfo(p[9]);
                    if (role == 0) {
                        Client* c = dynamic_cast<Client*>(u.get());
                        if (c) {
                            if (p.size() > 10) c->setGender(safeStoi(p[10], 1));
                            if (p.size() > 11 && !p[11].empty()) {
                                stringstream ss(p[11]); string cardStr;
                                while (getline(ss, cardStr, ';')) {
                                    stringstream cs(cardStr); string num, cvv, exp;
                                    getline(cs, num, '~'); getline(cs, cvv, '~'); getline(cs, exp, '~');
                                    if (!num.empty() && !cvv.empty() && !exp.empty()) c->addCard(Card(num, cvv, exp));
                                }
                            }
                        }
                    }
                    else if (role == 1) {
                        Pilot* pi = dynamic_cast<Pilot*>(u.get());
                        if (pi) {
                            const bool legacy = p.size() > 13 && p[10].empty() && p[11].empty();
                            if (legacy) { pi->setEducation(safeStoi(p[12], 1)); pi->setExperience(safeStoi(p[13], 0)); }
                            else { if (p.size() > 10) pi->setEducation(safeStoi(p[10], 1)); if (p.size() > 11) pi->setExperience(safeStoi(p[11], 0)); }
                        }
                    }
                    else if (role == 2) {
                        Stewardess* st = dynamic_cast<Stewardess*>(u.get());
                        if (st) {
                            const bool legacy = p.size() > 14 && p[10].empty() && p[11].empty() && p[12].empty();
                            if (legacy) { st->setExperience(safeStoi(p[13], 0)); st->setTrainingStatus(safeStoi(p[14], 0)); }
                            else { if (p.size() > 10) st->setExperience(safeStoi(p[10], 0)); if (p.size() > 11) st->setTrainingStatus(safeStoi(p[11], 0)); }
                        }
                    }
                    else if (role == 3) {
                        Dispatcher* d = dynamic_cast<Dispatcher*>(u.get());
                        if (d) {
                            const bool legacy = p.size() > 13 && p[10].empty() && p[11].empty();
                            if (legacy) { d->setEducation(safeStoi(p[12], 1)); d->setExperience(safeStoi(p[13], 0)); }
                            else { if (p.size() > 10) d->setEducation(safeStoi(p[10], 1)); if (p.size() > 11) d->setExperience(safeStoi(p[11], 0)); }
                        }
                    }
                    else if (role == 4) {
                        Admin* ad = dynamic_cast<Admin*>(u.get());
                        if (ad) {
                            const bool legacy = p.size() > 15 && p[10].empty() && !p[11].empty();
                            if (legacy) { ad->setEducation(safeStoi(p[11], 2)); ad->setPosition(p[14]); ad->setMainAdmin(p[15] == "1"); }
                            else { if (p.size() > 10) ad->setEducation(safeStoi(p[10], 2)); if (p.size() > 11) ad->setPosition(p[11]); if (p.size() > 12) ad->setMainAdmin(p[12] == "1"); }
                        }
                    }
                    users_.add(std::move(u));
                }
                if (fu.bad()) throw FileException("сбой чтения users.txt");
            }
        }
        catch (const FileException& e) { setColor(CLR_ERROR); cout << "\n  " << e.what() << "\n"; setColor(CLR_NORMAL); throw; }

        try {
            ifstream ff(FILE_FLIGHTS);
            if (ff.is_open()) {
                string line;
                while (getline(ff, line)) {
                    if (line.empty()) continue;
                    vector<string> p; splitByPipe(line, p);
                    if (p.size() < 8) continue;
                    auto f = make_unique<Flight>();
                    if (p.size() == 8) {
                        f->setFlightNumber(p[0]); f->setOrigin("Минск (MSQ)"); f->setDestination(p[1]);
                        f->setDepartureTime(p[2]); f->setArrivalTime(p[3]); f->setAircraftModel(p[4]);
                        f->setStatus(safeStoi(p[5])); f->setBasePrice(safeStod(p[6])); f->setApproved(p[7] == "1");
                    }
                    else {
                        f->setFlightNumber(p[0]); f->setOrigin(p[1]); f->setDestination(p[2]);
                        f->setDepartureTime(p[3]); f->setArrivalTime(p[4]); f->setAircraftModel(p[5]);
                        f->setStatus(safeStoi(p[6])); f->setBasePrice(safeStod(p[7])); f->setApproved(p[8] == "1");
                        if (p.size() > 9 && !p[9].empty()) {
                            stringstream ss(p[9]); string crew;
                            while (getline(ss, crew, ',')) f->addCrew(crew);
                        }
                        if (p.size() > 10) f->setNotes(p[10]);
                        if (p.size() > 12) f->setSeatConfiguration(safeStoi(p[11], -1), safeStoi(p[12], -1));
                    }
                    flights_.add(std::move(f));
                }
                if (ff.bad()) throw FileException("сбой чтения flights.txt");
            }
        }
        catch (const FileException& e) { setColor(CLR_ERROR); cout << "\n  " << e.what() << "\n"; setColor(CLR_NORMAL); throw; }

        try {
            ifstream ft(FILE_TICKETS);
            if (ft.is_open()) {
                string line;
                while (getline(ft, line)) {
                    if (line.empty()) continue;
                    vector<string> p; splitByPipe(line, p);
                    if (p.size() < 7) continue;
                    auto t = make_unique<Ticket>();
                    t->setId(safeStoi(p[0])); t->setClientLogin(p[1]); t->setFlightNumber(p[2]);
                    t->setSeat(safeStoi(p[3])); t->setPrice(safeStod(p[4]));
                    t->setStatus(safeStoi(p[5])); t->setActive(p[6] == "1");
                    if (p.size() > 7) t->setCancellationReason(safeStoi(p[7]));
                    if (p.size() > 8) t->setCancellationNoticeShown(p[8] == "1");
                    if (p.size() > 9) t->setServiceClass(safeStoi(p[9]));
                    if (p.size() > 10) t->setMealType(safeStoi(p[10]));
                    if (p.size() > 11) t->setBaggageType(safeStoi(p[11]));
                    if (p.size() > 12) t->setFarePrice(safeStod(p[12]));
                    if (p.size() > 13) t->setMealPrice(safeStod(p[13]));
                    if (p.size() > 14) t->setBaggagePrice(safeStod(p[14]));
                    if (t->getId() >= nextTicketId_) nextTicketId_ = t->getId() + 1;
                    tickets_.add(std::move(t));
                }
                if (ft.bad()) throw FileException("сбой чтения tickets.txt");
            }
        }
        catch (const FileException& e) { setColor(CLR_ERROR); cout << "\n  " << e.what() << "\n"; setColor(CLR_NORMAL); throw; }

        try {
            ifstream fa(FILE_AIRCRAFT);
            if (fa.is_open()) {
                string line;
                while (getline(fa, line)) {
                    if (line.empty()) continue;
                    vector<string> p; splitByPipe(line, p);
                    if (p.size() < 4) continue;
                    auto a = make_unique<Aircraft>();
                    a->setModel(p[0]); a->setCapacity(safeStoi(p[1], 100));
                    a->setTailNumber(p[2]); a->setAvailable(p[3] == "1");
                    if (p.size() > 5) a->setSeatConfiguration(safeStoi(p[4]), safeStoi(p[5]));
                    else { int b = p.size() > 4 ? safeStoi(p[4]) : (a->getCapacity() / 10); a->setSeatConfiguration(b, a->getCapacity() - b); }
                    aircrafts_.add(std::move(a));
                }
                if (fa.bad()) throw FileException("сбой чтения aircraft.txt");
            }
        }
        catch (const FileException& e) { setColor(CLR_ERROR); cout << "\n  " << e.what() << "\n"; setColor(CLR_NORMAL); throw; }
    }

    void AirportSystem::initDefaultFiles() {
        if (fileEmpty(FILE_USERS)) {
            auto admin = make_unique<Admin>();
            admin->setLogin("admin"); admin->setPasswordHash(hashPassword("admin123"));
            admin->setFio("Главный Администратор"); admin->setEmail("admin@airport.by");
            admin->setPhone("+375000000000"); admin->setAge(30);
            admin->setActive(true); admin->setApproved(true);
            admin->setPosition("Главный администратор"); admin->setEducation(2); admin->setMainAdmin(true);
            admin->setAboutInfo("Главный системный администратор аэропорта.");
            users_.add(std::move(admin)); saveUsers();
        }
        if (fileEmpty(FILE_AIRCRAFT)) {
            auto mk = [](const string& m, int cap, const string& tail) {
                auto a = make_unique<Aircraft>();
                a->setModel(m); a->setCapacity(cap); a->setTailNumber(tail); a->setAvailable(true);
                int business = cap / 10; a->setSeatConfiguration(business, cap - business);
                return a;
                };
            aircrafts_.add(mk("Boeing 737", 180, "EI-ABC"));
            aircrafts_.add(mk("Airbus A320", 160, "EI-XYZ"));
            aircrafts_.add(mk("Boeing 777", 350, "EI-DEF"));
            aircrafts_.add(mk("Embraer E175", 90, "EI-GHI"));
            saveAircraft();
        }
        if (fileEmpty(FILE_FLIGHTS)) {
            auto mk = [](const string& n, const string& o, const string& d, const string& dep,
                const string& arr, const string& ac, double p) {
                    auto f = make_unique<Flight>();
                    f->setFlightNumber(n); f->setOrigin(o); f->setDestination(d);
                    f->setDepartureTime(dep); f->setArrivalTime(arr); f->setAircraftModel(ac);
                    f->setStatus(0); f->setBasePrice(p); f->setApproved(true);
                    return f;
                };
            flights_.add(mk("FL001", "Минск (MSQ)", "Москва (SVO)", "2026-12-01 10:00", "2026-12-01 12:30", "Boeing 737", 5500.0));
            flights_.add(mk("FL002", "Минск (MSQ)", "Стамбул (IST)", "2026-12-01 14:00", "2026-12-01 17:30", "Airbus A320", 8500.0));
            flights_.add(mk("FL003", "Минск (MSQ)", "Дубай (DXB)", "2026-12-02 09:15", "2026-12-02 15:45", "Boeing 777", 12500.0));
            flights_.add(mk("FL004", "Минск (MSQ)", "Ереван (EVN)", "2026-12-02 16:00", "2026-12-02 19:30", "Embraer E175", 7200.0));
            flights_.add(mk("FL005", "Минск (MSQ)", "Ташкент (TAS)", "2026-12-03 08:00", "2026-12-03 13:00", "Boeing 737", 9500.0));
            saveFlights();
        }
        if (fileEmpty(FILE_TICKETS)) saveTickets();
    }

    void AirportSystem::ensureDemoData() {
        if (flights_.empty()) initDefaultFiles();
        if (aircrafts_.empty()) initDefaultFiles();
    }

    void AirportSystem::selectCrew(Flight* f) {
        vector<string> pilots;
        int pidx = 1;
        setColor(CLR_TITLE); cout << "\n  --- ДОСТУПНЫЕ ПИЛОТЫ ---\n"; setColor(CLR_NORMAL);
        users_.forEach([&](const User& u) {
            if (!u.isActive() || u.getRole() != 1 || !u.isApproved()) return;
            if (isCrewBusyAt(u.getLogin(), f->getFlightNumber(), f->getDepartureTime(), f->getArrivalTime())) {
                setColor(CLR_HINT);
                cout << "  - " << u.getFio() << " — занят\n";
                setColor(CLR_NORMAL);
                return;
            }
            pilots.push_back(u.getLogin());
            cout << "  " << pidx++ << ") " << u.getFio() << "\n";
            });
        if (pilots.empty()) {
            cout << "  Нет доступных пилотов.\n";
        }
        else {
            cout << "\n  Введите номера пилотов через запятую (Enter - пропустить): ";
            string s; getline(cin, s);
            vector<string> selected;
            stringstream ss(s); string token;
            while (getline(ss, token, ',')) {
                istringstream iss(token); int num; char l;
                if ((iss >> num) && !(iss >> l) && num >= 1 && num <= (int)pilots.size()) {
                    string login = pilots[num - 1];
                    bool dup = false;
                    for (const string& sp : selected) if (sp == login) { dup = true; break; }
                    if (dup) { setColor(CLR_HINT); cout << "  [!] Уже добавлен\n"; setColor(CLR_NORMAL); continue; }
                    selected.push_back(login);
                }
            }
            for (const string& p : selected) f->addCrew(p);
        }

        vector<string> stews;
        int sidx = 1;
        setColor(CLR_TITLE); cout << "\n  --- ДОСТУПНЫЕ СТЮАРДЕССЫ ---\n"; setColor(CLR_NORMAL);
        users_.forEach([&](const User& u) {
            if (!u.isActive() || u.getRole() != 2 || !u.isApproved()) return;
            Stewardess* st = dynamic_cast<Stewardess*>(const_cast<User*>(&u));
            if (!st || st->getExperience() <= 0) return;
            if (isCrewBusyAt(u.getLogin(), f->getFlightNumber(), f->getDepartureTime(), f->getArrivalTime())) {
                setColor(CLR_HINT);
                cout << "  - " << u.getFio() << " — занята\n";
                setColor(CLR_NORMAL);
                return;
            }
            stews.push_back(u.getLogin());
            cout << "  " << sidx++ << ") " << u.getFio() << "\n";
            });
        if (stews.empty()) {
            cout << "  Нет доступных стюардесс.\n";
        }
        else {
            cout << "\n  Введите номера стюардесс через запятую (Enter - пропустить): ";
            string s; getline(cin, s);
            vector<string> selected;
            stringstream ss(s); string token;
            while (getline(ss, token, ',')) {
                istringstream iss(token); int num; char l;
                if ((iss >> num) && !(iss >> l) && num >= 1 && num <= (int)stews.size()) {
                    string login = stews[num - 1];
                    bool dup = false;
                    for (const string& sp : selected) if (sp == login) { dup = true; break; }
                    if (dup) { setColor(CLR_HINT); cout << "  [!] Уже добавлена\n"; setColor(CLR_NORMAL); continue; }
                    selected.push_back(login);
                }
            }
            for (const string& p : selected) f->addCrew(p);
        }
        saveData();
    }

    void AirportSystem::saveReceipt(int ticketId) {
        Ticket* t = findTicket(ticketId);
        if (!t) return;
        Flight* f = findFlight(t->getFlightNumber());
        User* u = findUser(t->getClientLogin());
        if (!f) return;

        ofstream rec("receipts.txt", ios::app);
        if (!rec) {
            setColor(CLR_ERROR); cout << "\n  [!] Не удалось сохранить квитанцию\n"; setColor(CLR_NORMAL);
            return;
        }
        rec << "\n";
        rec << "==============================================\n";
        rec << "          КВИТАНЦИЯ / МАРШРУТНЫЙ ЛИСТ         \n";
        rec << "==============================================\n";
        rec << "Билет №        : " << t->getId() << "\n";
        rec << "Дата оформления: " << nowDateTime() << "\n\n";
        rec << "КЛИЕНТ:\n";
        rec << "  ФИО    : " << (u ? u->getFio() : t->getClientLogin()) << "\n";
        rec << "  Логин  : " << t->getClientLogin() << "\n";
        if (u) rec << "  Телефон: " << u->getPhone() << "\n";
        if (u) rec << "  Email  : " << u->getEmail() << "\n";
        rec << "\nРЕЙС:\n";
        rec << "  Номер  : " << f->getFlightNumber() << "\n";
        rec << "  Откуда : " << f->getOrigin() << "\n";
        rec << "  Куда   : " << f->getDestination() << "\n";
        rec << "  Вылет  : " << f->getDepartureTime() << "\n";
        rec << "  Прилёт : " << f->getArrivalTime() << "\n";
        rec << "  Самолёт: " << f->getAircraftModel() << "\n";
        rec << "  Место  : " << t->getSeat() << "\n";
        rec << "  Класс  : " << (t->getServiceClass() == 1 ? "Бизнес" : "Стандарт (эконом)") << "\n";
        rec << "  Тариф  : " << t->getFarePrice() << " BYN\n";
        rec << "  Питание: " << (t->getMealType() == 0 ? "Без питания" : t->getMealType() == 1 ? "Стандартное меню" : t->getMealType() == 2 ? "Вегетарианское меню" : "Детское/диетическое меню") << " (" << t->getMealPrice() << " BYN)\n";
        rec << "  Багаж  : " << (t->getBaggageType() == 0 ? "Ручная кладь до 10 кг" : t->getBaggageType() == 1 ? "До 23 кг" : "До 32 кг") << " (" << t->getBaggagePrice() << " BYN)\n\n";
        rec << "СТОИМОСТЬ      : " << fixed << setprecision(2) << t->getPrice() << " BYN\n";
        rec << "СТАТУС         : " << getTicketStatusName(t->getStatus()) << "\n";
        rec << "==============================================\n";
        rec.close();
    }

    void AirportSystem::registerUser(int role) {
        cls(); setColor(CLR_SUCCESS);
        cout << "\n"; printLine(62, '=');
        cout << "  РЕГИСТРАЦИЯ (" << getRoleName(role) << ")\n"; printLine(62, '=');
        setColor(CLR_NORMAL); cout << "\n";
        auto u = UserFactory::create(role);
        string lg;
        while (true) {
            lg = inputStr("Логин");
            try {
                if (lg.empty()) throw ValidationException("логин пуст");
                if (!isValidLogin(lg)) throw ValidationException("только латиница, цифры, _");
                if (loginExists(lg)) throw DuplicateException("логин " + lg);
                if (role == 4 && toLowerStr(lg) == "admin") throw ValidationException("логин зарезервирован");
                break;
            }
            catch (const AirportException& e) {
                setColor(CLR_ERROR); cout << "  " << e.what() << "\n"; setColor(CLR_NORMAL);
            }
        }
        u->setLogin(lg);
        while (true) {
            setColor(CLR_INPUT); cout << "  Пароль: "; setColor(CLR_NORMAL);
            string p1 = inputPassword();
            setColor(CLR_INPUT); cout << "  Подтвердите: "; setColor(CLR_NORMAL);
            string p2 = inputPassword();
            if (p1.empty()) { setColor(CLR_ERROR); cout << "  Пустой пароль.\n"; setColor(CLR_NORMAL); continue; }
            if (p1 != p2) { setColor(CLR_ERROR); cout << "  Не совпадают.\n"; setColor(CLR_NORMAL); continue; }
            u->setPasswordHash(hashPassword(p1)); break;
        }
        u->setFio(inputOnlyLetters("ФИО"));
        u->setAge(safeInput<int>("Возраст", 18, 120));

        if (role != 0) {
            cout << "  Расскажите о себе (любая информация для одобрения заявки, Enter - пропустить): ";
            string about; getline(cin, about);
            if (!about.empty()) u->setAboutInfo(about);
        }

        if (role == 1) {
            dynamic_cast<Pilot*>(u.get())->setExperience(safeInput<int>("Стаж (лет)", 0, 60));
            int edu = safeInput<int>("Образование (1-сред,2-высш)", 1, 2);
            if (edu == 1) { setColor(CLR_ERROR); cout << "\n  [!] Вы не можете быть пилотом. Требуется высшее.\n"; setColor(CLR_NORMAL); waitKey(); return; }
            dynamic_cast<Pilot*>(u.get())->setEducation(edu);
            u->setPhone(inputPhone("Телефон"));
            u->setEmail(inputEmail("Email"));
            u->setApproved(false);
        }
        else if (role == 2) {
            int exp = safeInput<int>("Стаж (лет, 0 если нет)", 0, 60);
            auto* s = dynamic_cast<Stewardess*>(u.get());
            s->setExperience(exp);
            if (exp == 0) {
                setColor(CLR_ERROR);
                cout << "\n  [!] ОШИБКА: без опыта нельзя быть стюардессой.\n"; setColor(CLR_NORMAL);
                cout << "\n  Подать заявку на обучение? (1-Да, 0-Нет): ";
                int ch = safeInput<int>("Выбор", 0, 1);
                if (ch == 0) { setColor(CLR_HINT); cout << "  Отменено.\n"; setColor(CLR_NORMAL); waitKey(); return; }
                s->setTrainingStatus(1);
            }
            u->setPhone(inputPhone("Телефон"));
            u->setEmail(inputEmail("Email"));
            u->setApproved(false);
        }
        else if (role == 3) {
            dynamic_cast<Dispatcher*>(u.get())->setExperience(safeInput<int>("Стаж (лет)", 0, 60));
            int edu = safeInput<int>("Образование (1-сред,2-высш)", 1, 2);
            if (edu == 1) { setColor(CLR_ERROR); cout << "\n  [!] Требуется высшее.\n"; setColor(CLR_NORMAL); waitKey(); return; }
            dynamic_cast<Dispatcher*>(u.get())->setEducation(edu);
            u->setPhone(inputPhone("Телефон"));
            u->setEmail(inputEmail("Email"));
            u->setApproved(false);
        }
        else if (role == 4) {
            auto* a = dynamic_cast<Admin*>(u.get());
            a->setPosition(inputOnlyLetters("Должность"));
            int edu = safeInput<int>("Образование (1-сред,2-высш)", 1, 2);
            if (edu == 1) { setColor(CLR_ERROR); cout << "\n  [!] Требуется высшее.\n"; setColor(CLR_NORMAL); waitKey(); return; }
            a->setEducation(edu);
            a->setMainAdmin(false);
            u->setPhone(inputPhone("Телефон"));
            u->setEmail(inputEmail("Email"));
            u->setApproved(false);
        }
        else {
            cout << "  Пол (1-муж, 2-жен): ";
            dynamic_cast<Client*>(u.get())->setGender(safeInput<int>("Выберите", 1, 2));
            u->setPhone(inputPhone("Телефон"));
            u->setEmail(inputEmail("Email"));
            u->setApproved(true);

            setColor(CLR_HINT);
            cout << "\n  Данные ваших карт доступны только в вашем личном кабинете.\n";
            cout << "  Желаете добавить карту? (1-Да, 0-Нет): ";
            setColor(CLR_NORMAL);
            if (safeInput<int>("Выбор", 0, 1) == 1) {
                Card newCard = inputCard();
                dynamic_cast<Client*>(u.get())->addCard(newCard);
            }
        }
        u->setActive(true);
        users_.add(std::move(u));
        saveData();
        setColor(CLR_SUCCESS); cout << "\n  [OK] Регистрация успешна!\n";
        setColor(CLR_NORMAL); waitKey();
    }

    User* AirportSystem::login(int role) {
        cls(); setColor(CLR_SUCCESS);
        cout << "\n"; printLine(62, '=');
        cout << "  ВХОД (" << getRoleName(role) << ")\n"; printLine(62, '=');
        setColor(CLR_NORMAL); cout << "\n";
        string lg = inputStr("Логин");
        setColor(CLR_INPUT); cout << "  Пароль: "; setColor(CLR_NORMAL);
        string pass = inputPassword();
        string hash = hashPassword(pass);
        string lgLow = toLowerStr(lg);
        User* found = users_.find([&](const User& u) {
            return toLowerStr(u.getLogin()) == lgLow
                && u.getPasswordHash() == hash && u.isActive();
            });
        try {
            if (!found) throw AuthException("неверный логин или пароль");
            if (found->getRole() != role) throw AuthException("неверная роль");
            if (!found->isApproved()) {
                setColor(CLR_HINT); cout << "\n  Учётная запись ожидает подтверждения.\n";
                setColor(CLR_NORMAL); waitKey(); return nullptr;
            }
        }
        catch (const AirportException& e) {
            setColor(CLR_ERROR); cout << "\n  " << e.what() << "\n"; setColor(CLR_NORMAL);
            waitKey(); return nullptr;
        }

        checkCancelledFlights(found);

        setColor(CLR_SUCCESS); cout << "\n  Добро пожаловать, " << found->getFio() << "!\n";
        setColor(CLR_NORMAL); Sleep(800);
        return found;
    }

    void AirportSystem::checkCancelledFlights(User* u) {
        if (!u) return;
        if (u->getRole() == 0) {
            bool any = false;
            tickets_.forEach([&](const Ticket& t) {
                if (toLowerStr(t.getClientLogin()) != toLowerStr(u->getLogin())) return;
                Flight* f = findFlight(t.getFlightNumber());
                if (!f || f->getStatus() != 4) return;
                if (t.getCancellationReason() != 2 || t.isCancellationNoticeShown()) return;
                any = true;
                setColor(CLR_SUCCESS);
                cout << "\n  Уважаемый(ая) " << u->getFio() << "!\n";
                cout << "  Приносим Вам искренние извинения: Ваш рейс "
                    << f->getFlightNumber() << " (" << f->getOrigin()
                    << " -> " << f->getDestination() << ") был отменён.\n";
                cout << "  Денежные средства в размере " << fixed << setprecision(2)
                    << t.getPrice() << " BYN (билет № " << t.getId() << ")\n";
                cout << "  будут возвращены на Вашу карту в течение 3–5 рабочих дней.\n";
                setColor(CLR_HINT);
                cout << "  Приносим свои извинения за доставленные неудобства.\n";
                setColor(CLR_NORMAL);
                });
            if (any) {
                tickets_.forEachMut([&](Ticket& t) {
                    if (toLowerStr(t.getClientLogin()) == toLowerStr(u->getLogin()) &&
                        t.getCancellationReason() == 2) {
                        Flight* f = findFlight(t.getFlightNumber());
                        if (f && f->getStatus() == 4) t.setCancellationNoticeShown(true);
                    }
                    });
                saveData();
                waitKey();
            }
        }
        else if (u->getRole() == 1 || u->getRole() == 2) {
            bool any = false;
            flights_.forEach([&](const Flight& f) {
                if (f.getStatus() == 4 && f.hasCrew(u->getLogin())) {
                    any = true;
                    setColor(CLR_INFO);
                    cout << "\n  [Сообщение экипажу] Рейс №" << f.getFlightNumber()
                        << " (" << f.getOrigin() << " -> " << f.getDestination()
                        << ") отменён.\n";
                    setColor(CLR_NORMAL);
                }
                });
            if (any) waitKey();
        }
    }

    void AirportSystem::clientMenu(Client* c) {
        while (true) {
            const char* items[] = {
                "Просмотреть доступные рейсы",
                "Купить билет",
                "Отменить покупку",
                "Просмотреть купленные билеты",
                "Мои карты",
                "Редактировать данные профиля",
                "Выход в главное меню"
            };
            int choice = navigateMenu("ЛИЧНЫЙ КАБИНЕТ (КЛИЕНТ)", items, 7, c->getFio().c_str());
            switch (choice) {
            case 0: viewClientFlights(); break;
            case 1: bookTicket(c); break;
            case 2: cancelTicket(c); break;
            case 3: viewMyTickets(c); break;
            case 4: manageCards(c); break;
            case 5: c->editProfile(); saveData(); break;
            case 6: return;
            }
        }
    }

    void AirportSystem::manageCards(Client* c) {
        while (true) {
            cls(); setColor(CLR_TITLE);
            cout << "\n  МОИ КАРТЫ\n"; printLine(62, '=');
            setColor(CLR_HINT); cout << "  Данные ваших карт доступны только в вашем личном кабинете.\n";
            cout << "  Администраторы и другие сотрудники не имеют к ним доступа.\n\n";
            setColor(CLR_NORMAL);
            const auto& cards = c->getCards();
            if (cards.empty()) {
                cout << "  Нет добавленных карт.\n";
            }
            else {
                cout << "  " << left << setw(4) << "№" << setw(24) << "Номер карты" << setw(10) << "Срок" << "\n";
                printLine(62, '-');
                for (size_t i = 0; i < cards.size(); i++) {
                    string maskedCard = "**** **** **** " + cards[i].number.substr(12);
                    cout << "  " << left << setw(4) << i + 1
                        << setw(24) << maskedCard
                        << setw(10) << cards[i].expiry << "\n";
                }
                printLine(62, '-');
            }
            cout << "\n  1) Добавить карту\n";
            if (!cards.empty()) cout << "  2) Удалить карту\n";
            cout << "  0) Назад\n";
            int ch = safeInput<int>("Выбор", 0, cards.empty() ? 1 : 2);
            if (ch == 0) return;

            if (ch == 1) {
                Card newCard = inputCard();
                c->addCard(newCard);
                saveData();
                setColor(CLR_SUCCESS); cout << "  [OK] Карта добавлена.\n"; setColor(CLR_NORMAL);
                waitKey();
            }
            else if (ch == 2) {
                int idx = safeInput<int>("Номер карты для удаления (0-назад)", 0, (int)cards.size());
                if (idx > 0) {
                    cout << "\n  Вы уверены, что хотите удалить карту **** **** **** "
                        << cards[idx - 1].number.substr(12) << "?\n";
                    cout << "  1) Удалить\n";
                    cout << "  2) Отмена\n";
                    int confirm = safeInput<int>("Выбор", 1, 2);
                    if (confirm == 1) {
                        c->removeCard(idx - 1);
                        saveData();
                        setColor(CLR_SUCCESS); cout << "  [OK] Карта удалена.\n"; setColor(CLR_NORMAL);
                    }
                    else {
                        setColor(CLR_HINT); cout << "  Удаление отменено.\n"; setColor(CLR_NORMAL);
                    }
                    waitKey();
                }
            }
        }
    }

    void AirportSystem::viewClientFlights() {
        cls(); setColor(CLR_TITLE);
        cout << "\n  ДОСТУПНЫЕ РЕЙСЫ\n"; printLine(125, '=');
        setColor(CLR_HINT);
        cout << "  " << left
            << setw(4) << "№" << setw(8) << "Рейс"
            << setw(16) << "Откуда" << setw(16) << "Куда"
            << setw(18) << "Вылет" << setw(18) << "Прилёт"
            << setw(14) << "Самолёт"
            << setw(14) << "Свободно" << setw(12) << "Цена (BYN)" << "\n";
        printLine(125, '-');
        setColor(CLR_NORMAL);
        bool found = false; int idx = 1;
        flights_.forEach([&](const Flight& f) {
            if (f.getStatus() >= 2) return;
            found = true;
            int total = getAircraftCapacity(f.getAircraftModel());
            int occ = getOccupiedSeats(f.getFlightNumber());
            int freeS = (total - occ > 0) ? total - occ : 0;
            ostringstream ss; ss << freeS << " из " << total;
            if (freeS == 0) setColor(CLR_ERROR);
            else if (freeS < total / 5) setColor(CLR_INPUT);
            else setColor(CLR_NORMAL);
            cout << "  " << left
                << setw(4) << idx++ << setw(8) << f.getFlightNumber()
                << setw(16) << fmtCol(f.getOrigin(), 16) << setw(16) << fmtCol(f.getDestination(), 16)
                << setw(18) << f.getDepartureTime() << setw(18) << f.getArrivalTime()
                << setw(14) << fmtCol(f.getAircraftModel(), 14)
                << setw(14) << ss.str() << setw(12) << fixed << setprecision(2) << f.getBasePrice() << "\n";
            setColor(CLR_NORMAL);
            });
        printLine(125, '-');
        if (!found) { setColor(CLR_HINT); cout << "  Нет доступных рейсов.\n"; setColor(CLR_NORMAL); }
        waitKey();
    }

    void AirportSystem::bookTicket(Client* c) {
        cls(); setColor(CLR_TITLE);
        cout << "\n  ПОКУПКА БИЛЕТА\n"; printLine(125, '=');
        setColor(CLR_HINT);
        cout << "  " << left
            << setw(4) << "№" << setw(8) << "Рейс"
            << setw(16) << "Откуда" << setw(16) << "Куда"
            << setw(18) << "Вылет" << setw(18) << "Прилёт"
            << setw(14) << "Самолёт"
            << setw(14) << "Свободно" << setw(12) << "Цена (BYN)" << "\n";
        printLine(125, '-');
        setColor(CLR_NORMAL);

        vector<string> avail;
        int idx = 1;
        flights_.forEach([&](const Flight& f) {
            if (f.getStatus() >= 2) return;
            int totalSeats = getAircraftCapacity(f.getAircraftModel());
            int occupied = getOccupiedSeats(f.getFlightNumber());
            int freeSeats = (totalSeats - occupied > 0) ? totalSeats - occupied : 0;
            if (freeSeats <= 0) return;
            avail.push_back(f.getFlightNumber());
            ostringstream ss; ss << freeSeats << " из " << totalSeats;
            if (freeSeats == 0) setColor(CLR_ERROR);
            else if (freeSeats < totalSeats / 5) setColor(CLR_INPUT);
            else setColor(CLR_NORMAL);
            cout << "  " << left
                << setw(4) << idx++ << setw(8) << f.getFlightNumber()
                << setw(16) << fmtCol(f.getOrigin(), 16) << setw(16) << fmtCol(f.getDestination(), 16)
                << setw(18) << f.getDepartureTime() << setw(18) << f.getArrivalTime()
                << setw(14) << fmtCol(f.getAircraftModel(), 14)
                << setw(14) << ss.str() << setw(12) << fixed << setprecision(2) << f.getBasePrice() << "\n";
            setColor(CLR_NORMAL);
            });
        printLine(125, '-');
        if (avail.empty()) {
            setColor(CLR_HINT); cout << "\n  Нет рейсов для покупки.\n"; setColor(CLR_NORMAL);
            waitKey(); return;
        }

        int choice = safeInput<int>("Номер рейса из списка (0 - назад)", 0, (int)avail.size());
        if (choice == 0) return;
        Flight* f = findFlight(avail[choice - 1]);
        if (!f) { setColor(CLR_ERROR); cout << "  Рейс не найден.\n"; setColor(CLR_NORMAL); waitKey(); return; }

        int aircraftBusiness = 0, aircraftEconomy = 0;
        for (size_t i = 0; i < aircrafts_.size(); ++i) {
            Aircraft* a = aircrafts_.at(i);
            if (a && a->getModel() == f->getAircraftModel()) {
                aircraftBusiness = a->getBusinessSeats();
                aircraftEconomy = a->getEconomySeats();
                break;
            }
        }
        int business = f->hasCustomSeatConfiguration() ? f->getBusinessSeats() : aircraftBusiness;
        int economy = f->hasCustomSeatConfiguration() ? f->getEconomySeats() : aircraftEconomy;
        if (business < 0 || economy < 0 || business + economy == 0) {
            business = 0; economy = getAircraftCapacity(f->getAircraftModel());
        }
        if (business < 0 || economy < 0 || business + economy > getAircraftCapacity(f->getAircraftModel())) {
            setColor(CLR_ERROR); cout << "\n  Ошибка компоновки мест рейса. Обратитесь к авиадиспетчеру.\n";
            setColor(CLR_NORMAL); waitKey(); return;
        }

    select_tariff:
        int serviceClass = 0;
        while (serviceClass == 0) {
            cls(); setColor(CLR_TITLE);
            cout << "\n  ВЫБОР ТАРИФА\n"; printLine(76, '=');
            setColor(CLR_NORMAL);
            cout << "  Рейс: " << f->getFlightNumber() << " | " << f->getOrigin()
                << " -> " << f->getDestination() << "\n";
            cout << "  Базовая стоимость: " << fixed << setprecision(2) << f->getBasePrice() << " BYN\n\n";
            setColor(CLR_INFO);
            cout << "  1) Стандарт (эконом)\n";
            cout << "  2) Бизнес-класс\n";
            cout << "  3) Просмотреть информацию о возможных тарифах\n";
            cout << "  0) Выйти из меню покупки билета\n";
            setColor(CLR_NORMAL);
            int tariffChoice = safeInput<int>("Ваш выбор", 0, 3);
            if (tariffChoice == 0) return;
            if (tariffChoice == 3) {
                cls(); setColor(CLR_TITLE);
                cout << "\n  ИНФОРМАЦИЯ О ТАРИФАХ\n"; printLine(78, '=');

                setColor(CLR_INFO);
                cout << "\n  СТАНДАРТ (ЭКОНОМ)\n"; printLine(78, '-');
                setColor(CLR_NORMAL);
                cout << "  • Стоимость: базовая цена рейса — " << fixed << setprecision(2)
                    << f->getBasePrice() << " BYN.\n";
                cout << "  • Комфорт: стандартное место эконом-класса.\n";
                cout << "  • Ручная кладь: до 10 кг включена в стоимость.\n";
                cout << "  • Питание выбирается отдельно: без питания — 0 BYN;\n";
                cout << "    стандартное меню — 15 BYN; вегетарианское — 18 BYN;\n";
                cout << "    детское/диетическое — 15 BYN.\n";
                cout << "  • Багаж выбирается отдельно: до 23 кг — 45 BYN; до 32 кг — 75 BYN.\n";

                setColor(CLR_INFO);
                cout << "\n  БИЗНЕС-КЛАСС\n"; printLine(78, '-');
                setColor(CLR_NORMAL);
                cout << "  • Стоимость: базовая цена рейса × 1,8 — " << fixed << setprecision(2)
                    << (f->getBasePrice() * 1.8) << " BYN.\n";
                cout << "  • Комфорт: повышенный комфорт и место бизнес-класса.\n";
                cout << "  • Питание: включено бесплатно.\n";
                cout << "  • Багаж: до 32 кг включён бесплатно.\n";
                cout << "  • Дополнительная оплата за питание и багаж не взимается.\n";

                setColor(CLR_HINT);
                cout << "\n  ВАЖНО\n"; printLine(78, '-');
                setColor(CLR_NORMAL);
                cout << "  Количество мест каждого класса ограничено компоновкой самолёта/рейса.\n";
                cout << "  После выбора тарифа система покажет занятые места отдельно\n";
                cout << "  для бизнес-класса и стандарта.\n";
                printLine(78, '=');
                waitKey();
                continue;
            }
            if (tariffChoice == 1 && economy == 0) {
                setColor(CLR_ERROR); cout << "\n  В стандартном классе мест нет.\n"; setColor(CLR_NORMAL); waitKey();
                continue;
            }
            if (tariffChoice == 2 && business == 0) {
                setColor(CLR_ERROR); cout << "\n  В бизнес-классе мест нет.\n"; setColor(CLR_NORMAL); waitKey();
                continue;
            }
            serviceClass = tariffChoice;
        }

        const bool isBusiness = serviceClass == 2;
        const int seatMin = isBusiness ? 1 : business + 1;
        const int seatMax = isBusiness ? business : business + economy;
        const double fare = f->getBasePrice() * (isBusiness ? 1.8 : 1.0);

        vector<int> occupiedBusiness, occupiedEconomy;
        tickets_.forEach([&](const Ticket& t) {
            if (!t.isActive() || t.getFlightNumber() != f->getFlightNumber() ||
                (t.getStatus() != 0 && t.getStatus() != 1)) return;
            if (t.getSeat() >= 1 && t.getSeat() <= business) occupiedBusiness.push_back(t.getSeat());
            else if (t.getSeat() > business && t.getSeat() <= business + economy) occupiedEconomy.push_back(t.getSeat());
            });
        sort(occupiedBusiness.begin(), occupiedBusiness.end());
        sort(occupiedEconomy.begin(), occupiedEconomy.end());

        setColor(CLR_TITLE);
        cout << "\n  ВЫБОР МЕСТА — " << (isBusiness ? "БИЗНЕС-КЛАСС" : "СТАНДАРТ (ЭКОНОМ)") << "\n";
        printLine(78, '='); setColor(CLR_NORMAL);
        auto printOccupied = [&](const char* label, int first, int last, const vector<int>& busy) {
            cout << "  " << label << " (" << first << "-" << last << "): ";
            if (first > last) { cout << "мест нет\n"; return; }
            if (busy.empty()) { setColor(CLR_SUCCESS); cout << "занятых мест нет"; setColor(CLR_NORMAL); }
            else {
                setColor(CLR_ERROR);
                for (size_t i = 0; i < busy.size(); ++i) cout << (i ? ", " : "") << busy[i];
                setColor(CLR_NORMAL); cout << " — заняты";
            }
            cout << "\n";
            };
        printOccupied("Бизнес", 1, business, occupiedBusiness);
        printOccupied("Стандарт", business + 1, business + economy, occupiedEconomy);
        const vector<int>& selectedBusy = isBusiness ? occupiedBusiness : occupiedEconomy;
        int seat = 0;
        while (true) {
            seat = safeInput<int>("Номер места (0 - назад к выбору тарифа)", 0, seatMax);
            if (seat == 0) goto select_tariff;
            if (seat < seatMin) {
                setColor(CLR_ERROR); cout << "  Для выбранного класса доступны места " << seatMin << "-" << seatMax << ".\n";
                setColor(CLR_NORMAL); continue;
            }
            if (find(selectedBusy.begin(), selectedBusy.end(), seat) != selectedBusy.end()) {
                setColor(CLR_ERROR); cout << "  Место " << seat << " занято. Выберите другое.\n"; setColor(CLR_NORMAL);
                continue;
            }
            break;
        }

        int meal = 0, baggage = 0;
        double mealCost = 0.0, baggageCost = 0.0;
        if (!isBusiness) {
            setColor(CLR_TITLE); cout << "\n  ВЫБОР ПИТАНИЯ\n"; printLine(62, '='); setColor(CLR_NORMAL);
            cout << "  1) Без питания — 0 BYN\n";
            cout << "  2) Стандартное меню — +15 BYN\n";
            cout << "  3) Вегетарианское меню — +18 BYN\n";
            cout << "  4) Детское/диетическое меню — +15 BYN\n";
            cout << "  0) НАЗАД К ВЫБОРУ ТАРИФА\n";
            int mealChoice = safeInput<int>("Питание", 0, 4);
            if (mealChoice == 0) goto select_tariff;
            meal = mealChoice - 1;
            mealCost = meal == 1 ? 15.0 : (meal == 2 ? 18.0 : (meal == 3 ? 15.0 : 0.0));

            setColor(CLR_TITLE); cout << "\n  ВЫБОР БАГАЖА\n"; printLine(62, '='); setColor(CLR_NORMAL);
            cout << "  1) Только ручная кладь до 10 кг — 0 BYN\n";
            cout << "  2) Багаж до 23 кг — +45 BYN\n";
            cout << "  3) Багаж до 32 кг — +75 BYN\n";
            cout << "  0) НАЗАД К ВЫБОРУ ТАРИФА\n";
            int baggageChoice = safeInput<int>("Багаж", 0, 3);
            if (baggageChoice == 0) goto select_tariff;
            baggage = baggageChoice - 1;
            baggageCost = baggage == 1 ? 45.0 : (baggage == 2 ? 75.0 : 0.0);
        }
        else {
            meal = 1; baggage = 2; 
        }

        const double total = fare + mealCost + baggageCost;
        setColor(CLR_TITLE); cout << "\n  ПРЕДВАРИТЕЛЬНЫЙ ЧЕК\n"; printLine(62, '='); setColor(CLR_NORMAL);
        cout << "  Рейс: " << f->getFlightNumber() << " | " << f->getOrigin() << " -> " << f->getDestination() << "\n";
        cout << "  Класс: " << (isBusiness ? "Бизнес-класс" : "Стандарт (эконом)") << "\n";
        cout << "  Место: " << seat << "\n";
        cout << "  Тариф: " << fixed << setprecision(2) << fare << " BYN\n";
        cout << "  Питание: " << (isBusiness ? "включено бесплатно" : meal == 0 ? "без питания" : meal == 1 ? "стандартное меню" : meal == 2 ? "вегетарианское меню" : "детское/диетическое меню") << " — " << mealCost << " BYN\n";
        cout << "  Багаж: " << (isBusiness ? "до 32 кг включён бесплатно" : baggage == 0 ? "ручная кладь до 10 кг" : baggage == 1 ? "до 23 кг" : "до 32 кг") << " — " << baggageCost << " BYN\n";
        printLine(62, '-');
        setColor(CLR_SUCCESS); cout << "  ИТОГО К ОПЛАТЕ: " << fixed << setprecision(2) << total << " BYN\n"; setColor(CLR_NORMAL);
        int confirm = safeInput<int>("Продолжить оплату? (1 - да, 0 - отмена)", 0, 1);
        if (confirm == 0) return;

        if (c->getCards().empty()) {
            setColor(CLR_HINT); cout << "\n  У вас нет добавленных карт.\n"; setColor(CLR_NORMAL);
            int addCard = safeInput<int>("Добавить карту сейчас? (1 - да, 0 - назад)", 0, 1);
            if (addCard == 0) return;
            c->addCard(inputCard()); saveData();
        }

        const auto& cards = c->getCards();
        cout << "\n  ВЫБОР КАРТЫ ДЛЯ ОПЛАТЫ\n"; printLine(62, '-');
        for (size_t i = 0; i < cards.size(); ++i) {
            cout << "  " << i + 1 << ") **** **** **** " << cards[i].number.substr(12)
                << " (" << cards[i].expiry << ")\n";
        }
        int cardIdx = safeInput<int>("Карта (0 - назад)", 0, (int)cards.size());
        if (cardIdx == 0) return;

        double amount = safeInput<double>("Введите сумму оплаты (BYN)", total, total);
        auto t = make_unique<Ticket>();
        t->setId(nextTicketId_++); t->setClientLogin(c->getLogin());
        t->setFlightNumber(f->getFlightNumber()); t->setSeat(seat);
        t->setPrice(total); t->setStatus(1); t->setActive(true);
        t->setServiceClass(isBusiness ? 1 : 0);
        t->setMealType(meal); t->setBaggageType(baggage);
        t->setFarePrice(fare); t->setMealPrice(mealCost); t->setBaggagePrice(baggageCost);
        int newId = t->getId();
        tickets_.add(std::move(t));
        saveData(); saveReceipt(newId);

        cls(); setColor(CLR_TITLE); cout << "\n"; printLine(62, '=');
        cout << "              ОПЛАТА УСПЕШНА\n"; printLine(62, '=');
        setColor(CLR_SUCCESS); cout << "\n  [OK] Билет успешно куплен и оплачен!\n";
        setColor(CLR_INFO); cout << "\n  Квитанция добавлена в файл: receipts.txt\n";
        setColor(CLR_TITLE); cout << "\n  ============================================\n";
        setColor(CLR_SUCCESS);
        cout << "   Спасибо за покупку! Ваш билет уже оплачен.\n";
        cout << "       Желаем вам приятного полёта!\n";
        setColor(CLR_TITLE); cout << "  ============================================\n";
        setColor(CLR_NORMAL); waitKey();
    }

    void AirportSystem::cancelTicket(Client* c) {
        cls(); setColor(CLR_TITLE);
        cout << "\n  ОТМЕНА ПОКУПКИ БИЛЕТА\n"; printLine(62, '=');
        setColor(CLR_NORMAL);

        vector<Ticket*> myTickets;
        tickets_.forEachMut([&](Ticket& t) {
            if (t.isActive() && sameLogin(t.getClientLogin(), c->getLogin())) {
                myTickets.push_back(&t);
            }
            });

        if (myTickets.empty()) {
            setColor(CLR_HINT); cout << "\n  У вас нет активных билетов для отмены.\n"; setColor(CLR_NORMAL);
            waitKey();
            return;
        }

        for (size_t i = 0; i < myTickets.size(); ++i) {
            myTickets[i]->displayInfo((int)i + 1, c->getFio());
            printLine(40, '-');
        }

        int choice = safeInput<int>("Номер билета из списка (0-назад)", 0, (int)myTickets.size());
        if (choice == 0) return;

        Ticket* t = myTickets[choice - 1];

        Flight* f = findFlight(t->getFlightNumber());
        if (f && (f->getStatus() == 2 || f->getStatus() == 3)) {
            setColor(CLR_ERROR);
            cout << "  Нельзя сдать билет: рейс уже " << getFlightStatusName(f->getStatus()) << ".\n";
            setColor(CLR_NORMAL); waitKey(); return;
        }

        setColor(CLR_ERROR); cout << "  Уверены? (да/нет): "; setColor(CLR_NORMAL);
        string v; getline(cin, v);
        if (v != "да") return;
        t->setStatus(2); t->setActive(false); t->setCancellationReason(1);
        saveData();

        {
            ofstream rec("receipts.txt", ios::app);
            if (rec) {
                rec << "\n";
                rec << "==============================================\n";
                rec << "           ОТМЕНА БИЛЕТА / ВОЗВРАТ           \n";
                rec << "==============================================\n";
                rec << "Билет №       : " << t->getId() << "\n";
                rec << "Дата отмены   : " << nowDateTime() << "\n\n";
                rec << "КЛИЕНТ:\n";
                rec << "  ФИО    : " << c->getFio() << "\n";
                rec << "  Логин  : " << c->getLogin() << "\n";
                Flight* fCancel = findFlight(t->getFlightNumber());
                if (fCancel) {
                    rec << "\nРЕЙС:\n";
                    rec << "  Номер  : " << fCancel->getFlightNumber() << "\n";
                    rec << "  Откуда : " << fCancel->getOrigin() << "\n";
                    rec << "  Куда   : " << fCancel->getDestination() << "\n";
                    rec << "  Вылет  : " << fCancel->getDepartureTime() << "\n";
                }
                rec << "\nСУММА К ВОЗВРАТУ: " << fixed << setprecision(2) << t->getPrice() << " BYN\n";
                rec << "Возврат будет произведён в течение 3–5 рабочих дней.\n";
                rec << "==============================================\n";
                rec.close();
            }
        }

        cls();
        setColor(CLR_TITLE);
        cout << "\n"; printLine(62, '=');
        cout << "              ПОКУПКА ОТМЕНЕНА\n";
        printLine(62, '=');

        setColor(CLR_SUCCESS);
        cout << "\n  [OK] Билет успешно отменён.\n";

        setColor(CLR_INFO);
        cout << "\n  Денежные средства будут возвращены на карту\n";
        cout << "  в течение 3-5 рабочих дней.\n";

        setColor(CLR_HINT);
        cout << "\n  Если у вас возникли вопросы по возврату,\n";
        cout << "  свяжитесь со службой поддержки:\n";

        setColor(CLR_NORMAL);
        cout << "  Телефон: +375 (29) 111-22-33\n";
        cout << "  Email:   support@airport.by\n";

        setColor(CLR_SUCCESS);
        cout << "\n  Будем рады видеть вас снова!\n";
        printLine(62, '=');
        setColor(CLR_NORMAL);
        waitKey();
    }

    void AirportSystem::viewMyTickets(Client* c) {
        cls(); setColor(CLR_TITLE);
        cout << "\n  МОИ БИЛЕТЫ\n"; printLine(62, '=');
        setColor(CLR_NORMAL);
        bool found = false;
        int displayIdx = 0;
        tickets_.forEach([&](const Ticket& t) {
            if (!t.isActive() || !sameLogin(t.getClientLogin(), c->getLogin())) return;
            found = true;
            displayIdx++;
            t.displayInfo(displayIdx, c->getFio());
            printLine(40, '-');
            });
        if (!found) { setColor(CLR_HINT); cout << "\n  Нет билетов.\n"; setColor(CLR_NORMAL); }
        waitKey();
    }

    // П.6: экипаж отдельными строками — Пилоты: ФИО, ФИО / Стюардессы: ФИО, ФИО
    void AirportSystem::employeeViewProfile(Employee* e) {
        cls(); setColor(CLR_TITLE);
        cout << "\n  ЛИЧНЫЙ КАБИНЕТ СОТРУДНИКА\n"; printLine(62, '=');
        setColor(CLR_NORMAL);
        e->displayInfo();
        cout << "\n"; printLine(62, '=');
        setColor(CLR_TITLE);
        cout << "  НАЗНАЧЕННЫЕ РЕЙСЫ\n"; printLine(62, '=');
        setColor(CLR_NORMAL);
        bool found = false;
        flights_.forEach([&](const Flight& f) {
            if (!f.hasCrew(e->getLogin())) return;
            found = true;
            f.displayInfo();
            auto dispCrewLine = [&](int role, const char* label) {
                setColor(CLR_INFO); cout << "  " << label << ": "; setColor(CLR_NORMAL);
                bool first = true;
                for (const string& login : f.getCrew()) {
                    User* cu = users_.find([&](const User& uu) {
                        return sameLogin(uu.getLogin(), login) && uu.isActive();
                        });
                    if (cu && cu->getRole() == role) {
                        if (!first) cout << ", ";
                        cout << cu->getFio();
                        first = false;
                    }
                }
                if (first) cout << "(нет)";
                cout << "\n";
                };
            dispCrewLine(1, "Пилоты");
            dispCrewLine(2, "Стюардессы");
            printLine(40, '-');
            });
        if (!found) { setColor(CLR_HINT); cout << "\n  Нет рейсов.\n"; setColor(CLR_NORMAL); }
        waitKey();
    }

    void AirportSystem::dispatcherViewProfile(Dispatcher* d) {
        cls(); setColor(CLR_TITLE);
        cout << "\n  ЛИЧНЫЙ КАБИНЕТ АВИАДИСПЕТЧЕРА\n"; printLine(62, '=');
        setColor(CLR_NORMAL);
        d->displayInfo();
        waitKey();
    }

    void AirportSystem::pilotMenu(Pilot* p) {
        while (true) {
            const char* items[] = { "Личный кабинет", "Редактировать данные", "Выход" };
            int choice = navigateMenu("ЛИЧНЫЙ КАБИНЕТ (ПИЛОТ)", items, 3, p->getFio().c_str());
            if (choice == 0) employeeViewProfile(p);
            else if (choice == 1) { p->editProfile(); saveData(); }
            else return;
        }
    }

    void AirportSystem::stewardessMenu(Stewardess* s) {
        while (true) {
            vector<const char*> v;
            v.push_back("Личный кабинет");
            v.push_back("Редактировать данные");
            if (s->getExperience() == 0) {
                int ts = s->getTrainingStatus();
                if (ts == 0 || ts == 3) v.push_back("Оформить заявку на обучение");
                else if (ts == 1)       v.push_back("Заявка (ожидает)");
                else if (ts == 2)       v.push_back("Пройти курс обучения");
            }
            v.push_back("Выход");

            int choice = navigateMenu("ЛИЧНЫЙ КАБИНЕТ (СТЮАРДЕССА)", v.data(), (int)v.size(), s->getFio().c_str());

            if (choice == 0) { employeeViewProfile(s); continue; }
            if (choice == 1) { s->editProfile(); saveData(); continue; }
            if (choice == (int)v.size() - 1) return;
            if (s->getExperience() == 0) {
                int ts = s->getTrainingStatus();
                if (ts == 0 || ts == 3) applyTraining(s);
                else if (ts == 1) { setColor(CLR_HINT); cout << "\n  Заявка ожидает.\n"; setColor(CLR_NORMAL); waitKey(); }
                else if (ts == 2) completeTraining(s);
            }
        }
    }

    void AirportSystem::applyTraining(Stewardess* s) {
        cls(); setColor(CLR_TITLE);
        cout << "\n  ЗАЯВКА НА ОБУЧЕНИЕ\n"; printLine(62, '='); setColor(CLR_NORMAL);
        cout << "\n  После одобрения вы сможете пройти курс.\n\n";
        setColor(CLR_ERROR); cout << "  Подтвердить? (да/нет): "; setColor(CLR_NORMAL);
        string v; getline(cin, v);
        if (v != "да") return;
        s->setTrainingStatus(1);
        saveData();
        setColor(CLR_SUCCESS); cout << "\n  [OK] Заявка подана!\n"; setColor(CLR_NORMAL); waitKey();
    }

    void AirportSystem::completeTraining(Stewardess* s) {
        cls(); setColor(CLR_SUCCESS);
        cout << "\n  *** ПОЗДРАВЛЯЕМ! Заявка одобрена!\n";
        cout << "  Тел.: +375 (29) 123-45-67 (учебный центр)\n\n";
        setColor(CLR_NORMAL);
        setColor(CLR_ERROR); cout << "  Курс пройден? (да/нет): "; setColor(CLR_NORMAL);
        string v; getline(cin, v);
        if (v != "да") return;
        cout << "\n  Прохождение курса";
        for (int i = 0; i < 3; i++) { Sleep(600); cout << "."; cout.flush(); }
        cout << "\n\n";
        s->setExperience(1); s->setTrainingStatus(0);
        saveData();
        setColor(CLR_SUCCESS); cout << "  [OK] Курс пройден!\n"; setColor(CLR_NORMAL); waitKey();
    }

    void AirportSystem::dispatcherMenu(Dispatcher* d) {
        while (true) {
            const char* items[] = {
                "Личный кабинет", "Редактировать данные",
                "Добавить рейс", "Редактировать рейс", "Удалить рейс",
                "Доступные самолёты", "Просмотр всех рейсов", "Выход"
            };
            int choice = navigateMenu("ЛИЧНЫЙ КАБИНЕТ (АВИАДИСПЕТЧЕР)", items, 8, d->getFio().c_str());
            switch (choice) {
            case 0: dispatcherViewProfile(d); break;
            case 1: d->editProfile(); saveData(); break;
            case 2: addFlight(); break;
            case 3: editFlight(); break;
            case 4: deleteFlight(); break;
            case 5: viewAircraft(); break;
            case 6: viewDispatcherFlights(); break;
            case 7: return;
            }
        }
    }

    void AirportSystem::viewDispatcherFlights() {
        while (true) {
            const char* items[] = { "В виде списка", "В виде таблицы", "Назад" };
            int choice = navigateMenu("ПРОСМОТР РЕЙСОВ", items, 3);
            if (choice == 0) viewFlightsList();
            else if (choice == 1) viewAllFlightsTable();
            else return;
        }
    }

    void AirportSystem::viewFlightsList() {
        cls(); setColor(CLR_TITLE);
        cout << "\n  ВСЕ РЕЙСЫ (СПИСОК)\n"; printLine(62, '=');
        setColor(CLR_NORMAL);
        int found = 0;
        flights_.forEach([&](const Flight& f) {
            found++;
            f.displayInfo();
            auto dispCrewLine = [&](int role, const char* label) {
                setColor(CLR_INFO); cout << "  " << label << ": "; setColor(CLR_NORMAL);
                bool first = true;
                for (const string& login : f.getCrew()) {
                    User* cu = users_.find([&](const User& uu) {
                        return sameLogin(uu.getLogin(), login) && uu.isActive();
                        });
                    if (cu && cu->getRole() == role) {
                        if (!first) cout << ", ";
                        cout << cu->getFio();
                        first = false;
                    }
                }
                if (first) cout << "(нет)";
                cout << "\n";
                };
            dispCrewLine(1, "Пилоты");
            dispCrewLine(2, "Стюардессы");
            printLine(40, '-');
            });
        if (found == 0) {
            setColor(CLR_HINT); cout << "  Нет рейсов.\n"; setColor(CLR_NORMAL);
        }
        else {
            cout << "  Итого: " << found << "\n";
        }
        waitKey();
    }

    void AirportSystem::addFlight() {
        cls(); setColor(CLR_TITLE);
        cout << "\n  ДОБАВЛЕНИЕ РЕЙСА\n"; printLine(62, '-'); setColor(CLR_NORMAL);
        auto f = make_unique<Flight>();

        string fn;
        while (true) {
            fn = inputFlightNumber();
            if (findFlight(fn)) {
                setColor(CLR_ERROR); cout << "  Рейс с таким номером уже существует. Введите другой.\n"; setColor(CLR_NORMAL);
            }
            else break;
        }
        f->setFlightNumber(fn);

        f->setOrigin(inputStr("Откуда"));
        f->setDestination(inputStr("Куда"));

        string dep, arr;
        while (true) {
            dep = inputDateTime("Время вылета (YYYY-MM-DD HH:MM)");
            arr = inputDateTime("Время прилёта (YYYY-MM-DD HH:MM)");
            if (dep >= arr) {
                setColor(CLR_ERROR); cout << "  Ошибка: дата и время вылета должны быть строго раньше прилёта!\n"; setColor(CLR_NORMAL);
            }
            else break;
        }
        f->setDepartureTime(dep);
        f->setArrivalTime(arr);

        vector<string> avail;
        aircrafts_.forEach([&](const Aircraft& a) {
            if (!a.isAvailable()) return;
            if (isAircraftBusyAt(a.getModel(), fn, dep, arr)) return;
            avail.push_back(a.getModel());
            });
        if (avail.empty()) {
            setColor(CLR_ERROR); cout << "  Нет свободных самолётов на это время.\n"; setColor(CLR_NORMAL);
            waitKey(); return;
        }
        cout << "  Свободные самолёты:\n";
        for (size_t i = 0; i < avail.size(); i++)
            cout << "    " << (i + 1) << ") " << avail[i] << " (мест: " << getAircraftCapacity(avail[i]) << ")\n";
        int ac = safeInput<int>("Выберите", 1, (int)avail.size());
        f->setAircraftModel(avail[ac - 1]); f->setStatus(0);
        int baseBusiness = 0, baseEconomy = 0;
        for (size_t i = 0; i < aircrafts_.size(); ++i) if (aircrafts_.at(i)->getModel() == f->getAircraftModel()) {
            baseBusiness = aircrafts_.at(i)->getBusinessSeats(); baseEconomy = aircrafts_.at(i)->getEconomySeats(); break;
        }
        cout << "  Базовая компоновка самолёта: бизнес " << baseBusiness << ", стандарт " << baseEconomy << "\n";
        cout << "  Использовать базовую компоновку? (1-Да, 0-Задать для рейса): ";
        if (safeInput<int>("Выбор", 0, 1) == 1) f->setSeatConfiguration(baseBusiness, baseEconomy);
        else {
            int b = safeInput<int>("Мест бизнес-класса", 0, getAircraftCapacity(f->getAircraftModel()));
            int e = safeInput<int>("Мест стандартного класса", 1, getAircraftCapacity(f->getAircraftModel()));
            while (b + e > getAircraftCapacity(f->getAircraftModel())) {
                cout << "Сумма превышает вместимость самолёта. Введите значения снова.\n";
                b = safeInput<int>("Мест бизнес-класса", 0, getAircraftCapacity(f->getAircraftModel()));
                e = safeInput<int>("Мест стандартного класса", 1, getAircraftCapacity(f->getAircraftModel()));
            }
            f->setSeatConfiguration(b, e);
        }
        f->setApproved(true);
        f->setBasePrice(safeInput<double>("Цена (BYN)", 0.0, 999999.0));

        string notesInput = inputStr("Заметки диспетчера (Enter - пропустить)");
        f->setNotes(notesInput);

        Flight* fPtr = f.get();
        flights_.add(std::move(f));
        saveData();

        setColor(CLR_SUCCESS); cout << "\n  [OK] Рейс добавлен и сразу доступен для продажи.\n"; setColor(CLR_NORMAL);
        cout << "\n  Желаете назначить экипаж сейчас? (1-Да, 0-Нет): ";
        int ch = safeInput<int>("Выбор", 0, 1);
        if (ch == 1) {
            selectCrew(fPtr);
        }
        waitKey();
    }

    void AirportSystem::editFlight() {
        cls(); setColor(CLR_TITLE);
        cout << "\n  РЕДАКТИРОВАНИЕ РЕЙСА\n"; printLine(130, '=');
        setColor(CLR_HINT);
        cout << "  " << left
            << setw(4) << "№" << setw(8) << "Рейс"
            << setw(18) << "Откуда" << setw(18) << "Куда"
            << setw(18) << "Вылет" << setw(18) << "Прилёт"
            << setw(16) << "Самолёт" << setw(12) << "Цена (BYN)" << "\n";
        printLine(130, '-'); setColor(CLR_NORMAL);

        vector<int> validIndices;
        int idx = 1;
        for (size_t i = 0; i < flights_.size(); ++i) {
            Flight* f = flights_.at(i);
            validIndices.push_back((int)i);
            cout << "  " << left
                << setw(4) << idx++ << setw(8) << f->getFlightNumber()
                << setw(18) << fmtCol(f->getOrigin(), 18) << setw(18) << fmtCol(f->getDestination(), 18)
                << setw(18) << f->getDepartureTime() << setw(18) << f->getArrivalTime()
                << setw(16) << fmtCol(f->getAircraftModel(), 16) << setw(12) << fixed << setprecision(2) << f->getBasePrice() << "\n";
        }
        printLine(130, '-');

        if (validIndices.empty()) {
            setColor(CLR_HINT); cout << "  Нет рейсов для редактирования.\n"; setColor(CLR_NORMAL); waitKey(); return;
        }

        int choice = safeInput<int>("Введите номер рейса из списка для редактирования (0 - назад)", 0, (int)validIndices.size());
        if (choice == 0) return;

        Flight* f = flights_.at(validIndices[choice - 1]);

        cls(); setColor(CLR_TITLE);
        cout << "\n  РЕДАКТИРОВАНИЕ РЕЙСА " << f->getFlightNumber() << "\n"; printLine(62, '-');
        setColor(CLR_HINT); cout << "  (Enter — оставить текущее)\n\n"; setColor(CLR_NORMAL);
        string v;

        setColor(CLR_INPUT); cout << "  Откуда [" << f->getOrigin() << "]: "; setColor(CLR_NORMAL); getline(cin, v);
        if (v.empty()) { setColor(CLR_HINT); cout << "  (Сохранено без изменений)\n"; }
        else { f->setOrigin(v); setColor(CLR_SUCCESS); cout << "  (Изменено)\n"; }
        setColor(CLR_NORMAL);

        setColor(CLR_INPUT); cout << "  Куда [" << f->getDestination() << "]: "; setColor(CLR_NORMAL); getline(cin, v);
        if (v.empty()) { setColor(CLR_HINT); cout << "  (Сохранено без изменений)\n"; }
        else { f->setDestination(v); setColor(CLR_SUCCESS); cout << "  (Изменено)\n"; }
        setColor(CLR_NORMAL);

        const string oldDep = f->getDepartureTime();
        const string oldArr = f->getArrivalTime();
        setColor(CLR_INPUT); cout << "  Время вылета [" << oldDep << "]: ";
        setColor(CLR_NORMAL); getline(cin, v);
        string newDep = v.empty() ? oldDep : v;

        setColor(CLR_INPUT); cout << "  Время прилёта [" << oldArr << "]: ";
        setColor(CLR_NORMAL); getline(cin, v);
        string newArr = v.empty() ? oldArr : v;

        if (!isValidDateTime(newDep) || !isValidDateTime(newArr)) {
            setColor(CLR_ERROR);
            cout << "  Ошибка формата. Обе даты оставлены без изменений.\n";
            setColor(CLR_NORMAL);
        }
        else if (newDep >= newArr) {
            setColor(CLR_ERROR);
            cout << "  Ошибка: дата и время вылета должны быть строго раньше прилёта. Обе даты оставлены без изменений.\n"; // было \\n
            setColor(CLR_NORMAL);
        }
        else {
            f->setDepartureTime(newDep);
            f->setArrivalTime(newArr);
            setColor(CLR_SUCCESS); cout << "  Даты рейса обновлены.\n"; setColor(CLR_NORMAL);
        }

        setColor(CLR_INPUT); cout << "  Цена (BYN) [" << fixed << setprecision(2) << f->getBasePrice() << "]: "; setColor(CLR_NORMAL); getline(cin, v);
        if (v.empty()) { setColor(CLR_HINT); cout << "  (Сохранено без изменений)\n"; }
        else {
            for (char& c : v) if (c == ',') c = '.';
            istringstream iss(v); double np; char l;
            if ((iss >> np) && !(iss >> l) && np >= 0) { f->setBasePrice(np); setColor(CLR_SUCCESS); cout << "  (Изменено)\n"; }
            else { setColor(CLR_ERROR); cout << "  (Ошибка ввода, не изменено)\n"; }
        }
        setColor(CLR_NORMAL);

        setColor(CLR_INPUT); cout << "  Заметки [" << f->getNotes() << "]: "; setColor(CLR_NORMAL); getline(cin, v);
        if (v.empty()) { setColor(CLR_HINT); cout << "  (Сохранено без изменений)\n"; }
        else { f->setNotes(v); setColor(CLR_SUCCESS); cout << "  (Изменено)\n"; }
        setColor(CLR_NORMAL);

        setColor(CLR_INFO); cout << "  Текущий статус: " << getFlightStatusName(f->getStatus()) << "\n";
        setColor(CLR_INPUT); cout << "  Новый статус (0-Запланирован, 1-Посадка, 2-Вылетел, 3-Прибыл, 4-Отменён, Enter-оставить): ";
        setColor(CLR_NORMAL);
        getline(cin, v);
        if (!v.empty()) {
            try {
                int ns = stoi(v);
                if (ns >= 0 && ns <= 4) {
                    if (ns == 4 && f->getStatus() != 4) {
                        int cnt = 0;
                        tickets_.forEachMut([&](Ticket& t) {
                            if (t.isActive() && t.getFlightNumber() == f->getFlightNumber()
                                && (t.getStatus() == 0 || t.getStatus() == 1)) {
                                t.setStatus(2);
                                t.setActive(false);
                                t.setCancellationReason(2);
                                ofstream receiptLog("receipts.txt", ios::app);
                                if (receiptLog) {
                                    receiptLog << "\n==============================================\n"
                                        << "ОТМЕНА РЕЙСА / ВОЗВРАТ\n"
                                        << "Билет №: " << t.getId() << "\n"
                                        << "Рейс: " << f->getFlightNumber() << " | "
                                        << f->getOrigin() << " -> " << f->getDestination() << "\n"
                                        << "Дата отмены: " << nowDateTime() << "\n"
                                        << "Сумма к возврату: " << fixed << setprecision(2) << t.getPrice() << " BYN\n"
                                        << "Причина: рейс отменён авиадиспетчером.\n"
                                        << "==============================================\n";
                                }
                                cnt++;
                            }
                            });
                        if (cnt > 0) {
                            setColor(CLR_HINT);
                            cout << "  (Автоматически отменено билетов: " << cnt << ")\n";
                            setColor(CLR_NORMAL);
                        }
                    }
                    f->setStatus(ns);
                    setColor(CLR_SUCCESS); cout << "  (Статус изменён)\n";
                }
                else { setColor(CLR_ERROR); cout << "  Неверный код статуса\n"; }
            }
            catch (...) { setColor(CLR_ERROR); cout << "  Ошибка ввода\n"; }
            setColor(CLR_NORMAL);
        }

        int aircraftCapacity = getAircraftCapacity(f->getAircraftModel());
        int currentBusiness = f->hasCustomSeatConfiguration() ? f->getBusinessSeats() : 0;
        int currentEconomy = f->hasCustomSeatConfiguration() ? f->getEconomySeats() : aircraftCapacity;
        if (!f->hasCustomSeatConfiguration()) {
            for (size_t i = 0; i < aircrafts_.size(); ++i) if (aircrafts_.at(i)->getModel() == f->getAircraftModel()) {
                currentBusiness = aircrafts_.at(i)->getBusinessSeats();
                currentEconomy = aircrafts_.at(i)->getEconomySeats();
                break;
            }
        }
        cout << "\n  Компоновка мест рейса: бизнес " << currentBusiness << ", стандарт " << currentEconomy << "\n";
        cout << "  Изменить компоновку мест? (1-Да, 0-Нет): ";
        if (safeInput<int>("Выбор", 0, 1) == 1) {
            int b = safeInput<int>("Мест бизнес-класса", 0, aircraftCapacity);
            int e = safeInput<int>("Мест стандартного класса", 1, aircraftCapacity);
            while (b + e > aircraftCapacity) {
                cout << "Сумма превышает вместимость самолёта. Повторите ввод.\n";
                b = safeInput<int>("Мест бизнес-класса", 0, aircraftCapacity);
                e = safeInput<int>("Мест стандартного класса", 1, aircraftCapacity);
            }
            bool hasOutOfRangeTicket = false;
            tickets_.forEach([&](const Ticket& t) {
                if (t.isActive() && t.getFlightNumber() == f->getFlightNumber() &&
                    (t.getStatus() == 0 || t.getStatus() == 1) && t.getSeat() > b + e) hasOutOfRangeTicket = true;
                });
            if (hasOutOfRangeTicket) {
                setColor(CLR_ERROR); cout << "  Нельзя уменьшить компоновку: есть проданные места за новым диапазоном.\n"; setColor(CLR_NORMAL);
            }
            else f->setSeatConfiguration(b, e);
        }

        cout << "\n  Желаете изменить/назначить экипаж? (1-Да, 0-Нет): ";
        int chCrew = safeInput<int>("Выбор", 0, 1);
        if (chCrew == 1) {
            f->clearCrew();
            selectCrew(f);
        }

        saveData();
        cout << "\n"; waitKey();
    }

    void AirportSystem::deleteFlight() {
        cls(); setColor(CLR_TITLE);
        cout << "\n  УДАЛЕНИЕ РЕЙСА\n"; printLine(130, '=');
        setColor(CLR_HINT);
        cout << "  " << left
            << setw(4) << "№" << setw(8) << "Рейс"
            << setw(18) << "Откуда" << setw(18) << "Куда"
            << setw(18) << "Вылет" << setw(18) << "Прилёт"
            << setw(16) << "Самолёт" << setw(12) << "Цена (BYN)" << "\n";
        printLine(130, '-'); setColor(CLR_NORMAL);

        vector<int> validIndices;
        int idx = 1;
        for (size_t i = 0; i < flights_.size(); ++i) {
            Flight* f = flights_.at(i);
            validIndices.push_back((int)i);
            cout << "  " << left
                << setw(4) << idx++ << setw(8) << f->getFlightNumber()
                << setw(18) << fmtCol(f->getOrigin(), 18) << setw(18) << fmtCol(f->getDestination(), 18)
                << setw(18) << f->getDepartureTime() << setw(18) << f->getArrivalTime()
                << setw(16) << fmtCol(f->getAircraftModel(), 16) << setw(12) << fixed << setprecision(2) << f->getBasePrice() << "\n";
        }
        printLine(130, '-');

        if (validIndices.empty()) {
            setColor(CLR_HINT); cout << "  Нет рейсов для удаления.\n"; setColor(CLR_NORMAL); waitKey(); return;
        }

        int choice = safeInput<int>("Введите номер рейса из списка для удаления (0 - назад)", 0, (int)validIndices.size());
        if (choice == 0) return;

        Flight* f = flights_.at(validIndices[choice - 1]);
        string deletedNum = f->getFlightNumber();

        int active = 0;
        tickets_.forEach([&](const Ticket& t) {
            if (t.isActive() && t.getFlightNumber() == deletedNum
                && (t.getStatus() == 0 || t.getStatus() == 1)) active++;
            });

        if (active > 0) {
            setColor(CLR_ERROR);
            cout << "\n  [!] На рейс " << deletedNum << " есть " << active << " активных билет(ов).\n";
            cout << "  Все они будут переведены в статус «Отменён».\n";
            cout << "  Продолжить? (да/нет): "; setColor(CLR_NORMAL);
            string v; getline(cin, v);
            if (v != "да") {
                setColor(CLR_HINT); cout << "  Операция отменена.\n"; setColor(CLR_NORMAL);
                waitKey(); return;
            }
            tickets_.forEachMut([&](Ticket& t) {
                if (t.isActive() && t.getFlightNumber() == deletedNum
                    && (t.getStatus() == 0 || t.getStatus() == 1)) {
                    t.setStatus(2);
                    t.setActive(false);
                }
                });
        }
        else {
            setColor(CLR_ERROR);
            cout << "\n  Удалить рейс " << deletedNum << "? (да/нет): "; setColor(CLR_NORMAL);
            string v; getline(cin, v);
            if (v != "да") {
                setColor(CLR_HINT); cout << "  Операция отменена.\n"; setColor(CLR_NORMAL);
                waitKey(); return;
            }
        }

        flights_.removeAt(validIndices[choice - 1]);
        saveData();
        setColor(CLR_SUCCESS); cout << "\n  [OK] Рейс " << deletedNum << " удалён.\n"; setColor(CLR_NORMAL);
        waitKey();
    }

    void AirportSystem::viewAircraft() {
        cls(); setColor(CLR_TITLE);
        cout << "\n  ДОСТУПНЫЕ САМОЛЁТЫ\n"; printLine(62, '='); setColor(CLR_NORMAL);
        bool found = false;
        aircrafts_.forEach([&](const Aircraft& a) {
            if (a.isAvailable()) { found = true; a.displayInfo(); printLine(40, '-'); }
            });
        if (!found) { setColor(CLR_HINT); cout << "\n  Нет.\n"; setColor(CLR_NORMAL); }
        waitKey();
    }

    void AirportSystem::adminMenu(Admin* a) {
        while (true) {
            vector<const char*> v;
            v.push_back("Мой профиль");
            v.push_back("Пользователи");
            v.push_back("Рейсы и билеты");
            v.push_back("Поиск и аналитика");
            if (a->isMainAdmin()) v.push_back("Заявки");
            v.push_back("Выход");

            int choice = navigateMenu("ПАНЕЛЬ АДМИНИСТРАТОРА", v.data(), (int)v.size(), a->getFio().c_str());

            if (choice == 0) { a->editProfile(); saveData(); }
            else if (choice == 1) adminUsersMenu(a);
            else if (choice == 2) adminFlightsMenu(a);
            else if (choice == 3) adminAnalyticsMenu(a);
            else if (a->isMainAdmin() && choice == 4) adminRequestsMenu(a);
            else return;
        }
    }

    void AirportSystem::adminUsersMenu(Admin* a) {
        while (true) {
            const char* items[] = {
                "Просмотр клиентов", "Управление клиентами",
                "Просмотр сотрудников", "Управление сотрудниками", "Назад"
            };
            int c = navigateMenu("ПОЛЬЗОВАТЕЛИ", items, 5, a->getFio().c_str());
            switch (c) {
            case 0: viewClientsMenu(); break;
            case 1: manageClientsMenu(a); break;
            case 2: viewEmployeesMenu(); break;
            case 3: manageEmployeesMenu(a); break;
            case 4: return;
            }
        }
    }

    void AirportSystem::adminFlightsMenu(Admin* a) {
        while (true) {
            const char* items[] = {
                "Добавить самолёт",
                "Все рейсы (таблица)",
                "Все билеты (таблица)",
                "Все самолёты (таблица)",
                "Очистить отменённые билеты",
                "Назад"
            };
            int c = navigateMenu("РЕЙСЫ И БИЛЕТЫ", items, 6, a->getFio().c_str());
            switch (c) {
            case 0: addAircraft(); break;
            case 1: viewAllFlightsTable(); break;
            case 2: viewAllTickets(); break;
            case 3: viewAircraftTable(); break;
            case 4: purgeCancelledTickets(); break;
            case 5: return;
            }
        }
    }

    void AirportSystem::adminAnalyticsMenu(Admin* a) {
        while (true) {
            const char* items[] = {
                "Поиск по ФИО", "Поиск рейсов по цене",
                "Сортировка пользователей по ФИО", "Сортировка рейсов по цене",
                "Количество рейсов по направлениям", "Назад"
            };
            int c = navigateMenu("ПОИСК И АНАЛИТИКА", items, 6, a->getFio().c_str());
            switch (c) {
            case 0: adminFilterByFIO(); break;
            case 1: adminSearchFlightsByPrice(); break;
            case 2: sortUsersByFio(); break;
            case 3: sortFlightsByPrice(); break;
            case 4: flightsByDestination(); break;
            case 5: return;
            }
        }
    }

    void AirportSystem::adminRequestsMenu(Admin* a) {
        while (true) {
            const char* items[] = { "Заявки пользователей", "Заявки на обучение стюардесс", "Назад" };
            int c = navigateMenu("ЗАЯВКИ", items, 3, a->getFio().c_str());
            switch (c) {
            case 0: approveUsers(); break;
            case 1: approveTraining(); break;
            case 2: return;
            }
        }
    }

    void AirportSystem::viewUsersTable(int role) {
        cls(); setColor(CLR_TITLE);
        cout << "\n  СПИСОК " << getRoleName(role) << " (ТАБЛИЦА)\n"; printLine(100, '-');
        cout << left << "  " << setw(30) << "ФИО" << setw(26) << "Email"
            << setw(14) << "Телефон" << setw(6) << "Возр." << setw(20) << "О себе" << "\n";
        printLine(100, '-'); setColor(CLR_NORMAL);
        int found = 0;
        users_.forEach([&](const User& u) {
            if (!u.isActive() || u.getRole() != role) return;
            found++;
            cout << left << "  " << setw(30) << fmtCol(u.getFio(), 30) << setw(26) << fmtCol(u.getEmail(), 26)
                << setw(14) << fmtCol(u.getPhone(), 14) << setw(6) << u.getAge() << setw(20) << fmtCol(u.getAboutInfo(), 20) << "\n";
            });
        printLine(100, '-');
        if (found == 0) { setColor(CLR_INPUT); cout << "  Список пуст.\n"; setColor(CLR_NORMAL); }
        else cout << "  Итого: " << found << "\n";
        waitKey();
    }

    void AirportSystem::viewUsersDetailed(int role) {
        cls(); setColor(CLR_TITLE);
        cout << "\n  ПОДРОБНО: " << getRoleName(role) << "\n"; printLine(62, '='); setColor(CLR_NORMAL);
        int found = 0;
        users_.forEach([&](const User& u) {
            if (!u.isActive() || u.getRole() != role) return;
            found++;
            setColor(CLR_INPUT); cout << "\n  [" << found << "] "; setColor(CLR_NORMAL);
            u.displayInfo();
            if (!u.getAboutInfo().empty()) {
                setColor(CLR_INFO); cout << "  О себе:      "; setColor(CLR_NORMAL); cout << u.getAboutInfo() << "\n";
            }
            printLine(62, '-');
            });
        if (found == 0) { setColor(CLR_INPUT); cout << "\n  Пусто.\n"; setColor(CLR_NORMAL); }
        waitKey();
    }

    void AirportSystem::viewAllFlightsTable() {
        cls(); setColor(CLR_TITLE);
        cout << "\n  ВСЕ РЕЙСЫ (ТАБЛИЦА)\n"; printLine(135, '=');
        cout << left << "  " << setw(4) << "№" << setw(8) << "Рейс"
            << setw(22) << "Откуда" << setw(22) << "Куда"
            << setw(18) << "Вылет" << setw(18) << "Прилёт"
            << setw(16) << "Самолёт" << setw(14) << "Статус" << setw(10) << "Цена" << "\n";
        printLine(135, '-'); setColor(CLR_NORMAL);
        int found = 0, idx = 1;
        flights_.forEach([&](const Flight& f) {
            found++;
            cout << left << "  " << setw(4) << idx++ << setw(8) << f.getFlightNumber()
                << setw(22) << fmtCol(f.getOrigin(), 22) << setw(22) << fmtCol(f.getDestination(), 22)
                << setw(18) << f.getDepartureTime() << setw(18) << f.getArrivalTime()
                << setw(16) << fmtCol(f.getAircraftModel(), 16) << setw(14) << getFlightStatusName(f.getStatus())
                << setw(10) << fixed << setprecision(2) << f.getBasePrice() << "\n";
            });
        printLine(135, '-');
        if (found == 0) { setColor(CLR_INPUT); cout << "  Нет рейсов.\n"; setColor(CLR_NORMAL); }
        else cout << "  Итого: " << found << "\n";
        waitKey();
    }

    void AirportSystem::viewAllTickets() {
        cls(); setColor(CLR_TITLE);
        cout << "\n  ВСЕ БИЛЕТЫ (ТАБЛИЦА)\n"; printLine(122, '=');
        cout << left << "  " << setw(6) << "№" << setw(32) << "Клиент (ФИО)"
            << setw(10) << "Рейс" << setw(8) << "Место" << setw(12) << "Цена (BYN)"
            << setw(12) << "Класс" << setw(12) << "Питание" << setw(12) << "Багаж" << setw(16) << "Статус" << "\n";
        printLine(122, '-'); setColor(CLR_NORMAL);
        int idx = 0;
        tickets_.forEach([&](const Ticket& t) {
            if (!t.isActive()) return;
            idx++;
            User* u = findUser(t.getClientLogin());
            string fio = u ? u->getFio() : t.getClientLogin();
            cout << left << "  " << setw(6) << idx << setw(32) << fmtCol(fio, 32)
                << setw(10) << t.getFlightNumber() << setw(8) << t.getSeat()
                << setw(12) << fixed << setprecision(2) << t.getPrice()
                << setw(12) << (t.getServiceClass() == 1 ? "Бизнес" : "Стандарт")
                << setw(12) << (t.getMealType() == 0 ? "Нет" : t.getMealType() == 1 ? "Стандарт" : t.getMealType() == 2 ? "Вегет." : "Детское")
                << setw(12) << (t.getServiceClass() == 1 ? "32 кг*" : t.getBaggageType() == 0 ? "Ручная" : t.getBaggageType() == 1 ? "23 кг" : "32 кг")
                << setw(16) << getTicketStatusName(t.getStatus()) << "\n";
            });
        printLine(122, '-');
        if (idx == 0) { setColor(CLR_INPUT); cout << "  Нет билетов.\n"; setColor(CLR_NORMAL); }
        else cout << "  Итого: " << idx << "\n";
        waitKey();
    }

    void AirportSystem::viewAircraftTable() {
        cls(); setColor(CLR_TITLE);
        cout << "\n  ВСЕ САМОЛЁТЫ (ТАБЛИЦА)\n"; printLine(90, '=');
        cout << left << "  " << setw(25) << "Модель" << setw(15) << "Борт.номер"
            << setw(12) << "Мест" << setw(12) << "Бизнес" << setw(12) << "Стандарт" << setw(10) << "Доступен" << "\n";
        printLine(90, '-'); setColor(CLR_NORMAL);
        int found = 0;
        aircrafts_.forEach([&](const Aircraft& a) {
            found++;
            cout << left << "  " << setw(25) << fmtCol(a.getModel(), 25) << setw(15) << fmtCol(a.getTailNumber(), 15)
                << setw(12) << a.getCapacity() << setw(12) << a.getBusinessSeats() << setw(12) << a.getEconomySeats() << setw(10) << (a.isAvailable() ? "Да" : "Нет") << "\n";
            });
        printLine(90, '-');
        cout << "  Итого: " << found << " самолётов\n";
        waitKey();
    }

    void AirportSystem::viewClientsMenu() {
        while (true) {
            const char* items[] = { "В виде таблицы", "Подробная информация", "Выход" };
            int c = navigateMenu("ПРОСМОТР КЛИЕНТОВ", items, 3);
            if (c == 0) viewUsersTable(0);
            else if (c == 1) viewUsersDetailed(0);
            else return;
        }
    }

    void AirportSystem::manageClientsMenu(Admin* a) {
        while (true) {
            const char* items[] = { "Редактировать данные клиента", "Очистить файл клиентов", "Выход" };
            int c = navigateMenu("УПРАВЛЕНИЕ КЛИЕНТАМИ", items, 3);
            if (c == 0) editUserFull(0);
            else if (c == 1) clearUsersByRole(0, a);
            else return;
        }
    }

    void AirportSystem::viewEmployeesMenu() {
        while (true) {
            const char* roles[] = { "Пилоты", "Стюардессы", "Диспетчеры", "Выход" };
            int rc = navigateMenu("ПРОСМОТР СОТРУДНИКОВ", roles, 4);
            if (rc == 3) return;
            int role = rc + 1;
            while (true) {
                const char* items[] = { "В виде таблицы", "Подробная информация", "Выход" };
                int c = navigateMenu(getRoleName(role), items, 3);
                if (c == 0) viewUsersTable(role);
                else if (c == 1) viewUsersDetailed(role);
                else break;
            }
        }
    }

    void AirportSystem::manageEmployeesMenu(Admin* a) {
        while (true) {
            const char* roles[] = { "Пилоты", "Стюардессы", "Диспетчеры", "Выход" };
            int rc = navigateMenu("УПРАВЛЕНИЕ СОТРУДНИКАМИ", roles, 4);
            if (rc == 3) return;
            int role = rc + 1;
            while (true) {
                const char* items[] = { "Редактировать данные", "Очистить файл", "Выход" };
                int c = navigateMenu(getRoleName(role), items, 3);
                if (c == 0) editUserFull(role);
                else if (c == 1) clearUsersByRole(role, a);
                else break;
            }
        }
    }

    void AirportSystem::editUserFull(int role) {
        cls(); setColor(CLR_TITLE);
        cout << "\n  РЕДАКТИРОВАНИЕ ПОЛЬЗОВАТЕЛЯ\n"; printLine(62, '-'); setColor(CLR_NORMAL);
        string lg = inputStr("Введите логин");
        User* u = findUser(lg);
        if (!u || u->getRole() != role) { setColor(CLR_ERROR); cout << "  Не найден или не та роль.\n"; setColor(CLR_NORMAL); waitKey(); return; }
        u->displayInfo();
        if (!u->getAboutInfo().empty()) {
            cout << "  О себе: " << u->getAboutInfo() << "\n";
        }
        cout << "\n"; setColor(CLR_HINT); cout << "  (Enter — оставить текущее)\n\n"; setColor(CLR_NORMAL);
        string v;
        setColor(CLR_INPUT); cout << "  ФИО [" << u->getFio() << "]: "; setColor(CLR_NORMAL); getline(cin, v);
        if (!v.empty()) {
            bool ok = true; for (char c : v) if (!isNameChar((unsigned char)c)) { ok = false; break; }
            if (ok) { u->setFio(v); setColor(CLR_SUCCESS); cout << "  (ФИО изменено)\n"; }
            else { setColor(CLR_ERROR); cout << "  (Только буквы, не изменено)\n"; }
            setColor(CLR_NORMAL);
        }
        setColor(CLR_INPUT); cout << "  Email [" << u->getEmail() << "]: "; setColor(CLR_NORMAL); getline(cin, v);
        if (!v.empty()) {
            if (v.find('@') != string::npos) { u->setEmail(v); setColor(CLR_SUCCESS); cout << "  (Email изменён)\n"; }
            else { setColor(CLR_ERROR); cout << "  (Некорректный email, не изменено)\n"; }
            setColor(CLR_NORMAL);
        }
        setColor(CLR_INPUT); cout << "  Телефон [" << u->getPhone() << "]: "; setColor(CLR_NORMAL); getline(cin, v);
        if (!v.empty()) {
            bool ok = true;
            for (size_t i = 0; i < v.size(); i++) { unsigned char c = (unsigned char)v[i]; if (i == 0 && c == '+') continue; if (!isdigit(c)) { ok = false; break; } }
            if (ok) { u->setPhone(v); setColor(CLR_SUCCESS); cout << "  (Телефон изменён)\n"; }
            else { setColor(CLR_ERROR); cout << "  (Только цифры, не изменено)\n"; }
            setColor(CLR_NORMAL);
        }
        setColor(CLR_INPUT); cout << "  Возраст [" << u->getAge() << "]: "; setColor(CLR_NORMAL); getline(cin, v);
        if (!v.empty()) {
            istringstream iss(v); int nv; char l;
            if ((iss >> nv) && !(iss >> l) && nv >= 18 && nv <= 120) { u->setAge(nv); setColor(CLR_SUCCESS); cout << "  (Возраст изменён)\n"; }
            else { setColor(CLR_ERROR); cout << "  (Неверный возраст, не изменено)\n"; }
            setColor(CLR_NORMAL);
        }
        setColor(CLR_INPUT); cout << "  О себе [" << u->getAboutInfo() << "]: "; setColor(CLR_NORMAL); getline(cin, v);
        if (!v.empty()) { u->setAboutInfo(v); setColor(CLR_SUCCESS); cout << "  (Информация о себе изменена)\n"; setColor(CLR_NORMAL); }

        if (role == 0) {
            Client* c = dynamic_cast<Client*>(u);
            if (c) {
                setColor(CLR_INPUT); cout << "  Пол (1-муж,2-жен) [" << c->getGender() << "]: "; setColor(CLR_NORMAL); getline(cin, v);
                if (!v.empty()) {
                    istringstream iss(v); int nv; char l;
                    if ((iss >> nv) && !(iss >> l) && nv >= 1 && nv <= 2) c->setGender(nv);
                }
            }
        }
        else if (role == 1) {
            Pilot* p = dynamic_cast<Pilot*>(u);
            if (p) {
                setColor(CLR_INPUT); cout << "  Стаж [" << p->getExperience() << "]: "; setColor(CLR_NORMAL); getline(cin, v); if (!v.empty()) { istringstream iss(v); int nv; char l; if ((iss >> nv) && !(iss >> l) && nv >= 0 && nv <= 60) p->setExperience(nv); }
                setColor(CLR_INPUT); cout << "  Образование (1-сред,2-высш) [" << p->getEducation() << "]: "; setColor(CLR_NORMAL); getline(cin, v); if (!v.empty()) { istringstream iss(v); int nv; char l; if ((iss >> nv) && !(iss >> l) && nv >= 1 && nv <= 2) p->setEducation(nv); }
            }
        }
        else if (role == 2) {
            Stewardess* s = dynamic_cast<Stewardess*>(u);
            if (s) {
                setColor(CLR_INPUT); cout << "  Стаж [" << s->getExperience() << "]: "; setColor(CLR_NORMAL); getline(cin, v); if (!v.empty()) { istringstream iss(v); int nv; char l; if ((iss >> nv) && !(iss >> l) && nv >= 0 && nv <= 60) s->setExperience(nv); }
                setColor(CLR_INPUT); cout << "  Статус обучения (0-нет,1-ожид,2-одобр,3-откл) [" << s->getTrainingStatus() << "]: "; setColor(CLR_NORMAL); getline(cin, v); if (!v.empty()) { istringstream iss(v); int nv; char l; if ((iss >> nv) && !(iss >> l) && nv >= 0 && nv <= 3) s->setTrainingStatus(nv); }
            }
        }
        else if (role == 3) {
            Dispatcher* d = dynamic_cast<Dispatcher*>(u);
            if (d) {
                setColor(CLR_INPUT); cout << "  Стаж [" << d->getExperience() << "]: "; setColor(CLR_NORMAL); getline(cin, v); if (!v.empty()) { istringstream iss(v); int nv; char l; if ((iss >> nv) && !(iss >> l) && nv >= 0 && nv <= 60) d->setExperience(nv); }
                setColor(CLR_INPUT); cout << "  Образование (1-сред,2-высш) [" << d->getEducation() << "]: "; setColor(CLR_NORMAL); getline(cin, v); if (!v.empty()) { istringstream iss(v); int nv; char l; if ((iss >> nv) && !(iss >> l) && nv >= 1 && nv <= 2) d->setEducation(nv); }
            }
        }
        else if (role == 4) {
            Admin* a = dynamic_cast<Admin*>(u);
            if (a) {
                setColor(CLR_INPUT); cout << "  Должность [" << a->getPosition() << "]: "; setColor(CLR_NORMAL); getline(cin, v);
                if (!v.empty()) a->setPosition(v);
                setColor(CLR_INPUT); cout << "  Образование (1-сред,2-высш) [" << a->getEducation() << "]: "; setColor(CLR_NORMAL); getline(cin, v);
                if (!v.empty()) { istringstream iss(v); int nv; char l; if ((iss >> nv) && !(iss >> l) && nv >= 1 && nv <= 2) a->setEducation(nv); }
            }
        }
        saveData();
        setColor(CLR_SUCCESS); cout << "\n  [OK] Все изменения сохранены.\n"; setColor(CLR_NORMAL); waitKey();
    }

    void AirportSystem::clearUsersByRole(int role, Admin* currentAdmin) {
        cls(); setColor(CLR_ERROR);
        cout << "\n  ОЧИСТКА РОЛИ: " << getRoleName(role) << "\n"; printLine(62, '-'); setColor(CLR_NORMAL);

        if (role == 4) {
            int adminCount = 0;
            users_.forEach([&](const User& u) {
                if (u.getRole() == 4 && u.isActive()) adminCount++;
                });
            if (adminCount <= 1) {
                setColor(CLR_ERROR);
                cout << "  [!] Нельзя удалить всех админов (включая себя).\n";
                setColor(CLR_NORMAL); waitKey(); return;
            }
        }

        cout << "  Все данные роли " << getRoleName(role) << " будут удалены каскадно:\n";
        cout << "  - экипажи в рейсах,\n  - билеты клиентов (если это клиенты).\n";
        cout << "  Уверены? (да/нет): ";
        string v; getline(cin, v);
        if (v != "да") return;

        vector<string> toDelete;
        for (size_t i = 0; i < users_.size(); i++) {
            User* u = users_.at(i);
            if (u->getRole() == role && u->isActive()) {
                if (currentAdmin && sameLogin(u->getLogin(), currentAdmin->getLogin())) continue;
                toDelete.push_back(u->getLogin());
            }
        }

        for (const string& login : toDelete) {
            flights_.forEachMut([&](Flight& f) { f.removeCrew(login); });
        }

        vector<size_t> tRemove;
        for (size_t i = 0; i < tickets_.size(); i++) {
            for (const string& login : toDelete) {
                if (sameLogin(tickets_.at(i)->getClientLogin(), login)) { tRemove.push_back(i); break; }
            }
        }
        for (int i = (int)tRemove.size() - 1; i >= 0; i--) tickets_.removeAt(tRemove[i]);

        vector<size_t> uRemove;
        for (size_t i = 0; i < users_.size(); i++) {
            User* u = users_.at(i);
            if (u->getRole() == role && u->isActive()) {
                if (currentAdmin && sameLogin(u->getLogin(), currentAdmin->getLogin())) continue;
                uRemove.push_back(i);
            }
        }
        for (int i = (int)uRemove.size() - 1; i >= 0; i--) users_.removeAt(uRemove[i]);

        saveData();
        setColor(CLR_SUCCESS);
        cout << "\n  [OK] Удалено пользователей: " << toDelete.size() << "\n";
        setColor(CLR_NORMAL); waitKey();
    }

    void AirportSystem::purgeCancelledTickets() {
        cls(); setColor(CLR_TITLE);
        cout << "\n  ОЧИСТКА ОТМЕНЁННЫХ БИЛЕТОВ\n"; printLine(62, '-'); setColor(CLR_NORMAL);
        int cnt = 0;
        tickets_.forEach([&](const Ticket& t) {
            if (!t.isActive() || t.getStatus() == 2) cnt++;
            });
        if (cnt == 0) {
            setColor(CLR_HINT); cout << "  Нет отменённых билетов.\n"; setColor(CLR_NORMAL);
            waitKey(); return;
        }
        cout << "  Найдено отменённых: " << cnt << "\n";
        cout << "  Удалить окончательно? (да/нет): ";
        string v; getline(cin, v);
        if (v != "да") return;
        vector<size_t> toRemove;
        for (size_t i = 0; i < tickets_.size(); i++) {
            if (!tickets_.at(i)->isActive() || tickets_.at(i)->getStatus() == 2) toRemove.push_back(i);
        }
        for (int i = (int)toRemove.size() - 1; i >= 0; i--) tickets_.removeAt(toRemove[i]);
        saveData();
        setColor(CLR_SUCCESS); cout << "  [OK] Удалено: " << cnt << "\n"; setColor(CLR_NORMAL);
        waitKey();
    }

    void AirportSystem::adminFilterByFIO() {
        cls(); setColor(CLR_TITLE);
        cout << "\n  ПОИСК ПО ФИО\n"; printLine(62, '-'); setColor(CLR_NORMAL);
        string query = inputStr("Введите ФИО или его часть");
        string qLow = query;
        for (char& c : qLow) c = (char)tolower((unsigned char)c);
        cls(); setColor(CLR_TITLE);
        cout << "\n  РЕЗУЛЬТАТЫ: \"" << query << "\"\n"; printLine(62, '-'); setColor(CLR_NORMAL);
        bool found = false;
        users_.forEach([&](const User& u) {
            if (!u.isActive()) return;
            string fLow = u.getFio();
            for (char& c : fLow) c = (char)tolower((unsigned char)c);
            if (fLow.find(qLow) != string::npos) { found = true; u.displayInfo(); printLine(40, '-'); }
            });
        if (!found) { setColor(CLR_INPUT); cout << "\n  Никого.\n"; setColor(CLR_NORMAL); }
        waitKey();
    }

    void AirportSystem::adminSearchFlightsByPrice() {
        cls(); setColor(CLR_TITLE);
        cout << "\n  ПОИСК РЕЙСОВ ПО ЦЕНЕ\n"; printLine(62, '-'); setColor(CLR_NORMAL);
        double mn = safeInput<double>("Мин. стоимость (BYN)", 0.0, 999999.0);
        double mx = safeInput<double>("Макс. стоимость (BYN)", mn, 999999.0);
        cls(); setColor(CLR_TITLE);
        cout << "\n  ДИАПАЗОН " << fixed << setprecision(2) << mn << " — " << mx << " BYN\n";
        printLine(62, '-'); setColor(CLR_NORMAL);
        bool found = false;
        flights_.forEach([&](const Flight& f) {
            if (f.getBasePrice() < mn || f.getBasePrice() > mx) return;
            found = true;
            f.displayInfo();
            auto dispCrewLine = [&](int role, const char* label) {
                setColor(CLR_INFO); cout << "  " << label << ": "; setColor(CLR_NORMAL);
                bool first = true;
                for (const string& login : f.getCrew()) {
                    User* cu = users_.find([&](const User& uu) {
                        return sameLogin(uu.getLogin(), login) && uu.isActive();
                        });
                    if (cu && cu->getRole() == role) {
                        if (!first) cout << ", ";
                        cout << cu->getFio();
                        first = false;
                    }
                }
                if (first) cout << "(нет)";
                cout << "\n";
                };
            dispCrewLine(1, "Пилоты");
            dispCrewLine(2, "Стюардессы");
            printLine(40, '-');
            });
        if (!found) { setColor(CLR_INPUT); cout << "\n  Нет рейсов.\n"; setColor(CLR_NORMAL); }
        waitKey();
    }

    void AirportSystem::sortUsersByFio() {
        cls(); setColor(CLR_TITLE);
        cout << "\n  ПОЛЬЗОВАТЕЛИ (ПО РОЛЯМ, ВНУТРИ — ПО ФИО)\n"; printLine(62, '='); setColor(CLR_NORMAL);

        users_.sortBy([](const User& a, const User& b) {
            if (a.getRole() != b.getRole()) return a.getRole() < b.getRole();
            return a.getFio() < b.getFio();
            });

        int currentRole = -1;
        bool found = false;
        users_.forEach([&](const User& u) {
            if (!u.isActive()) return;
            found = true;
            if (u.getRole() != currentRole) {
                if (currentRole != -1) cout << "\n";
                currentRole = u.getRole();
                setColor(CLR_INFO);
                cout << "  --- " << getRoleName(currentRole) << " ---\n";
                setColor(CLR_NORMAL);
            }
            cout << "    " << setw(35) << left << fmtCol(u.getFio(), 35)
                << " | " << u.getLogin() << "\n";
            });

        if (!found) { setColor(CLR_HINT); cout << "\n  Нет пользователей.\n"; setColor(CLR_NORMAL); }
        waitKey();
    }

    void AirportSystem::sortFlightsByPrice() {
        cls(); setColor(CLR_TITLE);
        cout << "\n  РЕЙСЫ (по цене)\n"; printLine(62, '='); setColor(CLR_NORMAL);
        flights_.sortBy([](const Flight& a, const Flight& b) { return a.getBasePrice() < b.getBasePrice(); });
        flights_.forEach([&](const Flight& f) {
            cout << "  " << setw(10) << left << f.getFlightNumber() << " | " << setw(20) << fmtCol(f.getDestination(), 20) << " | " << fixed << setprecision(2) << f.getBasePrice() << " BYN\n";
            });
        waitKey();
    }

    void AirportSystem::flightsByDestination() {
        while (true) {
            cls(); setColor(CLR_TITLE);
            cout << "\n  КОЛИЧЕСТВО РЕЙСОВ ПО НАПРАВЛЕНИЯМ\n"; printLine(62, '-'); setColor(CLR_NORMAL);
            vector<pair<string, int>> counts;
            flights_.forEach([&](const Flight& f) {
                bool fnd = false;
                for (auto& p : counts) if (p.first == f.getDestination()) { p.second++; fnd = true; break; }
                if (!fnd) counts.push_back({ f.getDestination(), 1 });
                });
            if (counts.empty()) { setColor(CLR_HINT); cout << "  Нет рейсов.\n"; setColor(CLR_NORMAL); waitKey(); return; }
            cout << "  0) Назад\n";
            for (size_t i = 0; i < counts.size(); i++) cout << "  " << (i + 1) << ") " << counts[i].first << " — " << counts[i].second << " рейс(ов)\n";
            int ch = safeInput<int>("Выбор", 0, (int)counts.size());
            if (ch == 0) return;
            string dir = counts[ch - 1].first;
            cls(); setColor(CLR_TITLE);
            cout << "\n  РЕЙСЫ В " << dir << "\n"; printLine(110, '-');
            cout << left << "  " << setw(10) << "Рейс" << setw(22) << "Вылет" << setw(18) << "Самолёт" << setw(12) << "Цена" << "\n";
            printLine(110, '-'); setColor(CLR_NORMAL);
            int total = 0;
            flights_.forEach([&](const Flight& f) {
                if (f.getDestination() != dir) return;
                total++;
                cout << left << "  " << setw(10) << f.getFlightNumber() << setw(22) << f.getDepartureTime()
                    << setw(18) << fmtCol(f.getAircraftModel(), 18) << setw(12) << fixed << setprecision(2) << f.getBasePrice() << "\n";
                });
            printLine(110, '-');
            cout << "  Итого: " << total << "\n";
            waitKey();
        }
    }

    void AirportSystem::approveUsers() {
        cls(); setColor(CLR_TITLE);
        cout << "\n  ЗАЯВКИ ПОЛЬЗОВАТЕЛЕЙ\n"; printLine(62, '='); setColor(CLR_NORMAL);
        bool found = false;
        users_.forEachMut([&](User& u) {
            if (!u.isActive() || u.isApproved()) return;
            Admin* a = dynamic_cast<Admin*>(&u);
            if (a && a->isMainAdmin()) return;
            found = true;
            u.displayInfo();
            cout << "\n  Подтвердить? (да/нет): ";
            string v; getline(cin, v);
            if (v == "да") { u.setApproved(true); setColor(CLR_SUCCESS); cout << "  [OK]\n"; }
            else { u.setActive(false); setColor(CLR_ERROR); cout << "  Отклонён.\n"; }
            setColor(CLR_NORMAL);
            });
        if (!found) { setColor(CLR_HINT); cout << "\n  Нет заявок.\n"; setColor(CLR_NORMAL); }
        saveData(); waitKey();
    }

    void AirportSystem::approveTraining() {
        cls(); setColor(CLR_TITLE);
        cout << "\n  ЗАЯВКИ НА ОБУЧЕНИЕ СТЮАРДЕСС\n"; printLine(62, '='); setColor(CLR_NORMAL);
        bool found = false;
        users_.forEachMut([&](User& u) {
            if (u.getRole() != 2 || !u.isActive()) return;
            Stewardess* s = dynamic_cast<Stewardess*>(&u);
            if (!s || s->getTrainingStatus() != 1) return;
            found = true;
            s->displayInfo();
            cout << "\n  Одобрить? (да/нет): ";
            string v; getline(cin, v);
            if (v == "да") { s->setTrainingStatus(2); setColor(CLR_SUCCESS); cout << "  [OK]\n"; }
            else { s->setTrainingStatus(3); setColor(CLR_ERROR); cout << "  Отклонено.\n"; }
            setColor(CLR_NORMAL);
            });
        if (!found) { setColor(CLR_HINT); cout << "\n  Нет заявок.\n"; setColor(CLR_NORMAL); }
        saveData(); waitKey();
    }

    void AirportSystem::addAircraft() {
        cls(); setColor(CLR_TITLE);
        cout << "\n  ДОБАВЛЕНИЕ САМОЛЁТА\n"; printLine(62, '-'); setColor(CLR_NORMAL);
        auto a = make_unique<Aircraft>();
        a->setModel(inputStr("Модель"));
        int business = safeInput<int>("Количество мест бизнес-класса", 0, 1000);
        int economy = safeInput<int>("Количество мест стандартного класса", 1, 1000);
        a->setSeatConfiguration(business, economy);
        a->setTailNumber(inputStr("Борт"));
        a->setAvailable(true);
        aircrafts_.add(std::move(a));
        saveData();
        setColor(CLR_SUCCESS); cout << "\n  [OK] Добавлен.\n"; setColor(CLR_NORMAL); waitKey();
    }

    void AirportSystem::run() {
        while (true) {
            const char* items[] = { "Вход под пользователем", "Вход под администратором", "Выход" };
            int choice = navigateMenu("АЭРОПОРТ — УЧЁТ ДЕЯТЕЛЬНОСТИ", items, 3);
            if (choice == 0) userMenu();
            else if (choice == 1) adminLogin();
            else {
                cls(); setColor(CLR_SUCCESS);
                cout << "\n\n"; printLine(62, '=');
                cout << "  До новых встреч!\n"; printLine(62, '=');
                setColor(CLR_NORMAL); cout << "\n";
                Sleep(1200); saveData(); return;
            }
        }
    }

    void AirportSystem::userMenu() {
        while (true) {
            const char* items[] = { "Клиент", "Стюардесса", "Пилот", "Авиадиспетчер", "Выход" };
            int choice = navigateMenu("МЕНЮ ПОЛЬЗОВАТЕЛЯ", items, 5);
            if (choice == 4) return;
            int role = (choice == 0) ? 0 : (choice == 1 ? 2 : (choice == 2 ? 1 : 3));
            roleMenu(role);
        }
    }

    void AirportSystem::roleMenu(int role) {
        while (true) {
            const char* items[] = { "Регистрация", "Авторизация", "Выход" };
            int choice = navigateMenu(getRoleName(role), items, 3);
            if (choice == 0) registerUser(role);
            else if (choice == 1) {
                User* u = login(role);
                if (u) u->showMenu(*this);
            }
            else return;
        }
    }

    void AirportSystem::adminLogin() {
        roleMenu(4);
    }



}


