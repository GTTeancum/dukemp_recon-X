#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <malloc.h>
typedef uint8_t uint8;
typedef uint32_t uint32;
static unsigned long long checks;
static unsigned allocs,frees,queries;
static void ck(bool x){++checks;if(!x){printf("HOLD %llu\n",checks);abort();}}
extern "C" unsigned long GetCurrentThreadId(void){return 28;}
size_t port_block_size(void*p){++queries;return malloc_usable_size(p);}
struct string {unsigned id;string(const char* =0):id(1){}};
struct image_layout {uint32 Bits[4];};
struct texture_data {uint32 Size;};
template<class T>class owned_pointer {
    T*p;bool own,array;
public:
    owned_pointer():p(0),own(false),array(false){}
    owned_pointer(owned_pointer&b):p(b.p),own(b.own),array(b.array){b.own=false;}
    ~owned_pointer(){if(own&&p){ck(array);++frees;delete[]p;}}
    owned_pointer Exchange(T*n,bool a){owned_pointer old(*this);p=n;own=true;array=a;return old;}
    T*GetPointer()const{return p;}
    bool IsOwned()const{return own;}
    bool IsArray()const{return array;}
};
class texture {
public:
    texture();
    texture(string const&,string const&,string const&,image_layout const&,texture_data const&,owned_pointer<uint8>&);
    ~texture();
    bool HasAlpha()const;
    void Unload();
    string Name,FileName,Description;
    image_layout Layout;
    texture_data Data;
    owned_pointer<uint8> Pixels;
    uint32 texture_cookie;
    bool has_texture_cookie,IsNull;
};
