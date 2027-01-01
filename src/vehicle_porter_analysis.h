#pragma once
#include "vehicle_porter.h"
namespace porter_analysis {
struct Profile { const char* name; std::vector<std::string> expected; bool wheels; };
inline const std::vector<Profile>& profiles() {
    static const std::vector<Profile> p={
        {"Car",{"Chassis","Front left wheel","Front right wheel","Rear left wheel","Rear right wheel","Door","Hood","Trunk","Interior"},true},
        {"Truck",{"Chassis","Front left wheel","Front right wheel","Rear left wheel","Rear right wheel","Cab","Cargo bed"},true},
        {"Bus",{"Chassis","Front left wheel","Front right wheel","Rear left wheel","Rear right wheel","Passenger door","Interior"},true},
        {"Motorcycle",{"Chassis","Front wheel","Rear wheel","Handlebars","Rider seat"},true},
        {"Boat",{"Hull","Helm","Propulsion","Interior"},false},
        {"Aircraft",{"Fuselage","Wing","Control surface","Propulsion","Cockpit"},false},
        {"Helicopter",{"Fuselage","Main rotor","Tail rotor","Propulsion","Cockpit"},false}};
    return p;
}
inline const std::vector<std::string>& extraRoles() {
    static const std::vector<std::string> r={"Cab","Cargo bed","Passenger door","Front wheel","Rear wheel","Handlebars","Rider seat","Hull","Helm","Propulsion","Fuselage","Wing","Control surface","Cockpit","Main rotor","Tail rotor"};
    return r;
}
struct Result {
    porter::Vec dimensions{};
    std::vector<std::string> missing,warnings;
    bool hasWheelbase=false; float wheelbase=0;
};
inline size_t suggestProfile(const porter::Project& p) {
    size_t best=0, count=0;
    std::set<std::string> mapped;
    for(auto& c:p.components) if(c.enabled && c.role!="Unassigned") mapped.insert(c.role);
    if(mapped.empty()) return profiles().size();
    for(size_t i=0;i<profiles().size();++i) {
        size_t hits=0; for(auto& role:profiles()[i].expected) hits+=mapped.count(role);
        if(hits>count) {best=i; count=hits;}
    }
    return count ? best : profiles().size();
}
inline Result analyze(const porter::Project& p,size_t profile,int axis) {
    Result r;
    if(profile>=profiles().size() || axis<0 || axis>1) throw std::runtime_error("Invalid configuration");
    for(int k=0;k<3;++k) r.dimensions[k]=p.high[k]-p.low[k];
    std::set<std::string> mapped; std::vector<float> front,rear;
    for(auto& c:p.components) {
        if(!c.enabled) continue;
        mapped.insert(c.role);
        bool f=c.role=="Front left wheel" || c.role=="Front right wheel" || c.role=="Front wheel";
        bool b=c.role=="Rear left wheel" || c.role=="Rear right wheel" || c.role=="Rear wheel";
        if(f || b) (f?front:rear).push_back(c.pivot[axis]+c.translation[axis]);
    }
    for(auto& role:profiles()[profile].expected) if(!mapped.count(role)) r.missing.push_back(role);
    if(profiles()[profile].wheels && !front.empty() && !rear.empty()) {
        auto mean=[](const std::vector<float>& a){float n=0; for(float x:a)n+=x; return n/a.size();};
        r.wheelbase=std::abs(mean(front)-mean(rear)); r.hasWheelbase=true;
        if(r.wheelbase<1e-5f) r.warnings.push_back("Wheel pivots overlap on the selected axis.");
    }
    r.warnings.push_back("Confirm source units, orientation and pivot placement.");
    r.warnings.push_back("Profiles describe expected components. Native donor compatibility is unverified.");
    return r;
}
}
