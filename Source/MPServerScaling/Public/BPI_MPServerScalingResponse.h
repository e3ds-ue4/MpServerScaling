// Copyright Eagle 3D Streaming All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "BPI_MPServerScalingResponse.generated.h"

/**
 * Blueprint Interface for receiving MP Server Scaling API responses
 * Implement this interface in any Blueprint to receive broadcasts when API requests complete
 */
UINTERFACE(MinimalAPI, Blueprintable)
class UBPI_MPServerScalingResponse : public UInterface
{
	GENERATED_BODY()
};

class IBPI_MPServerScalingResponse
{
	GENERATED_BODY()

public:
	/**
	 * Called when server creation request completes
	 * @param bSuccess - True if request succeeded, false if it failed (error, timeout, etc.)
	 * @param JsonString - JSON response from API (server data on success, error message on failure)
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "E3DS|MPS|Events")
	void OnServerCreated(bool bSuccess, const FString& JsonString);

	/**
	 * Called when server list request completes
	 * @param bSuccess - True if request succeeded, false if it failed (error, timeout, etc.)
	 * @param JsonString - JSON response from API (server list on success, error message on failure)
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "E3DS|MPS|Events")
	void OnServerListReceived(bool bSuccess, const FString& JsonString);
};
