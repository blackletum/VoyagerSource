//========= Copyright © 1996-2009, Valve Corporation, All rights reserved. ============//
// Paint cannon!!!! By theaperturecat
//=============================================================================//
#include "cbase.h"

#include "prop_paint_cannon.h"
#include "soundenvelope.h"
#include "paint_stream_manager.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"
#include <prop_paint_bomb.h>

extern ConVar max_noisy_blobs_per_second;
extern ConVar blobs_paused;

#define AIM_WAIT 0.3f
#define SHOOT_WAIT 0.1f

extern void SendProxy_Origin( const SendProp *pProp, const void *pStruct, const void *pData, DVariant *pOut, int iElement, int objectID );
extern void SendProxy_Angles( const SendProp *pProp, const void *pStruct, const void *pData, DVariant *pOut, int iElement, int objectID );

ConVar paint_cannon_launch_speed("paint_cannon_launch_speed", "4000", 0, "Launch speed for paint cannon");

BEGIN_DATADESC( CPropPaintCannon )
	DEFINE_FIELD( m_bActive, FIELD_BOOLEAN ),

	//DEFINE_FIELD( m_nBlobRandomSeed, FIELD_INTEGER ),

	//DEFINE_KEYFIELD( m_bSilent, FIELD_BOOLEAN, "Silent" ),
	DEFINE_KEYFIELD( m_bStartActive, FIELD_BOOLEAN, "start_active" ),
	//DEFINE_KEYFIELD( m_bDrawOnly, FIELD_BOOLEAN, "DrawOnly" ),

	//DEFINE_KEYFIELD( m_PaintPowerType, FIELD_INTEGER, "PaintType" ),
	//DEFINE_KEYFIELD( m_nMaxBlobCount, FIELD_INTEGER, "maxblobcount" ),

	//DEFINE_KEYFIELD( m_flBlobsPerSecond, FIELD_FLOAT, "blobs_per_second" ),
	//DEFINE_KEYFIELD( m_flMinSpeed, FIELD_FLOAT, "min_speed" ),
	//DEFINE_KEYFIELD( m_flMaxSpeed, FIELD_FLOAT, "max_speed" ),
	//DEFINE_KEYFIELD( m_flBlobSpreadRadius, FIELD_FLOAT, "blob_spread_radius" ),
	//DEFINE_KEYFIELD( m_flBlobSpreadAngle, FIELD_FLOAT, "blob_spread_angle" ),

	//DEFINE_KEYFIELD( m_flStreakPercentage, FIELD_FLOAT, "blob_streak_percentage" ),
	//DEFINE_KEYFIELD( m_flMinStreakTime, FIELD_FLOAT, "min_streak_time" ),
	//DEFINE_KEYFIELD( m_flMaxStreakTime, FIELD_FLOAT, "max_streak_time" ),
	//DEFINE_KEYFIELD( m_flMinStreakSpeedDampen, FIELD_FLOAT, "min_streak_speed_dampen" ),
	//DEFINE_KEYFIELD( m_flMaxStreakSpeedDampen, FIELD_FLOAT, "max_streak_speed_dampen" ),

	//DEFINE_KEYFIELD( m_nRenderMode, FIELD_INTEGER, "RenderMode" ),

	DEFINE_KEYFIELD( m_nAmbientSound, FIELD_INTEGER, "AmbientSound" ),

	//DEFINE_KEYFIELD( m_strLightPositionName, FIELD_STRING, "light_position_name" ),
	//DEFINE_FIELD( m_hLightPositionEntity, FIELD_EHANDLE ),

	DEFINE_INPUTFUNC( FIELD_VOID, "Start", InputStart ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Stop", InputStop ),
	//DEFINE_INPUTFUNC( FIELD_INTEGER, "ChangePaintType", InputChangePaintType ),

	DEFINE_THINKFUNC(ShootAimThink),
	DEFINE_THINKFUNC(ShootPaintBombThink),

	//DEFINE_FIELD( m_flNoisyBlobPercentage, FIELD_FLOAT ),
	//DEFINE_FIELD( m_flPercentageSinceLastNoisyBlob, FIELD_FLOAT ),

	//DEFINE_SOUNDPATCH( m_pFlowSoundLoop )

END_DATADESC()

LINK_ENTITY_TO_CLASS( prop_paint_cannon, CPropPaintCannon );

CPropPaintCannon::CPropPaintCannon( void )
		: m_flAccumulatedTime( 0.0f ),
		  m_bStartActive( false ),
		  m_bActive( false ),
		  m_flLastThinkTime( 0.0f )
		  //m_flStartTime( 0.0f ),
		  //m_nAmbientSound( PAINT_SPRAYER_SOUND_NONE )
		  //m_nMaxBlobCount( 0 ),
		  //m_pFlowSoundLoop( NULL ),
		 // m_bDrawOnly( false ),
		 // m_PaintPowerType( BOUNCE_POWER ), // bounce is default power in portal2.fgd
		  //m_nRenderMode( BLOB_RENDER_BLOBULATOR )
{
	curTarget = -1;
}


CPropPaintCannon::~CPropPaintCannon( void )
{
}


void CPropPaintCannon::Precache( void )
{
	PrecacheParticleSystem( "paint_splat_bounce_01" );
	PrecacheParticleSystem( "paint_splat_reflect_01" );
	PrecacheParticleSystem( "paint_splat_speed_01" );
	PrecacheParticleSystem( "paint_splat_erase_01" );

	PrecacheModel("models/props_underground/underground_paintdropper.mdl");

	BaseClass::Precache();
}

bool CalculateLaunchVelocity(
	const Vector& start,
	const Vector& end,
	float gravity,
	float maxSpeed,
	Vector& outVelocity)
{
	Vector displacement = end - start;

	float distance = displacement.Length();

	if (gravity <= 0.0f)
		return false;

	if (distance <= 0.001f)
	{
		outVelocity.Init();
		return true;
	}

	// Calculate optimal flight time.
	float flightTime = sqrtf((2.0f * distance) / gravity);

	// Calculate required launch velocity.
	outVelocity = displacement / flightTime;

	// Compensate for gravity.
	outVelocity.z += 0.5f * gravity * flightTime;

	// Check maximum launch speed.
	if (outVelocity.Length() > maxSpeed)
		return false;

	return true;
}

Vector GetScreenRay(
	const Vector& origin,
	const QAngle& angles,
	float fov,
	float aspectRatio,
	float x,
	float y)
{
	Vector forward, right, up;
	AngleVectors(angles, &forward, &right, &up);

	float scale = tanf(DEG2RAD(fov * 0.5f));

	Vector direction =
		forward +
		right * ((2.0f * x - 1.0f) * aspectRatio * scale) +
		up * ((1.0f - 2.0f * y) * scale);

	VectorNormalize(direction);

	return direction;
}

extern ConVar sv_gravity;

void CPropPaintCannon::ShootAimThink()
{
	if (curTarget == -1)
	{
		lposition = m_currentTarget.pos;
		lpaintType = m_currentTarget.type;
	}
	else
	{
		lpaintType = m_cannonTargets[curTarget].type;
		lposition = m_cannonTargets[curTarget].pos;

		if ((curTarget + 1) >= m_cannonTargets.Count())
		{
			m_cannonTargets.RemoveAll();
			curTarget = -1;
		}
		else
		{
			curTarget++;
		}
	}

	Vector launchdir = lposition-GetAbsOrigin();
	VectorNormalize(launchdir);

	Vector lpos2 = lposition + (launchdir * 100);//theaperturecat HACK

	CalculateLaunchVelocity(GetAbsOrigin(), lpos2, sv_gravity.GetFloat(), paint_cannon_launch_speed.GetFloat(), lvelocity);

QAngle angles;
VectorAngles(lvelocity, angles);

// Model's forward axis points down (-Z).
angles.x += 90.0f;

SetAbsAngles(angles);

	SetThink(&CPropPaintCannon::ShootPaintBombThink);
	SetNextThink(gpGlobals->curtime + SHOOT_WAIT);
}
void CPropPaintCannon::PopulateTargetsFromImage(const char * fileName, const QAngle & angles)
{
	KeyValues* pKV = new KeyValues("PaintProjection");

	char buff[MAX_PATH];

	V_snprintf(buff, MAX_PATH, "scripts/%s.txt", fileName);


	QAngle ll(angles);

	//ll.x += 90.0f;

	float fov = pKV->GetFloat("fov", 120);
	float aspect = pKV->GetFloat("aspect", 1.0f);

	KeyValues* pFov = pKV->FindKey("fov", false);

	Msg("Root name: %s\n", pKV->GetName());
	Msg("FOV key exists: %s\n", pFov ? "YES" : "NO");

	if (pFov)
	{
		Msg("FOV raw value: %s\n", pFov->GetString());
	}

	Msg("FOV parsed: %f\n", pKV->GetFloat("fov", -999.0f));

	Msg("FOV: %f\n", fov);


	if (pKV->LoadFromFile(
		filesystem,
		buff,
		"GAME"))
	{
		KeyValues* pPoints = pKV->FindKey("points");

		if (pPoints)
		{
			for (KeyValues* pPoint = pPoints->GetFirstSubKey();
				pPoint;
				pPoint = pPoint->GetNextKey())
			{
				CannonTarget point;

				float x = pPoint->GetFloat("x");
				float y = pPoint->GetFloat("y");

				Vector dir = GetScreenRay(GetAbsOrigin(),ll,fov,aspect, x,y);

				trace_t tr;

				UTIL_TraceLine(
					GetAbsOrigin(),
					GetAbsOrigin() + dir * MAX_TRACE_LENGTH,
					MASK_SOLID,
					this,
					COLLISION_GROUP_NONE,
					&tr
				);

				point.pos = tr.endpos;



				point.type = (PaintPowerType)pPoint->GetInt("painttype",100);

				m_cannonTargets.AddToTail(point);
			}
		}
	}

	pKV->deleteThis();

	curTarget = 0;

	SetNextThink(gpGlobals->curtime);
}



void CPropPaintCannon::ShootPaintBombThink()
{
	//Try to create the paint bomb
	CPropPaintBomb* pPaintBomb = (CPropPaintBomb*)CreateEntityByName("prop_paint_bomb");
	if (pPaintBomb)
	{
		pPaintBomb->Precache();
		pPaintBomb->SetPaintPowerType(lpaintType);
		DispatchSpawn(pPaintBomb);

		//Now attempt to drop into the world
		//CBasePlayer* pPlayer = UTIL_GetCommandClient();
		//trace_t tr;
		//Vector vecForward;
		//pPlayer->EyeVectors(&vecForward);
		//UTIL_TraceLine(pPlayer->EyePosition(), pPlayer->EyePosition() + (vecForward * MAX_TRACE_LENGTH), MASK_SOLID, pPlayer, COLLISION_GROUP_NONE, &tr);

		//if (tr.fraction != 1.0)
		//{
		///	tr.endpos.z += 12;
		//	pPaintBomb->Teleport(&tr.endpos, NULL, NULL);
		//	UTIL_DropToFloor(pPaintBomb, MASK_SOLID);
		//}

		pPaintBomb->Teleport(&GetAbsOrigin(), NULL, &lvelocity);

		//pPaintBomb->SetAbsVelocity(velocity);

		//This entity should send its object caps to the client
		pPaintBomb->UpdateObjectCapsCache();
	}
	SetThink(&CPropPaintCannon::ShootAimThink);
	if (curTarget == -1)
	{
		SetNextThink(TICK_NEVER_THINK);
	}
	else
	{
		SetNextThink(gpGlobals->curtime + AIM_WAIT);
	}
}

void CPropPaintCannon::Spawn( void )
{
	BaseClass::Spawn();

	Precache();

	SetModel("models/props_underground/underground_paintdropper.mdl");

	SetThink( &CPropPaintCannon::ShootAimThink );
	SetNextThink( TICK_NEVER_THINK );

	//m_nBlobRandomSeed = RandomInt( -9999, 9999 );

	if( m_bStartActive )
	{
		StartPaintSpray();
	}

	//if ( m_nMaxBlobCount == 0 )
	//{
		// It if was zero, this may be the default value, the corresponding may have not been rebuilt. Let's put a reasonable value.
	//	m_nMaxBlobCount = 250;
	//}

	//m_hLightPositionEntity = gEntList.FindEntityByName( NULL, m_strLightPositionName );

	//m_flNoisyBlobPercentage = max_noisy_blobs_per_second.GetFloat() / m_flBlobsPerSecond;
}


void CPropPaintCannon::Activate( void )
{
	BaseClass::Activate();

	// when you restore the level, curtime could be big, so we hit the max blobs allocation
	m_flLastThinkTime = gpGlobals->curtime;

	if( m_bStartActive )
	{
		m_bStartActive = false;
		StartPaintSpray();
	}
}


void CPropPaintCannon::UpdateOnRemove( void )
{

	BaseClass::UpdateOnRemove();
}


int CPropPaintCannon::Save( ISave &save )
{
	if ( !BaseClass::Save( save ) )
		return 0;

	return 1;
}


int CPropPaintCannon::Restore( IRestore &restore )
{
	if ( !BaseClass::Restore( restore ) )
		return 0;

	return 1;
}


int CPropPaintCannon::UpdateTransmitState( void )
{
	//if( m_bSilent )
	//{
	//	return SetTransmitState( FL_EDICT_DONTSEND );
	//}

	return SetTransmitState( FL_EDICT_ALWAYS );
}

/*void CPropPaintCannon::PaintSprayerThink(void)
{
	if( m_bActive )
	{
		float flDeltaTime = gpGlobals->curtime - m_flLastThinkTime;
		m_flLastThinkTime = gpGlobals->curtime;
		SprayPaint( flDeltaTime );

		SetNextThink( gpGlobals->curtime );
	}
}*/


void CPropPaintCannon::InputStart( inputdata_t &inputData )
{
	StartPaintSpray();
}


void CPropPaintCannon::InputStop( inputdata_t &inputData )
{
	StopPaintSpray();
}
void CPropPaintCannon::StartPaintSpray( void )
{
	if( m_bActive == false )
	{
		m_bActive = true;

		//m_flAccumulatedTime = 1.0f / m_flBlobsPerSecond;
		
		//m_flStartTime = gpGlobals->curtime;
		//m_flLastThinkTime = gpGlobals->curtime;
		//SetNextThink( gpGlobals->curtime+1.0f );
	}
}

void CPropPaintCannon::SetPewTarget(const CannonTarget& cTarget)
{
	if (GetNextThink() == TICK_NEVER_THINK)
	{
		m_currentTarget = cTarget;
		SetNextThink(gpGlobals->curtime);
	}
}

void CPropPaintCannon::StopPaintSpray( void )
{
	m_bActive = false;

	//SetNextThink( TICK_NEVER_THINK );
}

CON_COMMAND_F(cannon_start_config, "Start cannon with config file", 0)
{
	CPropPaintCannon* pCannon =
		(CPropPaintCannon*)gEntList.FindEntityByClassname(
			NULL, "prop_paint_cannon"
		);

	if (!pCannon)
	{
		Warning("No paint cannon found!\n");
		return;
	}
	pCannon->PopulateTargetsFromImage("smile_projection", UTIL_GetLocalPlayer()->EyeAngles());
}

CON_COMMAND_F(launch_cannon, "Launch bomb from cannon at position (default !picker) color (BOUNCE_POWER). launch_cannon [x y z] [type_number]", 0)
{
	CannonTarget target;

	CPropPaintCannon* pCannon =
		(CPropPaintCannon*)gEntList.FindEntityByClassname(
			NULL, "prop_paint_cannon"
		);

	if (!pCannon)
	{
		Warning("No paint cannon found!\n");
		return;
	}

	if (args.ArgC() == 1)
	{
		CBasePlayer* pPlayer = UTIL_GetLocalPlayer();

		Vector forward;
		pPlayer->EyeVectors(&forward);

		Vector start = pPlayer->EyePosition();
		Vector end = start + forward * MAX_TRACE_LENGTH;

		trace_t tr;

		UTIL_TraceLine(
			start,
			end,
			MASK_SOLID,
			pPlayer,
			COLLISION_GROUP_NONE,
			&tr
		);

		if(!tr.DidHit())
		{ 
			return;
		}

		target.pos = tr.endpos;
	}
	else if(args.ArgC() >= 4)
	{
		target.pos.x = atof(args.Arg(1));
		target.pos.y = atof(args.Arg(2));
		target.pos.z = atof(args.Arg(3));
	}
	else
	{
		Warning("Give a full position!");
		return;
	}

	if (args.ArgC() == 5)
	{
		target.type = (PaintPowerType)atoi(args.Arg(4));
	}
	else
	{
		target.type = BOUNCE_POWER;
	}

	pCannon->SetPewTarget(target);
}