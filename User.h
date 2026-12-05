#pragma once
#include <string>
#include <vector>
#include <memory>
#include "Utils.h"

namespace airport {
    class AirportSystem;

    // базовый абстрактный класс 
    class User {
    protected:
        int id_;
        std::string login_, passwordHash_, fio_, email_, phone_;
        int age_;
        bool active_, approved_;
        int role_;
        std::string about_;
        std::vector<std::string> notifications_;
        static int nextId_;
    public:
        User();
        virtual ~User() = default;

        int getId() const { return id_; }
        const std::string& getLogin() const { return login_; }
        const std::string& getPasswordHash() const { return passwordHash_; }
        const std::string& getFio() const { return fio_; }
        const std::string& getEmail() const { return email_; }
        const std::string& getPhone() const { return phone_; }
        int getAge() const { return age_; }
        bool isActive() const { return active_; }
        bool isApproved() const { return approved_; }
        int getRole() const { return role_; }
        const std::string& getAbout() const { return about_; }
        const std::string& getAboutInfo() const { return about_; }
        const std::vector<std::string>& getNotifications() const { return notifications_; }

        void setLogin(const std::string& l) { login_ = l; }
        void setPasswordHash(const std::string& h) { passwordHash_ = h; }
        void setFio(const std::string& f) { fio_ = f; }
        void setEmail(const std::string& e) { email_ = e; }
        void setPhone(const std::string& p) { phone_ = p; }
        void setAge(int a) { age_ = a; }
        void setActive(bool a) { active_ = a; }
        void setApproved(bool a) { approved_ = a; }
        void setRole(int r) { role_ = r; }
        void setAbout(const std::string& a) {
            about_ = a;
            for (char& ch : about_) if (ch == '|' || ch == '\n' || ch == '\r') ch = ' ';
        }
        void setAboutInfo(const std::string& a) { setAbout(a); }

        void addNotification(const std::string& msg) { notifications_.push_back(msg); }
        void clearNotifications() { notifications_.clear(); }

        static int getNextId() { return nextId_; }
        static void resetCounter(int v) { nextId_ = v; }

        virtual void displayInfo() const = 0;
        virtual void editProfile() = 0;
        virtual void showMenu(AirportSystem& sys) = 0;

        virtual void displayInfo(bool shortForm) const {
            if (shortForm) std::cout << "  " << fio_ << "\n";
            else displayInfo();
        }

        friend std::ostream& operator<<(std::ostream& os, const User& u);
        friend std::istream& operator>>(std::istream& is, User& u);
        bool operator==(const User& o) const { return sameLogin(login_, o.login_); }
        bool operator<(const User& o) const { return fio_ < o.fio_; }
    };

    class Client : public User {
    private:
        int gender_;
        std::vector<Card> cards_;
    public:
        Client();
        int getGender() const { return gender_; }
        void setGender(int g) { gender_ = g; }

        const std::vector<Card>& getCards() const { return cards_; }
        void addCard(const Card& c) { cards_.push_back(c); }
        void removeCard(size_t idx) { if (idx < cards_.size()) cards_.erase(cards_.begin() + idx); }
        void clearCards() { cards_.clear(); }

        void displayInfo() const override;
        void editProfile() override;
        void showMenu(AirportSystem& sys) override;
    };

    class Employee : public User {
    protected:
        int experience_;
    public:
        Employee();
        int getExperience() const { return experience_; }
        void setExperience(int e) { experience_ = e; }
        virtual void displayEmployeePart() const;
        void displayInfo() const override = 0;
    };

    class Pilot : public Employee {
    private:
        int education_;
    public:
        Pilot();
        int getEducation() const { return education_; }
        void setEducation(int e) { education_ = e; }
        void displayInfo() const override;
        void editProfile() override;
        void showMenu(AirportSystem& sys) override;
    };

    class Stewardess : public Employee {
    private:
        int trainingStatus_;
    public:
        Stewardess();
        int getTrainingStatus() const { return trainingStatus_; }
        void setTrainingStatus(int s) { trainingStatus_ = s; }
        void displayInfo() const override;
        void editProfile() override;
        void showMenu(AirportSystem& sys) override;
    };

    class Dispatcher : public Employee {
    private:
        int education_;
    public:
        Dispatcher();
        int getEducation() const { return education_; }
        void setEducation(int e) { education_ = e; }
        void displayInfo() const override;
        void editProfile() override;
        void showMenu(AirportSystem& sys) override;
    };

    class Admin : public Employee {
    private:
        std::string position_;
        int education_;
        bool mainAdmin_;
    public:
        Admin();
        const std::string& getPosition() const { return position_; }
        int getEducation() const { return education_; }
        bool isMainAdmin() const { return mainAdmin_; }
        void setPosition(const std::string& p) { position_ = p; }
        void setEducation(int e) { education_ = e; }
        void setMainAdmin(bool m) { mainAdmin_ = m; }
        void displayInfo() const override;
        void editProfile() override;
        void showMenu(AirportSystem& sys) override;
    };

    class UserFactory {
    public:
        static std::unique_ptr<User> create(int role);
    };

} 
