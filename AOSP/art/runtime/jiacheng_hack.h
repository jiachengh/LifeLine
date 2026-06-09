#ifndef ART_RUNTIME_JIACHENG_HACK_H_
#define ART_RUNTIME_JIACHENG_HACK_H_

#include <string>

namespace art {

namespace mirror {

class Object;

}

namespace jiacheng {

size_t GetSizeFromObj(mirror::Object* obj);

std::string GetClassNameFromObj(mirror::Object* obj);

std::string GetCurrentMethodInfo();

}  // namespace jiacheng
}  // namespace art

#endif  // ART_RUNTIME_JIACHENG_HACK_H_