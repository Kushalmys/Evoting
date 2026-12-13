#pragma once
#include <string>
#include <vector>
#include <map>
#include <set>
#include <random>
#include <ctime>
#include <stdexcept>
#include "sha256.h"

class VoteError : public std::runtime_error { using std::runtime_error::runtime_error; };

inline std::string randomHex(int n){
    static std::random_device rd; std::string s;
    while(n--)s+="0123456789abcdef"[rd()%16];
    return s;
}

// Abstraction + encapsulation: secrets are never exposed
class User {
    std::string id_, salt_, hash_;
    int fails_=0; time_t lockedUntil_=0;
    static std::string stretch(std::string s){for(int i=0;i<10000;i++)s=sha256(s);return s;}
public:
    User(std::string id,const std::string& pin):id_(id),salt_(randomHex(16)),hash_(stretch(salt_+pin)){}
    virtual ~User()=default;
    virtual std::string role() const=0;            // polymorphism
    virtual int maxAttempts() const{return 3;}
    const std::string& id() const{return id_;}
    void login(const std::string& pin){
        if(time(nullptr)<lockedUntil_)throw VoteError("locked");
        if(stretch(salt_+pin)!=hash_){
            if(++fails_>=maxAttempts()){lockedUntil_=time(nullptr)+300;fails_=0;}
            throw VoteError("bad login");
        }
        fails_=0;
    }
};
class Voter : public User {                        // inheritance
    std::set<int> voted_;          // election numbers
public:
    using User::User;
    std::string role() const override{return "voter";}
    bool hasVoted(int e) const{return voted_.count(e)>0;}
    int votedCount() const{return voted_.size();}
    void markVoted(int e){if(!voted_.insert(e).second)throw VoteError("already voted");}
};
class Admin : public User {
public:
    using User::User;
    std::string role() const override{return "admin";}
    int maxAttempts() const override{return 5;}
};

struct Candidate { int id; std::string name, party, symbol; };

// Ballot holds NO voter identity (secret ballot)
class Ballot {
    int choice_; std::string prev_, nonce_, hash_;
    std::string compute() const{return sha256(prev_+"|"+std::to_string(choice_)+"|"+nonce_);}
public:
    Ballot(int c,std::string prev):choice_(c),prev_(prev),nonce_(randomHex(16)),hash_(compute()){}
    int choice() const{return choice_;}
    const std::string& hash() const{return hash_;}
    bool valid(const std::string& prev) const{return prev_==prev&&hash_==compute();}
    void tamper(){choice_=choice_%5+1;}            // for the demo only
};
// Hash chain: changing any old ballot breaks verification
class Ledger {
    std::vector<Ballot> chain_;
    std::string start_, head_;                     // head_ = last hash
public:
    explicit Ledger(std::string s):start_(s),head_(s){}
    bool contains(const std::string& h) const{for(auto& b:chain_)if(b.hash()==h)return true;return false;}
    int size() const{return chain_.size();}
    std::string add(int choice){chain_.emplace_back(choice,head_);return head_=chain_.back().hash();}
    bool verify() const{
        std::string p=start_;
        for(auto& b:chain_){if(!b.valid(p))return false;p=b.hash();}
        return p==head_;
    }
    std::map<int,int> tally() const{std::map<int,int> t;for(auto& b:chain_)t[b.choice()]++;return t;}
    void tamper(){if(!chain_.empty())chain_[0].tamper();}
};
