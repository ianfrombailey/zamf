#include "SLES/OpenSLES.h"

#include "Decomp.h"

// the interface ids live in libOpenSLES; the host has no engine, so they only need to exist.
static const SLInterfaceID_ s_ids[4] = {};
const SLInterfaceID SL_IID_ENGINE = &s_ids[0];
const SLInterfaceID SL_IID_PLAY = &s_ids[1];
const SLInterfaceID SL_IID_SEEK = &s_ids[2];
const SLInterfaceID SL_IID_VOLUME = &s_ids[3];

SLresult slCreateEngine(SLObjectItf* engine, SLuint32 optionCount, const SLEngineOption* options,
                        SLuint32 interfaceCount, const SLInterfaceID* interfaceIds,
                        const SLboolean* interfaceRequired)
{
    NotPorted(0, "slCreateEngine");
}
