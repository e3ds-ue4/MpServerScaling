// Copyright Eagle 3D Streaming All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "Interfaces/IHttpRequest.h"

#include "E3DSMPS_HttpRequest.generated.h"

/**
 * Request type enum for identifying which API endpoint was called
 */
UENUM(BlueprintType)
enum class EMPSRequestType : uint8
{
	CreateServer,
	GetServerList,
	GetServerListLatestVersion
};

/**
 * E3DS Multiplayer Server Scaling - Async HTTP Request Node
 * Provides 2 Blueprint async nodes for E3DS cloud API
 */
UCLASS()
class MPSERVERSCALING_API UE3DSMPS_HttpRequest : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()

public:
	// ========== Delegate Declarations ==========

	/** Called when request completes successfully - outputs JSON response */
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FE3DSMPS_OnSuccess, const FString&, JsonResponse);

	/** Called when request fails - outputs error message */
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FE3DSMPS_OnFailed, const FString&, JsonResponse);

	// ========== Blueprint Async Nodes (Static) ==========

	/**
	 * Request E3DS cloud to create a new dedicated server instance
	 * @param ApiKey - Your E3DS API key (get it from your eagle 3d streaming account's control panel page)
	 * @param AppName - Name of your server application
	 * @param Version - Version of the server app (e.g., latest or 2 or 5 or ...)
	 * @param CmdLineParameters - Command line parameters (e.g., "-map=LobbyMap -maxPlayerNumPerDS=16")
	 */
	UFUNCTION(BlueprintCallable, Category = "E3DS|MPS",
		meta = (BlueprintInternalUseOnly = "true", DisplayName = "E3DSMPS Request Create New Server"))
	static UE3DSMPS_HttpRequest* E3DSMPS_Request_CreateNewServer(
		const FString& ApiKey,
		const FString& AppName,
		const FString& Version,
		const FString& CmdLineParameters);

	/**
	 * Query available servers for the specified app
	 * @param ApiKey - Your E3DS API key
	 * @param AppName - Name of your server application
	 * @param bLatestVersionOnly - If true, only returns servers running the latest version
	 * @return Async action node - Connect to OnSuccess/OnFailed delegates
	 */
	UFUNCTION(BlueprintCallable, Category = "E3DS|MPS",
		meta = (BlueprintInternalUseOnly = "true", DisplayName = "E3DSMPS Request Get Server List"))
	static UE3DSMPS_HttpRequest* E3DSMPS_Request_GetServerList(
		const FString& ApiKey,
		const FString& AppName,
		bool bLatestVersionOnly);

	// ========== JSON Utility Functions ==========

	/**
	 * Extract a field from JSON and return it as a string (handles strings, objects, and arrays)
	 * Supports nested navigation using dot notation and array indexing with numbers.
	 *
	 * PRIORITY SYSTEM for ambiguous numeric paths:
	 * - First tries as object field name, then falls back to array index
	 * - Example: "data.1" tries field named "1" first, then array index 1
	 *
	 * EXAMPLE JSON:
	 * {
	 *   "error": "Invalid key",
	 *   "message": "Hello",
	 *   "data": {
	 *     "serverPublicIp": "192.168.1.1",
	 *     "appInfo": {
	 *       "appName": "MyApp"
	 *     },
	 *     "dsServerList": []
	 *   },
	 *   "servers": [
	 *     {"name": "Server1", "ip": "10.0.0.1"},
	 *     {"name": "Server2", "ip": "10.0.0.2"}
	 *   ],
	 *   "1": "Field named '1'"
	 * }
	 *
	 * EXAMPLE USAGE:
	 * - "error" → "Invalid key" (string field)
	 * - "data" → {"serverPublicIp":"192.168.1.1","appInfo":{...},"dsServerList":[]} (object as JSON string)
	 * - "data.serverPublicIp" → "192.168.1.1" (nested string)
	 * - "data.appInfo.appName" → "MyApp" (deeply nested string)
	 * - "data.dsServerList" → [] (array as JSON string)
	 * - "servers" → [{"name":"Server1",...},{"name":"Server2",...}] (array as JSON string)
	 * - "servers.0" → {"name":"Server1","ip":"10.0.0.1"} (array element as JSON string)
	 * - "servers.0.name" → "Server1" (nested in array element)
	 * - "servers.1.ip" → "10.0.0.2" (nested in array element)
	 * - "1" → "Field named '1'" (field name takes priority over array index)
	 *
	 * @param JsonString - The JSON string to parse
	 * @param FieldPath - Field path using dot notation (e.g., "data.servers.0.name")
	 * @param OutStringValue - The extracted value as a string (objects/arrays serialized to JSON)
	 * @param OutSuccess - True if field was found and extracted successfully
	 */
	UFUNCTION(BlueprintCallable, Category = "E3DS|MPS|Utilities",
		meta = (DisplayName = "Extract JSON String Field"))
	static void ExtractJsonStringField(const FString& JsonString, const FString& FieldPath, FString& OutStringValue, bool& OutSuccess);

	/**
	 * Get the number of elements in a JSON array string
	 *
	 * EXAMPLE:
	 * - Input: [{"text":"hi"},{"text":"bye"}] → Output: 2
	 * - Input: [] → Output: 0
	 * - Input: [1,2,3,4,5] → Output: 5
	 *
	 * @param JsonArrayString - The JSON array string (e.g., [{"text":"hi"},{"text":"bye"}])
	 * @param OutArrayLength - The number of elements in the array (only valid if OutSuccess is true)
	 * @param OutSuccess - True if string is a valid JSON array
	 */
	UFUNCTION(BlueprintCallable, Category = "E3DS|MPS|Utilities",
		meta = (DisplayName = "Get JSON Array Length"))
	static void GetJsonArrayLength(const FString& JsonArrayString, int32& OutArrayLength, bool& OutSuccess);

	// ========== Delegate Outputs (for Blueprint) ==========

	/** Fires when request completes successfully */
	UPROPERTY(BlueprintAssignable)
	FE3DSMPS_OnSuccess OnSuccess;

	/** Fires when request fails */
	UPROPERTY(BlueprintAssignable)
	FE3DSMPS_OnFailed OnFailed;

	// ========== UBlueprintAsyncActionBase Interface ==========

	virtual void Activate() override;

private:
	// ========== Request Parameters ==========

	EMPSRequestType RequestType;
	FString ApiKey;
	FString AppName;
	FString Version;
	FString CmdLineParameters;
	bool bLatestVersionOnly;

	// ========== HTTP State ==========

	TSharedPtr<IHttpRequest, ESPMode::ThreadSafe> HttpRequest;

	// ========== Internal Methods ==========

	/** Send the HTTP request */
	void SendHttpRequest();

	/** Unified response callback for all HTTP requests */
	void OnHttpResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bWasSuccessful);
};
