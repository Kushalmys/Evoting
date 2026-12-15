// WebAssembly entry point (GitHub Pages)
#include <emscripten/emscripten.h>
#include "routes.h"
extern "C" EMSCRIPTEN_KEEPALIVE const char* api(const char* path,const char* body){
    static VotingSystem e; static bool ready=(e.seed(),true); (void)ready;
    static string out;
    try{out=route(e,path,parse(body));}
    catch(const VoteError& x){out=string("{\"error\":\"")+x.what()+"\"}";}
    return out.c_str();
}
