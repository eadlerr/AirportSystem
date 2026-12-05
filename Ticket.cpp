#define _CRT_SECURE_NO_WARNINGS
#include "Ticket.h"

using namespace std;

namespace airport {

    void Ticket::displayInfo(int displayId, const string& clientFio) const {
        setColor(CLR_INFO); cout << "\n  Билет №"; setColor(CLR_NORMAL); cout << (displayId != -1 ? displayId : id_) << "\n";
        setColor(CLR_INFO); cout << "  Клиент:    "; setColor(CLR_NORMAL);
        if (clientFio.empty()) cout << clientLogin_ << "\n";
        else cout << clientFio << "\n";
        setColor(CLR_INFO); cout << "  Рейс:      "; setColor(CLR_NORMAL); cout << flightNumber_ << "\n";
        setColor(CLR_INFO); cout << "  Место:     "; setColor(CLR_NORMAL); cout << seat_ << "\n";
        setColor(CLR_INFO); cout << "  Класс:     "; setColor(CLR_NORMAL); cout << (serviceClass_ == 1 ? "Бизнес" : "Стандарт (эконом)") << "\n";
        setColor(CLR_INFO); cout << "  Питание:   "; setColor(CLR_NORMAL);
        cout << (mealType_ == 0 ? "Без питания" : mealType_ == 1 ? "Стандартное меню" : mealType_ == 2 ? "Вегетарианское меню" : "Детское/диетическое меню") << " (" << fixed << setprecision(2) << mealPrice_ << " BYN)\n";
        setColor(CLR_INFO); cout << "  Багаж:     "; setColor(CLR_NORMAL);
        cout << (serviceClass_ == 1 ? "До 32 кг (включён)" : baggageType_ == 0 ? "Ручная кладь до 10 кг" : baggageType_ == 1 ? "До 23 кг" : "До 32 кг") << " (" << baggagePrice_ << " BYN)\n";
        setColor(CLR_INFO); cout << "  Тариф:     "; setColor(CLR_NORMAL); cout << farePrice_ << " BYN\n";
        setColor(CLR_INFO); cout << "  Стоимость: "; setColor(CLR_NORMAL); cout << fixed << setprecision(2) << price_ << " BYN\n";
        setColor(CLR_INFO); cout << "  Статус:    "; setColor(CLR_NORMAL); cout << getTicketStatusName(status_) << "\n";
    }

    ostream& operator<<(ostream& os, const Ticket& t) {
        os << "Билет #" << t.id_ << " (" << t.clientLogin_ << ", рейс " << t.flightNumber_ << ")";
        return os;
    }

    istream& operator>>(istream& is, Ticket& t) {
        is >> t.id_ >> t.clientLogin_ >> t.flightNumber_ >> t.price_; return is;
    }

}