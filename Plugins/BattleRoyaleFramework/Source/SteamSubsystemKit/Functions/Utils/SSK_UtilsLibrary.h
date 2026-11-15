// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SSK_SharedFile.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "SSK_UtilsLibrary.generated.h"

/**
 * 
 */
UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_UtilsLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintCallable, DisplayName = "Is Controller Connected", meta = (Keywords = "IsControllerConnected"), Category = "Steam Subsystem Kit || SDK Functions || Inputs")
	static bool IsControllerConnected();

	UFUNCTION(BlueprintCallable, DisplayName = "Open Steam Keyboard", meta = (Keywords = "OpenSteamKeyboard"), Category = "Steam Subsystem Kit || SDK Functions || Utils")
	static bool OpenSteamKeyboard(int32 KeyboardMode, int32 TextFieldXPosition, int32 TextFieldYPosition, int32 TextFieldWidth, int32 TextFieldHeight);
	
	UFUNCTION(BlueprintCallable, DisplayName = "Overlay Needs Present", meta=(Keywords="BOverlayNeedsPresent"), Category="Steam Subsystem Kit || SDK Functions || Utils")
	static bool OverlayNeedsPresent();
	
	UFUNCTION(BlueprintCallable, DisplayName = "Get App ID", meta=(Keywords="GetAppID"), Category="Steam Subsystem Kit || SDK Functions || Utils")
	static FSSK_AppId GetAppID();

	UFUNCTION(BlueprintCallable, DisplayName = "Get Current Battery Power", meta=(Keywords="GetCurrentBatteryPower"), Category="Steam Subsystem Kit || SDK Functions || Utils")
	static int32 GetCurrentBatteryPower();

	UFUNCTION(BlueprintCallable, DisplayName = "Get Entered Gamepad Text Input", meta=(Keywords="GetEnteredGamepadTextInput"), Category="Steam Subsystem Kit || SDK Functions || Utils")
	static FString GetEnteredGamepadTextInput();

	UFUNCTION(BlueprintCallable, DisplayName = "Get Entered Gamepad Text Length", meta=(Keywords="GetEnteredGamepadTextLength"), Category="Steam Subsystem Kit || SDK Functions || Utils")
	static int32 GetEnteredGamepadTextLength();

	//Thanks to @marown for fixing this function
	UFUNCTION(BlueprintCallable, DisplayName = "Get Image RGBA", meta=(Keywords="GetImageRGBA"), Category="Steam Subsystem Kit || SDK Functions || Utils")
	static bool GetImageRGBA(int32 Image, TArray<FColor>& OutData, int32& OutWidth, int32& OutHeight);

	UFUNCTION(BlueprintCallable, DisplayName = "Get IP Country", meta=(Keywords="GetIPCountry"), Category="Steam Subsystem Kit || SDK Functions || Utils")
	static FString GetIPCountry();

	UFUNCTION(BlueprintCallable, DisplayName = "Get Seconds Since App Active", meta=(Keywords="GetSecondsSinceAppActive"), Category="Steam Subsystem Kit || SDK Functions || Utils")
	static int32 GetSecondsSinceAppActive();

	UFUNCTION(BlueprintCallable, DisplayName = "Get Seconds Since Computer Active", meta=(Keywords="GetSecondsSinceComputerActive"), Category="Steam Subsystem Kit || SDK Functions || Utils")
	static int32 GetSecondsSinceComputerActive();

	UFUNCTION(BlueprintCallable, DisplayName = "Get Server Real Time", meta=(Keywords="GetServerRealTime"), Category="Steam Subsystem Kit || SDK Functions || Utils")
	static int32 GetServerRealTime();

	UFUNCTION(BlueprintCallable, DisplayName = "Get Steam UI Language", meta=(Keywords="GetSteamUILanguage"), Category="Steam Subsystem Kit || SDK Functions || Utils")
	static FString GetSteamUILanguage();

	UFUNCTION(BlueprintCallable, DisplayName = "Is Overlay Enabled", meta=(Keywords="IsOverlayEnabled"), Category="Steam Subsystem Kit || SDK Functions || Utils")
	static bool IsOverlayEnabled();

	UFUNCTION(BlueprintCallable, DisplayName = "Is Steam China Launcher", meta=(Keywords="IsSteamChinaLauncher"), Category="Steam Subsystem Kit || SDK Functions || Utils")
	static bool IsSteamChinaLauncher();

	UFUNCTION(BlueprintCallable, DisplayName = "Init Filter Text", meta=(Keywords="InitFilterText"), Category="Steam Subsystem Kit || SDK Functions || Utils")
	static bool InitFilterText();

	UFUNCTION(BlueprintCallable, DisplayName = "Filter Text", meta=(Keywords="FilterText", ToolTip="Filters text using Steam's content filtering system for Workshop content, chat, and names"), Category="Steam Subsystem Kit || SDK Functions || Utils")
	static int32 FilterText(TEnumAsByte<ESSK_TextFilteringContext> Context, FSSK_SteamId SourceSteamId, const FString& InputMessage, FString& OutFilteredText);

	UFUNCTION(BlueprintCallable, DisplayName = "Save Game Object to Byte Array", meta=(Keywords="SaveGameToByteArray", ToolTip="Converts a Save Game Object to Byte Array for Steam Cloud storage"), Category="Steam Subsystem Kit || Helper Functions || Utils")
	static TArray<uint8> SaveGameObjectToByteArray(USaveGame* SaveGameObject);

	UFUNCTION(BlueprintCallable, DisplayName = "Byte Array to Save Game Object", meta=(Keywords="ByteArrayToSaveGame", ToolTip="Converts Byte Array back to Save Game Object from Steam Cloud data"), Category="Steam Subsystem Kit || Helper Functions || Utils")
	static USaveGame* ByteArrayToSaveGameObject(const TArray<uint8>& Data, TSubclassOf<USaveGame> SaveGameClass);

	// UGC Validation Utilities
	UFUNCTION(BlueprintCallable, DisplayName = "Is Valid UGC Tag", meta=(Keywords="IsValidUGCTag", ToolTip="Checks if a UGC tag meets Steam's requirements: =255 chars, no commas, printable characters only"), Category="Steam Subsystem Kit || Helper Functions || UGC")
	static bool IsValidUGCTag(const FString& TagName);

	UFUNCTION(BlueprintCallable, DisplayName = "Sanitize UGC Tag", meta=(Keywords="SanitizeUGCTag", ToolTip="Cleans a UGC tag by removing commas, non-printable chars, and truncating to 255 chars"), Category="Steam Subsystem Kit || Helper Functions || UGC")
	static FString SanitizeUGCTag(const FString& TagName);

	UFUNCTION(BlueprintCallable, DisplayName = "Validate UGC Tags Array", meta=(Keywords="ValidateUGCTagsArray", ToolTip="Validates an array of UGC tags and returns invalid ones for debugging"), Category="Steam Subsystem Kit || Helper Functions || UGC")
	static bool ValidateUGCTagsArray(const TArray<FString>& Tags, TArray<FString>& InvalidTags);

	UFUNCTION(BlueprintCallable, DisplayName = "Sanitize UGC Tags Array", meta=(Keywords="SanitizeUGCTagsArray", ToolTip="Sanitizes an array of UGC tags, removing invalid ones and cleaning valid ones"), Category="Steam Subsystem Kit || Helper Functions || UGC")
	static TArray<FString> SanitizeUGCTagsArray(const TArray<FString>& Tags);

	UFUNCTION(BlueprintCallable, DisplayName = "Is Steam In Big Picture Mode", meta=(Keywords="IsSteamInBigPictureMode"), Category="Steam Subsystem Kit || SDK Functions || Utils")
	static bool IsSteamInBigPictureMode();

	UFUNCTION(BlueprintCallable, DisplayName = "Is Steam Running In VR", meta=(Keywords="IsSteamRunningInVR"), Category="Steam Subsystem Kit || SDK Functions || Utils")
	static bool IsSteamRunningInVR();

	UFUNCTION(BlueprintCallable, DisplayName = "Is VR Headset Streaming Enabled", meta=(Keywords="IsVRHeadsetStreamingEnabled"), Category="Steam Subsystem Kit || SDK Functions || Utils")
	static bool IsVRHeadsetStreamingEnabled();

	UFUNCTION(BlueprintCallable, DisplayName = "Is Steam Running On Steam Deck", meta=(Keywords="IsSteamRunningOnSteamDeck"), Category="Steam Subsystem Kit || SDK Functions || Utils")
	static bool IsSteamRunningOnSteamDeck();

	UFUNCTION(BlueprintCallable, DisplayName = "Set Overlay Notification Inset", meta=(Keywords="SetOverlayNotificationInset"), Category="Steam Subsystem Kit || SDK Functions || Utils")
	static void SetOverlayNotificationInset(int32 HorizontalInset, int32 VerticalInset);

	UFUNCTION(BlueprintCallable, DisplayName = "Set Overlay Notification Position", meta=(Keywords="SetOverlayNotificationPosition"), Category="Steam Subsystem Kit || SDK Functions || Utils")
	static void SetOverlayNotificationPosition(TEnumAsByte<ESSK_NotificationPosition> NotificationPosition);

	UFUNCTION(BlueprintCallable, DisplayName = "Set VR Headset Streaming Enabled", meta=(Keywords="SetVRHeadsetStreamingEnabled"), Category="Steam Subsystem Kit || SDK Functions || Utils")
	static void SetVRHeadsetStreamingEnabled(bool bEnabled);

	UFUNCTION(BlueprintCallable, DisplayName = "Show Gamepad Text Input", meta=(Keywords="ShowGamepadTextInput"), Category="Steam Subsystem Kit || SDK Functions || Utils")
	static bool ShowGamepadTextInput(TEnumAsByte<ESSK_EGamepadTextInputMode> InputMode, TEnumAsByte<ESSK_EGamepadTextInputLineMode> LineInputMode, const FString& Description, int32 CharMax, const FString& ExistingText);

	UFUNCTION(BlueprintCallable, DisplayName = "Show Floating Gamepad Text Input", meta=(Keywords="ShowFloatingGamepadTextInput"), Category="Steam Subsystem Kit || SDK Functions || Utils")
	static bool ShowFloatingGamepadTextInput(TEnumAsByte<ESSK_EFloatingGamepadTextInputMode> KeyboardMode, int32 TextFieldXPosition, int32 TextFieldYPosition, int32 TextFieldWidth, int32 TextFieldHeight);


	UFUNCTION(BlueprintCallable, DisplayName = "Start Vr Dashboard", meta=(Keywords="StartVrDashboard"), Category="Steam Subsystem Kit || SDK Functions || Utils")
	static void StartVrDashboard();

	UFUNCTION(BlueprintCallable, DisplayName = "Set Game Launcher Mode", meta=(Keywords="SetGameLauncherMode"), Category="Steam Subsystem Kit || SDK Functions || Utils")
	static void SetGameLauncherMode(bool bLauncherMode);

	// Steam Lobby Auto-Join Functions
	UFUNCTION(BlueprintCallable, DisplayName = "Check For Steam Lobby Invite", meta=(Keywords="CheckSteamLobbyInvite", ToolTip="Parses +connect_lobby argument from command line and returns Steam ID"), Category="Steam Subsystem Kit || Helper Functions || Steam Lobby")
	static bool CheckForSteamLobbyInvite(FSSK_SteamId& OutSteamLobbyId);

	// EasySaveStruct Integration - JSON Serialization Functions
	UFUNCTION(BlueprintCallable, CustomThunk, DisplayName = "Serialize Struct To JSON", meta=(CustomStructureParam = "InStruct", Keywords="SerializeStructToJSON", ToolTip="Converts any struct to JSON string for saving or networking"), Category="Steam Subsystem Kit || Helper Functions || JSON Serialization")
	static bool SerializeStructToJSON(const int32& InStruct, FString& OutJsonString);

	UFUNCTION(BlueprintCallable, CustomThunk, DisplayName = "Deserialize JSON To Struct", meta=(CustomStructureParam = "OutStruct", Keywords="DeserializeJSONToStruct", ToolTip="Converts JSON string back to any struct"), Category="Steam Subsystem Kit || Helper Functions || JSON Serialization")
	static bool DeserializeJSONToStruct(const FString& InJsonString, int32& OutStruct);

	UFUNCTION(BlueprintCallable, CustomThunk, DisplayName = "Serialize Struct Array To JSON", meta=(SetParam = "InStructArray", Keywords="SerializeStructArrayToJSON", ToolTip="Converts array of structs to JSON string"), Category="Steam Subsystem Kit || Helper Functions || JSON Serialization")
	static bool SerializeStructArrayToJSON(const TArray<int32>& InStructArray, FString& OutJsonString);

	UFUNCTION(BlueprintCallable, CustomThunk, DisplayName = "Deserialize JSON To Struct Array", meta=(SetParam = "OutStructArray", Keywords="DeserializeJSONToStructArray", ToolTip="Converts JSON string back to array of structs"), Category="Steam Subsystem Kit || Helper Functions || JSON Serialization")
	static bool DeserializeJSONToStructArray(const FString& InJsonString, TArray<int32>& OutStructArray);

	// EasySaveStruct Integration - File I/O Functions
	UFUNCTION(BlueprintCallable, DisplayName = "Read Text File", meta=(Keywords="ReadTextFile", ToolTip="Reads entire text file content as string"), Category="Steam Subsystem Kit || Helper Functions || File I/O")
	static FString ReadTextFile(const FString& FilePath);

	UFUNCTION(BlueprintCallable, DisplayName = "Write Text File", meta=(Keywords="WriteTextFile", ToolTip="Writes string content to text file"), Category="Steam Subsystem Kit || Helper Functions || File I/O")
	static bool WriteTextFile(const FString& Content, const FString& FilePath);

	UFUNCTION(BlueprintCallable, DisplayName = "Does File Exist", meta=(Keywords="DoesFileExist", ToolTip="Checks if file exists on disk"), Category="Steam Subsystem Kit || Helper Functions || File I/O")
	static bool DoesFileExist(const FString& FilePath);

	// JSON API Helper Functions
	UFUNCTION(BlueprintCallable, DisplayName = "String Array To JSON", meta=(Keywords="StringArrayToJSON", ToolTip="Converts array of strings to JSON array format"), Category="Steam Subsystem Kit || Helper Functions || JSON Serialization")
	static FString StringArrayToJSON(const TArray<FString>& StringArray);

	UFUNCTION(BlueprintCallable, DisplayName = "JSON To String Array", meta=(Keywords="JSONToStringArray", ToolTip="Converts JSON array back to array of strings"), Category="Steam Subsystem Kit || Helper Functions || JSON Serialization")
	static TArray<FString> JSONToStringArray(const FString& JsonString);

	UFUNCTION(BlueprintCallable, DisplayName = "Build JSON Object", meta=(Keywords="BuildJSONObject", ToolTip="Builds a simple JSON object from key-value pairs"), Category="Steam Subsystem Kit || Helper Functions || JSON Serialization")
	static FString BuildJSONObject(const TMap<FString, FString>& KeyValuePairs);

	UFUNCTION(BlueprintCallable, DisplayName = "Parse JSON Value", meta=(Keywords="ParseJSONValue", ToolTip="Extracts a string value from a JSON object by key"), Category="Steam Subsystem Kit || Helper Functions || JSON Serialization")
	static FString ParseJSONValue(const FString& JsonString, const FString& Key);

	UFUNCTION(BlueprintCallable, DisplayName = "Escape JSON String", meta=(Keywords="EscapeJSONString", ToolTip="Properly escapes special characters for JSON"), Category="Steam Subsystem Kit || Helper Functions || JSON Serialization")
	static FString EscapeJSONString(const FString& InputString);

	UFUNCTION(BlueprintCallable, DisplayName = "Is Valid JSON", meta=(Keywords="IsValidJSON", ToolTip="Checks if a string is valid JSON format"), Category="Steam Subsystem Kit || Helper Functions || JSON Serialization")
	static bool IsValidJSON(const FString& JsonString);

	// EasySaveStruct Integration - Generic Helper Functions (Internal)
	static bool ConvertStructToJSONString(const FStructProperty* InStruct, FString& OutJsonString, void* StructPtr);
	static bool ConvertJSONStringToStruct(const FString& InJsonString, FStructProperty* OutStruct, void* StructPtr);
	static bool ConvertStructArrayToJSONString(const FArrayProperty* InArrayProperty, bool ShowLog, FString& OutJsonString, void* StructArrayPtr);
	static bool ConvertJSONStringToStructArray(const FString& InJsonString, bool ShowLog, FArrayProperty* OutStructArray, void* StructArrayPtr);

private:
	// Custom thunk function declarations for Blueprint integration
	DECLARE_FUNCTION(execSerializeStructToJSON);
	DECLARE_FUNCTION(execDeserializeJSONToStruct);
	DECLARE_FUNCTION(execSerializeStructArrayToJSON);
	DECLARE_FUNCTION(execDeserializeJSONToStructArray);
	
};
