// jiacheng start

#include "jiacheng_hack.h"
#include "jiacheng_utils.h"

#include "mirror/object-inl.h"
#include "mirror/class-inl.h"
#include "mirror/string-inl.h"
#include "base/locks.h"
#include "thread-inl.h"
#include "gc/heap.h"
#include "dex/descriptors_names.h"
#include "stack.h"

#include <thread>

namespace art {


namespace jiacheng {



static const char* GetDescriptor(ObjPtr<mirror::Class> klass, std::string* storage) {
  size_t dim = 0u;
  Locks::mutator_lock_->AssertSharedHeld(Thread::Current());
  while (klass->IsArrayClass()) {
    ++dim;
    klass = klass->GetComponentType<kDefaultVerifyFlags, kWithoutReadBarrier>();
  }
  if (klass->IsProxyClass()) {
    ObjPtr<mirror::String> name = klass->GetName<kVerifyNone, kWithoutReadBarrier>();
    *storage = DotToDescriptor(name->ToModifiedUtf8().c_str());
  } else {
    const char* descriptor;
    if (klass->IsPrimitive()) {
      descriptor = Primitive::Descriptor(klass->GetPrimitiveType());
    } else {
      const DexFile* dex_file;
      ObjPtr<mirror::DexCache> dex_cache = klass->GetDexCache();
      if (dex_cache != nullptr) {
        dex_file = dex_cache->GetDexFile();
        const dex::TypeId& type_id = dex_file->GetTypeId(klass->GetDexTypeIndex());
        descriptor = dex_file->GetTypeDescriptor(type_id);
      } else {
        descriptor = "dex_cache null";
      }
    }
    
    if (dim == 0) {
      return descriptor;
    }
    *storage = descriptor;
  }
  storage->insert(0u, dim, '[');
  return storage->c_str();
}

std::string GetClassNameFromObj(mirror::Object* obj) {
  if (obj == nullptr) {
    return "null";
  }
  std::string klass_name;
  Locks::mutator_lock_->AssertSharedHeld(Thread::Current());
  ObjPtr<mirror::Class> klass = obj->GetClass<kVerifyNone, kWithoutReadBarrier>();
  if (klass.IsNull()) {
    klass_name = "(raw)";
  }
  std::string temp;
  klass_name = PrettyDescriptor(klass->GetDescriptor(&temp));
  if (klass->IsClassClass()) {
    klass_name += "<" + PrettyDescriptor(GetDescriptor(obj->AsClass(), &temp)) + ">";
  }
  return klass_name;
}

size_t GetSizeFromObj(mirror::Object* obj) {
  Locks::mutator_lock_->AssertSharedHeld(Thread::Current());
  return obj->SizeOf();
}


static std::string RecordStack(Thread* self) {
  std::stringstream ss;
  const size_t max_depth = 5;
  size_t current_depth = 0;
  Locks::mutator_lock_->AssertSharedHeld(Thread::Current());
  
  StackVisitor::WalkStack(
      [&](const art::StackVisitor* stack_visitor) REQUIRES_SHARED(Locks::mutator_lock_) {
        if (current_depth >= max_depth) {
          return false;
        }
        // current_depth += 1;
        ArtMethod* m = stack_visitor->GetMethod();
        if (m != nullptr && !m->IsRuntimeMethod()) {
          // m = m->GetInterfaceMethodIfProxy(kRuntimePointerSize);
          uint32_t dex_pc = stack_visitor->GetDexPc();
          ss << "-->" << m->PrettyMethod();
          ss << "(dex_pc=" << dex_pc << ")";
        }
        return true;
      },
      self,
      /* context= */ nullptr,
      art::StackVisitor::StackWalkKind::kIncludeInlinedFrames);
  return ss.str();
}

std::string GetCurrentMethodInfo() {
  Thread* self = Thread::Current();
  // uint32_t dex_pc;
  // std::string method_str = "";
  // Locks::mutator_lock_->AssertSharedHeld(Thread::Current());
  // ArtMethod* method = self->GetCurrentMethod(&dex_pc);
  // if (method != nullptr) {
  //   method_str = method->PrettyMethod();
  // }
  // return method_str + " dex_pc= " + std::to_string(dex_pc);
  return RecordStack(self);
}


}  // namespace jiacheng
}  // namespace art

// jiacheng end