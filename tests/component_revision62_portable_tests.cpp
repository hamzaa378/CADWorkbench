#include "core/ComponentRevision62.h"
#include <iostream>
#include <stdexcept>
#include <random>
using namespace cad::revision62;
int main(){int checks=0;auto check=[&](bool b){++checks;if(!b)throw std::runtime_error("revision policy failure");};
try{
    const std::string f(64,'a'),old(64,'b'),next(64,'c');
    check(inventory({}));check(!adoption({},f,old,"1",next,"2"));
    check(!hexDigest(std::string(64,'Z')));check(!hexDigest(std::string(63,'a')));
    std::mt19937 rng(62);
    for(int round=0;round<1000;++round){std::vector<Binding> rows;const int n=1+int(rng()%128);
        for(int i=0;i<n;++i)rows.push_back({"owner"+std::to_string(i),"def",f,old,"1"});
        check(inventory(rows));check(adoption(rows,f,old,"1",next,"2"));check(!adoption(rows,f,next,"1",old,"2"));check(!adoption(rows,f,old,"1",next,"1"));check(!adoption(rows,f,old,"1",old,"2"));check(!adoption(rows,next,old,"1",next,"2"));check(!adoption(rows,f,old,"1",next,""));
        auto bad=rows;const auto i=rng()%rows.size();bad[i].digest=next;check(!adoption(bad,f,old,"1",next,"2"));bad=rows;bad[i].version="other";check(!adoption(bad,f,old,"1",next,"2"));bad=rows;bad[i].family="invalid";check(!inventory(bad));bad=rows;bad[i].owner="";check(!inventory(bad));bad=rows;bad.push_back(rows[0]);check(!inventory(bad));
        if(n>1){bad=rows;bad[i].definition="different";check(!inventory(bad));}
    }
    std::vector<Binding> oversized;for(int i=0;i<129;++i)oversized.push_back({std::to_string(i),"def",f,old,"1"});check(!inventory(oversized));
    std::cout<<checks<<" external component revision policy assertions passed\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
