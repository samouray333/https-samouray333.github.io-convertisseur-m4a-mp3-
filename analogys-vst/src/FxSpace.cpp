// Galactic d'Airwindows (Chris Johnson, licence MIT), fichiers d'origine non modifies.
#include "audioeffectx.h"
#include "FxFactory.hpp"
namespace aw_Galactic {
#include "../airwindows/Galactic.cpp"
#include "../airwindows/GalacticProc.cpp"
}
AudioEffect* makeSpace() { return makeZeroed<aw_Galactic::Galactic>(); }
