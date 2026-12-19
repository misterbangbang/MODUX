#pragma once
#include <array>
#include <cstdint>
#include <cstddef>
#include <cstring>
// SHA256 of exactly the Claw sample tested in development.
inline bool matchesClaw(const uint8_t* p,size_t n){
 if(n!=462848u)return false;
 constexpr uint32_t K[64]={
 0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
 0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
 0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
 0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
 0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
 0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
 0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
 0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
 uint32_t h[8]={0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
 auto rr=[](uint32_t x,unsigned k){return (x>>k)|(x<<(32-k));};
 auto block=[&](const uint8_t* q){
  uint32_t w[64];for(int i=0;i<16;++i)w[i]=(uint32_t(q[4*i])<<24)|(uint32_t(q[4*i+1])<<16)|(uint32_t(q[4*i+2])<<8)|q[4*i+3];
  for(int i=16;i<64;i++){uint32_t a=w[i-15],b=w[i-2];w[i]=w[i-16]+(rr(a,7)^rr(a,18)^(a>>3))+w[i-7]+(rr(b,17)^rr(b,19)^(b>>10));}
  uint32_t a=h[0],b=h[1],c=h[2],d=h[3],e=h[4],f=h[5],g=h[6],v=h[7];
  for(int i=0;i<64;i++){uint32_t t=v+(rr(e,6)^rr(e,11)^rr(e,25))+((e&f)^(~e&g))+K[i]+w[i],u=(rr(a,2)^rr(a,13)^rr(a,22))+((a&b)^(a&c)^(b&c));v=g;g=f;f=e;e=d+t;d=c;c=b;b=a;a=t+u;}
  uint32_t r[8]={a,b,c,d,e,f,g,v};for(int i=0;i<8;i++)h[i]+=r[i];
 };
 size_t i=0;for(;i+64<=n;i+=64)block(p+i);
 uint8_t tail[128]={};size_t rem=n-i;std::memcpy(tail,p+i,rem);tail[rem]=0x80;
 size_t end=rem<56?64:128;uint64_t bits=uint64_t(n)*8;
 for(unsigned j=0;j<8;j++)tail[end-1-j]=uint8_t(bits>>(8*j));
 block(tail);if(end==128)block(tail+64);
 constexpr uint32_t expected[8]={0x2a952eef,0xa4b6717d,0xb2793094,0xebf4261d,0x6c0d44c3,0xf7e0dea4,0xb47a44c6,0x427d3dd2};
 return std::memcmp(h,expected,sizeof h)==0;
}
