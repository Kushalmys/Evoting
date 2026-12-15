#pragma once
#include <memory>
#include <iostream>
#include "models.h"

// Abstract election: each type supplies its own candidates
class Election {
public:
    Ledger ledger; std::vector<Candidate> candidates; bool open=true;
    explicit Election(std::string key):ledger(key){}
    virtual ~Election()=default;
    virtual std::string name() const=0;
protected:
    void add(std::string n,std::string p,std::string s){candidates.push_back({(int)candidates.size()+1,n,p,s});}
    void addNota(){add("NOTA","","nota");}
};
class LokSabha : public Election {
public:
    LokSabha():Election("LS"){add("Asha Rao","Green Future Party","tree");add("Vikram Singh","People's Unity Front","hands");
        add("Meena Iyer","Progress Alliance","cycle");add("Imran Sheikh","Citizens' Voice","bell");addNota();}
    std::string name() const override{return "Lok Sabha";}
};
class Assembly : public Election {
public:
    Assembly():Election("AS"){add("Kavya Gowda","Green Future Party","tree");add("Ravi Kumar","People's Unity Front","hands");
        add("Farah Ali","Progress Alliance","cycle");add("Joseph D'Souza","Citizens' Voice","bell");addNota();}
    std::string name() const override{return "Assembly";}
};
class Panchayat : public Election {
public:
    Panchayat():Election("PC"){add("Lakshmi Devi","Independent","lamp");add("Mahesh Naik","Independent","tractor");
        add("Sunita Patil","Independent","book");add("Gopal Das","Independent","ball");addNota();}
    std::string name() const override{return "Panchayat";}
};

// Observer pattern: the system notifies listeners of events (no identities logged)
class Observer{public:virtual ~Observer()=default;virtual void notify(const std::string& ev)=0;};
class AuditLog : public Observer {
public:
    std::vector<std::string> entries;
    void notify(const std::string& ev) override{
        char t[16];time_t n=time(nullptr);strftime(t,sizeof t,"%H:%M:%S",localtime(&n));
        entries.push_back(std::string(t)+"  "+ev);}
};

// Composition: the system owns voters, sessions and elections
class VotingSystem {
    struct Session{std::string id,otp;bool verified;time_t expires;int tries;};
    std::map<std::string,std::unique_ptr<Voter>> voters_;
    std::map<std::string,Session> sessions_;
    Admin admin_{"admin","Admin@123"};
    Session& session(const std::string& t){
        auto it=sessions_.find(t);
        if(it==sessions_.end()||time(nullptr)>it->second.expires)throw VoteError("session expired");
        return it->second;
    }
public:
    AuditLog audit;
    std::vector<std::unique_ptr<Election>> elections;
    Election& at(int i){if(i<0||i>=(int)elections.size())throw VoteError("bad election");return *elections[i];}
    void seed(){
        elections.emplace_back(new LokSabha);elections.emplace_back(new Assembly);elections.emplace_back(new Panchayat);
        for(int i=1;i<=5;i++){auto id="VOTER00"+std::to_string(i);voters_[id].reset(new Voter(id,"1234"));}
        int past[]={1,2,1,3,4,1,2,3,5,2,4,1};
        for(int i=0;i<12;i++){auto id="DEMO"+std::to_string(100+i);voters_[id].reset(new Voter(id,"1234"));
            for(int e=0;e<3;e++){voters_[id]->markVoted(e);elections[e]->ledger.add(past[(i+e*5)%12]);}}
    }
    int registered() const{return voters_.size();}
    std::pair<std::string,std::string> login(const std::string& id,const std::string& pin){
        auto it=voters_.find(id);
        if(it==voters_.end())throw VoteError("bad login");
        try{it->second->login(pin);}catch(const VoteError&){audit.notify("Failed sign-in");throw;}
        if(it->second->votedCount()==(int)elections.size())throw VoteError("already voted");
        static std::random_device rd;
        std::string tok=randomHex(32),otp=std::to_string(100000+rd()%900000);
        sessions_[tok]={id,otp,false,time(nullptr)+300,0};
        std::cout<<"[demo SMS] OTP for "<<id<<": "<<otp<<std::endl;
        audit.notify("OTP issued");
        return {tok,otp};
    }
    const Voter& verifyOtp(const std::string& t,const std::string& otp){
        Session& s=session(t);
        if(s.otp!=otp){if(++s.tries>=3)sessions_.erase(t);throw VoteError("bad otp");}
        s.verified=true;
        return *voters_[s.id];
    }
    std::string vote(const std::string& t,int e,int c){
        Session& s=session(t);
        if(!s.verified)throw VoteError("otp needed");
        Election& el=at(e);
        if(!el.open)throw VoteError("voting closed");
        if(c<1||c>(int)el.candidates.size())throw VoteError("bad candidate");
        voters_[s.id]->markVoted(e);
        audit.notify("Ballot added: "+el.name());
        return el.ledger.add(c);
    }
    void adminLogin(const std::string& p){admin_.login(p);}
};
