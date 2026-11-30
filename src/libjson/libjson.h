// libjson's c interface (upstream library inside the native library).
#pragma once

typedef void JSONNODE;

extern "C" void json_delete(JSONNODE* node);
