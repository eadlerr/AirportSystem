#pragma once
#include <iostream>
#include <string>
#include "Utils.h"

namespace airport {

    class Ticket {
    private:
        int id_, seat_, status_;
        std::string clientLogin_, flightNumber_;
        double price_;
        int serviceClass_, mealType_, baggageType_;
        double farePrice_, mealPrice_, baggagePrice_;
        bool active_;
        int cancellationReason_;
        bool cancellationNoticeShown_;
    public:
        Ticket() : id_(0), seat_(0), status_(0), price_(0.0), serviceClass_(0), mealType_(0), baggageType_(0), farePrice_(0.0), mealPrice_(0.0), baggagePrice_(0.0), active_(true), cancellationReason_(0), cancellationNoticeShown_(false) {}
        int getId() const { return id_; }
        const std::string& getClientLogin() const { return clientLogin_; }
        const std::string& getFlightNumber() const { return flightNumber_; }
        int getSeat() const { return seat_; }
        double getPrice() const { return price_; }
        int getServiceClass() const { return serviceClass_; }
        int getMealType() const { return mealType_; }
        int getBaggageType() const { return baggageType_; }
        double getFarePrice() const { return farePrice_; }
        double getMealPrice() const { return mealPrice_; }
        double getBaggagePrice() const { return baggagePrice_; }
        int getStatus() const { return status_; }
        bool isActive() const { return active_; }
        int getCancellationReason() const { return cancellationReason_; }
        bool isCancellationNoticeShown() const { return cancellationNoticeShown_; }
        void setId(int v) { id_ = v; }
        void setClientLogin(const std::string& v) { clientLogin_ = v; }
        void setFlightNumber(const std::string& v) { flightNumber_ = v; }
        void setSeat(int v) { seat_ = v; }
        void setPrice(double v) { price_ = v; }
        void setServiceClass(int v) { serviceClass_ = v; }
        void setMealType(int v) { mealType_ = v; }
        void setBaggageType(int v) { baggageType_ = v; }
        void setFarePrice(double v) { farePrice_ = v; }
        void setMealPrice(double v) { mealPrice_ = v; }
        void setBaggagePrice(double v) { baggagePrice_ = v; }
        void setStatus(int v) { status_ = v; }
        void setActive(bool v) { active_ = v; }
        void setCancellationReason(int v) { cancellationReason_ = v; }
        void setCancellationNoticeShown(bool v) { cancellationNoticeShown_ = v; }

        void displayInfo(int displayId = -1, const std::string& clientFio = "") const;
        friend std::ostream& operator<<(std::ostream& os, const Ticket& t);
        friend std::istream& operator>>(std::istream& is, Ticket& t);
        bool operator==(const Ticket& o) const { return id_ == o.id_; }
        bool operator<(const Ticket& o) const { return price_ < o.price_; }
    };

}