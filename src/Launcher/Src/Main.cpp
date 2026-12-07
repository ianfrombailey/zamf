// the port's launcher: the platform layer runs the game the way the android activity did.
#include "PortMac.h"

int main(int argc, char** argv)
{
    return port::mac::Run(argc, argv);
}
