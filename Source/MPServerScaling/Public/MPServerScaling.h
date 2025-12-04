// Copyright Eagle 3D Streaming All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

// Shared log category for the entire plugin
DECLARE_LOG_CATEGORY_EXTERN(LogE3DSMPS, Log, All);

class MPSERVERSCALING_API FMPServerScalingModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
};
