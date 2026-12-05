#include "AirportSystem.h"
#include "Utils.h"
#include <windows.h>

namespace airport {
    HANDLE hConsole;
}

int main() {
    using namespace airport;

    SetConsoleCP(1251);
    SetConsoleOutputCP(1251);
    hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    SetConsoleTitle(TEXT("Аэропорт | Учёт деятельности"));

    CONSOLE_CURSOR_INFO cci;
    GetConsoleCursorInfo(hConsole, &cci);
    cci.bVisible = FALSE;
    SetConsoleCursorInfo(hConsole, &cci);

    try {
        AirportSystem::getInstance().run();
    }
    catch (const std::exception& e) {
        setColor(CLR_ERROR);
        std::cout << "\n  Критическая ошибка: " << e.what() << "\n";
        setColor(CLR_NORMAL);
    }
    return 0;
}