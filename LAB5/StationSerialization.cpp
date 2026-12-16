#include "StationSaver.h"
#include "StationLoader.h"
#include "FileValidator.h"
#include "Modules.h"
#include "Environments.h"
#include "LoggingProxy.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <chrono>
#include <ctime>
#include <cstdint>
#include <stdexcept>
#include <cmath>

namespace {
constexpr const char* MAGIC = "STATION_SAVE_V1";
std::uint32_t checksum(const std::string& s) {
    std::uint32_t h = 2166136261u;
    for (unsigned char c : s) { h ^= c; h *= 16777619u; }
    return h;
}
std::string payloadOf(const StationMemento& m) {
    std::ostringstream o;
    o << std::setprecision(17);
    const auto& r=m.resourcesData; const auto& st=m.stateData; const auto& e=m.environmentData;
    o << r.energy << ' ' << r.oxygen << ' ' << r.safetyLevel << '\n';
    o << st.maxModules << ' ' << st.currentModules << ' ' << st.totalDamage << ' '
      << st.nextModuleId << ' ' << st.turn << ' ' << std::quoted(st.environmentType) << ' '
      << std::quoted(st.saveTimestamp) << '\n';
    o << std::quoted(e.type) << ' ' << e.hazardLevel << ' ' << e.temperature << ' ' << e.radiationLevel << '\n';
    o << m.modulesData.size() << '\n';
    for (const auto& x:m.modulesData)
      o << x.id << ' ' << x.kind << ' ' << x.positionIndex << ' ' << x.sector << ' ' << x.age << ' '
        << std::quoted(x.type) << ' ' << std::quoted(x.name) << ' ' << x.health << ' ' << x.efficiency << ' '
        << x.reserve << ' ' << x.researchPoints << ' ' << x.researchTicks << ' '
        << x.active << ' ' << x.blocked << '\n';
    o << m.activeEventsData.size() << '\n';
    for (const auto& a:m.activeEventsData)
      o << std::quoted(a.type) << ' ' << a.strength << ' ' << a.remainingTime << ' ' << a.affectedModuleIndex << '\n';
    return o.str();
}
StationMemento capture(const CommandCenter& c) {
    StationMemento m;
    m.resourcesData={c.getEnergy(),c.getOxygen(),c.getSafetyLevel()};
    m.stateData.maxModules=c.getMaxModules(); m.stateData.currentModules=c.getModuleCount();
    m.stateData.totalDamage=c.getTotalDamage(); m.stateData.nextModuleId=c.nextModuleId();
    m.stateData.turn=c.getTurn(); m.stateData.environmentType=c.environmentType();
    auto now=std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm,&now);
#else
    localtime_r(&now,&tm);
#endif
    std::ostringstream ts; ts<<std::put_time(&tm,"%Y-%m-%dT%H:%M:%S"); m.stateData.saveTimestamp=ts.str();
    m.environmentData.type=m.stateData.environmentType;
    for (std::size_t i=0;i<c.modules().size();++i) {
      const Module& b=*c.modules()[i]; ModuleData x;
      x.id=b.getId(); x.kind=static_cast<int>(b.getKind()); x.positionIndex=static_cast<int>(i);
      x.sector=b.getSector(); x.age=b.getAge(); x.type=b.getTypeName(); x.name=b.getName();
      x.health=b.getHealth(); x.efficiency=b.getEfficiency(); x.reserve=b.getReserve();
      x.active=b.isActive(); x.blocked=b.isBlocked();
      if (auto r=dynamic_cast<const ResearchModule*>(&b)) {
        x.researchPoints=r->getResearchPoints(); x.researchTicks=r->researchSessionTicks();
      }
      m.modulesData.push_back(x);
    }
    return m;
}
StationMemento parsePayload(const std::string& body) {
    StationMemento m; std::istringstream in(body);
    auto& r=m.resourcesData; auto& s=m.stateData; auto& e=m.environmentData;
    if (!(in>>r.energy>>r.oxygen>>r.safetyLevel)) throw std::runtime_error("Некорректный раздел ресурсов");
    if (!(in>>s.maxModules>>s.currentModules>>s.totalDamage>>s.nextModuleId>>s.turn>>std::quoted(s.environmentType)>>std::quoted(s.saveTimestamp)))
      throw std::runtime_error("Некорректное состояние станции");
    if (!(in>>std::quoted(e.type)>>e.hazardLevel>>e.temperature>>e.radiationLevel)) throw std::runtime_error("Некорректное окружение");
    std::size_t n=0; if (!(in>>n) || n>10000 || n!=s.currentModules || n>s.maxModules) throw std::runtime_error("Некорректное количество модулей");
    for(std::size_t i=0;i<n;++i) {
      ModuleData x;
      if (!(in>>x.id>>x.kind>>x.positionIndex>>x.sector>>x.age>>std::quoted(x.type)>>std::quoted(x.name)
        >>x.health>>x.efficiency>>x.reserve>>x.researchPoints>>x.researchTicks>>x.active>>x.blocked))
        throw std::runtime_error("Повреждён раздел модулей");
      if(x.id<=0 || x.kind<0 || x.kind>3 || x.health<0 || x.efficiency<0 || x.reserve<0 || x.positionIndex<0)
        throw std::runtime_error("Недопустимые значения модуля");
      m.modulesData.push_back(x);
    }
    if (!(in>>n) || n>10000) throw std::runtime_error("Некорректный раздел событий");
    for(std::size_t i=0;i<n;++i) { ActiveEventData a; if(!(in>>std::quoted(a.type)>>a.strength>>a.remainingTime>>a.affectedModuleIndex)) throw std::runtime_error("Повреждён раздел событий"); m.activeEventsData.push_back(a); }
    std::string extra; if(in>>extra) throw std::runtime_error("Лишние данные в файле");
    if(r.energy<0 || r.oxygen<0 || s.maxModules==0 || s.nextModuleId<=0 || s.turn<0) throw std::runtime_error("Недопустимое состояние");
    return m;
}
}
StationMemento CommandCenter::createMemento() const { return capture(*this); }
void CommandCenter::restore(const StationMemento& memento) { StationLoader().restore(*this, memento); }

void StationSaver::save(const CommandCenter& station,const std::string& filename) const {
    StationMemento m=station.createMemento(); const std::string body=payloadOf(m);
    const auto sum=checksum(body);
    std::ofstream out(filename,std::ios::binary|std::ios::trunc);
    if(!out) throw std::runtime_error("Не удалось открыть файл сохранения");
    out<<MAGIC<<"\n1\n"<<std::hex<<std::setw(8)<<std::setfill('0')<<sum<<"\n"<<body;
    out.flush(); if(!out) throw std::runtime_error("Ошибка записи файла сохранения");
    LoggingProxy::log(LogLevel::INFO,"SAVE","Состояние сохранено: "+filename);
}
bool FileValidator::validate(const std::string& filename,std::string* error) {
    try {
      std::ifstream in(filename,std::ios::binary); if(!in) throw std::runtime_error("Не удалось открыть файл");
      std::string magic,version,hash; if(!std::getline(in,magic)||magic!=MAGIC) throw std::runtime_error("Неверная сигнатура");
      if(!std::getline(in,version)||version!="1") throw std::runtime_error("Неподдерживаемая версия");
      if(!std::getline(in,hash)) throw std::runtime_error("Нет контрольной суммы");
      std::ostringstream b; b<<in.rdbuf(); if(in.bad()) throw std::runtime_error("Ошибка чтения");
      const auto expected=static_cast<std::uint32_t>(std::stoul(hash,nullptr,16));
      if(checksum(b.str())!=expected) throw std::runtime_error("Контрольная сумма не совпадает");
      (void)parsePayload(b.str());
      if (error) error->clear();
      return true;
    } catch(const std::exception& e) { if(error)*error=e.what(); return false; }
}
StationMemento StationLoader::load(const std::string& filename) const {
    std::string error; if(!FileValidator::validate(filename,&error)) throw std::runtime_error("Ошибка валидации сохранения: "+error);
    std::ifstream in(filename,std::ios::binary); if(!in) throw std::runtime_error("Не удалось открыть файл");
    std::string line; std::getline(in,line); std::getline(in,line); std::getline(in,line);
    std::ostringstream body; body<<in.rdbuf(); auto m=parsePayload(body.str());
    LoggingProxy::log(LogLevel::INFO,"LOAD","Снимок прочитан: "+filename); return m;
}
void StationLoader::restore(CommandCenter& station,const StationMemento& m) const {
    // Полностью строим новый набор до изменения рабочего объекта.
    std::vector<std::unique_ptr<Module>> modules;
    for(const auto& x:m.modulesData) {
      std::unique_ptr<Module> p;
      switch(static_cast<ModuleKind>(x.kind)) {
      case ModuleKind::Energy: p=std::make_unique<EnergyModule>(x.id); break;
      case ModuleKind::Crew: p=std::make_unique<CrewModule>(x.id); break;
      case ModuleKind::Research: p=std::make_unique<ResearchModule>(x.id); break;
      case ModuleKind::Reactor: p=std::make_unique<ReactorModule>(x.id); break;
      }
      if(!p || p->getTypeName()!=x.type) throw std::runtime_error("Неизвестный тип модуля в снимке");
      p->restoreBaseState(x.health,x.efficiency,x.reserve,x.active,x.blocked,x.sector,x.age,x.name);
      if(auto r=dynamic_cast<ResearchModule*>(p.get())) r->restoreResearchState(x.researchPoints,x.researchTicks);
      modules.push_back(std::move(p));
    }
    std::shared_ptr<Environment> env;
    if(m.stateData.environmentType=="Орбита Земли" || m.stateData.environmentType=="earth") env=std::make_shared<EarthOrbit>();
    else if(m.stateData.environmentType=="Глубокий космос" || m.stateData.environmentType=="deep") env=std::make_shared<DeepSpace>();
    else if(m.stateData.environmentType=="Астероидное поле" || m.stateData.environmentType=="asteroid") env=std::make_shared<AsteroidField>();
    else throw std::runtime_error("Неизвестный тип окружения");
    station.restoreScalars(m.resourcesData.energy,m.resourcesData.oxygen,m.resourcesData.safetyLevel,
      m.stateData.maxModules,m.stateData.totalDamage,m.stateData.nextModuleId,m.stateData.turn);
    station.setEnvironment(std::move(env));
    station.replaceModules(std::move(modules));
    station.notifyRestored();
    LoggingProxy::log(LogLevel::INFO,"LOAD","Состояние станции восстановлено");
}
