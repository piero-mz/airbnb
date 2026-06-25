#ifndef CONSOLE_UI_H
#define CONSOLE_UI_H

#include "QueryManager.h"
#include "DataLoader.h"
#include "MetricsCollector.h"

class ConsoleUI {
private:
    DataLoader& loader;
    QueryManager& manager;
    MetricsCollector& metrics;

    // Menus
    void showMainMenu() const;
    void showCityMenu() const;
    void showM1Menu() const;
    void showM2Menu() const;
    void showM3Menu() const;
    void showM4Menu() const;
    void showM5Menu() const;
    void showM6Menu() const;
    void showM7Menu() const;

    // Acciones
    void loadCityData();
    void runModuleM1();
    void runModuleM2();
    void runModuleM3();
    void runModuleM4();
    void runModuleM5();
    void runModuleM6();
    void runModuleM7();
    void exportResults();
    void showMetrics();

    int  readInt(const std::string& prompt, int minVal, int maxVal);
    std::string readString(const std::string& prompt);

public:
    ConsoleUI(DataLoader& dl, QueryManager& qm, MetricsCollector& mc);
    void run();
};

#endif
