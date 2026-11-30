#include "Registry.hh"

extern "C" {
#include "Registry.h"
}

namespace Registry {

static bool IsCharacterValid(Character character) {
    switch (character) {
    case Character::Mario ... Character::SmallMiiOutfitBFemale:
    case Character::MediumMiiOutfitAMale ... Character::MediumMiiOutfitBFemale:
    case Character::LargeMiiOutfitAMale ... Character::LargeMiiOutfitBFemale:
    case Character::MediumMii ... Character::LargeMii:
        return true;
    default:
        return false;
    }
}

static bool IsVehicleValid(Vehicle vehicle) {
    switch (vehicle) {
    case Vehicle::StandardKartSmall ... Vehicle::Phantom:
        return true;
    default:
        return false;
    }
}

bool IsCombinationValid(Character character, Vehicle vehicle) {
    if (!IsCharacterValid(character) || !IsVehicleValid(vehicle)) {
        return false;
    }
    return getCharacterWeightClass(static_cast<u32>(character)) ==
            getVehicleWeightClass(static_cast<u32>(vehicle));
}

bool IsControllerValid(Controller controller) {
    switch (controller) {
    case Controller::WiiWheel ... Controller::GameCube:
        return true;
    default:
        return false;
    }
}

bool IsRaceCourse(Course course) {
    switch (course) {
    case Course::MarioCircuit ... Course::GBAShyGuyBeach:
        return true;
    default:
        return false;
    }
}

} // namespace Registry