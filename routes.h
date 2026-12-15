#pragma once
#include <sstream>
#include <cstdlib>
#include "election.h"
using std::string;

static std::map<string,string> parse(const string& body){
    std::map<string,string> m;std::stringstream ss(body);string p;
    while(std::getline(ss,p,'&')){
        auto q=p.find('=');if(q==string::npos)continue;
        string v=p.substr(q+1),d;
        for(size_t i=0;i<v.size();i++){
            if(v[i]=='%'&&i+2<v.size()){d+=(char)strtol(v.substr(i+1,2).c_str(),0,16);i+=2;}
            else d+=v[i]=='+'?' ':v[i];
        }
        m[p.substr(0,q)]=d;
    }
    return m;
}
static string flag(bool b){return b?"true":"false";}
static string route(VotingSystem& v,const string& path,std::map<string,string> f){
    if(path=="/api/login"){auto r=v.login(f["id"],f["pin"]);
        return "{\"token\":\""+r.first+"\",\"demoOtp\":\""+r.second+"\"}";}
    if(path=="/api/otp"){const Voter& who=v.verifyOtp(f["token"],f["otp"]);
        string j="{\"elections\":[";int i=0;
        for(auto& e:v.elections){j+=string(i?",":"")+"{\"done\":"+flag(who.hasVoted(i))+",\"candidates\":[";i++;
            for(auto& c:e->candidates)j+=(c.id>1?",":"")+string("{\"id\":")+std::to_string(c.id)+",\"name\":\""+c.name+"\",\"party\":\""+c.party+"\",\"symbol\":\""+c.symbol+"\"}";
            j+="]}";}
        return j+"]}";}
    if(path=="/api/vote")return "{\"receipt\":\""+v.vote(f["token"],atoi(f["election"].c_str()),atoi(f["choice"].c_str()))+"\"}";
    if(path=="/api/check"){bool found=false;for(auto& e:v.elections)found=found||e->ledger.contains(f["receipt"]);
        return "{\"found\":"+flag(found)+"}";}
    if(path=="/api/admin"){v.adminLogin(f["password"]);
        if(f["action"]=="tamper")v.at(atoi(f["election"].c_str())).ledger.tamper();
        if(f["action"]=="toggle"){Election& e=v.at(atoi(f["election"].c_str()));e.open=!e.open;}
        string j="{\"registered\":"+std::to_string(v.registered())+",\"elections\":[";int i=0;
        for(auto& e:v.elections){auto t=e->ledger.tally();
            j+=string(i++?",":"")+"{\"name\":\""+e->name()+"\",\"open\":"+flag(e->open)+",\"intact\":"+flag(e->ledger.verify())+",\"total\":"+std::to_string(e->ledger.size())+",\"results\":[";
            for(auto& c:e->candidates)j+=(c.id>1?",":"")+string("{\"name\":\"")+c.name+"\",\"votes\":"+std::to_string(t[c.id])+"}";
            j+="]}";}
        j+="],\"log\":[";auto& a=v.audit.entries;
        for(size_t k=a.size(),n=0;k&&n<8;n++)j+=string(n?",":"")+"\""+a[--k]+"\"";
        return j+"]}";}
    throw VoteError("not found");
}
