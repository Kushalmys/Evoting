#pragma once
#include <memory>
#include <iostream>
#include "models.h"

// Composition: Election owns users, candidates and the ledger
class Election {
    struct Session{std::string id,otp;bool verified;time_t expires;int tries;};
    std::map<std::string,std::unique_ptr<Voter>> voters_;
    std::map<std::string,Session> sessions_;
    std::vector<Candidate> cands_;
    Ledger ledger_;
    Admin admin_{"admin","Admin@123"};
    Session& session(const std::string& t){
        auto it=sessions_.find(t);
        if(it==sessions_.end()||time(nullptr)>it->second.expires)throw VoteError("session expired");
        return it->second;
    }
public:
    void seed(){
        cands_={{1,"Asha Rao","Green Future Party","🌳"},{2,"Vikram Singh","People's Unity Front","🤝"},
                {3,"Meena Iyer","Progress Alliance","🚲"},{4,"Imran Khan Sheikh","Citizens' Voice","🔔"}};
        for(int i=1;i<=5;i++){auto id="VOTER00"+std::to_string(i);voters_[id].reset(new Voter(id,"1234"));}
        int past[]={1,2,1,3,4,1,2,3,1,2,4,1};
        for(int i=0;i<12;i++){auto id="DEMO"+std::to_string(100+i);voters_[id].reset(new Voter(id,"1234"));
            voters_[id]->markVoted();ledger_.add(past[i]);}
    }
    std::pair<std::string,std::string> login(const std::string& id,const std::string& pin){
        auto it=voters_.find(id);
        if(it==voters_.end())throw VoteError("bad login");
        it->second->login(pin);
        if(it->second->hasVoted())throw VoteError("already voted");
        static std::random_device rd;
        std::string tok=randomHex(32),otp=std::to_string(100000+rd()%900000);
        sessions_[tok]={id,otp,false,time(nullptr)+300,0};
        std::cout<<"[demo SMS] OTP for "<<id<<": "<<otp<<std::endl;
        return {tok,otp};
    }
    void verifyOtp(const std::string& t,const std::string& otp){
        Session& s=session(t);
        if(s.otp!=otp){if(++s.tries>=3)sessions_.erase(t);throw VoteError("bad otp");}
        s.verified=true;
    }
    std::string vote(const std::string& t,int c){
        Session& s=session(t);
        if(!s.verified)throw VoteError("otp needed");
        if(c<1||c>(int)cands_.size())throw VoteError("bad candidate");
        voters_[s.id]->markVoted();
        auto receipt=ledger_.add(c);
        sessions_.erase(t);
        return receipt;
    }
    const std::vector<Candidate>& candidates() const{return cands_;}
    void adminLogin(const std::string& p){admin_.login(p);}
    std::map<int,int> tally() const{return ledger_.tally();}
    bool intact() const{return ledger_.verify();}
    void tamper(){ledger_.tamper();}
};
