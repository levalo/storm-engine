extern int registeredModules;

namespace storm_portability_test
{
struct Registration
{
    Registration()
    {
        ++registeredModules;
    }
};

Registration registration;
}
