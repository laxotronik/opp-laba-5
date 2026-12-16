#include "Lab4Scenarios.h"

#include <cstdio>
#include <iostream>
#include <string>

#include "CommandCenter.h"
#include "LoggingProxy.h"
#include "StationFacade.h"

namespace {
    void section(const std::string& title) {
        std::cout << "\n========== " << title << " ==========\n";
    }

    void run(StationFacade& facade, const std::string& input) {
        std::cout << "> " << input << '\n';
        const Result result = facade.processInput(input);
        if (!result.message.empty())
            std::cout << (result.ok ? "" : "ОШИБКА: ") << result.message << '\n';
    }
}

void runLab4Scenarios() {
    LoggingProxy::setEnabled(true);
    std::string formatError;
    LoggingProxy::global().setFormatterFromString("text", formatError);

    section("1. Консоль, текстовый формат");
    {
        CommandCenter center(1000.0, 500.0, 10, 6);
        StationFacade facade(center);
        run(facade, "set_logger console");
        run(facade, "set_format text");
        run(facade, "build energy");
        run(facade, "activate 0");
    }

    section("2. Файл, JSON");
    std::remove("logs_lab4.json");
    {
        CommandCenter center(1000.0, 500.0, 10, 6);
        StationFacade facade(center);
        run(facade, "set_logger file logs_lab4.json");
        run(facade, "set_format json");
        run(facade, "build biology");
        run(facade, "activate 0");
        run(facade, "research 0");
        run(facade, "set_logger console");
    }
    std::cout << "(JSON-журнал записан в logs_lab4.json)\n";

    section("3. Null-режим и аварийное событие");
    {
        CommandCenter center(1000.0, 500.0, 10, 6);
        StationFacade facade(center);
        run(facade, "build crew");
        run(facade, "set_logger null");
        run(facade, "damage 0 120"); // предметная операция выполняется без записи в журнал
        run(facade, "set_logger console");
        run(facade, "damage 0 1");  // показывает WARNING/ALERT в консоли
        run(facade, "repair 0");
    }

    section("4. Переключение формата на лету");
    {
        CommandCenter center(1000.0, 500.0, 10, 6);
        StationFacade facade(center);
        run(facade, "build reactor");
        run(facade, "set_format csv");
        run(facade, "list_modules");
        run(facade, "set_format text");
        run(facade, "list_modules");
    }
}