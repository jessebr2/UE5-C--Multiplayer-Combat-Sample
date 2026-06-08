// Copyright Olinick Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "MultiplayerSessionsSubsystem.generated.h"

/** Setting describing the name of the current Server (value is FString) */
#define SETTING_SERVERNAME FName(TEXT("SERVERNAME"))

/** Setting describing the name of the Match Type (value is FString) */
#define SETTING_MATCHTYPE FName(TEXT("MATCHTYPE"))

/**
 * Custom delegates that UI/Menu/Controller classes can bind to for session-related callbacks.
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMultiplayerOnCreateSessionCompleteSignature, bool, bWasSuccessful);
DECLARE_MULTICAST_DELEGATE_TwoParams(FMultiplayerOnFindSessionsCompleteSignature, const TArray<FOnlineSessionSearchResult>& SessionResults, bool bWasSuccessful);
DECLARE_MULTICAST_DELEGATE_OneParam(FMultiplayerOnJoinSessionCompleteSignature, EOnJoinSessionCompleteResult::Type Result);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMultiplayerOnDestroySessionCompleteSignature, bool, bWasSuccessful);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMultiplayerOnStartSessionCompleteSignature, bool, bWasSuccessful);

/**
 * Subsystem responsible for handling multiplayer session logic.
 * This allows creating, finding, joining, destroying, and starting sessions.
 * It wraps around the IOnlineSessionInterface and exposes easier methods for menus and UI.
 */
UCLASS()
class MULTIPLAYERSESSIONS_API UMultiplayerSessionsSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
	
public:
	UMultiplayerSessionsSubsystem();

	/**
	*  To handle session functionality. The UI/Menu/Controller class will call these
	*/

	/**
	 * Attempts to create a new session.
	 * If an existing session is found, it will be destroyed first before creating a new one.
	 */
	void CreateSession(int32 NumPublilcConnections, FString MatchType, FString ServerName, FString MapName);

	/**
	 * Searches for available sessions using the online subsystem.
	 */
	void FindSessions(int32 MaxSearchResults);

	/**
	 * Attempts to join a specific session from search results.
	 */
	void JoinSession(const FOnlineSessionSearchResult& SessionResult);

	/**
	 * Destroys the current session, if any.
	 */
	void DestroySession();

	/**
	 * Starts the current session (e.g. when the lobby is ready to begin the match).
	 */
	void StartSession();

	/**
	 * Updates the map name for the current session.
	 */
	void UpdateSessionMapName(const FString& NewMapName);

	/**
	* Delegates that other systems (UI, menus, Controllers) can bind to
	*/
	FMultiplayerOnCreateSessionCompleteSignature MultiplayerOnCreateSessionCompleteDelegate;
	FMultiplayerOnFindSessionsCompleteSignature MultiplayerOnFindSessionsCompleteDelegate;
	FMultiplayerOnJoinSessionCompleteSignature MultiplayerOnJoinSessionCompleteDelegate;
	FMultiplayerOnDestroySessionCompleteSignature MultiplayerOnDestroySessionCompleteDelegate;
	FMultiplayerOnStartSessionCompleteSignature MultiplayerOnStartSessionCompleteDelegate;

	/** 
	* Cached values to be reused when re-creating a session after destroying the old one 
	*/
	int32 DesiredNumPublicConnections{};
	FString DesiredMatchType{};
	FString DesiredServerName{};
	FString DesiredMapName{};

protected:

	/**
	*  Internal callbacks for the delegates we'll add to the Online Session Interface delegate list.
	* These don't need to be called outside this class.
	*/
	void OnCreateSessionComplete(FName SessionName, bool bWasSuccessful);
	void OnFindSessionsComplete(bool bWasSuccessful);
	void OnJoinSessionComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result);
	void OnDestroySessionComplete(FName SessionName, bool bWasSuccessful);
	void OnStartSessionComplete(FName SessionName, bool bWasSuccessful);

private:
	/**
	 * Retrieves the session interface from the current online subsystem (Steam, EOS, NULL, etc).
	 */
	IOnlineSessionPtr GetSessionInterface();

	/** Main interface to interact with session-related features (create/join/find/etc.) */
	IOnlineSessionPtr SessionInterface;

	/** Stores session settings used in the last session creation */
	TSharedPtr<FOnlineSessionSettings> LastSessionSettings;

	/** Stores results from the last FindSessions call */
	TSharedPtr<FOnlineSessionSearch> LastSessionSearch;

	/**
	* To add to the Online Session Interface delegate list.
	* We'll bind our MultiplayerSessionsSubsystem internal callbacks to these.
	*/
	/** Delegates bound to native session interface events */
	FOnCreateSessionCompleteDelegate CreateSessionCompleteDelegate;
	FOnFindSessionsCompleteDelegate FindSessionsCompleteDelegate;
	FOnJoinSessionCompleteDelegate JoinSessionCompleteDelegate;
	FOnDestroySessionCompleteDelegate DestroySessionCompleteDelegate;
	FOnStartSessionCompleteDelegate StartSessionCompleteDelegate;

	/** Handles used to safely remove the delegates */
	FDelegateHandle CreateSessionCompleteDelegateHandle;
	FDelegateHandle FindSessionsCompleteDelegateHandle;
	FDelegateHandle JoinSessionCompleteDelegateHandle;
	FDelegateHandle DestroySessionCompleteDelegateHandle;
	FDelegateHandle StartSessionCompleteDelegateHandle;

	/** If true, a new session will be created immediately after destroying the existing one */
	bool bCreateSessionOnDestroy{ false };

	/** Backup settings in case we need to recreate a session after destroying it */
	int32 LastNumPublicConections;
	FString LastMatchType;
	FString LastServerName;
	FString LastMapName;

	/** Flags to prevent race conditions - only one operation per type allowed at a time */
	bool bIsCreatingSession{ false };
	bool bIsFindingSessions{ false };
	bool bIsJoiningSession{ false };
};
