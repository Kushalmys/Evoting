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
static string route(Election& e,const string& path,std::map<string,string> f){
    if(path=="/api/login"){auto r=e.login(f["id"],f["pin"]);
        return "{\"token\":\""+r.first+"\",\"demoOtp\":\""+r.second+"\"}";}
    if(path=="/api/otp"){e.verifyOtp(f["token"],f["otp"]);
        string j="{\"candidates\":[";
        for(auto& c:e.candidates())j+=(c.id>1?",":"")+string("{\"id\":")+std::to_string(c.id)+",\"name\":\""+c.name+"\",\"party\":\""+c.party+"\",\"symbol\":\""+c.symbol+"\"}";
        return j+"]}";}
    if(path=="/api/vote")return "{\"receipt\":\""+e.vote(f["token"],atoi(f["choice"].c_str()))+"\"}";
    if(path=="/api/admin"){e.adminLogin(f["password"]);
        if(f["tamper"]=="1")e.tamper();
        auto t=e.tally();string j="{\"intact\":";j+=e.intact()?"true":"false";j+=",\"results\":[";
        for(auto& c:e.candidates())j+=(c.id>1?",":"")+string("{\"name\":\"")+c.name+"\",\"votes\":"+std::to_string(t[c.id])+"}";
        return j+"]}";}
    throw VoteError("not found");
}
