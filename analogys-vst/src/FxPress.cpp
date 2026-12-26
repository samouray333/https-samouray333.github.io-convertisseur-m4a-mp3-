// Pressure4 d'Airwindows (Chris Johnson, licence MIT), fichiers d'origine non modifies.
#include "audioeffectx.h"
#include "FxFactory.hpp"
namespace aw_Pressure4 {
#include "../airwindows/Pressure4.cpp"
#include "../airwindows/Pressure4Proc.cpp"
}
AudioEffect* makePress() { return makeZeroed<aw_Pressure4::Pressure4>(); }
