// the port's launcher: the platform layer runs the game the way the android activity did.
#ifdef __vita__
#include "PortVita.h"

int main()
{
    return port::vita::Run();
}
#else
#include "PortMac.h"

int main(int argc, char** argv)
{
    return port::mac::Run(argc, argv);
}
#endif
