#include "Module.h"

#include <algorithm>
#include <sstream>

#include "LoggingProxy.h"

Module::Module(int id, std::shared_ptr<const ModuleTypeInfo> info, ModuleKind kind)
    : id_(id), kind_(kind), info_(std::move(info)),
    health_(info_->maxHealth), efficiency_(info_->baseEfficiency), sector_(id) {}

std::string Module::label() const { return info_->name + "#" + std::to_string(id_); }

void Module::emit(ModuleEventType type, double damage, double energy) {
    ModuleEvent e{ type, id_, damage, std::chrono::system_clock::now(), energy };
    notify(e);
}

void Module::activate() {
    if (isDestroyed() || active_) return;
    active_ = true;
    LoggingProxy::log(LogLevel::INFO, "MODULE:" + label(), "Activated");
    emit(ModuleEventType::Activated);
}

void Module::deactivate() {
    if (!active_) return;
    active_ = false;
    LoggingProxy::log(LogLevel::INFO, "MODULE:" + label(), "Deactivated");
}

void Module::block() {
    if (blocked_ || isDestroyed()) return;
    blocked_ = true;
    LoggingProxy::log(LogLevel::WARNING, "MODULE:" + label(), "Blocked by environment");
}

void Module::unblock() {
    if (!blocked_) return;
    blocked_ = false;
    LoggingProxy::log(LogLevel::INFO, "MODULE:" + label(), "Unblocked");
}

void Module::takeDamage(double amount) {
    if (isDestroyed() || amount <= 0.0) return;
    health_ = std::max(0.0, health_ - amount);
    LoggingProxy::log(LogLevel::WARNING, "MODULE:" + label(), "Damage " + LoggingProxy::fmt(amount) +
        " (Durability " + LoggingProxy::fmt(health_) + "/" + LoggingProxy::fmt(info_->maxHealth) + ")");
    if (getHealthRatio() <= 0.25) {
        LoggingProxy::log(LogLevel::ALERT, "MODULE:" + label(), "Critical damage! Durability " +
            LoggingProxy::fmt(health_) + "/" + LoggingProxy::fmt(info_->maxHealth));
    }
    emit(ModuleEventType::Damaged, amount);
    if (health_ <= 0.0) {
        active_ = false;
        LoggingProxy::log(LogLevel::ALERT, "MODULE:" + label(), "Destroyed");
        emit(ModuleEventType::Destroyed, amount);
    }
}

void Module::repair(double amount) {
    if (isDestroyed() || amount <= 0.0) return;
    health_ = std::min(info_->maxHealth, health_ + amount);
}

void Module::scaleEfficiency(double factor) {
    efficiency_ = std::clamp(efficiency_ * factor, 0.0, kMaxEfficiency);
}

void Module::consumeEnergy(double envModifier) {
    const double need = info_->baseEnergyConsumption * envModifier;
    const double fromReserve = std::min(reserve_, need);
    reserve_ -= fromReserve;
    const double fromCenter = need - fromReserve;
    if (fromCenter > 0.0) emit(ModuleEventType::EnergyConsumed, 0.0, fromCenter);
}

void Module::addReserve(double amount) {
    reserve_ = std::min(kMaxReserve, reserve_ + amount);
}

bool Module::withdrawReserve(double amount) {
    if (amount <= 0.0 || amount > reserve_) return false;   // частичного списания не бывает
    reserve_ -= amount;
    return true;
}

std::string Module::describe() const {
    std::ostringstream os;
    const char* state = isDestroyed() ? "DESTROYED" : blocked_ ? "BLOCKED" : active_ ? "ACTIVE" : "IDLE";
    os << label() << (name_.empty() ? std::string() : " «" + name_ + "»") << " [HP " << LoggingProxy::fmt(health_) << "/" << LoggingProxy::fmt(info_->maxHealth)
        << ", eff " << LoggingProxy::fmt(efficiency_, 2) << ", " << state
        << ", sector " << sector_ << ", reserve " << LoggingProxy::fmt(reserve_) << "]";
    return os.str();
}

std::ostream& operator<<(std::ostream& out, const Module& module) {
    return out << module.describe();
}
void Module::restoreBaseState(double health, double efficiency, double reserve, bool active,
                              bool blocked, int sector, int age, const std::string& name) {
    health_ = std::clamp(health, 0.0, info_->maxHealth);
    efficiency_ = std::clamp(efficiency, 0.0, 3.0);
    reserve_ = std::clamp(reserve, 0.0, kMaxReserve);
    active_ = active && health_ > 0.0;
    blocked_ = blocked;
    sector_ = sector;
    age_ = std::max(0, age);
    name_ = name;
}
