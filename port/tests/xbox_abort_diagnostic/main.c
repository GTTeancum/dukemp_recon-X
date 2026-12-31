#include <windows.h>
#include <nxdk/mount.h>
#include <stdlib.h>
#include <stdint.h>
extern int port_xbox_abort_diag_init(const char *home);
struct rec { uint32_t magic,version,size,caller,thread,pages,pages_valid,checksum; };
struct receipt {uint32_t magic,version,size,sequence,armed,previous_valid;struct rec prev;};
extern volatile struct receipt duke_abort_diagnostic_receipt;
__declspec(noinline) static void actual_fixture_abort(void){abort();}
int main(void){const char *home="E:\\DukeDiagProbe";if(!nxIsDriveMounted('E')&&!nxMountDrive('E',"\\Device\\Harddisk0\\Partition1\\"))return 2;DWORD attr=GetFileAttributesA(home);if(attr==INVALID_FILE_ATTRIBUTES&&!CreateDirectoryA(home,0))return 3;if(!port_xbox_abort_diag_init(home))return 4;if(!duke_abort_diagnostic_receipt.previous_valid)actual_fixture_abort();for(;;)Sleep(1000);}
