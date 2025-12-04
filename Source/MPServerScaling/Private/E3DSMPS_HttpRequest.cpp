// Copyright Eagle 3D Streaming All Rights Reserved.

#include "E3DSMPS_HttpRequest.h"
#include "MPServerScaling.h"
#include "HttpModule.h"
#include "Interfaces/IHttpResponse.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

// ========== Blueprint Async Node Factory Methods ==========

UE3DSMPS_HttpRequest* UE3DSMPS_HttpRequest::E3DSMPS_Request_CreateNewServer(
	const FString& ApiKey, const FString& AppName, const FString& Version, const FString& CmdLineParameters)
{
	UE3DSMPS_HttpRequest* Node = NewObject<UE3DSMPS_HttpRequest>();
	Node->RequestType = EMPSRequestType::CreateServer;
	Node->ApiKey = ApiKey;
	Node->AppName = AppName;
	Node->Version = Version;
	Node->CmdLineParameters = CmdLineParameters;
	Node->bLatestVersionOnly = false;

	return Node;
}

UE3DSMPS_HttpRequest* UE3DSMPS_HttpRequest::E3DSMPS_Request_GetServerList(
	const FString& ApiKey, const FString& AppName, bool bLatestVersionOnly)
{
	UE3DSMPS_HttpRequest* Node = NewObject<UE3DSMPS_HttpRequest>();
	Node->RequestType = bLatestVersionOnly ? EMPSRequestType::GetServerListLatestVersion : EMPSRequestType::GetServerList;
	Node->ApiKey = ApiKey;
	Node->AppName = AppName;
	Node->Version = TEXT("");
	Node->CmdLineParameters = TEXT("");
	Node->bLatestVersionOnly = bLatestVersionOnly;

	return Node;
}



// ========== Activation ==========

void UE3DSMPS_HttpRequest::Activate()
{
	// Validate required parameters
	if (ApiKey.IsEmpty())
	{
		const FString ErrorMsg = TEXT("{\"error\":\"ApiKey cannot be empty\"}");
		UE_LOG(LogE3DSMPS, Error, TEXT("ApiKey is empty"));
		OnFailed.Broadcast(ErrorMsg);
		SetReadyToDestroy();
		return;
	}

	if (AppName.IsEmpty())
	{
		const FString ErrorMsg = TEXT("{\"error\":\"AppName cannot be empty\"}");
		UE_LOG(LogE3DSMPS, Error, TEXT("AppName is empty"));
		OnFailed.Broadcast(ErrorMsg);
		SetReadyToDestroy();
		return;
	}

	SendHttpRequest();
}

// ========== API Constants ==========

const FString API_BaseURL = TEXT("https://agw.eaglepixelstreaming.com/api/v3/ss");
const FString API_Domain = TEXT("prod3.eagle3dstreaming.com");
const FString Endpoint_CreateServer = TEXT("/startServerApp");
const FString Endpoint_ListServers = TEXT("/dslist/");
const FString Endpoint_ListLatestVersion = TEXT("/dslistOflatestverison/");

// ========== HTTP Request Sender ==========

void UE3DSMPS_HttpRequest::SendHttpRequest()
{
	// Determine endpoint and timeout based on request type
	FString Endpoint;
	float Timeout=5.0f;
	switch (RequestType)
	{
	case EMPSRequestType::CreateServer:
		Endpoint = Endpoint_CreateServer;
		Timeout = 30.0f; // 30 seconds for server creation
		break;
	case EMPSRequestType::GetServerList:
		Endpoint = Endpoint_ListServers;
		Timeout = 5.0f; // 5 seconds for list queries
		break;
	case EMPSRequestType::GetServerListLatestVersion:
		Endpoint = Endpoint_ListLatestVersion;
		Timeout = 5.0f; // 5 seconds for list queries
		break;
	}

	// Create HTTP request
	HttpRequest = FHttpModule::Get().CreateRequest();
	HttpRequest->SetURL(API_BaseURL + Endpoint);
	HttpRequest->SetVerb(TEXT("POST"));
	HttpRequest->SetHeader(TEXT("Content-Type"), TEXT("application/json"));
	HttpRequest->SetTimeout(Timeout);

	// Set E3DS API parameters as HTTP headers
	HttpRequest->SetHeader(TEXT("apiKey"), ApiKey);
	HttpRequest->SetHeader(TEXT("domain"), API_Domain);
	HttpRequest->SetHeader(TEXT("appName"), AppName);

	// Add request-specific headers
	if (RequestType == EMPSRequestType::CreateServer)
	{
		if (!Version.IsEmpty())
		{
			HttpRequest->SetHeader(TEXT("version"), Version);
		}
		else {
			HttpRequest->SetHeader(TEXT("version"), TEXT("latest"));
		}
		if (!CmdLineParameters.IsEmpty())
		{
			HttpRequest->SetHeader(TEXT("cmdLineParameters"), CmdLineParameters);
		}
	}

	// E3DS API requires empty JSON body
	HttpRequest->SetContentAsString(TEXT("{}"));

	// Bind unified callback
	HttpRequest->OnProcessRequestComplete().BindUObject(this, &UE3DSMPS_HttpRequest::OnHttpResponse);

	// Send request
	UE_LOG(LogE3DSMPS, Log, TEXT("Sending POST request to: %s"), *(API_BaseURL + Endpoint));
	HttpRequest->ProcessRequest();
}
// ========== Response Callback ==========

void UE3DSMPS_HttpRequest::OnHttpResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bWasSuccessful)
{
	FString JsonResponse;

	// Check if HTTP request completed successfully (network/connectivity level)
	if (!bWasSuccessful || !Response.IsValid())
	{
		// Complete failure - timeout, DNS error, network error, etc.
		JsonResponse = TEXT("{\"error\":\"Unable to contact E3DS server\"}");
		UE_LOG(LogE3DSMPS, Error, TEXT("HTTP request failed - network error"));
		OnFailed.Broadcast(JsonResponse);
	}
	else
	{
		// HTTP request succeeded - API sent a response (even if it contains an error)
		JsonResponse = Response->GetContentAsString();
		const int32 ResponseCode = Response->GetResponseCode();
		UE_LOG(LogE3DSMPS, Log, TEXT("HTTP Response [%d]: %s"), ResponseCode, *JsonResponse);

		// Check if the API response contains an "error" field (either at root or in "data.error")
		FString ErrorMessage;
		bool bHasError = false;

		// Try root level "error" first
		ExtractJsonStringField(JsonResponse, TEXT("error"), ErrorMessage, bHasError);

		// If not found at root, try "data.error"
		if (!bHasError)
		{
			ExtractJsonStringField(JsonResponse, TEXT("data.error"), ErrorMessage, bHasError);
		}

		if (bHasError)
		{
			// API returned an error - fire OnFailed with the error message
			UE_LOG(LogE3DSMPS, Warning, TEXT("API returned error: %s"), *ErrorMessage);
			OnFailed.Broadcast(ErrorMessage);
		}
		else
		{
			// Success - no error field found
			OnSuccess.Broadcast(JsonResponse);
		}
	}

	SetReadyToDestroy();
}

// ========== JSON Utility Functions ==========

void UE3DSMPS_HttpRequest::ExtractJsonStringField(const FString& JsonString, const FString& FieldPath, FString& OutStringValue, bool& OutSuccess)
{
	OutSuccess = false;
	OutStringValue.Empty();

	// Parse JSON string
	TSharedPtr<FJsonObject> JsonObject;
	TSharedRef<TJsonReader<>> JsonReader = TJsonReaderFactory<>::Create(JsonString);

	if (!FJsonSerializer::Deserialize(JsonReader, JsonObject) || !JsonObject.IsValid())
	{
		UE_LOG(LogE3DSMPS, Warning, TEXT("ExtractJsonStringField: Failed to parse JSON"));
		return;
	}

	// ========== BLOCK 1: Navigate to parent object/array ==========
	TSharedPtr<const FJsonValue> CurrentValue = MakeShared<FJsonValueObject>(JsonObject);
	FString FinalFieldName = FieldPath;

	// Check if field path contains dots (nested fields)
	if (FieldPath.Contains(TEXT(".")))
	{
		// Split the path into components
		TArray<FString> PathComponents;
		FieldPath.ParseIntoArray(PathComponents, TEXT("."));

		// Keep the last component as the field name
		FinalFieldName = PathComponents.Last();

		// Navigate through nested objects/arrays (all but the last component)
		for (int32 i = 0; i < PathComponents.Num() - 1; i++)
		{
			const FString& Component = PathComponents[i];
			bool bNavigated = false;

			// Try as object field first
			if (CurrentValue->Type == EJson::Object)
			{
				const TSharedPtr<FJsonObject> CurrentObject = CurrentValue->AsObject();
				TSharedPtr<const FJsonValue> FieldValue = CurrentObject->TryGetField(Component);

				if (FieldValue.IsValid())
				{
					CurrentValue = FieldValue;
					bNavigated = true;
				}
			}

			// If not navigated and component is numeric, try as array index
			if (!bNavigated && Component.IsNumeric())
			{
				if (CurrentValue->Type == EJson::Array)
				{
					const TArray<TSharedPtr<FJsonValue>> ArrayValues = CurrentValue->AsArray();
					int32 Index = FCString::Atoi(*Component);

					if (Index >= 0 && Index < ArrayValues.Num())
					{
						CurrentValue = ArrayValues[Index];
						bNavigated = true;
					}
					else
					{
						UE_LOG(LogE3DSMPS, Warning, TEXT("ExtractJsonStringField: Array index %d out of bounds (size: %d)"), Index, ArrayValues.Num());
						return;
					}
				}
			}

			if (!bNavigated)
			{
				UE_LOG(LogE3DSMPS, Warning, TEXT("ExtractJsonStringField: Could not navigate to component '%s'"), *Component);
				return;
			}
		}
	}

	// ========== BLOCK 2: Extract final field as string/array/object ==========
	TSharedPtr<const FJsonValue> FinalValue;
	bool bFoundFinalValue = false;

	// Try to get final field from current value
	if (CurrentValue->Type == EJson::Object)
	{
		const TSharedPtr<FJsonObject> CurrentObject = CurrentValue->AsObject();
		FinalValue = CurrentObject->TryGetField(FinalFieldName);

		if (FinalValue.IsValid())
		{
			bFoundFinalValue = true;
		}
		// If not found and FinalFieldName is numeric, try as array (shouldn't happen but handle edge case)
		else if (FinalFieldName.IsNumeric() && CurrentValue->Type == EJson::Array)
		{
			const TArray<TSharedPtr<FJsonValue>> ArrayValues = CurrentValue->AsArray();
			int32 Index = FCString::Atoi(*FinalFieldName);

			if (Index >= 0 && Index < ArrayValues.Num())
			{
				FinalValue = ArrayValues[Index];
				bFoundFinalValue = true;
			}
		}
	}
	// If we're at an array, try numeric index
	else if (CurrentValue->Type == EJson::Array && FinalFieldName.IsNumeric())
	{
		const TArray<TSharedPtr<FJsonValue>> ArrayValues = CurrentValue->AsArray();
		int32 Index = FCString::Atoi(*FinalFieldName);

		if (Index >= 0 && Index < ArrayValues.Num())
		{
			FinalValue = ArrayValues[Index];
			bFoundFinalValue = true;
		}
		else
		{
			UE_LOG(LogE3DSMPS, Warning, TEXT("ExtractJsonStringField: Array index %d out of bounds (size: %d)"), Index, ArrayValues.Num());
			return;
		}
	}

	if (!bFoundFinalValue)
	{
		UE_LOG(LogE3DSMPS, Warning, TEXT("ExtractJsonStringField: Field '%s' not found"), *FinalFieldName);
		return;
	}

	// Serialize the final value to string based on its type
	switch (FinalValue->Type)
	{
	case EJson::String:
		OutStringValue = FinalValue->AsString();
		OutSuccess = true;
		break;

	case EJson::Array:
		{
			TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&OutStringValue);
			if (FJsonSerializer::Serialize(FinalValue->AsArray(), Writer))
			{
				OutSuccess = true;
			}
			else
			{
				UE_LOG(LogE3DSMPS, Warning, TEXT("ExtractJsonStringField: Failed to serialize array"));
			}
		}
		break;

	case EJson::Object:
		{
			TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&OutStringValue);
			if (FJsonSerializer::Serialize(FinalValue->AsObject().ToSharedRef(), Writer))
			{
				OutSuccess = true;
			}
			else
			{
				UE_LOG(LogE3DSMPS, Warning, TEXT("ExtractJsonStringField: Failed to serialize object"));
			}
		}
		break;

	case EJson::Number:
		OutStringValue = FString::SanitizeFloat(FinalValue->AsNumber());
		OutSuccess = true;
		break;

	case EJson::Boolean:
		OutStringValue = FinalValue->AsBool() ? TEXT("true") : TEXT("false");
		OutSuccess = true;
		break;

	case EJson::Null:
		OutStringValue = TEXT("null");
		OutSuccess = true;
		break;

	default:
		UE_LOG(LogE3DSMPS, Warning, TEXT("ExtractJsonStringField: Unknown JSON value type"));
		break;
	}
}

void UE3DSMPS_HttpRequest::GetJsonArrayLength(const FString& JsonArrayString, int32& OutArrayLength, bool& OutSuccess)
{
	OutSuccess = false;
	OutArrayLength = 0;

	// Parse JSON array string
	TArray<TSharedPtr<FJsonValue>> JsonArray;
	TSharedRef<TJsonReader<>> JsonReader = TJsonReaderFactory<>::Create(JsonArrayString);

	if (!FJsonSerializer::Deserialize(JsonReader, JsonArray))
	{
		UE_LOG(LogE3DSMPS, Warning, TEXT("GetJsonArrayLength: Failed to parse JSON array"));
		return;
	}

	OutArrayLength = JsonArray.Num();
	OutSuccess = true;
}
