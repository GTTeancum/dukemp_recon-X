#include <windows.h>
#include <nxdk/mount.h>
#include <stdint.h>
#include "xbox_save_sha256_selftest.h"

/* Detached single-path diagnostic, not game code. No output files or save parser. */
struct Receipt {
    uint32_t magic[4],version,size,seq,status,stage,winerror,hash_checks;
    uint32_t mounted_before,owned_mount,mounted_after,closed,unmounted;
    uint32_t size_lo,size_hi,write_lo,write_hi,bytes_lo,bytes_hi,reads,eof,metadata_same;
    unsigned char digest[32];
};
static_assert(sizeof(Receipt)==132,"save metadata ABI");
extern "C" {alignas(16) volatile Receipt duke_test_save_metadata={{0x454b5544,0x45564153,0x36353253,0x54504352},1,sizeof(Receipt)};}
static volatile Receipt& r=duke_test_save_metadata;
static bool stop(unsigned stage,bool api_failed=false){if(!r.stage){r.stage=stage;r.winerror=api_failed?GetLastError():0;}return false;}
static void words(uint64_t x,volatile uint32_t& lo,volatile uint32_t& hi){lo=(uint32_t)x;hi=(uint32_t)(x>>32);}
static bool read_file(HANDLE f,unsigned char *digest)
{
    LARGE_INTEGER length={},length_after={};
    FILETIME write={},write_after={};
    if(!GetFileSizeEx(f,&length))return stop(5,true);
    if(length.QuadPart<0||(uint64_t)length.QuadPart>64u*1024u*1024u)return stop(6);
    words((uint64_t)length.QuadPart,r.size_lo,r.size_hi);
    if(!GetFileTime(f,nullptr,nullptr,&write))return stop(7,true);
    r.write_lo=write.dwLowDateTime;r.write_hi=write.dwHighDateTime;
    port_save_sha256 sha;port_sha_init(sha);
    unsigned char buffer[4096];
    uint64_t seen=0;
    while(seen<(uint64_t)length.QuadPart){
        const uint64_t left=(uint64_t)length.QuadPart-seen;
        const DWORD ask=(DWORD)(left<sizeof(buffer)?left:sizeof(buffer));
        DWORD got=0;++r.reads;
        if(!ReadFile(f,buffer,ask,&got,nullptr))return stop(8,true);
        if(!got||got>ask)return stop(9);
        if(!port_sha_update(sha,buffer,got))return stop(10);
        seen+=got;words(seen,r.bytes_lo,r.bytes_hi);
    }
    DWORD tail=0;++r.reads;
    if(!ReadFile(f,buffer,1,&tail,nullptr))return stop(11,true);
    if(tail!=0)return stop(12);
    r.eof=1;
    if(!GetFileSizeEx(f,&length_after))return stop(13,true);
    if(!GetFileTime(f,nullptr,nullptr,&write_after))return stop(14,true);
    if(length.QuadPart!=length_after.QuadPart||write.dwLowDateTime!=write_after.dwLowDateTime||
       write.dwHighDateTime!=write_after.dwHighDateTime||sha.count!=seen)return stop(15);
    r.metadata_same=1;
    return port_sha_final(sha,digest)||stop(16);
}
static bool run()
{
    unsigned checks=0;
    const bool hash_ok=port_save_sha256_selftest(checks);r.hash_checks=checks;
    if(!hash_ok)return stop(1);
    r.mounted_before=nxIsDriveMounted('E');
    if(!r.mounted_before){
        if(!nxMountDrive('E',"\\Device\\Harddisk0\\Partition1\\"))return stop(2,true);
        r.owned_mount=1;
    }
    bool ok=false;
    unsigned char digest[32]={};
    HANDLE f=INVALID_HANDLE_VALUE;
    if(!nxIsDriveMounted('E'))stop(3);
    else{
        f=CreateFileA("E:\\DukeMP-port\\duke\\base\\save\\my game.sav",GENERIC_READ,FILE_SHARE_READ,
                      nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(f==INVALID_HANDLE_VALUE)stop(4,true);
        else{
            ok=read_file(f,digest);
            if(!CloseHandle(f)){stop(17,true);ok=false;}
            else r.closed=1;
        }
    }
    if(r.owned_mount&&(f==INVALID_HANDLE_VALUE||r.closed)){
        if(!nxUnmountDrive('E')){stop(18,true);ok=false;}
        else r.unmounted=1;
    }
    r.mounted_after=nxIsDriveMounted('E');
    if((r.owned_mount&&r.mounted_after)||(!r.owned_mount&&!r.mounted_after)){stop(19);ok=false;}
    if(ok&&!r.stage&&r.closed&&r.eof&&r.metadata_same){
        for(unsigned i=0;i<32;++i)r.digest[i]=digest[i];
        return true;
    }
    return false;
}
int main()
{
    r.status=3;__atomic_store_n(&r.seq,1,__ATOMIC_RELEASE);
    const bool ok=run();r.status=ok?1:2;
    __atomic_store_n(&r.seq,2,__ATOMIC_RELEASE);
    for(;;)Sleep(1000);
}
