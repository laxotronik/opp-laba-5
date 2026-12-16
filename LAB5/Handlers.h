#pragma once
#include "Handler.h"

// Четыре обработчика, по группам. Они только разбирают текст в команды и проверяют формат аргументов;
// есть ли такой модуль и хватает ли энергии, решают фасад и посредник.

// activate, deactivate, move, repair, damage
class ModuleCommandsHandler : public Handler {
protected:
    bool owns(const std::string& verb) const override;
    ParseResult parse(const std::string& verb, const std::vector<std::string>& args) const override;
};

// energy, request, transfer, research, build
class StationCommandsHandler : public Handler {
protected:
    bool owns(const std::string& verb) const override;
    ParseResult parse(const std::string& verb, const std::vector<std::string>& args) const override;
};

// tick, env, event
class WorldCommandsHandler : public Handler {
protected:
    bool owns(const std::string& verb) const override;
    ParseResult parse(const std::string& verb, const std::vector<std::string>& args) const override;
};

// save, load
class PersistenceCommandsHandler : public Handler {
protected:
    bool owns(const std::string& verb) const override;
    ParseResult parse(const std::string& verb, const std::vector<std::string>& args) const override;
};

// set_logger, set_format
class LoggingCommandsHandler : public Handler {
protected:
    bool owns(const std::string& verb) const override;
    ParseResult parse(const std::string& verb, const std::vector<std::string>& args) const override;
};

// status, help
class InfoCommandsHandler : public Handler {
protected:
    bool owns(const std::string& verb) const override;
    ParseResult parse(const std::string& verb, const std::vector<std::string>& args) const override;
};
