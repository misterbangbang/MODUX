#include "fat_volume.hpp"
#include <fstream>
#include <iostream>
#include <iterator>
int main(int argc,char**argv){
 if(argc<3)return 1;
 a4000fs::SectorImage img(8*1024*1024/512);
 a4000fs::FatVolume v;std::string err;
 if(!v.format(img,a4000fs::Layout::Flat,"HERITAGE",&err)||!v.open(img,&err)){std::cerr<<err;return 1;}
 for(int i=2;i<argc;i++){std::string path=argv[i],name=path.substr(path.find_last_of('/')+1);std::ifstream f(path,std::ios::binary);if(!f)return 1;std::vector<uint8_t> data{std::istreambuf_iterator<char>(f),{}};if(!v.write_file(name,data,0,&err)){std::cerr<<err;return 1;}std::cout<<name<<" "<<data.size()<<"\n";}
 std::ofstream f(argv[1],std::ios::binary);f.write((char*)img.data.data(),img.data.size());
}
