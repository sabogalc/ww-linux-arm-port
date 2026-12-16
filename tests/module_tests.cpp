// Synthetic fixtures only: no Nintendo executable or resource data.
// SPDX-License-Identifier: GPL-3.0-only
#include "module_entries.hpp"
#include "module_archive.hpp"
#include "gcrt/recomp.h"
#include "disc_validation.hpp"
#include <starlet/disc/image.hpp>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <random>
#include <stdexcept>
#include <unistd.h>

using Bytes = std::vector<std::uint8_t>;
static unsigned checks = 0;
static void check(bool ok, const char* message) {
    ++checks; if (!ok) throw std::runtime_error(message);
}
static void put(Bytes& a, std::size_t n, std::uint32_t x) {
    a.at(n) = x >> 24; a.at(n+1) = x >> 16; a.at(n+2) = x >> 8; a.at(n+3) = x;
}
static Bytes rel(std::uint32_t target = 0x80003100) {
    Bytes b(0x80);
    put(b,0,7); put(b,0x0c,1); put(b,0x10,0x40); put(b,0x1c,3);
    put(b,0x28,0x48); put(b,0x2c,8); put(b,0x4c,0x50);
    b[0x52] = 10; put(b,0x54,target); b[0x5a] = 203;
    return b;
}
static Bytes yaz(const Bytes& source) {
    Bytes b(16); std::memcpy(b.data(),"Yaz0",4); put(b,4,source.size());
    for (std::size_t i=0; i<source.size(); i+=8) {
        b.push_back(0xff);
        b.insert(b.end(),source.begin()+i,source.begin()+std::min(i+8,source.size()));
    }
    return b;
}
static Bytes rarc(const std::vector<std::pair<std::string, Bytes>>& files, std::size_t name_pad=0) {
    const std::size_t entries=0x50, strings=entries+files.size()*20;
    Bytes names(name_pad,0);
    std::vector<std::size_t> offsets;
    for (const auto& f:files) { offsets.push_back(names.size()); names.insert(names.end(),f.first.begin(),f.first.end()); names.push_back(0); }
    const std::size_t data=(strings+names.size()+31)&~std::size_t(31);
    std::size_t length=0; for (const auto& f:files) length+=f.second.size();
    Bytes b(data+length); std::memcpy(b.data(),"RARC",4);
    put(b,4,b.size()); put(b,8,0x20); put(b,12,data-0x20); put(b,16,length);
    put(b,0x20,1); put(b,0x24,0x20); put(b,0x28,files.size()); put(b,0x2c,entries-0x20);
    put(b,0x30,names.size()); put(b,0x34,strings-0x20);
    std::copy(names.begin(),names.end(),b.begin()+strings);
    std::size_t off=0;
    for (std::size_t i=0;i<files.size();++i) {
        put(b,entries+i*20+4,0x01000000u|offsets[i]);
        put(b,entries+i*20+8,off); put(b,entries+i*20+12,files[i].second.size());
        std::copy(files[i].second.begin(),files[i].second.end(),b.begin()+data+off);
        off+=files[i].second.size();
    }
    return b;
}
static Bytes iso(const Bytes& archive) {
    Bytes b(0x2000+archive.size()); std::memcpy(b.data(),"GZLE01",6);
    put(b,0x1c,0xc2339f3d); put(b,0x420,0x1000); put(b,0x424,0x800); put(b,0x428,33);
    put(b,0x1000,0x100); put(b,0x1048,0x80003100); put(b,0x1090,4); put(b,0x10e0,0x80003100);
    put(b,0x1100,0x4e800020); // synthetic blr, not copied game code
    put(b,0x800,0x01000000); put(b,0x808,2);
    put(b,0x80c,0); put(b,0x810,0x2000); put(b,0x814,archive.size());
    std::memcpy(b.data()+0x818,"RELS.arc",9);
    std::copy(archive.begin(),archive.end(),b.begin()+0x2000);
    return b;
}
static void write(const std::filesystem::path& p,const Bytes& b) {
    std::ofstream f(p,std::ios::binary); f.write(reinterpret_cast<const char*>(b.data()),b.size());
    if(!f) throw std::runtime_error("fixture write failed");
}
int main() {
    std::string temporary;
    try {
        for (std::uint32_t word : {0u, 1u, 0x87654321u, 0xffffffffu}) {
            for (std::uint32_t n=0;n<64;++n) {
                const std::uint64_t twice=(std::uint64_t(word)<<32)|word;
                check(GC_ROTL(word,n)==std::uint32_t(twice>>(32-(n&31))), "portable 32-bit rotate");
            }
        }
        std::string error; Bytes decoded;
        const auto module=rel(); const auto packed=yaz(module);
        check(gcr::archive::yaz0(packed.data(),packed.size(),decoded,4096,error)&&decoded==module,"Yaz0 literals");
        Bytes overlap(16); std::memcpy(overlap.data(),"Yaz0",4); put(overlap,4,6);
        overlap.insert(overlap.end(),{0x80,'A',0x30,0});
        check(gcr::archive::yaz0(overlap.data(),overlap.size(),decoded,4096,error)&&decoded==Bytes(6,'A'),"Yaz0 overlapping run");
        Bytes longrun(16); std::memcpy(longrun.data(),"Yaz0",4); put(longrun,4,19);
        longrun.insert(longrun.end(),{0x80,'B',0,0,0});
        check(gcr::archive::yaz0(longrun.data(),longrun.size(),decoded,4096,error)&&decoded==Bytes(19,'B'),"Yaz0 long run");
        auto bad=overlap; bad[19]=5;
        check(!gcr::archive::yaz0(bad.data(),bad.size(),decoded,4096,error)&&decoded.empty(),"Yaz0 invalid distance");
        bad=overlap; put(bad,4,4);
        check(!gcr::archive::yaz0(bad.data(),bad.size(),decoded,4096,error),"Yaz0 output overrun");
        check(!gcr::archive::yaz0(packed.data(),packed.size(),decoded,32,error),"Yaz0 allocation cap");
        for(std::size_t n=0;n<packed.size();++n)
            check(!gcr::archive::yaz0(packed.data(),n,decoded,4096,error),"truncated Yaz0 accepted");
        const auto archive=rarc({{"actor.rel",module},{"unused.txt",Bytes{1,2}},{"actor2.rel",yaz(rel(0x80003200))}});
        std::vector<gcr::ModuleEntry> refs;
        check(gcr::rel_archive_entries(archive.data(),archive.size(),refs,error)&&refs.size()==2,"mixed RARC modules");
        check(refs[0].address==0x80003100 && refs[1].address==0x80003200,"REL imports");
        refs.clear(); const auto outer=yaz(archive);
        check(gcr::rel_archive_entries(outer.data(),outer.size(),refs,error)&&refs.size()==2,"Yaz0 outer archive");
        const auto padded=rarc({{"wide.rel",module}},65536);
        refs.clear(); check(gcr::rel_archive_entries(padded.data(),padded.size(),refs,error)&&refs.size()==1,"24-bit RARC name offset");
        bad=archive; put(bad,12,0xfffffff0);
        refs={{0x80000000,false}};
        check(!gcr::rel_archive_entries(bad.data(),bad.size(),refs,error)&&refs.size()==1,"bad RARC data offset/transaction");
        bad=archive; put(bad,0x28,0xffffffff);
        check(!gcr::rel_archive_entries(bad.data(),bad.size(),refs,error),"excessive RARC member count");
        bad=archive; put(bad,0x58,0xffffffff);
        check(!gcr::rel_archive_entries(bad.data(),bad.size(),refs,error),"bad RARC member offset");
        for(std::size_t n=0;n<archive.size();++n)
            check(!gcr::rel_archive_entries(archive.data(),n,refs,error),"truncated RARC accepted");
        const auto invalid_member=rarc({{"good.rel",module},{"bad.rel",Bytes{0}}});
        refs={{0x80000000,false}};
        check(!gcr::rel_archive_entries(invalid_member.data(),invalid_member.size(),refs,error)&&refs.size()==1,"archive partial output escaped");
        std::mt19937 random(0x575731);
        for(unsigned k=0;k<2000;++k) {
            Bytes bytes(random()%1024);
            for(auto& b:bytes) b=random();
            if(bytes.size()>=16 && k%2==0) { std::memcpy(bytes.data(),"Yaz0",4); put(bytes,4,random()%4096); }
            gcr::archive::yaz0(bytes.data(),bytes.size(),decoded,4096,error);
            std::vector<gcr::archive::Member> members;
            gcr::archive::rarc(bytes.data(),bytes.size(),members,error);
        }
        char temp[]="/tmp/ww-r1-test-XXXXXX";
        const char* dir=mkdtemp(temp); if(!dir) throw std::runtime_error("mkdtemp"); temporary=dir;
        const auto path=std::filesystem::path(dir)/"synthetic.iso";
        auto image_bytes=iso(archive); write(path,image_bytes);
        auto image=starlet::disc::open_disc_image(path.string()); starlet::disc::GameVolume volume(*image);
        const auto files=gcr::module_files(volume);
        check(files.size()==1&&files[0].archive,"FST RELS.arc enumeration");
        refs=gcr::module_entries(volume,files);
        check(refs.size()==2,"ISO to archive to module discovery integration");
        const auto first=ww::inspect_disc(path.string());
        check(first.id=="GZLE01"&&first.rels_archive&&first.module_files==1,"disc header validation");
        const auto key=ww::profile_key(first,{"",""});
        check(key==ww::profile_key(first,{"",""}),"stable profile key");
        const auto profile=std::filesystem::path(dir)/"profile.cfg";
        write(profile,Bytes{'#','1'}); const auto k1=ww::profile_key(first,{"",profile.string()});
        write(profile,Bytes{'#','2'}); check(k1!=ww::profile_key(first,{"",profile.string()}),"profile content invalidates cache");
        auto changed=archive; changed.back()^=1;
        write(path,iso(changed)); check(first.cache_key!=ww::inspect_disc(path.string()).cache_key,"same-size module edit invalidates cache");
        for(auto mode:{0,1,2}) {
            auto wrong=image_bytes;
            if(mode==0) wrong[3]='J'; else if(mode==1) wrong[7]=1; else wrong[6]=1;
            write(path,wrong); bool failed=false;
            try { (void)ww::inspect_disc(path.string()); } catch(const std::exception&) { failed=true; }
            check(failed,"unsupported disc accepted");
        }
        ww::ensure_writable_directory((std::filesystem::path(dir)/"saves").string());
        check(std::filesystem::is_empty(std::filesystem::path(dir)/"saves"),"writable-directory probe left files");
        check(gcr::module_key({}).empty(),"empty module key changed");
        auto changed_files=files; changed_files[0].archive=false;
        check(gcr::module_key(files)!=gcr::module_key(changed_files),"module kind missing from cache key");
        std::filesystem::remove_all(dir);
        std::printf("PASS: %u assertions; 2000 deterministic malformed-input probes. All data synthetic.\n",checks);
        return 0;
    } catch(const std::exception& e) {
        std::fprintf(stderr,"FAIL after %u checks: %s\n",checks,e.what());
        if(!temporary.empty()) std::filesystem::remove_all(temporary);
        return 1;
    }
}
