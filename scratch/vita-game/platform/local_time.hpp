/* Before aurora's OSTime.cpp: C++20's time zones look for a database that isn't on the Vita and fall back
 * to UTC; without the feature macro it uses localtime, which main_vita.c told the zone. */
#include <chrono>
#undef __cpp_lib_chrono
