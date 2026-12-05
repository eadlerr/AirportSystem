#pragma once
#include <string>
#include <vector>
#include "Repository.h"
#include "User.h"
#include "Flight.h"
#include "Ticket.h"
#include "Aircraft.h"

namespace airport {

    class AirportSystem {
    private:
        Repository<User>      users_;
        Repository<Flight>    flights_;
        Repository<Ticket>    tickets_;
        Repository<Aircraft>  aircrafts_;
        int nextTicketId_ = 1;

        AirportSystem();
        AirportSystem(const AirportSystem&) = delete;
        AirportSystem& operator=(const AirportSystem&) = delete;

        void splitByPipe(const std::string& line, std::vector<std::string>& parts) const;
        static bool fileEmpty(const char* name);
        static int safeStoi(const std::string& s, int def = 0);
        static double safeStod(const std::string& s, double def = 0.0);

        int getAircraftCapacity(const std::string& model) const;
        int getOccupiedSeats(const std::string& fn) const;
        Flight* findFlight(const std::string& fn);
        Ticket* findTicket(int id);
        bool loginExists(const std::string& lg);

        bool isCrewBusyAt(const std::string& login, const std::string& flightNumber,
            const std::string& dep, const std::string& arr) const;
        bool isAircraftBusyAt(const std::string& model, const std::string& flightNumber,
            const std::string& dep, const std::string& arr) const;

        void saveUsers();
        void saveFlights();
        void saveTickets();
        void saveAircraft();
        void saveData();
        void loadData();
        void initDefaultFiles();
        void ensureDemoData();
        void selectCrew(Flight* f);
        void saveReceipt(int ticketId);

        void checkCancelledFlights(User* u);

    public:
        static AirportSystem& getInstance();

        User* findUser(const std::string& login);
        User* findUserDirect(const std::string& login) { return findUser(login); }

        void run();
        void userMenu();
        void roleMenu(int role);
        void adminLogin();

        void registerUser(int role);
        User* login(int role);

        void clientMenu(Client* c);
        void manageCards(Client* c);
        void viewClientFlights();
        void bookTicket(Client* c);
        void cancelTicket(Client* c);
        void viewMyTickets(Client* c);

        void employeeViewProfile(Employee* e);
        void dispatcherViewProfile(Dispatcher* d);
        void pilotMenu(Pilot* p);

        void stewardessMenu(Stewardess* s);
        void applyTraining(Stewardess* s);
        void completeTraining(Stewardess* s);

        void dispatcherMenu(Dispatcher* d);
        void viewDispatcherFlights();
        void viewFlightsList();
        void addFlight();
        void editFlight();
        void deleteFlight();
        void viewAircraft();

        void adminMenu(Admin* a);
        void adminUsersMenu(Admin* a);
        void adminFlightsMenu(Admin* a);
        void adminAnalyticsMenu(Admin* a);
        void adminRequestsMenu(Admin* a);

        void viewUsersTable(int role);
        void viewUsersDetailed(int role);
        void viewAllFlightsTable();
        void viewAllTickets();
        void viewAircraftTable();

        void viewClientsMenu();
        void manageClientsMenu(Admin* a);
        void viewEmployeesMenu();
        void manageEmployeesMenu(Admin* a);

        void editUserFull(int role);
        void clearUsersByRole(int role, Admin* currentAdmin);
        void purgeCancelledTickets();

        void adminFilterByFIO();
        void adminSearchFlightsByPrice();
        void sortUsersByFio();
        void sortFlightsByPrice();
        void flightsByDestination();

        void approveUsers();
        void approveTraining();
        void addAircraft();
    };

}


