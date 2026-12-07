// the pet manager.
#include "pet_manager.h"

#include "pet.h"

// 001ff0f0
void PetManager::Init()
{
    Pet::ReadInPetDefs();
}

// 001ff100
void PetManager::CleanUp()
{
    Pet::ReleaseData();
}
