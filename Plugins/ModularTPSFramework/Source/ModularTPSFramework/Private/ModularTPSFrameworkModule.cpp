#include "Modules/ModuleManager.h"

class FModularTPSFrameworkModule : public IModuleInterface
{
public:
	virtual void StartupModule() override {}
	virtual void ShutdownModule() override {}
};

IMPLEMENT_MODULE(FModularTPSFrameworkModule, ModularTPSFramework)
