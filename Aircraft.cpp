#define _CRT_SECURE_NO_WARNINGS
#include "Aircraft.h"
#include "Utils.h"

using namespace std;

namespace airport {

    void Aircraft::displayInfo() const {
        setColor(CLR_INFO); cout << "\n  Модель:      "; setColor(CLR_NORMAL); cout << model_ << "\n";
        setColor(CLR_INFO); cout << "  Борт. номер: "; setColor(CLR_NORMAL); cout << tailNumber_ << "\n";
        setColor(CLR_INFO); cout << "  Вместимость: "; setColor(CLR_NORMAL); cout << capacity_ << " мест (бизнес: " << businessSeats_ << ", стандарт: " << economySeats_ << ")\n";
        setColor(CLR_INFO); cout << "  Доступен:    "; setColor(CLR_NORMAL); cout << (available_ ? "Да" : "Нет") << "\n";
    }

    ostream& operator<<(ostream& os, const Aircraft& a) {
        os << a.model_ << " [" << a.tailNumber_ << "] (" << a.capacity_ << " мест)";
        return os;
    }

    istream& operator>>(istream& is, Aircraft& a) {
        is >> a.model_ >> a.tailNumber_ >> a.capacity_; return is;
    }

}