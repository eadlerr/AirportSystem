#pragma once
#include <iostream>
#include <string>

namespace airport {

    class Aircraft {
    private:
        std::string model_, tailNumber_;
        int capacity_;
        int businessSeats_, economySeats_;
        bool available_;
    public:
        Aircraft() : capacity_(0), businessSeats_(0), economySeats_(0), available_(true) {}
        const std::string& getModel() const { return model_; }
        const std::string& getTailNumber() const { return tailNumber_; }
        int getCapacity() const { return capacity_; }
        int getBusinessSeats() const { return businessSeats_; }
        int getEconomySeats() const { return economySeats_; }
        bool isAvailable() const { return available_; }
        void setModel(const std::string& m) { model_ = m; }
        void setTailNumber(const std::string& t) { tailNumber_ = t; }
        void setCapacity(int c) { capacity_ = c; }
        void setBusinessSeats(int c) { businessSeats_ = c; }
        void setEconomySeats(int c) { economySeats_ = c; }
        void setSeatConfiguration(int business, int economy) { businessSeats_ = business; economySeats_ = economy; capacity_ = business + economy; }
        void setAvailable(bool a) { available_ = a; }

        void displayInfo() const;

        friend std::ostream& operator<<(std::ostream& os, const Aircraft& a);
        friend std::istream& operator>>(std::istream& is, Aircraft& a);
        bool operator==(const Aircraft& o) const { return model_ == o.model_; }
        bool operator<(const Aircraft& o) const { return capacity_ < o.capacity_; }
    };

}