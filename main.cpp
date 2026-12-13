#include <fstream>
#include <sstream>
#include <cstdlib>
#include "election.h"
#ifdef _WIN32
 #include <winsock2.h>
 #define CLOSE closesocket
#else
 #include <sys/socket.h>
 #include <netinet/in.h>
 #include <arpa/inet.h>
 #include <unistd.h>
 #include <csignal>
 #define CLOSE close
#endif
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
int main(){
#ifdef _WIN32
    WSADATA w;WSAStartup(MAKEWORD(2,2),&w);
#else
    signal(SIGPIPE,SIG_IGN);
#endif
    Election e;e.seed();
    auto s=socket(AF_INET,SOCK_STREAM,0);
    int on=1;setsockopt(s,SOL_SOCKET,SO_REUSEADDR,(const char*)&on,sizeof on);
    sockaddr_in a{};a.sin_family=AF_INET;a.sin_port=htons(8080);
    a.sin_addr.s_addr=inet_addr("127.0.0.1");      // this computer only
    if(bind(s,(sockaddr*)&a,sizeof a)||listen(s,10)){std::cerr<<"Port 8080 is busy\n";return 1;}
    std::cout<<"Open http://localhost:8080"<<std::endl;
    for(;;){
        auto c=accept(s,0,0);
#ifdef _WIN32
        DWORD tv=2000;
#else
        timeval tv{2,0};
#endif
        setsockopt(c,SOL_SOCKET,SO_RCVTIMEO,(const char*)&tv,sizeof tv);
        string req;char buf[2048];size_t h=string::npos,need=0;int n;
        while(req.size()<16384&&(n=recv(c,buf,sizeof buf,0))>0){
            req.append(buf,n);
            if(h==string::npos&&(h=req.find("\r\n\r\n"))!=string::npos){
                auto p=req.find("Content-Length:");
                if(p!=string::npos)need=strtoul(req.c_str()+p+15,0,10);
            }
            if(h!=string::npos&&req.size()>=h+4+need)break;
        }
        if(h!=string::npos){
            string method,path,body,type="application/json",status="200 OK";
            std::stringstream(req)>>method>>path;
            if(method=="GET"){std::ifstream in("web/index.html",std::ios::binary);std::stringstream x;x<<in.rdbuf();
                body=x.str();type="text/html; charset=utf-8";}
            else try{body=route(e,path,parse(req.substr(h+4)));}
            catch(const VoteError& x){status="400 Bad Request";body=string("{\"error\":\"")+x.what()+"\"}";}
            string res="HTTP/1.1 "+status+"\r\nContent-Type: "+type+"\r\nCache-Control: no-store\r\nX-Frame-Options: DENY\r\nConnection: close\r\nContent-Length: "+std::to_string(body.size())+"\r\n\r\n"+body;
            send(c,res.data(),res.size(),0);
        }
        CLOSE(c);
    }
}
