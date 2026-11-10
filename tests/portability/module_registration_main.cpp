#include <cstdio>
#include <cstdlib>

int registeredModules = 0;

int main()
{
    if (registeredModules != 1)
    {
        std::fprintf(stderr, "Expected one statically registered module, found %d.\n", registeredModules);
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
