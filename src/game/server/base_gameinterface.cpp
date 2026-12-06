//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#include "cbase.h"
#include "gameinterface.h"
#include "mapentities.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

void CServerGameClients::GetPlayerLimits( int& minplayers, int& maxplayers, int &defaultMaxPlayers ) const
{
#ifdef PORTAL2
	minplayers = defaultMaxPlayers = 1;
	maxplayers = CommandLine()->FindParm( "-allowspectators" ) ? 3 : 2;
#else
	minplayers = defaultMaxPlayers = 1; 
	maxplayers = MAX_PLAYERS;
#endif
}


// -------------------------------------------------------------------------------------------- //
// Mod-specific CServerGameDLL implementation.
// -------------------------------------------------------------------------------------------- //

void CServerGameDLL::LevelInit_ParseAllEntities( const char *pMapEntities )
{
}




//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#include "cbase.h"
#include "cdll_int.h"
#include "gameinterface.h"
#include "mapentities.h"
#include "ai_responsesystem.h"
#include "iachievementmgr.h"
#include "fmtstr.h"
#include "matchmaking/imatchframework.h"
#include "engine/inetsupport.h"
#include "dedicated_server_ugc_manager.h"
#include "server_log_http_dispatcher.h"

#include "netmessages.h"
#include "usermessages.h"

// NOTE: This has to be the last file included!
#include "tier0/memdbgon.h"


void CServerGameDLL::UpdateGCInformation()
{
	/** Removed for partner depot **/
}

// Marks the queue matchmaking game as starting
bool CServerGameDLL::ReportGCQueuedMatchStart(int32 iReservationStage, uint32* puiConfirmedAccounts, int numConfirmedAccounts)
{
	/** Removed for partner depot **/
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: A user has had their network id setup and validated 
//-----------------------------------------------------------------------------
void CServerGameClients::NetworkIDValidated(const char* pszUserName, const char* pszNetworkID, CSteamID steamID)
{
	/** Removed for partner depot **/
}



//
// Order workshop maps by MRU
//
static int Helper_SortWorkshopMapsMRU(const DedicatedServerUGCFileInfo_t* const* a, const DedicatedServerUGCFileInfo_t* const* b)
{
	if ((*a)->m_dblPlatFloatTimeReceived != (*b)->m_dblPlatFloatTimeReceived)
		return ((*a)->m_dblPlatFloatTimeReceived > (*b)->m_dblPlatFloatTimeReceived) ? -1 : 1;
	else
		return 0;
}

//
// Matchmaking game data buffer to set into SteamGameServer()->SetGameData
//
void CServerGameDLL::GetMatchmakingGameData(char* buf, size_t bufSize)
{
	Q_snprintf(buf,bufSize,"IDK what to put here");
}


static bool IsInteractiveCasterDebug()
{
	return false; // no need in debug code in non-dev builds
}


// validate if player is a caster and is not playing in the current game, then add them to the active caster list
// returns false if they are not allow to be a caster
bool CServerGameDLL::ValidateAndAddActiveCaster(const CSteamID& steamID, bool bAdd)
{
	return false;
}

// Returns which encryption key to use for messages to be encrypted for TV
EncryptedMessageKeyType_t CServerGameDLL::GetMessageEncryptionKey(INetMessage* pMessage)
{
	switch (pMessage->GetType())
	{
	case svc_VoiceData:
	{
		/*
		// check the voice data packets for being from an active caster and add the caster flag and use the public key
		CSVCMsg_VoiceData_t* pVoiceData = (CSVCMsg_VoiceData_t*)pMessage;
		CSteamID steamID(static_cast<uint64>(pVoiceData->xuid()));
		if (steamID.GetAccountID())
		{
			for (int j = 0; j < CSGameRules()->m_arrTournamentActiveCasterAccounts.Count(); j++)
			{
				if (steamID.GetAccountID() == CSGameRules()->m_arrTournamentActiveCasterAccounts[j])
				{
					pVoiceData->set_caster(true);
					return kEncryptedMessageKeyType_Public;
				}
			}
		}*/
	}
	return kEncryptedMessageKeyType_Private;

	case svc_UserMessage:
	{
		CSVCMsg_UserMessage_t* pUsrMessageHeader = (CSVCMsg_UserMessage_t*)pMessage;
		switch (pUsrMessageHeader->msg_type())
		{
		case UM_SayText:
		{
			CUsrMsg_SayText usrMsg;
			if (usrMsg.ParseFromArray(&pUsrMessageHeader->msg_data().at(0), pUsrMessageHeader->msg_data().size()))
			{
				if (usrMsg.textallchat())
					return kEncryptedMessageKeyType_Public;
			}
		}
		return kEncryptedMessageKeyType_Private;

		case UM_SayText2:
		{
			CUsrMsg_SayText2 usrMsg;
			if (usrMsg.ParseFromArray(&pUsrMessageHeader->msg_data().at(0), pUsrMessageHeader->msg_data().size()))
			{
				if (usrMsg.textallchat())
					return kEncryptedMessageKeyType_Public;
			}
		}
		return kEncryptedMessageKeyType_Private;

		case UM_TextMsg:
		case UM_RadioText:
		case UM_RawAudio:
		case UM_SendAudio:
			return kEncryptedMessageKeyType_Private;

		default:
			return kEncryptedMessageKeyType_None;
		}
	}
	return kEncryptedMessageKeyType_None;

	case svc_EncryptedData:
	default:
		return kEncryptedMessageKeyType_None;
	}
}

// If server game dll needs more time before server process quits then
// it should return true to hold game server reservation from this interface method.
// If this method returns false then the server process will clear the reservation
// and might shutdown to meet uptime or memory limit requirements.
bool CServerGameDLL::ShouldHoldGameServerReservation(float flTimeElapsedWithoutClients)
{
	/** Removed for partner depot **/
	return false; // let the server get unreserved
}

// Pure server validation failed for the given client, client supplied
// data is included in the payload
void CServerGameDLL::OnPureServerFileValidationFailure(edict_t* edictClient, const char* path, const char* fileName, uint32 crc, int32 hashType, int32 len, int packNumber, int packFileID)
{
	/** Removed for partner depot **/
}

// Last chance validation on connect packet for the client, non-NULL return value
// causes the client connect to be aborted with the provided error
char const* CServerGameDLL::ClientConnectionValidatePreNetChan(bool bGameServer, char const* adr, int nAuthProtocol, uint64 ullSteamID)
{
	/** Removed for partner depot **/
	return NULL;	// allow connections by default
}

// Network channel notification from engine to game server code
void CServerGameDLL::OnEngineClientNetworkEvent(edict_t* edictClient, uint64 ullSteamID, int nEventType, void* pvParam)
{
	/** Removed for partner depot **/
}

// Game server notifying GC with its sync packet
void CServerGameDLL::EngineGotvSyncPacket(const CEngineGotvSyncPacket* pPkt)
{
	/** Removed for partner depot **/
}

// GOTV client attempt redirect over SDR
bool CServerGameDLL::OnEngineClientProxiedRedirect(uint64 ullClient, const char* adrProxiedRedirect, const char* szSdrRouting)
{
	/** Removed for partner depot **/
	return false;
}

bool CServerGameDLL::LogForHTTPListeners(const char* szLogLine)
{
	//theaperturecat we do not need this
	//return GetServerLogHTTPDispatcher()->LogForHTTPListeners(szLogLine);
	return true;
}

ConVar mp_dev_gamemode("mp_dev_gamemode","test");

extern ConVar sv_portal_players;
extern ConVar sv_force_transmit_ents;

extern ConVar cm_is_current_community_map_coop;

extern KeyValues* FindLaunchOptionByValue(KeyValues* pLaunchOptions, char const* szLaunchOption);

//-----------------------------------------------------------------------------
// Purpose: Called to apply lobby settings to a dedicated server
//-----------------------------------------------------------------------------
bool CServerGameDLL::ApplyGameSettings(KeyValues* pKV)
{
	if (!pKV)
		return false;

#ifdef DEBUG
	DevMsg("\nApplyGameSettings() called.\nSession settings:\n\n");
	KeyValuesDumpAsDevMsg(pKV);
	DevMsg("\n");
#endif

	// NOTE: I am assuming all code not present in Swarm SDK was originally under a #ifdef PORTAL2
#ifdef PORTAL2
	char modDir[MAX_PATH];
	UTIL_GetModDir(modDir, MAX_PATH);
#endif

	// Fix the game settings request when a generic request for
	// map launch comes in (it might be nested under reservation
	// processing)
	bool bAlreadyLoadingMap = false;
	char const* szBspName = NULL;
	if (!Q_stricmp(pKV->GetName(), "::ExecGameTypeCfg"))
	{
		if (!engine)
			return false;

		char const* szNewMap = pKV->GetString("map/mapname", "");
		if (!szNewMap || !*szNewMap)
			return false;

		KeyValues* pLaunchOptions = engine->GetLaunchOptions();
		if (!pLaunchOptions)
			return false;

		if (FindLaunchOptionByValue(pLaunchOptions, "changelevel") ||
			FindLaunchOptionByValue(pLaunchOptions, "changelevel2"))
			return false;

		if (FindLaunchOptionByValue(pLaunchOptions, "map_background"))
		{
#ifdef PORTAL2
			// Seems like this is supposed to set max players to 1 for background maps..?
			// Decompilers (both IDA and Ghidra) showed CCollisionProperty::TestCollision()
			// being called here, but that's completely nonsensical in this context and seems wrong
			sv_portal_players.SetValue(1);

			ConVarRef coop("coop");
			if (coop.IsValid())
			{
				coop.SetValue(0);
			}

			pKV->SetInt("members/numSlots", 1);
#endif
			return true;
		}

		bAlreadyLoadingMap = true;

		if (FindLaunchOptionByValue(pLaunchOptions, "reserved"))
		{
			// We are already reserved, but we still need to let the engine
			// baseserver know how many human slots to allocate
			int numSlots = 1;

#ifdef PORTAL2
			numSlots = sv_portal_players.GetInt();
#endif

			pKV->SetInt("members/numSlots", numSlots);
			return true;
		}

#ifdef PORTAL2
		int numSlotsPortal = 1;

		if (FindLaunchOptionByValue(pLaunchOptions, "*mp")
			|| !FindLaunchOptionByValue(pLaunchOptions, "*sp")
			&& (V_stristr(szNewMap, "mp_coop_") || cm_is_current_community_map_coop.GetBool()))
		{
			numSlotsPortal = CommandLine()->FindParm("-allowspectators") ? 3 : 2;
		}
		else
		{
			numSlotsPortal = 1;
		}

		pKV->SetInt("members/numSlots", numSlotsPortal);
		DevMsg("  Adjusting game players %d.\n", numSlotsPortal);
		pKV->SetName(modDir);
#endif
	}

#ifdef PORTAL2
	if (V_stricmp(pKV->GetName(), modDir) || bAlreadyLoadingMap)
		return true;

	int numSlots = pKV->GetInt("members/numSlots", 0);
	if (numSlots)
	{
		sv_portal_players.SetValue(numSlots);
		ConVarRef coop_ref("coop");
		if (coop_ref.IsValid())
		{
			coop_ref.SetValue(numSlots >= 2 ? 1 : 0);
		}
		DevMsg("            game players = %d\n", numSlots);
	}

	// Promo items
	int promoSkins = pKV->GetInt("gameextras/skins", 0);
	if (promoSkins)
	{
		const char* szStatus = (promoSkins <= 0 ? "disabled" : "enabled");
		DevMsg("            extras skins = %s\n", szStatus);

		if (promoSkins <= 0)
			g_nPortal2PromoFlags &= ~1u;
		else
			g_nPortal2PromoFlags |= 1u;
	}
	int promoHelmets = pKV->GetInt("gameextras/helmets", 0);
	if (promoHelmets)
	{
		const char* szStatus = (promoHelmets <= 0 ? "disabled" : "enabled");
		DevMsg("            extras helmets = %s\n", szStatus);

		if (promoHelmets <= 0)
			g_nPortal2PromoFlags &= ~2u;
		else
			g_nPortal2PromoFlags |= 2u;
	}
	int promoAntenna = pKV->GetInt("gameextras/antenna", 0);
	if (promoAntenna)
	{
		const char* szStatus = (promoAntenna <= 0 ? "disabled" : "enabled");
		DevMsg("            extras antenna = %s\n", szStatus);

		if (promoAntenna <= 0)
			g_nPortal2PromoFlags &= ~4u;
		else
			g_nPortal2PromoFlags |= 4u;
	}

	// Challenge mode handling
	ConVarRef sv_bonus_challenge("sv_bonus_challenge");
	if (sv_bonus_challenge.IsValid())
	{
		char const* szGameMode = pKV->GetString("game/mode", "");
		if (!szGameMode || !*szGameMode)
		{
			szGameMode = mp_dev_gamemode.GetString();
		}

		bool bIsChallenge = false;
		if (!V_stricmp(szGameMode, "sp"))
		{
			const char* playType = pKV->GetString("options/play", "");
			bIsChallenge = !V_stricmp(playType, "challenge");
		}
		else
		{
			bIsChallenge = !V_stricmp(szGameMode, "coop_challenge");
		}
		sv_bonus_challenge.SetValue(bIsChallenge);
	}

	szBspName = pKV->GetString("game/map", "");
#endif


	//
	// Change map as the last command
	//
	if (szBspName && szBspName[0] && !bAlreadyLoadingMap)
	{
		// Vitaliy: Disable cheats as part of reservation in case they were enabled (unless we are on Steam Beta)
		if (sv_force_transmit_ents.IsFlagSet(FCVAR_DEVELOPMENTONLY) &&	// any convar with FCVAR_DEVELOPMENTONLY flag will be sufficient here
			sv_cheats && sv_cheats->GetBool())
		{
			sv_cheats->SetValue(0);
		}

#ifdef PORTAL2
		ConVarRef map_wants_save_disable("map_wants_save_disable");
		map_wants_save_disable.SetValue(0);

		// handle loading savegames
		const char* szSaveName = pKV->GetString("game/save", 0);
		if (szSaveName)
		{
			DevMsg("            loading savegame: %s %s (map %s)...\n", "load", szSaveName, szBspName);
			engine->ServerCommand("maxplayers 1\n");
			engine->ServerCommand(CFmtStr("%s %s\n", "load", szSaveName));
			engine->ServerExecute();
		}
		else
		{
#endif
			char const* szMapCommand = pKV->GetString("map/mapcommand", "map");
			DevMsg("            starting: %s %s...\n", szMapCommand, szBspName);
			engine->ServerCommand(CFmtStr("%s %s reserved\n",
				szMapCommand,
				szBspName));
#ifdef PORTAL2
		}
#endif
	}
	return true;
}

static KeyValues* g_pkvForcedClientNames = NULL;
static CUtlMap< AccountID_t, const char*, int, CDefLess< AccountID_t > > g_mapForcedClientNames;
CON_COMMAND_F(sv_load_forced_client_names_file, "Loads a file containing SteamID64 names for clients", FCVAR_GAMEDLL | FCVAR_RELEASE)
{
	if (!UTIL_IsCommandIssuedByServerAdmin())
		return;

	g_mapForcedClientNames.Purge();
	if (g_pkvForcedClientNames)
	{
		g_pkvForcedClientNames->deleteThis();
		g_pkvForcedClientNames = NULL;
	}

	if (args.ArgC() > 1)
	{
		CUtlBuffer bufForcedClientNames(0, 0, CUtlBuffer::TEXT_BUFFER);
		if (!g_pFullFileSystem->ReadFile(args.Arg(1), "MOD", bufForcedClientNames))
		{
			Warning("sv_load_forced_client_names_file: failed to load file \"%s\"!\n", args.Arg(1));
		}
		else
		{
			g_pkvForcedClientNames = new KeyValues("Names");
			if (!g_pkvForcedClientNames->LoadFromBuffer("Names", bufForcedClientNames))
			{
				Warning("sv_load_forced_client_names_file: failed to deserialize client forced names key values from file \"%s\"!\n", args.Arg(1));
				g_pkvForcedClientNames->deleteThis();
				g_pkvForcedClientNames = NULL;
			}
			else
			{
				FOR_EACH_SUBKEY(g_pkvForcedClientNames, kvSubkey)
				{
					uint64 ullSteamID = V_atoui64(kvSubkey->GetName());
					if (!ullSteamID)
					{
						Warning("sv_load_forced_client_names_file: unable to parse SteamID from \"%s\" key \"%s\"!\n", args.Arg(1), kvSubkey->GetName());
					}
					else
					{
						CSteamID steamID(ullSteamID);
						g_mapForcedClientNames.InsertOrReplace(steamID.GetAccountID(), kvSubkey->GetString());
					}
				}
			}
		}
	}

	if (!g_mapForcedClientNames.Count())
	{
		Msg("sv_load_forced_client_names_file: no client names enforced!\n");
	}
	else
	{
		Msg("sv_load_forced_client_names_file: loaded %d client name(s) to enforce!\n", g_mapForcedClientNames.Count());
	}
}

bool BForcedClientNamesOverridesLoaded()
{
	return (g_mapForcedClientNames.Count() != 0);
}

const char* CServerGameClients::ClientNameHandler(uint64 xuid, const char* pchName)
{
	CSteamID steamID(xuid);

	// Check if names are being enforced on the game servers
	if (steamID.IsValid() && steamID.BIndividualAccount())
	{
		int iLookup = g_mapForcedClientNames.Find(steamID.GetAccountID());
		if (iLookup != g_mapForcedClientNames.InvalidIndex())
		{
			return g_mapForcedClientNames.Element(iLookup);
		}
	}

	// Account not resolved, use whatever name they provided
	return pchName;
}

void CServerGameClients::ClientSvcUserMessage(edict_t* pEntity, int nType, int nPassthrough, uint32 cbSize, const void* pvBuffer)
{
}
