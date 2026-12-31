/* Optional own-port diagnostic. The public PDCLib abort semantics are unchanged. */
#include <windows.h>
#include <xboxkrnl/xboxkrnl.h>
#include <stdint.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
struct abort_record { uint32_t magic,version,size,caller,thread,pages,pages_valid,checksum; };
struct abort_readback { uint32_t magic,version,size,sequence,armed,previous_valid; struct abort_record previous; };
_Static_assert(sizeof(struct abort_record)==32,"record ABI");
_Static_assert(sizeof(struct abort_readback)==56,"receipt ABI");
__declspec(align(16)) volatile struct abort_readback duke_abort_diagnostic_receipt={0x47424441u,1,sizeof(struct abort_readback),0,0,0,{0}};
static HANDLE file=INVALID_HANDLE_VALUE;
static volatile LONG entered;
static uint32_t checksum(struct abort_record r){uint32_t v=2166136261u;r.checksum=0;const unsigned char *b=(const unsigned char*)&r;for(unsigned i=0;i<sizeof(r);++i){v^=b[i];v*=16777619u;}return v;}
static int flush(void){IO_STATUS_BLOCK ios={0};NTSTATUS status=NtFlushBuffersFile(file,&ios);return NT_SUCCESS(status)&&NT_SUCCESS(ios.Status);}
static int write_record(const struct abort_record *r){DWORD n=0;if(SetFilePointer(file,0,0,FILE_BEGIN)==INVALID_SET_FILE_POINTER)return 0;return WriteFile(file,r,sizeof(*r),&n,0)&&n==sizeof(*r)&&flush();}
int port_xbox_abort_diag_init(const char *home){char path[MAX_PATH];const char suffix[]="\\duke-port-abort-diagnostic-v1.bin";size_t len=strlen(home);if(len+sizeof(suffix)>sizeof(path))return 0;memcpy(path,home,len);memcpy(path+len,suffix,sizeof(suffix));file=CreateFileA(path,GENERIC_READ|GENERIC_WRITE,0,0,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,0);if(file==INVALID_HANDLE_VALUE)return 0;
 struct abort_record old={0};DWORD n=0;DWORD size=GetFileSize(file,0);int valid=size==sizeof(old)&&ReadFile(file,&old,sizeof(old),&n,0)&&n==sizeof(old)&&old.magic==0x31524241u&&old.version==1&&old.size==sizeof(old)&&old.checksum==checksum(old);
 struct abort_record blank={0};if(!write_record(&blank)||!SetEndOfFile(file)||!flush()){CloseHandle(file);file=INVALID_HANDLE_VALUE;return 0;}
 __atomic_store_n(&duke_abort_diagnostic_receipt.sequence,1,__ATOMIC_SEQ_CST);duke_abort_diagnostic_receipt.armed=1;duke_abort_diagnostic_receipt.previous_valid=valid;if(valid)duke_abort_diagnostic_receipt.previous=old;__atomic_store_n(&duke_abort_diagnostic_receipt.sequence,2,__ATOMIC_RELEASE);return 1;
}
void abort(void){if(file!=INVALID_HANDLE_VALUE&&InterlockedCompareExchange(&entered,1,0)==0){struct abort_record r={0x31524241u,1,sizeof(r),(uint32_t)(uintptr_t)__builtin_return_address(0),(uint32_t)GetCurrentThreadId(),0,0,0};MM_STATISTICS m={0};m.Length=sizeof(m);if(NT_SUCCESS(MmQueryStatistics(&m))){r.pages_valid=1;r.pages=m.AvailablePages;}r.checksum=checksum(r);(void)write_record(&r);}
 raise(SIGABRT);exit(EXIT_FAILURE);
}
