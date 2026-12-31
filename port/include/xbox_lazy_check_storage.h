#ifndef DUKEMP_XBOX_LAZY_CHECK_STORAGE_H
#define DUKEMP_XBOX_LAZY_CHECK_STORAGE_H
#include <stddef.h>
// Preserve ordinary zero-initialized process-lifetime test storage, charged
// only once an existing test actually needs it. Failed allocation publishes
// nothing; the caller owns its normal error handling.
template<class T> inline T *port_xbox_lazy_check_storage(T *&owner,
        void *(*allocate)(size_t,size_t)) {
    if (!owner && allocate) {
        void *p=allocate(1,sizeof(T));
        if (p) owner=static_cast<T*>(p);
    }
    return owner;
}
#endif
