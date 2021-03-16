#include <chrono>

using namespace std::chrono;

long long get_timestamp()
{
    auto time = duration_cast<milliseconds>(system_clock::now().time_since_epoch());

    return time.count();
}
