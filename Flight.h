#pragma once
#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include "Utils.h"

namespace airport {

    class Flight {
    private:
        std::string flightNumber_, origin_, destination_, departureTime_, arrivalTime_, aircraftModel_;
        int status_;
        int businessSeats_, economySeats_;
        double basePrice_;
        bool approved_;
        std::vector<std::string> crewLogins_;
        char* notes_;

        static char* dupStr(const char* src) {
            if (!src) return nullptr;
            size_t n = strlen(src) + 1;
            char* dst = new char[n];
            strcpy_s(dst, n, src); 
            return dst;
        }

    public:
        Flight() : status_(0), businessSeats_(-1), economySeats_(-1), basePrice_(0.0), approved_(true), notes_(nullptr) {}

        Flight(const Flight& o)
            : flightNumber_(o.flightNumber_), origin_(o.origin_), destination_(o.destination_),
            departureTime_(o.departureTime_), arrivalTime_(o.arrivalTime_),
            aircraftModel_(o.aircraftModel_), status_(o.status_), businessSeats_(o.businessSeats_), economySeats_(o.economySeats_), basePrice_(o.basePrice_),
            approved_(o.approved_), crewLogins_(o.crewLogins_), notes_(dupStr(o.notes_)) {
        }

        Flight& operator=(const Flight& o) {
            if (this != &o) {
                flightNumber_ = o.flightNumber_; origin_ = o.origin_; destination_ = o.destination_;
                departureTime_ = o.departureTime_; arrivalTime_ = o.arrivalTime_;
                aircraftModel_ = o.aircraftModel_; status_ = o.status_; businessSeats_ = o.businessSeats_; economySeats_ = o.economySeats_; basePrice_ = o.basePrice_;
                approved_ = o.approved_; crewLogins_ = o.crewLogins_;
                delete[] notes_;
                notes_ = dupStr(o.notes_);
            }
            return *this;
        }

        ~Flight() { delete[] notes_; }

        const char* getNotes() const { return notes_ ? notes_ : ""; }
        void setNotes(const std::string& s);

        const std::string& getFlightNumber() const { return flightNumber_; }
        const std::string& getOrigin() const { return origin_; }
        const std::string& getDestination() const { return destination_; }
        const std::string& getDepartureTime() const { return departureTime_; }
        const std::string& getArrivalTime() const { return arrivalTime_; }
        const std::string& getAircraftModel() const { return aircraftModel_; }
        int getStatus() const { return status_; }
        int getBusinessSeats() const { return businessSeats_; }
        int getEconomySeats() const { return economySeats_; }
        bool hasCustomSeatConfiguration() const { return businessSeats_ >= 0 && economySeats_ >= 0; }
        double getBasePrice() const { return basePrice_; }
        bool isApproved() const { return approved_; }
        const std::vector<std::string>& getCrew() const { return crewLogins_; }
        void setFlightNumber(const std::string& v) { flightNumber_ = v; }
        void setOrigin(const std::string& v) { origin_ = v; }
        void setDestination(const std::string& v) { destination_ = v; }
        void setDepartureTime(const std::string& v) { departureTime_ = v; }
        void setArrivalTime(const std::string& v) { arrivalTime_ = v; }
        void setAircraftModel(const std::string& v) { aircraftModel_ = v; }
        void setStatus(int s) { status_ = s; }
        void setSeatConfiguration(int business, int economy) { businessSeats_ = business; economySeats_ = economy; }
        void clearSeatConfiguration() { businessSeats_ = economySeats_ = -1; }
        void setBasePrice(double p) { basePrice_ = p; }
        void setApproved(bool a) { approved_ = a; }
        void addCrew(const std::string& login) { crewLogins_.push_back(login); }
        void clearCrew() { crewLogins_.clear(); }
        void removeCrew(const std::string& login) {
            crewLogins_.erase(
                std::remove_if(crewLogins_.begin(), crewLogins_.end(),
                    [&](const std::string& c) { return sameLogin(c, login); }),
                crewLogins_.end());
        }
        bool hasCrew(const std::string& login) const {
            for (const std::string& c : crewLogins_) if (sameLogin(c, login)) return true;
            return false;
        }


        void displayInfo() const;
        void displayInfo(bool shortForm) const {
            if (shortForm) std::cout << "  " << flightNumber_ << " | " << origin_ << " -> " << destination_ << "\n";
            else displayInfo();
        }
        friend std::ostream& operator<<(std::ostream& os, const Flight& f);
        friend std::istream& operator>>(std::istream& is, Flight& f);
        bool operator==(const Flight& o) const { return flightNumber_ == o.flightNumber_; }
        bool operator<(const Flight& o) const { return basePrice_ < o.basePrice_; }
    };

}
