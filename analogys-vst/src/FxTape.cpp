// ToTape6 d'Airwindows (Chris Johnson, licence MIT), fichiers d'origine non modifies.
#include "audioeffectx.h"
#include "FxFactory.hpp"
namespace aw_ToTape6 {
#include "../airwindows/ToTape6.cpp"
#include "../airwindows/ToTape6Proc.cpp"
}
AudioEffect* makeTape() { return makeZeroed<aw_ToTape6::ToTape6>(); }
