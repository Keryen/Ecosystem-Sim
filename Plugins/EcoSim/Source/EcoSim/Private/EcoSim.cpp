// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "Modules/ModuleManager.h"

#if WITH_GAMEPLAY_DEBUGGER
#include "Debug/GameplayDebuggerCategory_EcoSim.h"
#include "GameplayDebugger.h"
#endif

/** Registers EcoSim's Gameplay Debugger category; the module has no other startup work. */
class FEcoSimModule : public IModuleInterface
{
public:
	virtual void StartupModule() override
	{
#if WITH_GAMEPLAY_DEBUGGER
		IGameplayDebugger& GameplayDebugger = IGameplayDebugger::Get();
		GameplayDebugger.RegisterCategory(TEXT("EcoSim"), IGameplayDebugger::FOnGetCategory::CreateStatic(&FGameplayDebuggerCategory_EcoSim::MakeInstance),
			EGameplayDebuggerCategoryState::EnabledInGameAndSimulate);
		GameplayDebugger.NotifyCategoriesChanged();
#endif
	}

	virtual void ShutdownModule() override
	{
#if WITH_GAMEPLAY_DEBUGGER
		if (IGameplayDebugger::IsAvailable())
		{
			IGameplayDebugger& GameplayDebugger = IGameplayDebugger::Get();
			GameplayDebugger.UnregisterCategory(TEXT("EcoSim"));
			GameplayDebugger.NotifyCategoriesChanged();
		}
#endif
	}
};

IMPLEMENT_MODULE(FEcoSimModule, EcoSim)
