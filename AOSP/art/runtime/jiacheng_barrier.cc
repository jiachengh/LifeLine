// jiacheng start
#include "jiacheng_global.h"
#include "jiacheng_barrier.h"
#include "jiacheng_hack.h"
#include "jiacheng_utils.h"

#include "mirror/object-inl.h"
#include "thread.h"

namespace art {
namespace jiacheng {

    
thread_local uint32_t local_count = 0;

void FieldWriteBarrier(ObjPtr<mirror::Object> dst,
                       MemberOffset offset) {
    if (!IsWhiteApp()) return;

    local_count++;

    if (local_count >= 100) {
        local_count = 0;
        

        uint64_t key = (static_cast<uint64_t>(reinterpret_cast<uintptr_t>(dst.Ptr())) << 32)
                       | offset.Uint32Value();

        // LOG(INFO) << "jiacheng FieldWriteBarrier"
        //         << " dst= " << dst.Ptr()
        //         << " offset= " << offset
        //         << " key= " << key;

        GetLayeredBloomFilter()->Insert(key);
    }
}


void ArrayWriteBarrier(ObjPtr<mirror::Object> dst, MemberOffset offset) {
    if (!IsWhiteApp()) return;

    local_count++;

    if (local_count >= 100) {
        local_count = 0;
        

        uint64_t key = (static_cast<uint64_t>(reinterpret_cast<uintptr_t>(dst.Ptr())) << 32)
                       | offset.Uint32Value();

        // LOG(INFO) << "jiacheng ArrayWriteBarrier"
        //         << " dst= " << dst.Ptr()
        //         << " offset= " << offset
        //         << " key= " << key;

        GetLayeredBloomFilter()->Insert(key);
    }
}


void EveryFieldWriteBarrier(ObjPtr<mirror::Object> obj) {
    if (!IsWhiteApp()) return;
    uint64_t key = static_cast<uint64_t>(reinterpret_cast<uintptr_t>(obj.Ptr()));
    GetLayeredBloomFilter()->Insert(key);
}

inline LayeredBloomFilter* GetLayeredBloomFilter() {
    return Runtime::Current()->GetHeap()->GetLayeredBloomFilter();
}


void AllocationNewBarrier(uint64_t obj) {
    (void)obj;

    // if (!IsWhiteApp()) return;

    // local_count++;

    // if (local_count < 100) return;
    
    // local_count = 0;

    // mirror::Object* object = reinterpret_cast<mirror::Object*>(obj);
    // if (object == nullptr) return;

    // // std::string string_contain = "no contain";

    // // if (object->IsString()) {
    // //     ObjPtr<mirror::String> str_obj = object->AsString();
    // //     string_contain = str_obj->ToModifiedUtf8();
    // // }

    // std::string method = jiacheng::GetCurrentMethodInfo();

    // LOG(INFO) << "jiacheng AllocationNewBarrier()"
    //         << " ThreadId= " << Thread::Current()->GetThreadId()
    //         << " obj= " << object
    //         << " class_flags= " << object->GetClassFlags()
    //         << " class_name= " << jiacheng::GetClassNameFromObj(object)
    //         // << " string_contain= " << string_contain
    //         << " method= " << method
    //         ;
}

}
}

// jiacheng end