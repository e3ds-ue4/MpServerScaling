// Copyright Eagle 3D Streaming All Rights Reserved.

#include "MPServerScaling.h"

// Define the shared log category
DEFINE_LOG_CATEGORY(LogE3DSMPS);

#define LOCTEXT_NAMESPACE "FMPServerScalingModule"

void FMPServerScalingModule::StartupModule()
{
	UE_LOG(LogE3DSMPS, Log, TEXT("MPServerScaling module started"));
}

void FMPServerScalingModule::ShutdownModule()
{
	UE_LOG(LogE3DSMPS, Log, TEXT("MPServerScaling module shutdown"));
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FMPServerScalingModule, MPServerScaling)
