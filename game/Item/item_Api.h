#pragma once

#include "types.h"

class SvFgName;

namespace script {
class WordPtr;
} // namespace script

namespace item {
// the name of an item as the game writes it (with tags); the objects of the field have none. myDesign: NULL is possible
void GetName(script::WordPtr* out, const SvFgName& item, void* myDesign);
} // namespace item
