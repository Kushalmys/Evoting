#pragma once
#include <string>
#include <cstdint>
#include <cmath>
#include <cstdio>
// SHA-256. Constants = fractional bits of prime roots.
inline std::string sha256(std::string m){
    auto ro=[](uint32_t x,int n){return (x>>n)|(x<<(32-n));};
    auto frac=[](double v){return (uint32_t)((v-std::floor(v))*4294967296.0);};
    uint32_t k[64],h[8];
    for(int n=2,i=0;i<64;n++){bool p=true;for(int d=2;d*d<=n;d++)if(n%d==0)p=false;
        if(p){if(i<8)h[i]=frac(std::sqrt((double)n));k[i++]=frac(std::cbrt((double)n));}}
    uint64_t bits=m.size()*8ULL; m+='\x80';
    while(m.size()%64!=56)m+='\0';
    for(int i=7;i>=0;i--)m+=char(bits>>(i*8));
    for(size_t o=0;o<m.size();o+=64){
        uint32_t w[64],v[8];
        for(int i=0;i<16;i++){w[i]=0;for(int j=0;j<4;j++)w[i]=(w[i]<<8)|(unsigned char)m[o+i*4+j];}
        for(int i=16;i<64;i++)w[i]=w[i-16]+w[i-7]+(ro(w[i-15],7)^ro(w[i-15],18)^(w[i-15]>>3))+(ro(w[i-2],17)^ro(w[i-2],19)^(w[i-2]>>10));
        for(int i=0;i<8;i++)v[i]=h[i];
        for(int i=0;i<64;i++){
            uint32_t a=v[0],e=v[4];
            uint32_t t1=v[7]+(ro(e,6)^ro(e,11)^ro(e,25))+((e&v[5])^(~e&v[6]))+k[i]+w[i];
            uint32_t t2=(ro(a,2)^ro(a,13)^ro(a,22))+((a&v[1])^(a&v[2])^(v[1]&v[2]));
            for(int j=7;j>0;j--)v[j]=v[j-1];
            v[4]+=t1;v[0]=t1+t2;
        }
        for(int i=0;i<8;i++)h[i]+=v[i];
    }
    char out[65];for(int i=0;i<8;i++)snprintf(out+i*8,9,"%08x",h[i]);
    return out;
}
