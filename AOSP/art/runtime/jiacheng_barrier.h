// jiacheng start

#ifndef ART_RUNTIME_JIACHENG_BARRIER_H_
#define ART_RUNTIME_JIACHENG_BARRIER_H_

#include <string>

#include "mirror/object_reference.h"
#include "offsets.h"

#include "jiacheng_bloom_filter.h"

namespace art {

namespace mirror {
class Object;
}

namespace jiacheng {

void FieldWriteBarrier(ObjPtr<mirror::Object> dst,
                       MemberOffset offset)
    REQUIRES_SHARED(Locks::mutator_lock_);


void ArrayWriteBarrier(ObjPtr<mirror::Object> dst,
                       MemberOffset offset)
    REQUIRES_SHARED(Locks::mutator_lock_);


void EveryFieldWriteBarrier(ObjPtr<mirror::Object> obj)
    REQUIRES_SHARED(Locks::mutator_lock_);


inline LayeredBloomFilter* GetLayeredBloomFilter();


// The input object has been initialized (SetClass)
void AllocationNewBarrier(uint64_t obj) REQUIRES_SHARED(Locks::mutator_lock_);

} // namespace jiacheng
} // namespace art

#endif


// jiacheng end