
static port_sound_t *sounds;
static int kept;
struct port_xbox_memory_t {unsigned total_pages,available_pages,page_bytes;};
static unsigned available=512;
bool port_xbox_memory_info(port_xbox_memory_t*m){*m={16384,available,4096};return true;}
static unsigned char opaque;
static ogg_t decoder_marker={1,false};
