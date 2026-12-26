// ADClip7 d'Airwindows (Chris Johnson, licence MIT), fichiers d'origine non modifies.
#include "audioeffectx.h"
#include "FxFactory.hpp"
namespace aw_ADClip7 {
#include "../airwindows/ADClip7.cpp"
#include "../airwindows/ADClip7Proc.cpp"
}
AudioEffect* makeClip() { return makeZeroed<aw_ADClip7::ADClip7>(); }
