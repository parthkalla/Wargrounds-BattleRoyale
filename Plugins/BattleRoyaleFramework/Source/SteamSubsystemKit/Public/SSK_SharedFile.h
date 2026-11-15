// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Runtime/Launch/Resources/Version.h"
#include "FindSessionsCallbackProxy.h"
#include "OnlineKeyValuePair.h"
THIRD_PARTY_INCLUDES_START
#if WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE
#include "steam/steamclientpublic.h"
#include "steam/isteamuserstats.h"
#include "steam/isteaminventory.h"
#include "steam/isteammatchmaking.h"
#include "steam/isteamnetworking.h"
#include "steam/isteamremotestorage.h"
#include "steam/isteamscreenshots.h"
#include "steam/isteamugc.h"
#include "steam/steamnetworkingtypes.h"
#include "steam/isteamapps.h"
#include "steam/steamclientpublic.h"
#include "steam/isteaminput.h"
#include "steam/isteamdualsense.h"
#include "steam/isteamuser.h"
#include "steam/isteamutils.h"
#include "steam/isteamgameserver.h"
#include "steam/isteamvideo.h"
#include "steam/isteamgameserverstats.h"
#include "steam/isteammusic.h"
#include "steam/isteamcontroller.h"
#include "steam/isteamnetworkingutils.h"
#else
#if WITH_STEAMKIT && !WITH_ENGINE_STEAM
#include "steamclientpublic.h"
#include "isteamuserstats.h"
#include "isteaminventory.h"
#include "isteammatchmaking.h"
#include "isteamnetworking.h"
#include "isteamremotestorage.h"
#include "isteamscreenshots.h"
#include "isteamdualsense.h"
#include "isteamugc.h"
#include "steamnetworkingtypes.h"
#include "isteamapps.h"
#include "steamclientpublic.h"
#include "isteaminput.h"
#include "isteamuser.h"
#include "isteamutils.h"
#include "isteamgameserver.h"
#include "isteamvideo.h"
#include "isteamgameserverstats.h"
#include "isteammusic.h"
#include "isteamcontroller.h"
#include "isteamnetworkingutils.h"
#endif
#endif
THIRD_PARTY_INCLUDES_END
#include "OnlineSessionSettings.h"
#include "GameFramework/SaveGame.h"
#if ENGINE_MAJOR_VERSION >= 5
#include "GameFramework/OnlineReplStructs.h"
#else
// Forward declaration for UE4
class FUniqueNetId;
struct FUniqueNetIdRepl; // Forward declaration to allow function declaration
#endif
#include "Interfaces/IPv4/IPv4Address.h"
#include "UObject/Object.h"
#include "SSK_SharedFile.generated.h"


UENUM(BlueprintType)
enum ESSK_BeginAuthSessionResult
{
	BeginAuthSessionResultOK = 0 UMETA(DisplayName = "OK"),
	BeginAuthSessionResultInvalidTicket = 1 UMETA(DisplayName = "Invalid Ticket"),
	BeginAuthSessionResultDuplicateRequest = 2 UMETA(DisplayName = "Duplicate Request"),
	BeginAuthSessionResultInvalidVersion = 3 UMETA(DisplayName = "Invalid Version"),
	BeginAuthSessionResultGameMismatch = 4 UMETA(DisplayName = "Game Mismatch"),
	BeginAuthSessionResultExpiredTicket = 5 UMETA(DisplayName = "Expired Ticket"),
	BeginAuthSessionResultFailure = 6 UMETA(DisplayName = "Failure")
};

UENUM(BlueprintType)
enum ESSK_VoiceResult
{
	VoiceResultOK = 0 UMETA(DisplayName = "OK"),
	VoiceResultNotInitialized = 1 UMETA(DisplayName = "Not Initialized"),
	VoiceResultNotRecording = 2 UMETA(DisplayName = "Not Recording"),
	VoiceResultNoData = 3 UMETA(DisplayName = "No Data"),
	VoiceResultBufferTooSmall = 4 UMETA(DisplayName = "Buffer Too Small"),
	VoiceResultDataCorrupted = 5 UMETA(DisplayName = "Data Corrupted"),
	VoiceResultRestricted = 6 UMETA(DisplayName = "Restricted"),
	VoiceResultUnsupportedCodec = 7 UMETA(DisplayName = "Unsupported Codec"),
	VoiceResultReceiverOutOfDate = 8 UMETA(DisplayName = "Receiver Out Of Date"),
	VoiceResultReceiverDidNotAnswer = 9 UMETA(DisplayName = "Receiver Did Not Answer"),
};

USTRUCT(BlueprintType)
struct FSSK_AppId
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	int32 AppID = 0;

	FSSK_AppId()
	{
		AppID = 0;
	}
	FSSK_AppId(int32 AppID)
	{
		this->AppID = AppID;
	}
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	AppId_t GetAppID() const
	{
		return AppID;
	}
#endif
};

USTRUCT(BlueprintType)
struct FSSK_DepotId
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	int32 DepotID = 0;

	FSSK_DepotId()
	{
		DepotID = 0;
	}
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	FSSK_DepotId(DepotId_t DepotID)
	{
		this->DepotID = DepotID;
	}
	DepotId_t GetDepotID() const
	{
		return DepotID;
	}
#endif
};

USTRUCT(BlueprintType)
struct FSSK_AccountID
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	int32 AccountID = 0;

	FSSK_AccountID()
	{
		AccountID = 0;
	}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	FSSK_AccountID(AccountID_t AccountID)
	{
		this->AccountID = AccountID;
	}
	AccountID_t GetAccountID() const
	{
		return AccountID;
	}
#endif
};

UENUM(BlueprintType)
enum ESSK_Result
{
	ResultNone = 0,							// no result
	ResultOK	= 1,							// success
	ResultFail = 2,							// generic failure 
	ResultNoConnection = 3,					// no/failed network connection
//	ResultNoConnectionRetry = 4,				// OBSOLETE - removed
	ResultInvalidPassword = 5,				// password/ticket is invalid
	ResultLoggedInElsewhere = 6,				// same user logged in elsewhere
	ResultInvalidProtocolVer = 7,			// protocol version is incorrect
	ResultInvalidParam = 8,					// a parameter is incorrect
	ResultFileNotFound = 9,					// file was not found
	ResultBusy = 10,							// called method busy - action not taken
	ResultInvalidState = 11,					// called object was in an invalid state
	ResultInvalidName = 12,					// name is invalid
	ResultInvalidEmail = 13,					// email is invalid
	ResultDuplicateName = 14,				// name is not unique
	ResultAccessDenied = 15,					// access is denied
	ResultTimeout = 16,						// operation timed out
	ResultBanned = 17,						// VAC2 banned
	ResultAccountNotFound = 18,				// account not found
	ResultInvalidSteamID = 19,				// steamID is invalid
	ResultServiceUnavailable = 20,			// The requested service is currently unavailable
	ResultNotLoggedOn = 21,					// The user is not logged on
	ResultPending = 22,						// Request is pending (may be in process, or waiting on third party)
	ResultEncryptionFailure = 23,			// Encryption or Decryption failed
	ResultInsufficientPrivilege = 24,		// Insufficient privilege
	ResultLimitExceeded = 25,				// Too much of a good thing
	ResultRevoked = 26,						// Access has been revoked (used for revoked guest passes)
	ResultExpired = 27,						// License/Guest pass the user is trying to access is expired
	ResultAlreadyRedeemed = 28,				// Guest pass has already been redeemed by account, cannot be acked again
	ResultDuplicateRequest = 29,				// The request is a duplicate and the action has already occurred in the past, ignored this time
	ResultAlreadyOwned = 30,					// All the games in this guest pass redemption request are already owned by the user
	ResultIPNotFound = 31,					// IP address not found
	ResultPersistFailed = 32,				// failed to write change to the data store
	ResultLockingFailed = 33,				// failed to acquire access lock for this operation
	ResultLogonSessionReplaced = 34,
	ResultConnectFailed = 35,
	ResultHandshakeFailed = 36,
	ResultIOFailure = 37,
	ResultRemoteDisconnect = 38,
	ResultShoppingCartNotFound = 39,			// failed to find the shopping cart requested
	ResultBlocked = 40,						// a user didn't allow it
	ResultIgnored = 41,						// target is ignoring sender
	ResultNoMatch = 42,						// nothing matching the request found
	ResultAccountDisabled = 43,
	ResultServiceReadOnly = 44,				// this service is not accepting content changes right now
	ResultAccountNotFeatured = 45,			// account doesn't have value, so this feature isn't available
	ResultAdministratorOK = 46,				// allowed to take this action, but only because requester is admin
	ResultContentVersion = 47,				// A Version mismatch in content transmitted within the Steam protocol.
	ResultTryAnotherCM = 48,					// The current CM can't service the user making a request, user should try another.
	ResultPasswordRequiredToKickSession = 49,// You are already logged in elsewhere, this cached credential login has failed.
	ResultAlreadyLoggedInElsewhere = 50,		// You are already logged in elsewhere, you must wait
	ResultSuspended = 51,					// Long running operation (content download) suspended/paused
	ResultCancelled = 52,					// Operation canceled (typically by user: content download)
	ResultDataCorruption = 53,				// Operation canceled because data is ill formed or unrecoverable
	ResultDiskFull = 54,						// Operation canceled - not enough disk space.
	ResultRemoteCallFailed = 55,				// an remote call or IPC call failed
	ResultPasswordUnset = 56,				// Password could not be verified as it's unset server side
	ResultExternalAccountUnlinked = 57,		// External account (PSN, Facebook...) is not linked to a Steam account
	ResultPSNTicketInvalid = 58,				// PSN ticket was invalid
	ResultExternalAccountAlreadyLinked = 59,	// External account (PSN, Facebook...) is already linked to some other account, must explicitly request to replace/delete the link first
	ResultRemoteFileConflict = 60,			// The sync cannot resume due to a conflict between the local and remote files
	ResultIllegalPassword = 61,				// The requested new password is not legal
	ResultSameAsPreviousValue = 62,			// new value is the same as the old one ( secret question and answer )
	ResultAccountLogonDenied = 63,			// account login denied due to 2nd factor authentication failure
	ResultCannotUseOldPassword = 64,			// The requested new password is not legal
	ResultInvalidLoginAuthCode = 65,			// account login denied due to auth code invalid
	ResultAccountLogonDeniedNoMail = 66,		// account login denied due to 2nd factor auth failure - and no mail has been sent
	ResultHardwareNotCapableOfIPT = 67,		// 
	ResultIPTInitError = 68,					// 
	ResultParentalControlRestricted = 69,	// operation failed due to parental control restrictions for current user
	ResultFacebookQueryError = 70,			// Facebook query returned an error
	ResultExpiredLoginAuthCode = 71,			// account login denied due to auth code expired
	ResultIPLoginRestrictionFailed = 72,
	ResultAccountLockedDown = 73,
	ResultAccountLogonDeniedVerifiedEmailRequired = 74,
	ResultNoMatchingURL = 75,
	ResultBadResponse = 76,					// parse failure, missing field, etc.
	ResultRequirePasswordReEntry = 77,		// The user cannot complete the action until they re-enter their password
	ResultValueOutOfRange = 78,				// the value entered is outside the acceptable range
	ResultUnexpectedError = 79,				// something happened that we didn't expect to ever happen
	ResultDisabled = 80,						// The requested service has been configured to be unavailable
	ResultInvalidCEGSubmission = 81,			// The set of files submitted to the CEG server are not valid !
	ResultRestrictedDevice = 82,				// The device being used is not allowed to perform this action
	ResultRegionLocked = 83,					// The action could not be complete because it is region restricted
	ResultRateLimitExceeded = 84,			// Temporary rate limit exceeded, try again later, different from ResultLimitExceeded which may be permanent
	ResultAccountLoginDeniedNeedTwoFactor = 85,	// Need two-factor code to login
	ResultItemDeleted = 86,					// The thing we're trying to access has been deleted
	ResultAccountLoginDeniedThrottle = 87,	// login attempt failed, try to throttle response to possible attacker
	ResultTwoFactorCodeMismatch = 88,		// two factor code mismatch
	ResultTwoFactorActivationCodeMismatch = 89,	// activation code for two-factor didn't match
	ResultAccountAssociatedToMultiplePartners = 90,	// account has been associated with multiple partners
	ResultNotModified = 91,					// data not modified
	ResultNoMobileDevice = 92,				// the account does not have a mobile device associated with it
	ResultTimeNotSynced = 93,				// the time presented is out of range or tolerance
	ResultSmsCodeFailed = 94,				// SMS code failure (no match, none pending, etc.)
	ResultAccountLimitExceeded = 95,			// Too many accounts access this resource
	ResultAccountActivityLimitExceeded = 96,	// Too many changes to this account
	ResultPhoneActivityLimitExceeded = 97,	// Too many changes to this phone
	ResultRefundToWallet = 98,				// Cannot refund to payment method, must use wallet
	ResultEmailSendFailure = 99,				// Cannot send an email
	ResultNotSettled = 100,					// Can't perform operation till payment has settled
	ResultNeedCaptcha = 101,					// Needs to provide a valid captcha
	ResultGSLTDenied = 102,					// a game server login token owned by this token's owner has been banned
	ResultGSOwnerDenied = 103,				// game server owner is denied for other reason (account lock, community ban, vac ban, missing phone)
	ResultInvalidItemType = 104,				// the type of thing we were requested to act on is invalid
	ResultIPBanned = 105,					// the ip address has been banned from taking this action
	ResultGSLTExpired = 106,					// this token has expired from disuse; can be reset for use
	ResultInsufficientFunds = 107,			// user doesn't have enough wallet funds to complete the action
	ResultTooManyPending = 108,				// There are too many of this thing pending already
	ResultNoSiteLicensesFound = 109,			// No site licenses found
	ResultWGNetworkSendExceeded = 110,		// the WG couldn't send a response because we exceeded max network send size
	ResultAccountNotFriends = 111,			// the user is not mutually friends
	ResultLimitedUserAccount = 112,			// the user is limited
	ResultCantRemoveItem = 113,				// item can't be removed
	ResultAccountDeleted = 114,				// account has been deleted
	ResultExistingUserCancelledLicense = 115,	// A license for this already exists, but cancelled
	ResultCommunityCooldown = 116,			// access is denied because of a community cooldown (probably from support profile data resets)
	ResultNoLauncherSpecified = 117,			// No launcher was specified, but a launcher was needed to choose correct realm for operation.
	ResultMustAgreeToSSA = 118,				// User must agree to china SSA or global SSA before login
	ResultLauncherMigrated = 119,			// The specified launcher type is no longer supported; the user should be directed elsewhere
	ResultSteamRealmMismatch = 120,			// The user's realm does not match the realm of the requested resource
	ResultInvalidSignature = 121,			// signature check did not match
	ResultParseFailure = 122,				// Failed to parse input
	ResultNoVerifiedPhone = 123,				// account does not have a verified phone number
};








UENUM(BlueprintType)
enum class ESMatchType : uint8 {
	MT_MatchMakingSession       UMETA(DisplayName="Matchmaking Session"),
	MT_Lobby					UMETA(DisplayName="Lobby Session"),
};



UENUM(BlueprintType)
enum ESSKAttributeType
{
	String,
	Bool,
	Integer
};

USTRUCT(BlueprintType)
struct FSIKAttribute
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	TEnumAsByte<ESSKAttributeType> AttributeType = ESSKAttributeType::String;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	FString StringValue = "";

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	bool BoolValue = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	int32 IntValue = 0;
	
	FSIKAttribute()
	{
		AttributeType = ESSKAttributeType::String;
		StringValue = "";
		BoolValue = false;
		IntValue = 0;
	}
	FVariantData GetVariantData() const
	{
		FVariantData VariantData;
		switch (AttributeType)
		{
		case ESSKAttributeType::String:
			VariantData.SetValue(StringValue);
			break;
		case ESSKAttributeType::Bool:
			VariantData.SetValue(BoolValue);
			break;
		case ESSKAttributeType::Integer:
			VariantData.SetValue(IntValue);
			break;
		default:
			VariantData.SetValue(StringValue);
			break;
		}
		return VariantData;
	}

	FSIKAttribute(FVariantData VariantData)
	{
		switch (VariantData.GetType())
		{
		case EOnlineKeyValuePairDataType::String:
			AttributeType = ESSKAttributeType::String;
			VariantData.GetValue(StringValue);
			break;
		case EOnlineKeyValuePairDataType::Bool:
			AttributeType = ESSKAttributeType::Bool;
			VariantData.GetValue(BoolValue);
			break;
		case EOnlineKeyValuePairDataType::Int32:
			AttributeType = ESSKAttributeType::Integer;
			VariantData.GetValue(IntValue);
			break;
		default:
			AttributeType = ESSKAttributeType::String;
			VariantData.GetValue(StringValue);
			break;
		}
	}
};

USTRUCT(BlueprintType)
struct FSSK_SteamId
{
	GENERATED_BODY()

	UPROPERTY()
	int64 Result = 0;

	FSSK_SteamId()
	{
		Result = 0;
	}
	FSSK_SteamId(int64 SteamID)
	{
		Result = SteamID;
	}
	
	FSSK_SteamId(FString SteamID)
	{
		Result = FCString::Atoi64(*SteamID);
	}
	
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	CSteamID GetSteamID() const
	{
		CSteamID SteamID;
		SteamID.SetFromUint64(Result);
		return SteamID;
	}

	FSSK_SteamId(CSteamID SteamID)
	{
		Result = SteamID.ConvertToUint64();
	}

	CSteamID GetSteamID()
	{
		CSteamID SteamID;
		SteamID.SetFromUint64(Result);
		return SteamID;
	}
#endif
};



USTRUCT(BlueprintType)
struct FSSessionFindStruct
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category="EOS Struct")
	FBlueprintSessionResult SessionResult = FBlueprintSessionResult();

	UPROPERTY(BlueprintReadWrite, Category="EOS Struct")
	TMap<FString, FSIKAttribute> SessionSettings = TMap<FString, FSIKAttribute>();

	UPROPERTY(BlueprintReadWrite, Category="EOS Struct")
	FString SessionName = FString();

	UPROPERTY(BlueprintReadWrite, Category="EOS Struct")
	int32 CurrentNumberOfPlayers = 0;

	UPROPERTY(BlueprintReadWrite, Category="EOS Struct")
	int32 MaxNumberOfPlayers = 0;

	UPROPERTY(BlueprintReadWrite, Category="EOS Struct")
	bool bIsDedicatedServer = false;

	UPROPERTY(BlueprintReadWrite, Category="EOS Struct")
	FSSK_SteamId LobbyId = FSSK_SteamId();
};

USTRUCT(BlueprintType)
struct FSSK_AuthTicket
{
	GENERATED_BODY()

	int32 Value = 0;

	FSSK_AuthTicket()
	{
		Value = 0;
	}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	FSSK_AuthTicket(HAuthTicket AuthTicket)
	{
		Value = AuthTicket;
	}

	HAuthTicket GetAuthTicket() const
	{
		return Value;
	}
#endif
};

UENUM()
enum ESSK_SteamIPType
{
	SteamIPTypeIPv4 = 0 UMETA(DisplayName = "IPv4"),
	SteamIPTypeIPv6 = 1 UMETA(DisplayName = "IPv6"),
};

USTRUCT(BlueprintType)
struct FSSK_FriendsGroupID
{
	GENERATED_BODY()

	int32 Value = 0;

	FSSK_FriendsGroupID()
	{
		Value = 0;
	}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	
	FSSK_FriendsGroupID(FriendsGroupID_t FriendsGroupID)
	{
		Value = FriendsGroupID;
	}

	FriendsGroupID_t GetFriendsGroupID() const
	{
		return Value;
	}
#endif
};


USTRUCT(BlueprintType)
struct FSSK_SteamIPAddress
{
	GENERATED_BODY()

public:

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	TEnumAsByte<ESSK_SteamIPType> m_eType = ESSK_SteamIPType::SteamIPTypeIPv4;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	int32 m_unIPv4 = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	int32 m_ipv6Qword;

	FSSK_SteamIPAddress()
	{
		m_eType = ESSK_SteamIPType::SteamIPTypeIPv4;
		m_unIPv4 = 0;
		m_ipv6Qword = 0;
	}
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	FSSK_SteamIPAddress(SteamIPAddress_t SteamIPAddress): m_ipv6Qword(0)
	{
		m_eType = (ESSK_SteamIPType)SteamIPAddress.m_eType;
		m_unIPv4 = SteamIPAddress.m_unIPv4;
	}
#endif
};


UENUM(BlueprintType)
enum ESSK_DenyReason
{
	DenyInvalid = 0 UMETA(DisplayName = "Invalid"),
	DenyInvalidVersion = 1 UMETA(DisplayName = "Invalid Version"),
	DenyGeneric = 2 UMETA(DisplayName = "Generic"),
	DenyNotLoggedOn = 3 UMETA(DisplayName = "Not Logged On"),
	DenyNoLicense = 4 UMETA(DisplayName = "No License"),
	DenyCheater = 5 UMETA(DisplayName = "Cheater"),
	DenyLoggedInElseWhere = 6 UMETA(DisplayName = "Logged In Elsewhere"),
	DenyUnknownText = 7 UMETA(DisplayName = "Unknown Text"),
	DenyIncompatibleAnticheat = 8 UMETA(DisplayName = "Incompatible Anticheat"),
	DenyMemoryCorruption = 9 UMETA(DisplayName = "Memory Corruption"),
	DenyIncompatibleSoftware = 10 UMETA(DisplayName = "Incompatible Software"),
	DenySteamConnectionLost = 11 UMETA(DisplayName = "Steam Connection Lost"),
	DenySteamConnectionError = 12 UMETA(DisplayName = "Steam Connection Error"),
	DenySteamResponseTimedOut = 13 UMETA(DisplayName = "Steam Response Timed Out"),
	DenySteamValidationStalled = 14 UMETA(DisplayName = "Steam Validation Stalled"),
	DenySteamOwnerLeftGuestUser = 15 UMETA(DisplayName = "Steam Owner Left Guest User"),
};

UENUM(BlueprintType)
enum ESSK_SteamPartyBeaconLocationType
{
	SteamPartyBeaconLocationType_Invalid = 0 UMETA(DisplayName = "Invalid"),
	SteamPartyBeaconLocationType_ChatGroup = 1 UMETA(DisplayName = "Chat Group"),
	SteamPartyBeaconLocationType_Max = 2 UMETA(DisplayName = "Max"),
};

USTRUCT(BlueprintType)
struct FSSK_SteamPartyBeaconLocation
{
	GENERATED_BODY()

public:

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	TEnumAsByte<ESSK_SteamPartyBeaconLocationType> m_eType = ESSK_SteamPartyBeaconLocationType::SteamPartyBeaconLocationType_Invalid;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	int64 m_ulLocationID = 0;

	FSSK_SteamPartyBeaconLocation()
	{
		m_eType = ESSK_SteamPartyBeaconLocationType::SteamPartyBeaconLocationType_Invalid;
		m_ulLocationID = 0;
	}
	
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	FSSK_SteamPartyBeaconLocation(SteamPartyBeaconLocation_t SteamPartyBeaconLocation)
	{
		m_eType = (ESSK_SteamPartyBeaconLocationType)SteamPartyBeaconLocation.m_eType;
		m_ulLocationID = SteamPartyBeaconLocation.m_ulLocationID;
	}

	SteamPartyBeaconLocation_t GetSteamPartyBeaconLocation() const
	{
		SteamPartyBeaconLocation_t SteamPartyBeaconLocation;
		SteamPartyBeaconLocation.m_eType = static_cast<ESteamPartyBeaconLocationType>(m_eType.GetValue());
		SteamPartyBeaconLocation.m_ulLocationID = m_ulLocationID;
		return SteamPartyBeaconLocation;
	}
#endif
};

UENUM(BlueprintType)
enum ESSK_LobbyDistanceFilter
{
	LobbyDistanceFilterClose = 0 UMETA(DisplayName = "Close"),
	LobbyDistanceFilterDefault = 1 UMETA(DisplayName = "Default"),
	LobbyDistanceFilterFar = 2 UMETA(DisplayName = "Far"),
	LobbyDistanceFilterWorldwide = 3 UMETA(DisplayName = "Worldwide"),
};

UENUM(BlueprintType)
enum ESSK_LobbyComparisonType
{
	LobbyComparisonEqualToOrLessThan = 0 UMETA(DisplayName = "Equal To Or Less Than"),
	LobbyComparisonLessThan = 1 UMETA(DisplayName = "Less Than"),
	LobbyComparisonEqualTo = 2 UMETA(DisplayName = "Equal To"),
	LobbyComparisonGreaterThan = 3 UMETA(DisplayName = "Greater Than"),
	LobbyComparisonEqualToOrGreaterThan = 4 UMETA(DisplayName = "Equal To Or Greater Than"),
	LobbyComparisonNotEqualTo = 5 UMETA(DisplayName = "Not Equal To"),
};

UENUM(BlueprintType)
enum ESSK_LobbyType
{
	LobbyTypePrivate = 0 UMETA(DisplayName = "Private"),
	LobbyTypeFriendsOnly = 1 UMETA(DisplayName = "Friends Only"),
	LobbyTypePublic = 2 UMETA(DisplayName = "Public"),
	LobbyTypeInvisible = 3 UMETA(DisplayName = "Invisible"),
};

UENUM(BlueprintType)
enum ESSK_LobbyChatEntryType
{
	ChatEntryTypeInvalid = 0 UMETA(DisplayName = "Invalid"),
	ChatEntryTypeChatMsg = 1 UMETA(DisplayName = "Chat Message"),
	ChatEntryTypeTyping = 2 UMETA(DisplayName = "Typing"),
	ChatEntryTypeInviteGame = 3 UMETA(DisplayName = "Invite Game"),
	ChatEntryTypeEmote = 4 UMETA(DisplayName = "Emote"),
	ChatEntryTypeLeftConversation = 6 UMETA(DisplayName = "Left Conversation"),
	ChatEntryTypeEntered = 7 UMETA(DisplayName = "Entered"),
	ChatEntryTypeWasKicked = 8 UMETA(DisplayName = "Was Kicked"),
	ChatEntryTypeWasBanned = 9 UMETA(DisplayName = "Was Banned"),
	ChatEntryTypeDisconnected = 10 UMETA(DisplayName = "Disconnected"),
	ChatEntryTypeHistoricalChat = 11 UMETA(DisplayName = "Historical Chat"),
	ChatEntryTypeLinkBlocked = 14 UMETA(DisplayName = "Link Blocked"),
};

UENUM(BlueprintType)
enum ESSK_ChatRoomEnterResponse
{
	None = 0 UMETA(DisplayName = "None"),
	ChatRoomEnterResponseSuccess = 1 UMETA(DisplayName = "Success"),
	ChatRoomEnterResponseDoesntExist = 2 UMETA(DisplayName = "Doesn't Exist"),
	ChatRoomEnterResponseNotAllowed = 3 UMETA(DisplayName = "Not Allowed"),
	ChatRoomEnterResponseFull = 4 UMETA(DisplayName = "Full"),
	ChatRoomEnterResponseError = 5 UMETA(DisplayName = "Error"),
	ChatRoomEnterResponseBanned = 6 UMETA(DisplayName = "Banned"),
	ChatRoomEnterResponseLimited = 7 UMETA(DisplayName = "Limited"),
	ChatRoomEnterResponseClanDisabled = 8 UMETA(DisplayName = "Clan Disabled"),
	ChatRoomEnterResponseCommunityBan = 9 UMETA(DisplayName = "Community Ban"),
	ChatRoomEnterResponseMemberBlockedYou = 10 UMETA(DisplayName = "Member Blocked You"),
	ChatRoomEnterResponseYouBlockedMember = 11 UMETA(DisplayName = "You Blocked Member"),
	ChatRoomEnterResponseRatelimitExceeded = 15 UMETA(DisplayName = "Ratelimit Exceeded"),
};

UENUM(BlueprintType)
enum ESSK_LobbyChatMemberStateChange
{
	ChatMemberStateChangeInvalid = 0 UMETA(DisplayName = "Invalid"),
	ChatMemberStateChangeEntered = 1 UMETA(DisplayName = "Entered"),
	ChatMemberStateChangeLeft = 2 UMETA(DisplayName = "Left"),
	ChatMemberStateChangeDisconnected = 4 UMETA(DisplayName = "Disconnected"),
	ChatMemberStateChangeKicked = 8 UMETA(DisplayName = "Kicked"),
	ChatMemberStateChangeBanned = 16 UMETA(DisplayName = "Banned"),
};

USTRUCT(BlueprintType)
struct FSSK_SessionFindSettings
{
	GENERATED_BODY()

	
	
};

USTRUCT(BlueprintType)
struct FSSK_ServerNetAddress
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category="Steam Subsystem Kit")
	int32 QueryPort = 0;

	UPROPERTY(BlueprintReadWrite, Category="Steam Subsystem Kit")
	int32 ConnectionPort = 0;

	UPROPERTY(BlueprintReadWrite, Category="Steam Subsystem Kit")
	FString IP = "";

	UPROPERTY(BlueprintReadWrite, Category="Steam Subsystem Kit")
	FString ConnectionAddress = "";

	UPROPERTY(BlueprintReadWrite, Category="Steam Subsystem Kit")
	FString QueryAddress = "";

	FSSK_ServerNetAddress()
	{
		QueryPort = 0;
	}
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	FSSK_ServerNetAddress(servernetadr_t ServerNetAddress)
	{
		QueryPort = ServerNetAddress.GetQueryPort();
		ConnectionPort = ServerNetAddress.GetConnectionPort();
		IP = FIPv4Address(ServerNetAddress.GetIP()).ToString();
		ConnectionAddress = ServerNetAddress.GetConnectionAddressString();
		QueryAddress = ServerNetAddress.GetQueryAddressString();
	}
#endif
};
USTRUCT(BlueprintType)
struct FSSK_FoundServers
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category="Steam Subsystem Kit")
	int32 Ping = 0;

	UPROPERTY(BlueprintReadWrite, Category="Steam Subsystem Kit")
	bool bHadSuccessfulResponse = false;

	UPROPERTY(BlueprintReadWrite, Category="Steam Subsystem Kit")
	bool bDoNotRefresh = false;

	UPROPERTY(BlueprintReadWrite, Category="Steam Subsystem Kit")
	FString GameDir = "";

	UPROPERTY(BlueprintReadWrite, Category="Steam Subsystem Kit")
	FString Map = "";

	UPROPERTY(BlueprintReadWrite, Category="Steam Subsystem Kit")
	FString GameDescription = "";

	UPROPERTY(BlueprintReadWrite, Category="Steam Subsystem Kit")
	FSSK_AppId AppID = 0;

	UPROPERTY(BlueprintReadWrite, Category="Steam Subsystem Kit")
	FSSK_SteamId ServerID = 0;

	UPROPERTY(BlueprintReadWrite, Category="Steam Subsystem Kit")
	int32 Players;

	UPROPERTY(BlueprintReadWrite, Category="Steam Subsystem Kit")
	int32 MaxPlayers;

	UPROPERTY(BlueprintReadWrite, Category="Steam Subsystem Kit")
	int32 BotPlayers;

	UPROPERTY(BlueprintReadWrite, Category="Steam Subsystem Kit")
	bool bPasswordProtected;

	UPROPERTY(BlueprintReadWrite, Category="Steam Subsystem Kit")
	bool bSecure;

	UPROPERTY(BlueprintReadWrite, Category="Steam Subsystem Kit")
	int32 TimeLastPlayed;

	UPROPERTY(BlueprintReadWrite, Category="Steam Subsystem Kit")
	int32 ServerVersion;

	UPROPERTY(BlueprintReadWrite, Category="Steam Subsystem Kit")
	FString ServerName;

	UPROPERTY(BlueprintReadWrite, Category="Steam Subsystem Kit")
	FString GameTags;

	UPROPERTY(BlueprintReadWrite, Category="Steam Subsystem Kit")
	FSSK_ServerNetAddress ServerNetAddress;

	FSSK_FoundServers()
	{
		Ping = 0;
		bHadSuccessfulResponse = false;
		bDoNotRefresh = false;
		GameDir = "";
		Map = "";
		GameDescription = "";
		AppID = 0;
		Players = 0;
		MaxPlayers = 0;
		BotPlayers = 0;
		bPasswordProtected = false;
		bSecure = false;
		TimeLastPlayed = 0;
		ServerVersion = 0;
		ServerName = "";
		GameTags = "";
	}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	FSSK_FoundServers(gameserveritem_t ServerItem)
	{
		Ping = ServerItem.m_nPing;
		bHadSuccessfulResponse = ServerItem.m_bHadSuccessfulResponse;
		bDoNotRefresh = ServerItem.m_bDoNotRefresh;
		GameDir = ServerItem.m_szGameDir;
		Map = ServerItem.m_szMap;
		GameDescription = ServerItem.m_szGameDescription;
		AppID = ServerItem.m_nAppID;
		Players = ServerItem.m_nPlayers;
		MaxPlayers = ServerItem.m_nMaxPlayers;
		BotPlayers = Players - ServerItem.m_nPlayers;
		bPasswordProtected = ServerItem.m_bPassword;
		bSecure = ServerItem.m_bSecure;
		TimeLastPlayed = ServerItem.m_ulTimeLastPlayed;
		ServerVersion = ServerItem.m_nServerVersion;
		ServerName = ServerItem.GetName();
		GameTags = ServerItem.m_szGameTags;
		ServerID = ServerItem.m_steamID;
		ServerNetAddress = ServerItem.m_NetAdr;
	}
#endif
};

UENUM(BlueprintType)
enum ESSK_MatchMakingServerResponse
{
	ServerResponded = 0 UMETA(DisplayName = "Server Responded"),
	ServerFailedToRespond = 1 UMETA(DisplayName = "Server Failed To Respond"),
	NoServersListedOnMasterServer = 2 UMETA(DisplayName = "No Servers Listed On Master Server"),
};

UENUM(BlueprintType)
enum ESSK_SteamNetworkingIdentityType
{
	SteamNetworkingIdentityType_Invalid = 0 UMETA(DisplayName = "Invalid"),
	SteamNetworkingIdentityType_SteamID = 16 UMETA(DisplayName = "SteamID"),
	SteamNetworkingIdentityType_IPAddress = 1 UMETA(DisplayName = "IP Address"),
	SteamNetworkingIdentityType_GenericString = 2 UMETA(DisplayName = "Generic String"),
	SteamNetworkingIdentityType_GenericBytes = 3 UMETA(DisplayName = "Generic Bytes"),
	SteamNetworkingIdentityType_InvalidString = 4 UMETA(DisplayName = "Invalid String"),
	SteamNetworkingIdentityType__Force32bit = 0x7fffffff UMETA(DisplayName = "Force 32bit"),
	SteamNetworkingIdentityType_XboxPairwiseID = 18 UMETA(DisplayName = "Xbox Pairwise ID"),
	SteamNetworkingIdentityType_SonyPSN = 19 UMETA(DisplayName = "Sony PSN"),
};

USTRUCT(BlueprintType)
struct FSSK_SteamNetworkingIPAddr
{

	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	TEnumAsByte<ESSK_SteamIPType> m_eType = ESSK_SteamIPType::SteamIPTypeIPv4;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	FString IpV4 = "";

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	FString IpV6 = "";

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	int32 m_port = 0;
	
	FSSK_SteamNetworkingIPAddr()
	{
		m_eType = ESSK_SteamIPType::SteamIPTypeIPv4;
		IpV4 = "";
		IpV6 = "";
		m_port = 0;
	}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	FSSK_SteamNetworkingIPAddr(SteamNetworkingIPAddr SteamNetworkingIPAddr)
	{
		
		if(SteamNetworkingIPAddr.IsIPv4())
		{
			m_eType = ESSK_SteamIPType::SteamIPTypeIPv4;
			FIPv4Address IPv4Address = SteamNetworkingIPAddr.GetIPv4();
			IpV4 = IPv4Address.ToString();
		}
		else
		{
			m_eType = ESSK_SteamIPType::SteamIPTypeIPv6;
		}
		m_port = SteamNetworkingIPAddr.m_port;
	};
#endif
};



USTRUCT(BlueprintType)
struct FSSK_SteamNetworkingIdentity 
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	TEnumAsByte<ESSK_SteamNetworkingIdentityType> m_eType = ESSK_SteamNetworkingIdentityType::SteamNetworkingIdentityType_Invalid;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	FSSK_SteamId m_steamID = FSSK_SteamId();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	FString m_szGenericString = "";

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	TArray<uint8> m_szGenericBytes = TArray<uint8>();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	FSSK_SteamNetworkingIPAddr m_ipAddress = FSSK_SteamNetworkingIPAddr();
	

	FSSK_SteamNetworkingIdentity()
	{
		m_eType = ESSK_SteamNetworkingIdentityType::SteamNetworkingIdentityType_Invalid;
		m_steamID = FSSK_SteamId();
		m_szGenericString = "";
		m_szGenericBytes = TArray<uint8>();
		m_ipAddress = FSSK_SteamNetworkingIPAddr();
	}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	FSSK_SteamNetworkingIdentity(SteamNetworkingIdentity SteamNetworkingIdentity)
	{
		m_eType = static_cast<ESSK_SteamNetworkingIdentityType>(SteamNetworkingIdentity.m_eType);
		switch (m_eType)
		{
		case SteamNetworkingIdentityType_Invalid:
			break;
		case SteamNetworkingIdentityType_SteamID:
			m_steamID = SteamNetworkingIdentity.GetSteamID();
			break;
		case SteamNetworkingIdentityType_IPAddress:
			m_ipAddress = SteamNetworkingIdentity.m_ip;
			break;
		case SteamNetworkingIdentityType_GenericString:
			m_szGenericString = SteamNetworkingIdentity.m_szGenericString;
			break;
		case SteamNetworkingIdentityType_GenericBytes:
			for (int i = 0; i < SteamNetworkingIdentity.m_cbSize; i++)
			{
				m_szGenericBytes.Add(SteamNetworkingIdentity.m_genericBytes[i]);
			}
			break;
		case SteamNetworkingIdentityType_InvalidString:
			break;
		case SteamNetworkingIdentityType__Force32bit:
			break;
		case SteamNetworkingIdentityType_XboxPairwiseID:
			break;
		case SteamNetworkingIdentityType_SonyPSN:
			break;
		default: ;
		}

	}

	SteamNetworkingIdentity GetSteamNetworkingIdentity()
	{
		SteamNetworkingIdentity SteamNetworkingIdentity;
		SteamNetworkingIdentity.m_eType = static_cast<ESteamNetworkingIdentityType>(m_eType.GetValue());
		switch (m_eType)
		{
		case SteamNetworkingIdentityType_Invalid:
			return SteamNetworkingIdentity;
			break;
		case SteamNetworkingIdentityType_SteamID:
			SteamNetworkingIdentity.SetSteamID(m_steamID.GetSteamID());
			break;
		case SteamNetworkingIdentityType_IPAddress:
			{
				FIPv4Address IPv4Address = FIPv4Address();
				IPv4Address.Parse(m_ipAddress.IpV4, IPv4Address);
				SteamNetworkingIdentity.m_ip.SetIPv4(IPv4Address.Value,m_ipAddress.m_port);
			}
			break;
		case SteamNetworkingIdentityType_GenericString:
			char buf[1024];
			FCStringAnsi::Strcpy(buf, TCHAR_TO_ANSI(*m_szGenericString));
			SteamNetworkingIdentity.SetGenericString(buf);
			break;
		case SteamNetworkingIdentityType_GenericBytes:
			SteamNetworkingIdentity.SetGenericBytes(m_szGenericBytes.GetData(), m_szGenericBytes.Num());
			break;
		default:
			;
		}
		return SteamNetworkingIdentity;
	}
#endif	
};

UENUM(BlueprintType)
enum ESSK_NotificationPosition
{
	PositionTopLeft = 0 UMETA(DisplayName = "Top Left"),
	PositionTopRight = 1 UMETA(DisplayName = "Top Right"),
	PositionBottomLeft = 2 UMETA(DisplayName = "Bottom Left"),
	PositionBottomRight = 3 UMETA(DisplayName = "Bottom Right"),
};

UENUM(BlueprintType)
enum ESSK_SteamItemFlags
{
	SteamItemFlagsNoTrade = 0  UMETA(DisplayName = "No Trade"),
	SteamItemFlagsRemoved = 1 UMETA(DisplayName = "Removed"),
	SteamItemFlagsConsumed = 2 UMETA(DisplayName = "Consumed"),
};

USTRUCT(BlueprintType)
struct FSSK_SteamInventoryResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	int32 Result = 0;

	FSSK_SteamInventoryResult()
	{
		Result = 0;
	}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	FSSK_SteamInventoryResult(SteamInventoryResult_t SteamInventoryResult)
	{
		Result = SteamInventoryResult;
	}
	SteamInventoryResult_t GetSteamInventoryResult() const
	{
		return Result;
	}
#endif
};

USTRUCT(BlueprintType)
struct FSSK_SteamItemDef
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	int32 Result = 0;

	FSSK_SteamItemDef()
	{
		Result = 0;
	}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	FSSK_SteamItemDef(SteamItemDef_t SteamItemDef)
	{
		Result = SteamItemDef;
	}
	SteamItemDef_t GetSteamItemDef() const
	{
		return Result;
	}
#endif
};

USTRUCT(BlueprintType)
struct FSSK_SteamItemInstanceID
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	int64 Result = 0;

	FSSK_SteamItemInstanceID()
	{
		Result = 0;
	}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	FSSK_SteamItemInstanceID(SteamItemInstanceID_t SteamItemInstanceID)
	{
		Result = SteamItemInstanceID;
	}
	SteamItemInstanceID_t GetSteamItemInstanceID() const
	{
		return Result;
	}
#endif
};

USTRUCT(BlueprintType)
struct FSSK_SteamInventoryUpdateHandle
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	int64 Result = 0;

	FSSK_SteamInventoryUpdateHandle()
	{
		Result = 0;
	}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	FSSK_SteamInventoryUpdateHandle(SteamInventoryUpdateHandle_t SteamInventoryUpdateHandle)
	{
		Result = SteamInventoryUpdateHandle;
	}
	SteamInventoryUpdateHandle_t GetSteamInventoryUpdateHandle() const
	{
		return Result;
	}
#endif
};

USTRUCT(BlueprintType)
struct FSSK_SteamItemDetails
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	FSSK_SteamItemInstanceID ItemID = FSSK_SteamItemInstanceID();

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	FSSK_SteamItemDef Definition = FSSK_SteamItemDef();

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	int32 Quantity = 0;

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	TEnumAsByte<ESSK_SteamItemFlags> Flags = TEnumAsByte<ESSK_SteamItemFlags>();

	FSSK_SteamItemDetails()
	{
		ItemID = FSSK_SteamItemInstanceID();
		Definition = FSSK_SteamItemDef();
		Quantity = 0;
		Flags = TEnumAsByte<ESSK_SteamItemFlags>();
	}
	
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	FSSK_SteamItemDetails(SteamItemDetails_t SteamItemDetails)
	{
		ItemID = SteamItemDetails.m_itemId;
		Definition = SteamItemDetails.m_iDefinition;
		Quantity = SteamItemDetails.m_unQuantity;
		Flags = static_cast<ESSK_SteamItemFlags>(SteamItemDetails.m_unFlags);
	}
#endif
};

UENUM(BlueprintType)
enum ESSK_AudioPlayback_Status
{
	Playback_Undefined = 0 UMETA(DisplayName = "Undefined"),
	Playback_Playing = 1 UMETA(DisplayName = "Playing"),
	Playback_Paused = 2 UMETA(DisplayName = "Paused"),
	Playback_Idle = 3 UMETA(DisplayName = "Idle"),
};

UENUM(BlueprintType)
enum ESSK_SteamNetworkingAvailability
{
	SteamNetworkingAvailability_CannotTry = -102 UMETA(DisplayName = "Cannot Try"),
	SteamNetworkingAvailability_Failed = -101 UMETA(DisplayName = "Failed"),
	SteamNetworkingAvailability_Previously = -100 UMETA(DisplayName = "Previously"),
	SteamNetworkingAvailability_Retrying = -10 UMETA(DisplayName = "Retrying"),
	SteamNetworkingAvailability_NeverTried = 1 UMETA(DisplayName = "Never Tried"),
	SteamNetworkingAvailability_Waiting = 2 UMETA(DisplayName = "Waiting"),
	SteamNetworkingAvailability_Attempting = 3 UMETA(DisplayName = "Attempting"),
	SteamNetworkingAvailability_Current = 100 UMETA(DisplayName = "Current"),
	SteamNetworkingAvailability_Unknown = 0 UMETA(DisplayName = "Unknown"),
	SteamNetworkingAvailability__Force32bit = 0x7fffffff UMETA(DisplayName = "Force 32bit"),
};

USTRUCT(BlueprintType)
struct FSSK_SteamNetworkPingLocation
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	TArray<uint8> Data = TArray<uint8>();

	FSSK_SteamNetworkPingLocation()
	{
		Data = TArray<uint8>();
	}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	FSSK_SteamNetworkPingLocation(SteamNetworkPingLocation_t SteamNetworkPingLocation)
	{
		Data = TArray<uint8>();
		for (int i = 0; i < 512; i++)
		{
			Data.Add(SteamNetworkPingLocation.m_data[i]);
		}
	}
	SteamNetworkPingLocation_t GetSteamNetworkPingLocation() const
	{
		SteamNetworkPingLocation_t SteamNetworkPingLocation;
		for (int i = 0; i < 512; i++)
		{
			SteamNetworkPingLocation.m_data[i] = Data[i];
		}
		return SteamNetworkPingLocation;
	}
#endif
};

USTRUCT(BlueprintType)
struct FSSK_SteamNetworkingPOPID
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	int32 Value = 0;

	FSSK_SteamNetworkingPOPID()
	{
		Value = 0;
	}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	FSSK_SteamNetworkingPOPID(SteamNetworkingPOPID SteamNetworkingPOPID)
	{
		Value = SteamNetworkingPOPID;
	}
	SteamNetworkingPOPID GetSteamNetworkingPOPID() const
	{
		return Value;
	}
#endif
};

UENUM(BlueprintType)
enum ESSK_P2PSessionError
{
	P2PSessionErrorNone = 0 UMETA(DisplayName = "None"),
	P2PSessionErrorNotRunningApp = 1 UMETA(DisplayName = "Not Running App"),
	P2PSessionErrorNoRightsToApp = 2 UMETA(DisplayName = "No Rights To App"),
	P2PSessionErrorDestinationNotLoggedIn = 3 UMETA(DisplayName = "Destination Not Logged In"),
	P2PSessionErrorTimeout = 4 UMETA(DisplayName = "Timeout"),
	P2PSessionErrorMax = 5 UMETA(DisplayName = "Max"),
};

USTRUCT(BlueprintType)
struct FSSK_P2PSessionState
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	bool bConnectionActive = false;

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	bool bConnecting = false;

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	TEnumAsByte<ESSK_P2PSessionError> P2PSessionError = ESSK_P2PSessionError::P2PSessionErrorNone;

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	bool bUsingRelay = false;

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	int32 BytesQueuedForSend = 0;

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	int32 PacketsQueuedForSend = 0;

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	FString RemoteIP = "";

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	int32 RemotePort = 0;
	
	
	FSSK_P2PSessionState()
	{
		bConnectionActive = false;
		bConnecting = false;
		P2PSessionError = ESSK_P2PSessionError::P2PSessionErrorNone;
		bUsingRelay = false;
		BytesQueuedForSend = 0;
		PacketsQueuedForSend = 0;
		RemoteIP = "";
		RemotePort = 0;
	}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	FSSK_P2PSessionState(P2PSessionState_t P2PSessionState)
	{
		bConnectionActive = P2PSessionState.m_bConnectionActive != 0;
		bConnecting = P2PSessionState.m_bConnecting != 0;
		P2PSessionError = static_cast<ESSK_P2PSessionError>(P2PSessionState.m_eP2PSessionError);
		bUsingRelay = P2PSessionState.m_bUsingRelay != 0;
		BytesQueuedForSend = P2PSessionState.m_nBytesQueuedForSend;
		PacketsQueuedForSend = P2PSessionState.m_nPacketsQueuedForSend;
		RemoteIP = FIPv4Address(P2PSessionState.m_nRemoteIP).ToString();
		RemotePort = P2PSessionState.m_nRemotePort;
	}

	P2PSessionState_t GetP2PSessionState() const
	{
		P2PSessionState_t P2PSessionState;
		P2PSessionState.m_bConnectionActive = bConnectionActive;
		P2PSessionState.m_bConnecting = bConnecting;
		P2PSessionState.m_eP2PSessionError = static_cast<ESteamNetworkingConnectionState>(P2PSessionError.GetValue());
		P2PSessionState.m_bUsingRelay = bUsingRelay;
		P2PSessionState.m_nBytesQueuedForSend = BytesQueuedForSend;
		P2PSessionState.m_nPacketsQueuedForSend = PacketsQueuedForSend;
		FIPv4Address IPv4Address = FIPv4Address();
		IPv4Address.Parse(RemoteIP, IPv4Address);
		P2PSessionState.m_nRemoteIP = IPv4Address.Value;
		P2PSessionState.m_nRemotePort = RemotePort;
		return P2PSessionState;
	}
#endif
	
};

UENUM(BlueprintType)
enum ESSK_P2PSend
{
	P2PSendUnreliable = 0 UMETA(DisplayName = "Unreliable"),
	P2PSendUnreliableNoDelay = 1 UMETA(DisplayName = "Unreliable No Delay"),
	P2PSendReliable = 2 UMETA(DisplayName = "Reliable"),
	P2PSendReliableWithBuffering = 3 UMETA(DisplayName = "Reliable With Buffering"),
};

USTRUCT(BlueprintType)
struct FSSK_PublishedFileId
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	int64 PublishedFileId = 0;

	FSSK_PublishedFileId()
	{
		PublishedFileId = 0;
	}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	FSSK_PublishedFileId(PublishedFileId_t Input)
	{
		PublishedFileId = Input;
	}

	PublishedFileId_t GetPublishedFileId() const
	{
		return PublishedFileId;
	}
#endif
};


USTRUCT(BlueprintType)
struct FSSK_PublishedFileUpdateHandle
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	int64 PublishedFileUpdateHandle = 0;

	FSSK_PublishedFileUpdateHandle()
	{
		PublishedFileUpdateHandle = 0;
	}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	FSSK_PublishedFileUpdateHandle(PublishedFileUpdateHandle_t Input)
	{
		PublishedFileUpdateHandle = Input;
	}

	PublishedFileUpdateHandle_t GetPublishedFileUpdateHandle() const
	{
		return PublishedFileUpdateHandle;
	}
#endif
};

USTRUCT(BlueprintType)
struct FSSK_UGCFileWriteStreamHandle
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	int64 UGCFileWriteStreamHandle = 0;

	FSSK_UGCFileWriteStreamHandle()
	{
		UGCFileWriteStreamHandle = 0;
	}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	FSSK_UGCFileWriteStreamHandle(UGCFileWriteStreamHandle_t Input)
	{
		UGCFileWriteStreamHandle = Input;
	}

	UGCFileWriteStreamHandle_t GetUGCFileWriteStreamHandle() const
	{
		return UGCFileWriteStreamHandle;
	}
#endif
};

USTRUCT(BlueprintType)
struct FSSK_UGCHandle
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	int64 UGCHandle = 0;

	FSSK_UGCHandle()
	{
		UGCHandle = 0;
	}
	
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	FSSK_UGCHandle(UGCHandle_t Input)
	{
		UGCHandle = Input;
	}

	UGCHandle_t GetUGCHandle() const
	{
		return UGCHandle;
	}
#endif
};

UENUM(BlueprintType)
enum ESSK_RemoteStorageLocalFileChange
{
	RemoteStorageLocalFileChange_Invalid = 0 UMETA(DisplayName = "Invalid"),
	RemoteStorageLocalFileChange_FileUpdated = 1 UMETA(DisplayName = "File Updated"),
	RemoteStorageLocalFileChange_FileDeleted = 2 UMETA(DisplayName = "File Deleted"),
};

UENUM(BlueprintType)
enum ESSK_RemoteStorageFilePathType
{
	RemoteStorageFilePathType_Invalid = 0 UMETA(DisplayName = "Invalid"),
	RemoteStorageFilePathType_Absolute = 1 UMETA(DisplayName = "Absolute"),
	RemoteStorageFilePathType_APIFilename = 2 UMETA(DisplayName = "API Filename"),
};

UENUM(BlueprintType)
enum ESSK_RemoteStoragePlatform
{
	RemoteStoragePlatformNone = 0 UMETA(DisplayName = "None"),
	RemoteStoragePlatformWindows = 1 UMETA(DisplayName = "Windows"),
	RemoteStoragePlatformOSX = 2 UMETA(DisplayName = "Mac OSX"),
	RemoteStoragePlatformPS3 = 4 UMETA(DisplayName = "PS3"),
	RemoteStoragePlatformLinux = 8 UMETA(DisplayName = "Linux"),
	RemoteStoragePlatformReserved2 = 16 UMETA(DisplayName = "Reserved2"),
	RemoteStoragePlatformAll = -1 UMETA(DisplayName = "All"),
};

UENUM(BlueprintType)
enum ESSK_RemoteStoragePublishedFileVisibility
{
	RemoteStoragePublishedFileVisibilityPublic = 0 UMETA(DisplayName = "Public"),
	RemoteStoragePublishedFileVisibilityFriendsOnly = 1 UMETA(DisplayName = "Friends Only"),
	RemoteStoragePublishedFileVisibilityPrivate = 2 UMETA(DisplayName = "Private"),
	ERemoteStoragePublishedFileVisibilityUnlisted = 3 UMETA(DisplayName = "Unlisted"),
};

UENUM(BlueprintType)
enum ESSK_UGCReadAction
{
	UGCRead_ContinueReadingUntilFinished = 0 UMETA(DisplayName = "Continue Reading Until Finished"),
	UGCRead_ContinueReading = 1 UMETA(DisplayName = "Continue Reading"),
	UGCRead_Close = 2 UMETA(DisplayName = "Close"),
};

UENUM(BlueprintType)
enum ESSK_WorkshopEnumerationType
{
	WorkshopEnumerationTypeRankedByVote = 0 UMETA(DisplayName = "Ranked By Vote"),
	WorkshopEnumerationTypeRecent = 1 UMETA(DisplayName = "Recent"),
	WorkshopEnumerationTypeTrending = 2 UMETA(DisplayName = "Trending"),
	WorkshopEnumerationTypeFavoritesOfFriends = 3 UMETA(DisplayName = "Favorites Of Friends"),
	WorkshopEnumerationTypeVotedByFriends = 4 UMETA(DisplayName = "Voted By Friends"),
	WorkshopEnumerationTypeContentByFriends = 5 UMETA(DisplayName = "Content By Friends"),
	WorkshopEnumerationTypeRecentFromFollowedUsers = 6 UMETA(DisplayName = "Recent From Followed Users"),
};


UENUM(BlueprintType)
enum ESSK_TextFilteringContext
{
	TextFilteringContextUnknown = 0 UMETA(DisplayName = "Unknown"),
	TextFilteringContextGameContent = 1 UMETA(DisplayName = "Game Content"),
	TextFilteringContextChat = 2 UMETA(DisplayName = "Chat"),
	TextFilteringContextName = 3 UMETA(DisplayName = "Name"),
};

UENUM(BlueprintType)
enum ESSK_WorkshopFileType
{
	WorkshopFileTypeCommunity = 0 UMETA(DisplayName = "Community"),
	WorkshopFileTypeMicrotransaction = 1 UMETA(DisplayName = "Microtransaction"),
	WorkshopFileTypeCollection = 2 UMETA(DisplayName = "Collection"),
	WorkshopFileTypeArt = 3 UMETA(DisplayName = "Art"),
	WorkshopFileTypeVideo = 4 UMETA(DisplayName = "Video"),
	WorkshopFileTypeScreenshot = 5 UMETA(DisplayName = "Screenshot"),
	WorkshopFileTypeGame = 6 UMETA(DisplayName = "Game"),
	WorkshopFileTypeSoftware = 7 UMETA(DisplayName = "Software"),
	WorkshopFileTypeConcept = 8 UMETA(DisplayName = "Concept"),
	WorkshopFileTypeWebGuide = 9 UMETA(DisplayName = "Web Guide"),
	WorkshopFileTypeIntegratedGuide = 10 UMETA(DisplayName = "Integrated Guide"),
	WorkshopFileTypeMerch = 11 UMETA(DisplayName = "Merch"),
	WorkshopFileTypeControllerBinding = 12 UMETA(DisplayName = "Controller Binding"),
	WorkshopFileTypeSteamworksAccessInvite = 13 UMETA(DisplayName = "Steamworks Access Invite"),
	WorkshopFileTypeSteamVideo = 14 UMETA(DisplayName = "Steam Video"),
	WorkshopFileTypeGameManagedItem = 15 UMETA(DisplayName = "Game Managed Item"),
	WorkshopFileTypeMax = 16 UMETA(DisplayName = "Max"),
};

UENUM(BlueprintType)
enum ESSK_VRScreenshotType
{
	VRScreenshotType_None = 0 UMETA(DisplayName = "None"),
	VRScreenshotType_Mono = 1 UMETA(DisplayName = "Mono"),
	VRScreenshotType_Stereo = 2 UMETA(DisplayName = "Stereo"),
	VRScreenshotType_MonoCubemap = 3 UMETA(DisplayName = "Mono Cubemap"),
	VRScreenshotType_MonoPanorama = 4 UMETA(DisplayName = "Mono Panorama"),
	VRScreenshotType_StereoPanorama = 5 UMETA(DisplayName = "Stereo Panorama"),
};

USTRUCT(BlueprintType)
struct FSSK_ScreenshotHandle
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	int32 Result;

	FSSK_ScreenshotHandle()
	{
		Result = 0;
	}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	FSSK_ScreenshotHandle(ScreenshotHandle ScreenshotHandle)
	{
		Result = ScreenshotHandle;
	}
	ScreenshotHandle GetScreenshotHandle() const
	{
		return Result;
	}
#endif
};

UENUM(BlueprintType)
enum ESSK_ItemPreviewType
{
	ItemPreviewType_Image = 0 UMETA(DisplayName = "Image"),
	ItemPreviewType_YouTubeVideo = 1 UMETA(DisplayName = "YouTube Video"),
	ItemPreviewType_Sketchfab = 2 UMETA(DisplayName = "Sketchfab"),
	ItemPreviewType_EnvironmentMap_HorizontalCross = 3 UMETA(DisplayName = "Environment Map Horizontal Cross"),
	ItemPreviewType_EnvironmentMap_LatLong = 4 UMETA(DisplayName = "Environment Map Lat Long"),
	ItemPreviewType_ReservedMax = 255 UMETA(DisplayName = "Reserved Max"),
};

UENUM(BlueprintType)
enum ESSK_ItemState
{
	ItemStateNone = 0 UMETA(DisplayName = "None"),
	ItemStateSubscribed = 1 UMETA(DisplayName = "Subscribed"),
	ItemStateLegacyItem = 2 UMETA(DisplayName = "Legacy Item"),
	ItemStateInstalled = 4 UMETA(DisplayName = "Installed"),
	ItemStateNeedsUpdate = 8 UMETA(DisplayName = "Needs Update"),
	ItemStateDownloading = 16 UMETA(DisplayName = "Downloading"),
	ItemStateDownloadPending = 32 UMETA(DisplayName = "Download Pending"),
};

UENUM(BlueprintType)
enum ESSK_ItemStatistic
{
	ItemStatistic_NumSubscriptions = 0 UMETA(DisplayName = "Num Subscriptions"),
	ItemStatistic_NumFavorites = 1 UMETA(DisplayName = "Num Favorites"),
	ItemStatistic_NumFollowers = 2 UMETA(DisplayName = "Num Followers"),
	ItemStatistic_NumUniqueSubscriptions = 3 UMETA(DisplayName = "Num Unique Subscriptions"),
	ItemStatistic_NumUniqueFavorites = 4 UMETA(DisplayName = "Num Unique Favorites"),
	ItemStatistic_NumUniqueFollowers = 5 UMETA(DisplayName = "Num Unique Followers"),
	ItemStatistic_NumUniqueWebsiteViews = 6 UMETA(DisplayName = "Num Unique Website Views"),
	ItemStatistic_ReportScore = 7 UMETA(DisplayName = "Report Score"),
	ItemStatistic_NumSecondsPlayed = 8 UMETA(DisplayName = "Num Seconds Played"),
	ItemStatistic_NumPlaytimeSessions = 9 UMETA(DisplayName = "Num Playtime Sessions"),
	ItemStatistic_NumComments = 10 UMETA(DisplayName = "Num Comments"),
	ItemStatistic_NumSecondsPlayedDuringTimePeriod = 11 UMETA(DisplayName = "Num Seconds Played During Time Period"),
	ItemStatistic_NumPlaytimeSessionsDuringTimePeriod = 12 UMETA(DisplayName = "Num Playtime Sessions During Time Period"),
};

UENUM(BlueprintType)
enum ESSK_ItemUpdateStatus
{
	ItemUpdateStatusInvalid = 0 UMETA(DisplayName = "Invalid"),
	ItemUpdateStatusPreparingConfig = 1 UMETA(DisplayName = "Preparing Config"),
	ItemUpdateStatusPreparingContent = 2 UMETA(DisplayName = "Preparing Content"),
	ItemUpdateStatusUploadingContent = 3 UMETA(DisplayName = "Uploading Content"),
	ItemUpdateStatusUploadingPreviewFile = 4 UMETA(DisplayName = "Uploading Preview File"),
	ItemUpdateStatusCommittingChanges = 5 UMETA(DisplayName = "Committing Changes"),
};

UENUM(BlueprintType)
enum ESSK_UGCMatchingUGCType
{
	UGCMatchingUGCType_Items = 0 UMETA(DisplayName = "Items"),
	UGCMatchingUGCType_Items_Mtx = 1 UMETA(DisplayName = "Items Mtx"),
	UGCMatchingUGCType_Items_ReadyToUse = 2 UMETA(DisplayName = "Items Ready To Use"),
	UGCMatchingUGCType_Collections = 3 UMETA(DisplayName = "Collections"),
	UGCMatchingUGCType_Artwork = 4 UMETA(DisplayName = "Artwork"),
	UGCMatchingUGCType_Videos = 5 UMETA(DisplayName = "Videos"),
	UGCMatchingUGCType_Screenshots = 6 UMETA(DisplayName = "Screenshots"),
	UGCMatchingUGCType_AllGuides = 7 UMETA(DisplayName = "All Guides"),
	UGCMatchingUGCType_WebGuides = 8 UMETA(DisplayName = "Web Guides"),
	UGCMatchingUGCType_IntegratedGuides = 9 UMETA(DisplayName = "Integrated Guides"),
	UGCMatchingUGCType_UsableInGame = 10 UMETA(DisplayName = "Usable In Game"),
	UGCMatchingUGCType_ControllerBindings = 11 UMETA(DisplayName = "Controller Bindings"),
	UGCMatchingUGCType_GameManagedItems = 12 UMETA(DisplayName = "Game Managed Items"),
	UGCMatchingUGCType_All = -1 UMETA(DisplayName = "All"),
};

UENUM(BlueprintType)
enum ESSK_UGCQuery
{
	UGCQuery_RankedByVote = 0 UMETA(DisplayName = "Ranked By Vote"),
	UGCQuery_RankedByPublicationDate = 1 UMETA(DisplayName = "Ranked By Publication Date"),
	UGCQuery_AcceptedForGameRankedByAcceptanceDate = 2 UMETA(DisplayName = "Accepted For Game Ranked By Acceptance Date"),
	UGCQuery_RankedByTrend = 3 UMETA(DisplayName = "Ranked By Trend"),
	UGCQuery_FavoritedByFriendsRankedByPublicationDate = 4 UMETA(DisplayName = "Favorited By Friends Ranked By Publication Date"),
	UGCQuery_CreatedByFriendsRankedByPublicationDate = 5 UMETA(DisplayName = "Created By Friends Ranked By Publication Date"),
	UGCQuery_RankedByNumTimesReported = 6 UMETA(DisplayName = "Ranked By Num Times Reported"),
	UGCQuery_CreatedByFollowedUsersRankedByPublicationDate = 7 UMETA(DisplayName = "Created By Followed Users Ranked By Publication Date"),
	UGCQuery_NotYetRated = 8 UMETA(DisplayName = "Not Yet Rated"),
	UGCQuery_RankedByTotalVotesAsc = 9 UMETA(DisplayName = "Ranked By Total Votes Asc"),
	UGCQuery_RankedByVotesUp = 10 UMETA(DisplayName = "Ranked By Votes Up"),
	UGCQuery_RankedByTextSearch = 11 UMETA(DisplayName = "Ranked By Text Search"),
	UGCQuery_RankedByTotalUniqueSubscriptions = 12 UMETA(DisplayName = "Ranked By Total Unique Subscriptions"),
	UGCQuery_RankedByPlaytimeTrend = 13 UMETA(DisplayName = "Ranked By Playtime Trend"),
	UGCQuery_RankedByTotalPlaytime = 14 UMETA(DisplayName = "Ranked By Total Playtime"),
	UGCQuery_RankedByAveragePlaytimeTrend = 15 UMETA(DisplayName = "Ranked By Average Playtime Trend"),
	UGCQuery_RankedByLifetimeAveragePlaytime = 16 UMETA(DisplayName = "Ranked By Lifetime Average Playtime"),
	UGCQuery_RankedByPlaytimeSessionsTrend = 17 UMETA(DisplayName = "Ranked By Playtime Sessions Trend"),
	UGCQuery_RankedByLifetimePlaytimeSessions = 18 UMETA(DisplayName = "Ranked By Lifetime Playtime Sessions"),
	UGCQuery_RankedByLastUpdatedDate = 19 UMETA(DisplayName = "Ranked By Last Updated Date"),
};

UENUM(BlueprintType)
enum ESSK_UserUGCList
{
	UserUGCList_Published = 0 UMETA(DisplayName = "Published"),
	UserUGCList_VotedOn = 1 UMETA(DisplayName = "Voted On"),
	UserUGCList_VotedUp = 2 UMETA(DisplayName = "Voted Up"),
	UserUGCList_VotedDown = 3 UMETA(DisplayName = "Voted Down"),
	UserUGCList_WillVoteLater = 4 UMETA(DisplayName = "Will Vote Later"),
	UserUGCList_Favorited = 5 UMETA(DisplayName = "Favorited"),
	UserUGCList_Subscribed = 6 UMETA(DisplayName = "Subscribed"),
	UserUGCList_UsedOrPlayed = 7 UMETA(DisplayName = "Used Or Played"),
	UserUGCList_Followed = 8 UMETA(DisplayName = "Followed"),
};

UENUM(BlueprintType)
enum ESSK_UserUGCListSortOrder
{
	UserUGCListSortOrder_CreationOrderDesc = 0 UMETA(DisplayName = "Creation Order Desc"),
	UserUGCListSortOrder_CreationOrderAsc = 1 UMETA(DisplayName = "Creation Order Asc"),
	UserUGCListSortOrder_TitleAsc = 2 UMETA(DisplayName = "Title Asc"),
	UserUGCListSortOrder_LastUpdatedDesc = 3 UMETA(DisplayName = "Last Updated Desc"),
	UserUGCListSortOrder_SubscriptionDateDesc = 4 UMETA(DisplayName = "Subscription Date Desc"),
	UserUGCListSortOrder_VoteScoreDesc = 5 UMETA(DisplayName = "Vote Score Desc"),
	UserUGCListSortOrder_ForModeration = 6 UMETA(DisplayName = "For Moderation"),
};

UENUM(BlueprintType)
enum ESSK_UGCContentDescriptorID
{
	UserUGCListSortOrder_None = 0 UMETA(DisplayName = "None"),
	UGCContentDescriptor_NudityOrSexualContent = 1 UMETA(DisplayName = "Nudity Or Sexual Content"),
	UGCContentDescriptor_FrequentViolenceOrGore = 2 UMETA(DisplayName = "Frequent Violence Or Gore"),
	UGCContentDescriptor_AdultOnlySexualContent = 3 UMETA(DisplayName = "Adult Only Sexual Content"),
	UGCContentDescriptor_GratuitousSexualContent = 4 UMETA(DisplayName = "Gratuitous Sexual Content"),
	UGCContentDescriptor_AnyMatureContent = 5 UMETA(DisplayName = "Any Mature Content"),
};

USTRUCT(BlueprintType)
struct FSSK_UGCQueryHandle
{
	GENERATED_BODY()
	
	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	int64 Result;

	FSSK_UGCQueryHandle()
	{
		Result = 0;
	}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	FSSK_UGCQueryHandle(UGCQueryHandle_t UGCQueryHandle)
	{
		Result = UGCQueryHandle;
	}
	UGCQueryHandle_t GetUGCQueryHandle() const
	{
		return Result;
	}
#endif
};

USTRUCT(BlueprintType)
struct FSSK_UGCUpdateHandle
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	int64 Result;

	FSSK_UGCUpdateHandle()
	{
		Result = 0;
	}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	FSSK_UGCUpdateHandle(UGCUpdateHandle_t UGCUpdateHandle)
	{
		Result = UGCUpdateHandle;
	}
	UGCUpdateHandle_t GetUGCUpdateHandle() const
	{
		return Result;
	}
#endif
};


USTRUCT(BlueprintType)
struct FSSK_SteamUGCDetails
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	FSSK_PublishedFileId PublishedFileId = FSSK_PublishedFileId();

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	TEnumAsByte<ESSK_Result> Result = ESSK_Result::ResultFail;
	
	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
    TEnumAsByte<ESSK_WorkshopFileType> FileType = ESSK_WorkshopFileType::WorkshopFileTypeCommunity;
	
	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	FSSK_SteamId Owner = FSSK_SteamId();

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	FSSK_AppId CreatorAppID = FSSK_AppId();

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	FSSK_AppId ConsumerAppID = FSSK_AppId();

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	FString Title = "";

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	FString Description = "";

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	int32 TimeCreate = 0;

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	int32 TimeUpdated = 0;
	
	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	int32 TimeAddedToUserList = 0;

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	TEnumAsByte<ESSK_RemoteStoragePublishedFileVisibility> Visibility = ESSK_RemoteStoragePublishedFileVisibility::ERemoteStoragePublishedFileVisibilityUnlisted;

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	bool bBanned = false;

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	bool bAcceptedForUse = false;

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	bool bTagsTruncated = false;

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	FString Tags = "";

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	FSSK_UGCHandle File;

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	FSSK_UGCHandle PreviewFile;

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	FString FileName = "";

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	int32 FileSize = 0;

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	int32 PreviewFileSize = 0;

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	FString URL = "";

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	int32 VotesUp = 0;

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	int32 VotesDown = 0;

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	float Score = 0;

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	int32 NumChildren = 0;

	FSSK_SteamUGCDetails()
	{
		PublishedFileId = FSSK_PublishedFileId();
		Result = ESSK_Result::ResultFail;
        FileType = ESSK_WorkshopFileType::WorkshopFileTypeCommunity;
		Owner = FSSK_SteamId();
		CreatorAppID = FSSK_AppId();
		ConsumerAppID = FSSK_AppId();
		Title = "";
		Description = "";
		TimeCreate = 0;
		TimeUpdated = 0;
		TimeAddedToUserList = 0;
		Visibility = ESSK_RemoteStoragePublishedFileVisibility::ERemoteStoragePublishedFileVisibilityUnlisted;
		bBanned = false;
		bAcceptedForUse = false;
		bTagsTruncated = false;
		Tags = "";
		File = FSSK_UGCHandle();
		PreviewFile = FSSK_UGCHandle();
		FileName = "";
		FileSize = 0;
		PreviewFileSize = 0;
		URL = "";
		VotesUp = 0;
		VotesDown = 0;
		Score = 0;
		NumChildren = 0;
	}
	
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	FSSK_SteamUGCDetails (SteamUGCDetails_t SteamUGCDetails)
	{
		PublishedFileId = SteamUGCDetails.m_nPublishedFileId;
		Result = static_cast<ESSK_Result>(SteamUGCDetails.m_eResult);
		FileType = static_cast<ESSK_WorkshopFileType>(SteamUGCDetails.m_eFileType);
		Owner = SteamUGCDetails.m_ulSteamIDOwner;
		CreatorAppID = SteamUGCDetails.m_nCreatorAppID;
		ConsumerAppID = SteamUGCDetails.m_nConsumerAppID;
		Title = SteamUGCDetails.m_rgchTitle;
		Description = SteamUGCDetails.m_rgchDescription;
		TimeCreate = SteamUGCDetails.m_rtimeCreated;
		TimeUpdated = SteamUGCDetails.m_rtimeUpdated;
		TimeAddedToUserList = SteamUGCDetails.m_rtimeAddedToUserList;
		Visibility = static_cast<ESSK_RemoteStoragePublishedFileVisibility>(SteamUGCDetails.m_eVisibility);
		bBanned = SteamUGCDetails.m_bBanned;
		bAcceptedForUse = SteamUGCDetails.m_bAcceptedForUse;
		bTagsTruncated = SteamUGCDetails.m_bTagsTruncated;
		Tags = SteamUGCDetails.m_rgchTags;
		File = SteamUGCDetails.m_hFile;
		PreviewFile = SteamUGCDetails.m_hPreviewFile;
		FileName = SteamUGCDetails.m_pchFileName;
		FileSize = SteamUGCDetails.m_nFileSize;
		PreviewFileSize = SteamUGCDetails.m_nPreviewFileSize;
		URL = SteamUGCDetails.m_rgchURL;
		VotesUp = SteamUGCDetails.m_unVotesUp;
		VotesDown = SteamUGCDetails.m_unVotesDown;
		Score = SteamUGCDetails.m_flScore;
		NumChildren = SteamUGCDetails.m_unNumChildren;
	}
#endif
};

USTRUCT(BlueprintType)
struct FSSK_SteamLeaderboardEntries
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	int64 Result = 0;

	FSSK_SteamLeaderboardEntries()
	{
		Result = 0;
	}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	FSSK_SteamLeaderboardEntries(SteamLeaderboardEntries_t SteamLeaderboardEntries)
	{
		Result = SteamLeaderboardEntries;
	}
#endif	
};

USTRUCT(BlueprintType)
struct FSSK_SteamLeaderboard
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Steam Subsystem Kit")
	int64 Result = 0;

	FSSK_SteamLeaderboard()
	{
		Result = 0;
	}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	FSSK_SteamLeaderboard(SteamLeaderboard_t SteamLeaderboard)
	{
		Result = SteamLeaderboard;
	}
#endif
};


UENUM(BlueprintType)
enum ESSK_Universe
{
	UniverseInvalid = 0 UMETA(DisplayName = "Invalid"),
	UniversePublic = 1 UMETA(DisplayName = "Public"),
	UniverseBeta = 2 UMETA(DisplayName = "Beta"),
	UniverseInternal = 3 UMETA(DisplayName = "Internal"),
	UniverseDev = 4 UMETA(DisplayName = "Dev"),
	UniverseMax UMETA(DisplayName = "Max"),
};


USTRUCT(BlueprintType)
struct FSSK_PartyBeaconID
{
	GENERATED_BODY()

	int64 Result = 0;

	FSSK_PartyBeaconID()
	{
		Result = 0;
	}
	FSSK_PartyBeaconID(int64 PartyBeaconID)
	{
		Result = PartyBeaconID;
	}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	FSSK_PartyBeaconID(PartyBeaconID_t PartyBeaconID)
	{
		Result = PartyBeaconID;
	}

	PartyBeaconID_t GetPartyBeaconID() const
	{
		return Result;
	}
#endif
};


USTRUCT(BlueprintType)
struct FSSK_GameID
{
	GENERATED_BODY()

	int64 Result = 0;

	FSSK_GameID()
	{
		Result = 0;
	}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	FSSK_GameID(CGameID GameID)
	{
		Result = *GameID.GetUint64Ptr();
	}

	CGameID GetGameID() const
	{
		CGameID LocalId;
		LocalId.Set(Result);
		return LocalId;
	}
#endif
};

UENUM(BlueprintType)
enum ESSK_FriendFlags
{
	FriendFlagNone = 0x00 UMETA(DisplayName = "None"),
	FriendFlagBlocked = 0x01 UMETA(DisplayName = "Blocked"),
	FriendFlagFriendshipRequested = 0x02 UMETA(DisplayName = "Friendship Requested"),
	FriendFlagImmediate = 0x04 UMETA(DisplayName = "Immediate"),
	FriendFlagClanMember = 0x08 UMETA(DisplayName = "Clan Member"),
	FriendFlagOnGameServer = 0x10 UMETA(DisplayName = "On Game Server"),
	FriendFlagRequestingFriendship = 0x80 UMETA(DisplayName = "Requesting Friendship"),
	FriendFlagRequestingInfo = 0x100 UMETA(DisplayName = "Requesting Info"),
	FriendFlagIgnored = 0x200 UMETA(DisplayName = "Ignored"),
	FriendFlagIgnoredFriend = 0x400 UMETA(DisplayName = "Ignored Friend"),
	FriendFlagSuggested = 0x800 UMETA(DisplayName = "Suggested"),
	FriendFlagChatMember = 0x1000 UMETA(DisplayName = "Chat Member"),
	FriendFlagFlagAll = 0xFFFF UMETA(DisplayName = "Flag All"),
};

UENUM(BlueprintType)
enum ESSK_EGamepadTextInputLineMode
{
	ESSK_EGamepadTextInputLineModeSingleLine = 0 UMETA(DisplayName = "Single Line"),
	ESSK_EGamepadTextInputLineModeMultipleLines = 1 UMETA(DisplayName = "Multiple Lines"),
};

UENUM(BlueprintType)
enum ESSK_EGamepadTextInputMode
{
	ESSK_EGamepadTextInputModeNormal = 0 UMETA(DisplayName = "Normal"),
	ESSK_EGamepadTextInputModePassword = 1 UMETA(DisplayName = "Password"),
};

UENUM(BlueprintType)
enum ESSK_EFloatingGamepadTextInputMode
{
	//Enter dismisses the keyboard
	ESSK_EFloatingGamepadTextInputModeModeSingleLine = 0 UMETA(DisplayName = "Single Line"),
	//User needs to explicitly dismiss the keyboard
	ESSK_EFloatingGamepadTextInputModeModeMultipleLines = 1 UMETA(DisplayName = "Multiple Lines"),
	//Keyboard is displayed in a special mode that makes it easier to enter emails
	ESSK_EFloatingGamepadTextInputModeModeEmail = 2 UMETA(DisplayName = "Email"),
	//Numeric keypad is shown
	ESSK_EFloatingGamepadTextInputModeModeNumeric = 3 UMETA(DisplayName = "Numeric"),
};

UENUM(BlueprintType)
enum ESSK_ECommunityProfileItemType
{
	ESSK_ECommunityProfileItemType_AnimatedAvatar = 0 UMETA(DisplayName = "Animated avatar image (GIF)"),
	ESSK_ECommunityProfileItemType_AvatarFrame = 1 UMETA(DisplayName = "Avatar frame (may or may not be an animated PNG)"),
	ESSK_ECommunityProfileItemType_ProfileModifier = 2 UMETA(DisplayName = "Special profile modifier item, like Seasonal Profile or Artist Profile"),
	ESSK_ECommunityProfileItemType_ProfileBackground = 3 UMETA(DisplayName = "Profile background image or movie"),
	ESSK_ECommunityProfileItemType_MiniProfileBackground = 4 UMETA(DisplayName = "Background image or movie for the hover flyout for a user"),
};

UENUM(BlueprintType)
enum ESSK_ECommunityProfileItemProperty
{
	ESSK_ECommunityProfileItemProperty_ImageSmall = 0 UMETA(DisplayName = "URL to the small or animated version of the image"),
	ESSK_ECommunityProfileItemProperty_ImageLarge = 1 UMETA(DisplayName = "URL to the large or static version of the image"),
	ESSK_ECommunityProfileItemProperty_InternalName = 2 UMETA(DisplayName = "Internal name entered on the partner site (for debugging)"),
	ESSK_ECommunityProfileItemProperty_Title = 3 UMETA(DisplayName = "Localized name of the item"),
	ESSK_ECommunityProfileItemProperty_Description = 4 UMETA(DisplayName = "Localized description of the item"),
	ESSK_ECommunityProfileItemProperty_AppID = 5 UMETA(DisplayName = "AppID of the item (unsigned integer)"),
	ESSK_ECommunityProfileItemProperty_TypeID = 6 UMETA(DisplayName = "Type id of the item, unique to the appid (unsigned integer)"),
	ESSK_ECommunityProfileItemProperty_Class = 7 UMETA(DisplayName = "Class or type of item (internal value, unsigned integer)"),
	ESSK_ECommunityProfileItemProperty_MovieWebM = 8 UMETA(DisplayName = "URL to the webm video file"),
	ESSK_ECommunityProfileItemProperty_MovieMP4 = 9 UMETA(DisplayName = "URL to the mp4 video file"),
	ESSK_ECommunityProfileItemProperty_MovieWebMSmall = 10 UMETA(DisplayName = "URL to the small webm video file"),
	ESSK_ECommunityProfileItemProperty_MovieMP4Small = 11 UMETA(DisplayName = "URL to the small mp4 video file"),
};


USTRUCT(BlueprintType)
struct FSSK_InputActionSetHandle
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	int64 Result = 0;

	FSSK_InputActionSetHandle()
	{
		Result = 0;
	}
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	FSSK_InputActionSetHandle(InputActionSetHandle_t InputActionSetHandle)
	{
		Result = InputActionSetHandle;
	}
#endif
};

USTRUCT(BlueprintType)
struct FSSK_InputDigitalActionHandle
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	int64 Result = 0;

	FSSK_InputDigitalActionHandle()
	{
		Result = 0;
	}
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	FSSK_InputDigitalActionHandle(InputDigitalActionHandle_t InputDigitalActionHandle)
	{
		Result = InputDigitalActionHandle;
	}
#endif
};

USTRUCT(BlueprintType)
struct FSSK_InputAnalogActionHandle
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	int64 Result = 0;

	FSSK_InputAnalogActionHandle()
	{
		Result = 0;
	}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	FSSK_InputAnalogActionHandle(InputAnalogActionHandle_t InputAnalogActionHandle)
	{
		Result = InputAnalogActionHandle;
	}
#endif
};

USTRUCT(BlueprintType)
struct FSSK_InputHandle
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	int64 Result = 0;

	FSSK_InputHandle()
	{
		Result = 0;
	}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	FSSK_InputHandle(InputHandle_t InputHandle)
	{
		Result = InputHandle;
	}
#endif
};

UENUM(BlueprintType)
enum ESSK_InputSourceMode
{
	ESSK_InputSourceMode_None = 0 UMETA(DisplayName = "None"),
	  ESSK_InputSourceMode_Dpad UMETA(DisplayName = "Dpad"),
	   ESSK_InputSourceMode_Buttons UMETA(DisplayName = "Buttons"),
	   ESSK_InputSourceMode_FourButtons UMETA(DisplayName = "Four Buttons"),
	   ESSK_InputSourceMode_AbsoluteMouse UMETA(DisplayName = "Absolute Mouse"),
	   ESSK_InputSourceMode_RelativeMouse UMETA(DisplayName = "Relative Mouse"),
	   ESSK_InputSourceMode_JoystickMove UMETA(DisplayName = "Joystick Move"),
	   ESSK_InputSourceMode_JoystickMouse UMETA(DisplayName = "Joystick Mouse"),
	   ESSK_InputSourceMode_JoystickCamera UMETA(DisplayName = "Joystick Camera"),
	   ESSK_InputSourceMode_ScrollWheel UMETA(DisplayName = "Scroll Wheel"),
	   ESSK_InputSourceMode_Trigger UMETA(DisplayName = "Trigger"),
	   ESSK_InputSourceMode_TouchMenu UMETA(DisplayName = "Touch Menu"),
	   ESSK_InputSourceMode_MouseJoystick UMETA(DisplayName = "Mouse Joystick"),
	   ESSK_InputSourceMode_MouseRegion UMETA(DisplayName = "Mouse Region"),
	   ESSK_InputSourceMode_RadialMenu UMETA(DisplayName = "Radial Menu"),
	   ESSK_InputSourceMode_SingleButton UMETA(DisplayName = "Single Button"),
	   ESSK_InputSourceMode_Switches UMETA(DisplayName = "Switches")
};

USTRUCT(BlueprintType)
struct FSSK_InputAnalogActionData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	TEnumAsByte<ESSK_InputSourceMode> Mode = ESSK_InputSourceMode::ESSK_InputSourceMode_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	float X = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	float Y = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	bool bActive = false;

	FSSK_InputAnalogActionData()
	{
		Mode = ESSK_InputSourceMode::ESSK_InputSourceMode_None;
		X = 0.0f;
		Y = 0.0f;
		bActive = false;
	}
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	FSSK_InputAnalogActionData(InputAnalogActionData_t AnalogActionData)
	{
		Mode = static_cast<ESSK_InputSourceMode>(AnalogActionData.eMode);
		X = AnalogActionData.x;
		Y = AnalogActionData.y;
		bActive = AnalogActionData.bActive;
	}
#endif
};

USTRUCT(BlueprintType)
struct FSSK_InputDigitalActionData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	bool bActive = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	bool bState = false;

	FSSK_InputDigitalActionData()
	{
		bActive = false;
		bState = false;
	}
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	FSSK_InputDigitalActionData(InputDigitalActionData_t DigitalActionData)
	{
		bActive = DigitalActionData.bActive;
		bState = DigitalActionData.bState;
	}
#endif
};

UENUM(BlueprintType)
enum ESSK_SteamInputType
{
	ESSK_SteamInputType_Unknown,
	ESSK_SteamInputType_SteamController,
	ESSK_SteamInputType_XBox360Controller,
	ESSK_SteamInputType_XBoxOneController,
	ESSK_SteamInputType_GenericGamepad,		// DirectInput controllers
	ESSK_SteamInputType_PS4Controller,
	ESSK_SteamInputType_AppleMFiController,	// Unused
	ESSK_SteamInputType_AndroidController,	// Unused
	ESSK_SteamInputType_SwitchJoyConPair,		// Unused
	ESSK_SteamInputType_SwitchJoyConSingle,	// Unused
	ESSK_SteamInputType_SwitchProController,
	ESSK_SteamInputType_MobileTouch,			// Steam Link App On-screen Virtual Controller
	ESSK_SteamInputType_PS3Controller,		// Currently uses PS4 Origins
	ESSK_SteamInputType_PS5Controller,		// Added in SDK 151
	ESSK_SteamInputType_SteamDeckController,	// Added in SDK 153
	ESSK_SteamInputType_Count,
	ESSK_SteamInputType_MaximumPossibleValue = 255,
};

USTRUCT(BlueprintType)
struct FSSK_InputMotionData
{
	GENERATED_BODY()

	// Sensor-fused absolute rotation; will drift in heading toward average
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	float rotQuatX;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	float rotQuatY;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	float rotQuatZ;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	float rotQuatW;

	// Positional acceleration
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	float posAccelX;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	float posAccelY;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	float posAccelZ;

	// Angular velocity
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	float rotVelX;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	float rotVelY;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	float rotVelZ;

	FSSK_InputMotionData()
	{
		rotQuatX = 0.0f;
		rotQuatY = 0.0f;
		rotQuatZ = 0.0f;
		rotQuatW = 0.0f;
		posAccelX = 0.0f;
		posAccelY = 0.0f;
		posAccelZ = 0.0f;
		rotVelX = 0.0f;
		rotVelY = 0.0f;
		rotVelZ = 0.0f;
	}
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	FSSK_InputMotionData(InputMotionData_t MotionData)
	{
		rotQuatX = MotionData.rotQuatX;
		rotQuatY = MotionData.rotQuatY;
		rotQuatZ = MotionData.rotQuatZ;
		rotQuatW = MotionData.rotQuatW;
		posAccelX = MotionData.posAccelX;
		posAccelY = MotionData.posAccelY;
		posAccelZ = MotionData.posAccelZ;
		rotVelX = MotionData.rotVelX;
		rotVelY = MotionData.rotVelY;
		rotVelZ = MotionData.rotVelZ;
	}
#endif
};

UENUM(BlueprintType)
enum ESSK_InputActionOrigin
{
	// Steam Controller
	ESSK_InputActionOrigin_None,
	ESSK_InputActionOrigin_SteamController_A,
	ESSK_InputActionOrigin_SteamController_B,
	ESSK_InputActionOrigin_SteamController_X,
	ESSK_InputActionOrigin_SteamController_Y,
	ESSK_InputActionOrigin_SteamController_LeftBumper,
	ESSK_InputActionOrigin_SteamController_RightBumper,
	ESSK_InputActionOrigin_SteamController_LeftGrip,
	ESSK_InputActionOrigin_SteamController_RightGrip,
	ESSK_InputActionOrigin_SteamController_Start,
	ESSK_InputActionOrigin_SteamController_Back,
	ESSK_InputActionOrigin_SteamController_LeftPad_Touch,
	ESSK_InputActionOrigin_SteamController_LeftPad_Swipe,
	ESSK_InputActionOrigin_SteamController_LeftPad_Click,
	ESSK_InputActionOrigin_SteamController_LeftPad_DPadNorth,
	ESSK_InputActionOrigin_SteamController_LeftPad_DPadSouth,
	ESSK_InputActionOrigin_SteamController_LeftPad_DPadWest,
	ESSK_InputActionOrigin_SteamController_LeftPad_DPadEast,
	ESSK_InputActionOrigin_SteamController_RightPad_Touch,
	ESSK_InputActionOrigin_SteamController_RightPad_Swipe,
	ESSK_InputActionOrigin_SteamController_RightPad_Click,
	ESSK_InputActionOrigin_SteamController_RightPad_DPadNorth,
	ESSK_InputActionOrigin_SteamController_RightPad_DPadSouth,
	ESSK_InputActionOrigin_SteamController_RightPad_DPadWest,
	ESSK_InputActionOrigin_SteamController_RightPad_DPadEast,
	ESSK_InputActionOrigin_SteamController_LeftTrigger_Pull,
	ESSK_InputActionOrigin_SteamController_LeftTrigger_Click,
	ESSK_InputActionOrigin_SteamController_RightTrigger_Pull,
	ESSK_InputActionOrigin_SteamController_RightTrigger_Click,
	ESSK_InputActionOrigin_SteamController_LeftStick_Move,
	ESSK_InputActionOrigin_SteamController_LeftStick_Click,
	ESSK_InputActionOrigin_SteamController_LeftStick_DPadNorth,
	ESSK_InputActionOrigin_SteamController_LeftStick_DPadSouth,
	ESSK_InputActionOrigin_SteamController_LeftStick_DPadWest,
	ESSK_InputActionOrigin_SteamController_LeftStick_DPadEast,
	ESSK_InputActionOrigin_SteamController_Gyro_Move,
	ESSK_InputActionOrigin_SteamController_Gyro_Pitch,
	ESSK_InputActionOrigin_SteamController_Gyro_Yaw,
	ESSK_InputActionOrigin_SteamController_Gyro_Roll,
	ESSK_InputActionOrigin_SteamController_Reserved0,
	ESSK_InputActionOrigin_SteamController_Reserved1,
	ESSK_InputActionOrigin_SteamController_Reserved2,
	ESSK_InputActionOrigin_SteamController_Reserved3,
	ESSK_InputActionOrigin_SteamController_Reserved4,
	ESSK_InputActionOrigin_SteamController_Reserved5,
	ESSK_InputActionOrigin_SteamController_Reserved6,
	ESSK_InputActionOrigin_SteamController_Reserved7,
	ESSK_InputActionOrigin_SteamController_Reserved8,
	ESSK_InputActionOrigin_SteamController_Reserved9,
	ESSK_InputActionOrigin_SteamController_Reserved10,
	
	// PS4 Dual Shock
	ESSK_InputActionOrigin_PS4_X,
	ESSK_InputActionOrigin_PS4_Circle,
	ESSK_InputActionOrigin_PS4_Triangle,
	ESSK_InputActionOrigin_PS4_Square,
	ESSK_InputActionOrigin_PS4_LeftBumper,
	ESSK_InputActionOrigin_PS4_RightBumper,
	ESSK_InputActionOrigin_PS4_Options,	//Start
	ESSK_InputActionOrigin_PS4_Share,		//Back
	ESSK_InputActionOrigin_PS4_LeftPad_Touch,
	ESSK_InputActionOrigin_PS4_LeftPad_Swipe,
	ESSK_InputActionOrigin_PS4_LeftPad_Click,
	ESSK_InputActionOrigin_PS4_LeftPad_DPadNorth,
	ESSK_InputActionOrigin_PS4_LeftPad_DPadSouth,
	ESSK_InputActionOrigin_PS4_LeftPad_DPadWest,
	ESSK_InputActionOrigin_PS4_LeftPad_DPadEast,
	ESSK_InputActionOrigin_PS4_RightPad_Touch,
	ESSK_InputActionOrigin_PS4_RightPad_Swipe,
	ESSK_InputActionOrigin_PS4_RightPad_Click,
	ESSK_InputActionOrigin_PS4_RightPad_DPadNorth,
	ESSK_InputActionOrigin_PS4_RightPad_DPadSouth,
	ESSK_InputActionOrigin_PS4_RightPad_DPadWest,
	ESSK_InputActionOrigin_PS4_RightPad_DPadEast,
	ESSK_InputActionOrigin_PS4_CenterPad_Touch,
	ESSK_InputActionOrigin_PS4_CenterPad_Swipe,
	ESSK_InputActionOrigin_PS4_CenterPad_Click,
	ESSK_InputActionOrigin_PS4_CenterPad_DPadNorth,
	ESSK_InputActionOrigin_PS4_CenterPad_DPadSouth,
	ESSK_InputActionOrigin_PS4_CenterPad_DPadWest,
	ESSK_InputActionOrigin_PS4_CenterPad_DPadEast,
	ESSK_InputActionOrigin_PS4_LeftTrigger_Pull,
	ESSK_InputActionOrigin_PS4_LeftTrigger_Click,
	ESSK_InputActionOrigin_PS4_RightTrigger_Pull,
	ESSK_InputActionOrigin_PS4_RightTrigger_Click,
	ESSK_InputActionOrigin_PS4_LeftStick_Move,
	ESSK_InputActionOrigin_PS4_LeftStick_Click,
	ESSK_InputActionOrigin_PS4_LeftStick_DPadNorth,
	ESSK_InputActionOrigin_PS4_LeftStick_DPadSouth,
	ESSK_InputActionOrigin_PS4_LeftStick_DPadWest,
	ESSK_InputActionOrigin_PS4_LeftStick_DPadEast,
	ESSK_InputActionOrigin_PS4_RightStick_Move,
	ESSK_InputActionOrigin_PS4_RightStick_Click,
	ESSK_InputActionOrigin_PS4_RightStick_DPadNorth,
	ESSK_InputActionOrigin_PS4_RightStick_DPadSouth,
	ESSK_InputActionOrigin_PS4_RightStick_DPadWest,
	ESSK_InputActionOrigin_PS4_RightStick_DPadEast,
	ESSK_InputActionOrigin_PS4_DPad_North,
	ESSK_InputActionOrigin_PS4_DPad_South,
	ESSK_InputActionOrigin_PS4_DPad_West,
	ESSK_InputActionOrigin_PS4_DPad_East,
	ESSK_InputActionOrigin_PS4_Gyro_Move,
	ESSK_InputActionOrigin_PS4_Gyro_Pitch,
	ESSK_InputActionOrigin_PS4_Gyro_Yaw,
	ESSK_InputActionOrigin_PS4_Gyro_Roll,
	ESSK_InputActionOrigin_PS4_DPad_Move,
	ESSK_InputActionOrigin_PS4_Reserved1,
	ESSK_InputActionOrigin_PS4_Reserved2,
	ESSK_InputActionOrigin_PS4_Reserved3,
	ESSK_InputActionOrigin_PS4_Reserved4,
	ESSK_InputActionOrigin_PS4_Reserved5,
	ESSK_InputActionOrigin_PS4_Reserved6,
	ESSK_InputActionOrigin_PS4_Reserved7,
	ESSK_InputActionOrigin_PS4_Reserved8,
	ESSK_InputActionOrigin_PS4_Reserved9,
	ESSK_InputActionOrigin_PS4_Reserved10,

	// XBox One
	ESSK_InputActionOrigin_XBoxOne_A,
	ESSK_InputActionOrigin_XBoxOne_B,
	ESSK_InputActionOrigin_XBoxOne_X,
	ESSK_InputActionOrigin_XBoxOne_Y,
	ESSK_InputActionOrigin_XBoxOne_LeftBumper,
	ESSK_InputActionOrigin_XBoxOne_RightBumper,
	ESSK_InputActionOrigin_XBoxOne_Menu,  //Start
	ESSK_InputActionOrigin_XBoxOne_View,  //Back
	ESSK_InputActionOrigin_XBoxOne_LeftTrigger_Pull,
	ESSK_InputActionOrigin_XBoxOne_LeftTrigger_Click,
	ESSK_InputActionOrigin_XBoxOne_RightTrigger_Pull,
	ESSK_InputActionOrigin_XBoxOne_RightTrigger_Click,
	ESSK_InputActionOrigin_XBoxOne_LeftStick_Move,
	ESSK_InputActionOrigin_XBoxOne_LeftStick_Click,
	ESSK_InputActionOrigin_XBoxOne_LeftStick_DPadNorth,
	ESSK_InputActionOrigin_XBoxOne_LeftStick_DPadSouth,
	ESSK_InputActionOrigin_XBoxOne_LeftStick_DPadWest,
	ESSK_InputActionOrigin_XBoxOne_LeftStick_DPadEast,
	ESSK_InputActionOrigin_XBoxOne_RightStick_Move,
	ESSK_InputActionOrigin_XBoxOne_RightStick_Click,
	ESSK_InputActionOrigin_XBoxOne_RightStick_DPadNorth,
	ESSK_InputActionOrigin_XBoxOne_RightStick_DPadSouth,
	ESSK_InputActionOrigin_XBoxOne_RightStick_DPadWest,
	ESSK_InputActionOrigin_XBoxOne_RightStick_DPadEast,
	ESSK_InputActionOrigin_XBoxOne_DPad_North,
	ESSK_InputActionOrigin_XBoxOne_DPad_South,
	ESSK_InputActionOrigin_XBoxOne_DPad_West,
	ESSK_InputActionOrigin_XBoxOne_DPad_East,
	ESSK_InputActionOrigin_XBoxOne_DPad_Move,
	ESSK_InputActionOrigin_XBoxOne_LeftGrip_Lower,
	ESSK_InputActionOrigin_XBoxOne_LeftGrip_Upper,
	ESSK_InputActionOrigin_XBoxOne_RightGrip_Lower,
	ESSK_InputActionOrigin_XBoxOne_RightGrip_Upper,
	ESSK_InputActionOrigin_XBoxOne_Share, // Xbox Series X controllers only
	ESSK_InputActionOrigin_XBoxOne_Reserved6,
	ESSK_InputActionOrigin_XBoxOne_Reserved7,
	ESSK_InputActionOrigin_XBoxOne_Reserved8,
	ESSK_InputActionOrigin_XBoxOne_Reserved9,
	ESSK_InputActionOrigin_XBoxOne_Reserved10,

	// XBox 360
	ESSK_InputActionOrigin_XBox360_A,
	ESSK_InputActionOrigin_XBox360_B,
	ESSK_InputActionOrigin_XBox360_X,
	ESSK_InputActionOrigin_XBox360_Y,
	ESSK_InputActionOrigin_XBox360_LeftBumper,
	ESSK_InputActionOrigin_XBox360_RightBumper,
	ESSK_InputActionOrigin_XBox360_Start,		//Start
	ESSK_InputActionOrigin_XBox360_Back,		//Back
	ESSK_InputActionOrigin_XBox360_LeftTrigger_Pull,
	ESSK_InputActionOrigin_XBox360_LeftTrigger_Click,
	ESSK_InputActionOrigin_XBox360_RightTrigger_Pull,
	ESSK_InputActionOrigin_XBox360_RightTrigger_Click,
	ESSK_InputActionOrigin_XBox360_LeftStick_Move,
	ESSK_InputActionOrigin_XBox360_LeftStick_Click,
	ESSK_InputActionOrigin_XBox360_LeftStick_DPadNorth,
	ESSK_InputActionOrigin_XBox360_LeftStick_DPadSouth,
	ESSK_InputActionOrigin_XBox360_LeftStick_DPadWest,
	ESSK_InputActionOrigin_XBox360_LeftStick_DPadEast,
	ESSK_InputActionOrigin_XBox360_RightStick_Move,
	ESSK_InputActionOrigin_XBox360_RightStick_Click,
	ESSK_InputActionOrigin_XBox360_RightStick_DPadNorth,
	ESSK_InputActionOrigin_XBox360_RightStick_DPadSouth,
	ESSK_InputActionOrigin_XBox360_RightStick_DPadWest,
	ESSK_InputActionOrigin_XBox360_RightStick_DPadEast,
	ESSK_InputActionOrigin_XBox360_DPad_North,
	ESSK_InputActionOrigin_XBox360_DPad_South,
	ESSK_InputActionOrigin_XBox360_DPad_West,
	ESSK_InputActionOrigin_XBox360_DPad_East,	
	ESSK_InputActionOrigin_XBox360_DPad_Move,
	ESSK_InputActionOrigin_XBox360_Reserved1,
	ESSK_InputActionOrigin_XBox360_Reserved2,
	ESSK_InputActionOrigin_XBox360_Reserved3,
	ESSK_InputActionOrigin_XBox360_Reserved4,
	ESSK_InputActionOrigin_XBox360_Reserved5,
	ESSK_InputActionOrigin_XBox360_Reserved6,
	ESSK_InputActionOrigin_XBox360_Reserved7,
	ESSK_InputActionOrigin_XBox360_Reserved8,
	ESSK_InputActionOrigin_XBox360_Reserved9,
	ESSK_InputActionOrigin_XBox360_Reserved10,


	// Switch - Pro or Joycons used as a single input device.
	// This does not apply to a single joycon
	ESSK_InputActionOrigin_Switch_A,
	ESSK_InputActionOrigin_Switch_B,
	ESSK_InputActionOrigin_Switch_X,
	ESSK_InputActionOrigin_Switch_Y,
	ESSK_InputActionOrigin_Switch_LeftBumper,
	ESSK_InputActionOrigin_Switch_RightBumper,
	ESSK_InputActionOrigin_Switch_Plus,	//Start
	ESSK_InputActionOrigin_Switch_Minus,	//Back
	ESSK_InputActionOrigin_Switch_Capture,
	ESSK_InputActionOrigin_Switch_LeftTrigger_Pull,
	ESSK_InputActionOrigin_Switch_LeftTrigger_Click,
	ESSK_InputActionOrigin_Switch_RightTrigger_Pull,
	ESSK_InputActionOrigin_Switch_RightTrigger_Click,
	ESSK_InputActionOrigin_Switch_LeftStick_Move,
	ESSK_InputActionOrigin_Switch_LeftStick_Click,
	ESSK_InputActionOrigin_Switch_LeftStick_DPadNorth,
	ESSK_InputActionOrigin_Switch_LeftStick_DPadSouth,
	ESSK_InputActionOrigin_Switch_LeftStick_DPadWest,
	ESSK_InputActionOrigin_Switch_LeftStick_DPadEast,
	ESSK_InputActionOrigin_Switch_RightStick_Move,
	ESSK_InputActionOrigin_Switch_RightStick_Click,
	ESSK_InputActionOrigin_Switch_RightStick_DPadNorth,
	ESSK_InputActionOrigin_Switch_RightStick_DPadSouth,
	ESSK_InputActionOrigin_Switch_RightStick_DPadWest,
	ESSK_InputActionOrigin_Switch_RightStick_DPadEast,
	ESSK_InputActionOrigin_Switch_DPad_North,
	ESSK_InputActionOrigin_Switch_DPad_South,
	ESSK_InputActionOrigin_Switch_DPad_West,
	ESSK_InputActionOrigin_Switch_DPad_East,
	ESSK_InputActionOrigin_Switch_ProGyro_Move,  // Primary Gyro in Pro Controller, or Right JoyCon
	ESSK_InputActionOrigin_Switch_ProGyro_Pitch,  // Primary Gyro in Pro Controller, or Right JoyCon
	ESSK_InputActionOrigin_Switch_ProGyro_Yaw,  // Primary Gyro in Pro Controller, or Right JoyCon
	ESSK_InputActionOrigin_Switch_ProGyro_Roll,  // Primary Gyro in Pro Controller, or Right JoyCon
	ESSK_InputActionOrigin_Switch_DPad_Move,
	ESSK_InputActionOrigin_Switch_Reserved1,
	ESSK_InputActionOrigin_Switch_Reserved2,
	ESSK_InputActionOrigin_Switch_Reserved3,
	ESSK_InputActionOrigin_Switch_Reserved4,
	ESSK_InputActionOrigin_Switch_Reserved5,
	ESSK_InputActionOrigin_Switch_Reserved6,
	ESSK_InputActionOrigin_Switch_Reserved7,
	ESSK_InputActionOrigin_Switch_Reserved8,
	ESSK_InputActionOrigin_Switch_Reserved9,
	ESSK_InputActionOrigin_Switch_Reserved10,

	// Switch JoyCon Specific
	ESSK_InputActionOrigin_Switch_RightGyro_Move,  // Right JoyCon Gyro generally should correspond to Pro's single gyro
	ESSK_InputActionOrigin_Switch_RightGyro_Pitch,  // Right JoyCon Gyro generally should correspond to Pro's single gyro
	ESSK_InputActionOrigin_Switch_RightGyro_Yaw,  // Right JoyCon Gyro generally should correspond to Pro's single gyro
	ESSK_InputActionOrigin_Switch_RightGyro_Roll,  // Right JoyCon Gyro generally should correspond to Pro's single gyro
	ESSK_InputActionOrigin_Switch_LeftGyro_Move,
	ESSK_InputActionOrigin_Switch_LeftGyro_Pitch,
	ESSK_InputActionOrigin_Switch_LeftGyro_Yaw,
	ESSK_InputActionOrigin_Switch_LeftGyro_Roll,
	ESSK_InputActionOrigin_Switch_LeftGrip_Lower, // Left JoyCon SR Button
	ESSK_InputActionOrigin_Switch_LeftGrip_Upper, // Left JoyCon SL Button
	ESSK_InputActionOrigin_Switch_RightGrip_Lower,  // Right JoyCon SL Button
	ESSK_InputActionOrigin_Switch_RightGrip_Upper,  // Right JoyCon SR Button
	ESSK_InputActionOrigin_Switch_JoyConButton_N, // With a Horizontal JoyCon this will be Y or what would be Dpad Right when vertical
	ESSK_InputActionOrigin_Switch_JoyConButton_E, // X
	ESSK_InputActionOrigin_Switch_JoyConButton_S, // A
	ESSK_InputActionOrigin_Switch_JoyConButton_W, // B
	ESSK_InputActionOrigin_Switch_Reserved15,
	ESSK_InputActionOrigin_Switch_Reserved16,
	ESSK_InputActionOrigin_Switch_Reserved17,
	ESSK_InputActionOrigin_Switch_Reserved18,
	ESSK_InputActionOrigin_Switch_Reserved19,
	ESSK_InputActionOrigin_Switch_Reserved20,
	
	// Added in SDK 1.51
	ESSK_InputActionOrigin_PS5_X,
	ESSK_InputActionOrigin_PS5_Circle,
	ESSK_InputActionOrigin_PS5_Triangle,
	ESSK_InputActionOrigin_PS5_Square,
	ESSK_InputActionOrigin_PS5_LeftBumper,
	ESSK_InputActionOrigin_PS5_RightBumper,
	ESSK_InputActionOrigin_PS5_Option,	//Start
	ESSK_InputActionOrigin_PS5_Create,		//Back
	ESSK_InputActionOrigin_PS5_Mute,
	ESSK_InputActionOrigin_PS5_LeftPad_Touch,
	ESSK_InputActionOrigin_PS5_LeftPad_Swipe,
	ESSK_InputActionOrigin_PS5_LeftPad_Click,
	ESSK_InputActionOrigin_PS5_LeftPad_DPadNorth,
	ESSK_InputActionOrigin_PS5_LeftPad_DPadSouth,
	ESSK_InputActionOrigin_PS5_LeftPad_DPadWest,
	ESSK_InputActionOrigin_PS5_LeftPad_DPadEast,
	ESSK_InputActionOrigin_PS5_RightPad_Touch,
	ESSK_InputActionOrigin_PS5_RightPad_Swipe,
	ESSK_InputActionOrigin_PS5_RightPad_Click,
	ESSK_InputActionOrigin_PS5_RightPad_DPadNorth,
	ESSK_InputActionOrigin_PS5_RightPad_DPadSouth,
	ESSK_InputActionOrigin_PS5_RightPad_DPadWest,
	ESSK_InputActionOrigin_PS5_RightPad_DPadEast,
	ESSK_InputActionOrigin_PS5_CenterPad_Touch,
	ESSK_InputActionOrigin_PS5_CenterPad_Swipe,
	ESSK_InputActionOrigin_PS5_CenterPad_Click,
	ESSK_InputActionOrigin_PS5_CenterPad_DPadNorth,
	ESSK_InputActionOrigin_PS5_CenterPad_DPadSouth,
	ESSK_InputActionOrigin_PS5_CenterPad_DPadWest,
	ESSK_InputActionOrigin_PS5_CenterPad_DPadEast,
	ESSK_InputActionOrigin_PS5_LeftTrigger_Pull,
	ESSK_InputActionOrigin_PS5_LeftTrigger_Click,
	ESSK_InputActionOrigin_PS5_RightTrigger_Pull,
	ESSK_InputActionOrigin_PS5_RightTrigger_Click,
	ESSK_InputActionOrigin_PS5_LeftStick_Move,
	ESSK_InputActionOrigin_PS5_LeftStick_Click,
	ESSK_InputActionOrigin_PS5_LeftStick_DPadNorth,
	ESSK_InputActionOrigin_PS5_LeftStick_DPadSouth,
	ESSK_InputActionOrigin_PS5_LeftStick_DPadWest,
	ESSK_InputActionOrigin_PS5_LeftStick_DPadEast,
	ESSK_InputActionOrigin_PS5_RightStick_Move,
	ESSK_InputActionOrigin_PS5_RightStick_Click,
	ESSK_InputActionOrigin_PS5_RightStick_DPadNorth,
	ESSK_InputActionOrigin_PS5_RightStick_DPadSouth,
	ESSK_InputActionOrigin_PS5_RightStick_DPadWest,
	ESSK_InputActionOrigin_PS5_RightStick_DPadEast,
	ESSK_InputActionOrigin_PS5_DPad_North,
	ESSK_InputActionOrigin_PS5_DPad_South,
	ESSK_InputActionOrigin_PS5_DPad_West,
	ESSK_InputActionOrigin_PS5_DPad_East,
	ESSK_InputActionOrigin_PS5_Gyro_Move,
	ESSK_InputActionOrigin_PS5_Gyro_Pitch,
	ESSK_InputActionOrigin_PS5_Gyro_Yaw,
	ESSK_InputActionOrigin_PS5_Gyro_Roll,
	ESSK_InputActionOrigin_PS5_DPad_Move,
	ESSK_InputActionOrigin_PS5_LeftGrip,
	ESSK_InputActionOrigin_PS5_RightGrip,
	ESSK_InputActionOrigin_PS5_LeftFn,
	ESSK_InputActionOrigin_PS5_RightFn,
	ESSK_InputActionOrigin_PS5_Reserved5,
	ESSK_InputActionOrigin_PS5_Reserved6,
	ESSK_InputActionOrigin_PS5_Reserved7,
	ESSK_InputActionOrigin_PS5_Reserved8,
	ESSK_InputActionOrigin_PS5_Reserved9,
	ESSK_InputActionOrigin_PS5_Reserved10,
	ESSK_InputActionOrigin_PS5_Reserved11,
	ESSK_InputActionOrigin_PS5_Reserved12,
	ESSK_InputActionOrigin_PS5_Reserved13,
	ESSK_InputActionOrigin_PS5_Reserved14,
	ESSK_InputActionOrigin_PS5_Reserved15,
	ESSK_InputActionOrigin_PS5_Reserved16,
	ESSK_InputActionOrigin_PS5_Reserved17,
	ESSK_InputActionOrigin_PS5_Reserved18,
	ESSK_InputActionOrigin_PS5_Reserved19,
	ESSK_InputActionOrigin_PS5_Reserved20,

	// Added in SDK 1.53
	ESSK_InputActionOrigin_SteamDeck_A,
	ESSK_InputActionOrigin_SteamDeck_B,
	ESSK_InputActionOrigin_SteamDeck_X,
	ESSK_InputActionOrigin_SteamDeck_Y,
	ESSK_InputActionOrigin_SteamDeck_L1,
	ESSK_InputActionOrigin_SteamDeck_R1,
	ESSK_InputActionOrigin_SteamDeck_Menu,
	ESSK_InputActionOrigin_SteamDeck_View,
	ESSK_InputActionOrigin_SteamDeck_LeftPad_Touch,
	ESSK_InputActionOrigin_SteamDeck_LeftPad_Swipe,
	ESSK_InputActionOrigin_SteamDeck_LeftPad_Click,
	ESSK_InputActionOrigin_SteamDeck_LeftPad_DPadNorth,
	ESSK_InputActionOrigin_SteamDeck_LeftPad_DPadSouth,
	ESSK_InputActionOrigin_SteamDeck_LeftPad_DPadWest,
	ESSK_InputActionOrigin_SteamDeck_LeftPad_DPadEast,
	ESSK_InputActionOrigin_SteamDeck_RightPad_Touch,
	ESSK_InputActionOrigin_SteamDeck_RightPad_Swipe,
	ESSK_InputActionOrigin_SteamDeck_RightPad_Click,
	ESSK_InputActionOrigin_SteamDeck_RightPad_DPadNorth,
	ESSK_InputActionOrigin_SteamDeck_RightPad_DPadSouth,
	ESSK_InputActionOrigin_SteamDeck_RightPad_DPadWest,
	ESSK_InputActionOrigin_SteamDeck_RightPad_DPadEast,
	ESSK_InputActionOrigin_SteamDeck_L2_SoftPull,
	ESSK_InputActionOrigin_SteamDeck_L2,
	ESSK_InputActionOrigin_SteamDeck_R2_SoftPull,
	ESSK_InputActionOrigin_SteamDeck_R2,
	ESSK_InputActionOrigin_SteamDeck_LeftStick_Move,
	ESSK_InputActionOrigin_SteamDeck_L3,
	ESSK_InputActionOrigin_SteamDeck_LeftStick_DPadNorth,
	ESSK_InputActionOrigin_SteamDeck_LeftStick_DPadSouth,
	ESSK_InputActionOrigin_SteamDeck_LeftStick_DPadWest,
	ESSK_InputActionOrigin_SteamDeck_LeftStick_DPadEast,
	ESSK_InputActionOrigin_SteamDeck_LeftStick_Touch,
	ESSK_InputActionOrigin_SteamDeck_RightStick_Move,
	ESSK_InputActionOrigin_SteamDeck_R3,
	ESSK_InputActionOrigin_SteamDeck_RightStick_DPadNorth,
	ESSK_InputActionOrigin_SteamDeck_RightStick_DPadSouth,
	ESSK_InputActionOrigin_SteamDeck_RightStick_DPadWest,
	ESSK_InputActionOrigin_SteamDeck_RightStick_DPadEast,
	ESSK_InputActionOrigin_SteamDeck_RightStick_Touch,
	ESSK_InputActionOrigin_SteamDeck_L4,
	ESSK_InputActionOrigin_SteamDeck_R4,
	ESSK_InputActionOrigin_SteamDeck_L5,
	ESSK_InputActionOrigin_SteamDeck_R5,
	ESSK_InputActionOrigin_SteamDeck_DPad_Move,
	ESSK_InputActionOrigin_SteamDeck_DPad_North,
	ESSK_InputActionOrigin_SteamDeck_DPad_South,
	ESSK_InputActionOrigin_SteamDeck_DPad_West,
	ESSK_InputActionOrigin_SteamDeck_DPad_East,
	ESSK_InputActionOrigin_SteamDeck_Gyro_Move,
	ESSK_InputActionOrigin_SteamDeck_Gyro_Pitch,
	ESSK_InputActionOrigin_SteamDeck_Gyro_Yaw,
	ESSK_InputActionOrigin_SteamDeck_Gyro_Roll,
	ESSK_InputActionOrigin_SteamDeck_Reserved1,
	ESSK_InputActionOrigin_SteamDeck_Reserved2,
	ESSK_InputActionOrigin_SteamDeck_Reserved3,
	ESSK_InputActionOrigin_SteamDeck_Reserved4,
	ESSK_InputActionOrigin_SteamDeck_Reserved5,
	ESSK_InputActionOrigin_SteamDeck_Reserved6,
	ESSK_InputActionOrigin_SteamDeck_Reserved7,
	ESSK_InputActionOrigin_SteamDeck_Reserved8,
	ESSK_InputActionOrigin_SteamDeck_Reserved9,
	ESSK_InputActionOrigin_SteamDeck_Reserved10,
	ESSK_InputActionOrigin_SteamDeck_Reserved11,
	ESSK_InputActionOrigin_SteamDeck_Reserved12,
	ESSK_InputActionOrigin_SteamDeck_Reserved13,
	ESSK_InputActionOrigin_SteamDeck_Reserved14,
	ESSK_InputActionOrigin_SteamDeck_Reserved15,
	ESSK_InputActionOrigin_SteamDeck_Reserved16,
	ESSK_InputActionOrigin_SteamDeck_Reserved17,
	ESSK_InputActionOrigin_SteamDeck_Reserved18,
	ESSK_InputActionOrigin_SteamDeck_Reserved19,
	ESSK_InputActionOrigin_SteamDeck_Reserved20,

	ESSK_InputActionOrigin_Count, // If Steam has added support for new controllers origins will go here.
	ESSK_InputActionOrigin_MaximumPossibleValue = 32767, // Origins are currently a maximum of 16 bits.
};

UENUM(BlueprintType)
enum ESSK_ScePadTriggerEffectMode
{
	ESSK_SCE_PAD_TRIGGER_EFFECT_MODE_OFF,
	ESSK_SCE_PAD_TRIGGER_EFFECT_MODE_FEEDBACK,
	ESSK_SCE_PAD_TRIGGER_EFFECT_MODE_WEAPON,
	ESSK_SCE_PAD_TRIGGER_EFFECT_MODE_VIBRATION,
	ESSK_SCE_PAD_TRIGGER_EFFECT_MODE_MULTIPLE_POSITION_FEEDBACK,
	ESSK_SCE_PAD_TRIGGER_EFFECT_MODE_SLOPE_FEEDBACK,
	ESSK_SCE_PAD_TRIGGER_EFFECT_MODE_MULTIPLE_POSITION_VIBRATION,
};

USTRUCT(BlueprintType)
struct FSSK_ScePadTriggerEffectWeaponParam
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	int32 StartPosition = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	int32 EndPosition = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	int32 Strength = 0;

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	ScePadTriggerEffectWeaponParam ToStruct()
	{
		ScePadTriggerEffectWeaponParam Param;
		Param.startPosition = StartPosition;
		Param.endPosition = EndPosition;
		Param.strength = Strength;
		return Param;
	}
#endif
};

USTRUCT(BlueprintType)
struct FSSK_ScePadTriggerEffectVibrationParam
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	int32 Position = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	int32 Frequency = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	int32 Amplitude = 0;

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	ScePadTriggerEffectVibrationParam ToStruct()
	{
		ScePadTriggerEffectVibrationParam Param;
		Param.position = Position;
		Param.frequency = Frequency;
		Param.amplitude = Amplitude;
		return Param;
	}
#endif
};

USTRUCT(BlueprintType)
struct FSSK_ScePadTriggerEffectFeedbackParam
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	int32 Position = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	int32 Strength = 0;

	FSSK_ScePadTriggerEffectFeedbackParam()
	{
		Position = 0;
		Strength = 0;
	}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	ScePadTriggerEffectFeedbackParam ToStruct()
	{
		ScePadTriggerEffectFeedbackParam Param;
		Param.position = Position;
		Param.strength = Strength;
		return Param;
	}
#endif
};

USTRUCT(BlueprintType)
struct FSSK_ScePadTriggerEffectMultiplePositionFeedbackParam
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	TArray<int32> Strength;

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	ScePadTriggerEffectMultiplePositionFeedbackParam ToStruct()
	{
		ScePadTriggerEffectMultiplePositionFeedbackParam Param;
		uint8_t strength[SCE_PAD_TRIGGER_EFFECT_CONTROL_POINT_NUM];
		for (int i = 0; i < SCE_PAD_TRIGGER_EFFECT_CONTROL_POINT_NUM; i++)
		{
			strength[i] = Strength[i];
		}
		memcpy(Param.strength, strength, sizeof(strength));
		return Param;
	}
#endif
};

USTRUCT(BlueprintType)
struct FSSK_ScePadTriggerEffectOffParam
{
	GENERATED_BODY()

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	ScePadTriggerEffectOffParam ToStruct()
	{
		ScePadTriggerEffectOffParam Param;
		return Param;
	}
#endif
};

USTRUCT(BlueprintType)
struct FSSK_ScePadTriggerEffectSlopeFeedbackParam
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	int32 StartPosition = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	int32 EndPosition = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	int32 StartStrength = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	int32 EndStrength = 0;

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	ScePadTriggerEffectSlopeFeedbackParam ToStruct()
	{
		ScePadTriggerEffectSlopeFeedbackParam Param;
		Param.startPosition = StartPosition;
		Param.endPosition = EndPosition;
		Param.startStrength = StartStrength;
		Param.endStrength = EndStrength;
		return Param;
	}
#endif
};

USTRUCT(BlueprintType)
struct FSSK_ScePadTriggerEffectMultiplePositionVibrationParam
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	int32 Freequency = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	TArray<int32> Amplitude;

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	ScePadTriggerEffectMultiplePositionVibrationParam ToStruct()
	{
		ScePadTriggerEffectMultiplePositionVibrationParam Param;
		Param.frequency = Freequency;
		uint8_t amplitude[SCE_PAD_TRIGGER_EFFECT_CONTROL_POINT_NUM];
		for (int i = 0; i < SCE_PAD_TRIGGER_EFFECT_CONTROL_POINT_NUM; i++)
		{
			amplitude[i] = Amplitude[i];
		}
		memcpy(Param.amplitude, amplitude, sizeof(amplitude));
		return Param;
	}
#endif
};
	

USTRUCT(BlueprintType)
struct FSSK_ScePadTriggerEffectCommandData 
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	FSSK_ScePadTriggerEffectOffParam OffParam;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	FSSK_ScePadTriggerEffectFeedbackParam FeedbackParam;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	FSSK_ScePadTriggerEffectWeaponParam WeaponParam;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	FSSK_ScePadTriggerEffectVibrationParam VibrationParam;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	FSSK_ScePadTriggerEffectMultiplePositionFeedbackParam MultiplePositionFeedbackParam;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	FSSK_ScePadTriggerEffectSlopeFeedbackParam SlopeFeedbackParam;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	FSSK_ScePadTriggerEffectMultiplePositionVibrationParam MultiplePositionVibrationParam;

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	ScePadTriggerEffectCommandData ToStruct()
	{
		ScePadTriggerEffectCommandData Data;
		Data.offParam = OffParam.ToStruct();
		Data.feedbackParam = FeedbackParam.ToStruct();
		Data.weaponParam = WeaponParam.ToStruct();
		Data.vibrationParam = VibrationParam.ToStruct();
		Data.multiplePositionFeedbackParam = MultiplePositionFeedbackParam.ToStruct();
		Data.slopeFeedbackParam = SlopeFeedbackParam.ToStruct();
		Data.multiplePositionVibrationParam = MultiplePositionVibrationParam.ToStruct();
		return Data;
	}
#endif
};

UENUM(BlueprintType)
enum ESSK_SteamControllerLEDFlag
{
	ESSK_SteamControllerLEDFlag_SetColor,
	ESSK_SteamControllerLEDFlag_RestoreUserDefault
};

USTRUCT(BlueprintType)
struct FSSK_ScePadTriggerEffectCommand
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	TEnumAsByte<ESSK_ScePadTriggerEffectMode> Mode = ESSK_ScePadTriggerEffectMode::ESSK_SCE_PAD_TRIGGER_EFFECT_MODE_OFF;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steam Subsystem Kit")
	FSSK_ScePadTriggerEffectCommandData CommandData;

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	ScePadTriggerEffectCommand ToStruct()
	{
		ScePadTriggerEffectCommand Command;
		Command.mode = static_cast<ScePadTriggerEffectMode>(Mode.GetValue());
		Command.commandData = CommandData.ToStruct();
		return Command;
	}
#endif
};

UENUM(BlueprintType)
enum ESSK_SteamControllerPad
{
	ESSK_LeftPad = 0 UMETA(DisplayName = "Left Pad"),
	ESSK_RightPad = 1 UMETA(DisplayName = "Right Pad"),
};

UENUM(BlueprintType)
enum ESSK_XboxOrigin
{
	ESSK_XboxOrigin_A,
	ESSK_XboxOrigin_B,
	ESSK_XboxOrigin_X,
	ESSK_XboxOrigin_Y,
	ESSK_XboxOrigin_LeftBumper,
	ESSK_XboxOrigin_RightBumper,
	ESSK_XboxOrigin_Menu,  //Start
	ESSK_XboxOrigin_View,  //Back
	ESSK_XboxOrigin_LeftTrigger_Pull,
	ESSK_XboxOrigin_LeftTrigger_Click,
	ESSK_XboxOrigin_RightTrigger_Pull,
	ESSK_XboxOrigin_RightTrigger_Click,
	ESSK_XboxOrigin_LeftStick_Move,
	ESSK_XboxOrigin_LeftStick_Click,
	ESSK_XboxOrigin_LeftStick_DPadNorth,
	ESSK_XboxOrigin_LeftStick_DPadSouth,
	ESSK_XboxOrigin_LeftStick_DPadWest,
	ESSK_XboxOrigin_LeftStick_DPadEast,
	ESSK_XboxOrigin_RightStick_Move,
	ESSK_XboxOrigin_RightStick_Click,
	ESSK_XboxOrigin_RightStick_DPadNorth,
	ESSK_XboxOrigin_RightStick_DPadSouth,
	ESSK_XboxOrigin_RightStick_DPadWest,
	ESSK_XboxOrigin_RightStick_DPadEast,
	ESSK_XboxOrigin_DPad_North,
	ESSK_XboxOrigin_DPad_South,
	ESSK_XboxOrigin_DPad_West,
	ESSK_XboxOrigin_DPad_East,
	ESSK_XboxOrigin_Count,
};

UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_SharedFile : public UObject
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintPure, Category = "Steam Subsystem Kit || Helper Functions")
	static TArray<uint8> ConvertStringToUint8Array(FString String);

	UFUNCTION(BlueprintPure, Category = "Steam Subsystem Kit || Helper Functions")
	static FString ConvertUint8ArrayToString(TArray<uint8> Array);

	UFUNCTION(BlueprintPure, Category = "Steam Subsystem Kit || Helper Functions")
	static FString ConvertHexUint8ArrayToString(TArray<uint8> Array);

	UFUNCTION(BlueprintPure, Category = "Steam Subsystem Kit || Helper Functions")
	static TArray<uint8> ConvertFileToUint8Array(FString FilePath, bool& bSuccess);
	
	UFUNCTION(BlueprintPure, Category = "Steam Subsystem Kit || Helper Functions")
	static int64 ConvertSteamIdToInt64(FSSK_SteamId SteamId);

	UFUNCTION(BlueprintPure, Category = "Steam Subsystem Kit || Helper Functions")
	static FSSK_SteamId ConvertInt64ToSteamId(int64 Int64);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit || Helper Functions")
	static FSSK_AccountID GetAccountID(FSSK_SteamId SteamId);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit || Helper Functions")
	static TEnumAsByte<ESSK_Universe> GetUniverse(FSSK_SteamId SteamId);

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Steam Subsystem Kit || Helper Functions")
	static bool IsValidSteamId(FSSK_SteamId SteamId);

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Steam Subsystem Kit || Helper Functions")
	static bool IsValidGameId(FSSK_GameID GameId);
	
	UFUNCTION(BlueprintPure, Category = "Steam Subsystem Kit || Helper Functions")
	static bool IsEqualSteamId(FSSK_SteamId SteamId1, FSSK_SteamId SteamId2);

	UFUNCTION(BlueprintPure, Category = "Steam Subsystem Kit || Helper Functions")
	static bool IsEqualGameId(FSSK_GameID GameId1, FSSK_GameID GameId2);
	
	UFUNCTION(BlueprintPure, Category = "Steam Subsystem Kit || Helper Functions")
	static FSSK_SteamId GetSteamIdFromUniqueNetId(const FUniqueNetIdRepl& UniqueNetId);
};
