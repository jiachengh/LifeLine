// jiacheng start
#ifndef ART_RUNTIME_JIACHENG_UTILS_H_
#define ART_RUNTIME_JIACHENG_UTILS_H_

#include "jiacheng_global.h"
#include <string>

namespace art {
namespace jiacheng {

bool CheckHot();

uint32_t GenerateRandomKey();

uint64_t GenerateID();

std::string GetCurrentProcessName();

bool IsWhiteApp();

void PrintKernel(const std::string& info);

} // namespace jiacheng
} // namespace art


#endif

// jiacheng end