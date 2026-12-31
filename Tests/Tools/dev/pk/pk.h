#include "../Preview/Mesh.h"
#include "../Preview/Skyline.h"
#include "../Preview/Visibility.h"
#include "../Source/NeonDrive/CarMotion.h"
#include <fstream>
#include <iterator>
#include <cstdio>
#include <map>
using namespace ND;
inline void loadCity(){std::ifstream f("Preview/assets/yuzhong.bin",std::ios::binary);std::vector<uint8_t> d((std::istreambuf_iterator<char>(f)),{});Real::city().load(d.data(),d.size());}
