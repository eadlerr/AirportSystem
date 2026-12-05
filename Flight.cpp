#define _CRT_SECURE_NO_WARNINGS
#include "Flight.h"
#include "AirportSystem.h"

using namespace std;

namespace airport {

    void Flight::setNotes(const string& s) {
        delete[] notes_; notes_ = nullptr;
        if (!s.empty()) {
            string san = s;
            for (char& c : san) if (c == '|' || c == '\n') c = ' ';
            notes_ = new char[san.size() + 1];
            strcpy(notes_, san.c_str());
        }
    }

    void Flight::displayInfo() const {
        setColor(CLR_INFO); cout << "\n  Рейс:        "; setColor(CLR_NORMAL); cout << flightNumber_ << "\n";
        setColor(CLR_INFO); cout << "  Откуда:      "; setColor(CLR_NORMAL); cout << origin_ << "\n";
        setColor(CLR_INFO); cout << "  Куда:        "; setColor(CLR_NORMAL); cout << destination_ << "\n";
        setColor(CLR_INFO); cout << "  Вылет:       "; setColor(CLR_NORMAL); cout << departureTime_ << "\n";
        setColor(CLR_INFO); cout << "  Прилёт:      "; setColor(CLR_NORMAL); cout << arrivalTime_ << "\n";
        setColor(CLR_INFO); cout << "  Самолёт:     "; setColor(CLR_NORMAL); cout << aircraftModel_ << "\n";
        setColor(CLR_INFO); cout << "  Статус:      "; setColor(CLR_NORMAL); cout << getFlightStatusName(status_) << "\n";
        setColor(CLR_INFO); cout << "  Базовая цена: "; setColor(CLR_NORMAL); cout << fixed << setprecision(2) << basePrice_ << " BYN\n";
        if (notes_ && notes_[0]) {
            setColor(CLR_INFO); cout << "  Заметки:     "; setColor(CLR_NORMAL); cout << notes_ << "\n";
        }
        // Экипаж выводится отдельно в AirportSystem.cpp через dispCrewLine(...)
    }

    ostream& operator<<(ostream& os, const Flight& f) {
        os << f.flightNumber_ << ": " << f.origin_ << " -> " << f.destination_
            << " (" << f.basePrice_ << " BYN)";
        return os;
    }

    istream& operator>>(istream& is, Flight& f) {
        is >> f.flightNumber_ >> f.origin_ >> f.destination_ >> f.basePrice_; return is;
    }

}

