// jiacheng start
#include <chrono>
#include <atomic>
#include <set>
#include <thread>
#include <random>
#include <fstream>
#include <sstream>
#include <unordered_set>

#include <unistd.h>
#include <sys/mman.h>
#include <sys/syscall.h>
#include <cstdlib>

#include <errno.h>

#include "base/time_utils.h"
#include "runtime.h"

#include "jiacheng_utils.h"

extern char *__progname;

namespace art {
namespace jiacheng {

bool CheckHot(uint64_t nano) {
    static std::atomic<uint64_t> last_time(0);
    uint64_t get_last_time = last_time.load();
    uint64_t this_time = art::NanoTime();
    if (this_time - get_last_time < nano) {
        return true;
    } else {
        last_time.store(this_time);
        return false;
    }
}

uint32_t GenerateRandomKey() {
    static std::random_device rd; // obtain a random number from hardware
    static std::mt19937 gen(rd()); // seed the generator
    static std::uniform_int_distribution<> distr(0, 1000000000); // define the range
    return distr(gen);
}


uint64_t GenerateID() {
    static std::atomic<uint64_t> id(1);
    return id.fetch_add(1, std::memory_order_relaxed);
}


// Our tested APPs: Twitter, Facebook, Youtube, Tiktok, Amazon Shopping,
//             Google Map, Chrome, Firefox, Angry Bird, Candy Crush Saga
bool IsWhiteApp() {
    static std::atomic<int> white(0);
    static const std::unordered_set<std::string> white_app_set{
        "com.jiacheng.activitylifecycletest",

        "com.twitter.android",
        "com.facebook.katana",
        "com.instagram.android",
        "org.telegram.messenger",
        "jp.naver.line.android",
        "com.instagram.barcelona",
        
        "com.google.android.youtube",
        "com.ss.android.ugc.aweme",
        "com.spotify.music",
        "tv.twitch.android.app",
        "com.wemesh.android",
        "sg.bigo.live",

        "com.amazon.mShop.android.shopping",
        "com.google.android.apps.maps",
        "com.android.chrome",
        "org.mozilla.firefox",
        "com.linkedin.android",

        "com.rovio.angrybirds",
        "com.king.candycrushsaga",

        "com.taobao.taobao",
        "com.xunmeng.pinduoduo",

        "dex2oat64",

        "edu.cityu.memorywaster"
    };

    // std::string process_name = GetCurrentProcessName();
    // return white_app_set.find(process_name) != white_app_set.end();

    if (white.load(std::memory_order_relaxed) == 1) {
        return true;
    }
    std::string process_name = GetCurrentProcessName();
    if(white_app_set.find(process_name) != white_app_set.end()) {
        white.store(1, std::memory_order_relaxed);
        return true;
    }
    return false;
}

void PrintKernel(const std::string& info) {
    const char *c_info = info.c_str();
    syscall(435, c_info, info.size() + 1); // SYS_jiacheng_printk = 435
}

std::string GetCurrentProcessName() {
    // because android fromework would reset argv[0] to <pre-initialized>
    // so we have to modify source code in framework directory conrrespondingly
    return std::string(__progname);
}


} // namespace jiacheng
} // namespace art

// jiacheng end
