#include "vphysics_key_parser.h"

#include "parse_file.h"
#include "physics_surface_props.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#if 0
static bool EqualsCaseInsensitive( const char *pLhs, const char *pRhs )
{
	for ( ;; ++pLhs, ++pRhs )
	{
		char lhs = *pLhs;
		char rhs = *pRhs;
		if ( lhs >= 'A' && lhs <= 'Z' )
			lhs += 'a' - 'A';
		if ( rhs >= 'A' && rhs <= 'Z' )
			rhs += 'a' - 'A';
		if ( lhs != rhs )
			return false;
		if ( !lhs )
			return true;
	}
}

static void CopyString( char *pDest, const char *pSource, size_t nDestSize )
{
	const size_t nLength = strnlen( pSource, nDestSize - 1 );
	std::memcpy( pDest, pSource, nLength );
	std::memset( pDest + nLength, 0, nDestSize - nLength );
}

static float ReadFloat( const char *pValue )
{
	return static_cast<float>( std::atof( pValue ) );
}

static Vector ReadVector( const char *pValue )
{
	Vector vector( 0.0f, 0.0f, 0.0f );
	std::sscanf( pValue, "%f %f %f", &vector.x, &vector.y, &vector.z );
	return vector;
}

static Vector4D ReadVector4D( const char *pValue )
{
	Vector4D vector( 0.0f, 0.0f, 0.0f, 0.0f );
	std::sscanf( pValue, "%f %f %f %f", &vector.x, &vector.y, &vector.z, &vector.w );
	return vector;
}

CVPhysicsKeyParser::CVPhysicsKeyParser( const char *pKeyData )
: m_pText( pKeyData )
{
	m_BlockName[0] = '\0';
	NextBlock();
}

bool CVPhysicsKeyParser::ReadKeyValue( char *pKey, char *pValue )
{
	if ( !m_pText )
		return false;

	m_pText = ParseKeyValue( m_pText, pKey, pValue, MAX_TOKEN_LENGTH );
	return true;
}

void CVPhysicsKeyParser::NextBlock()
{
	char key[MAX_TOKEN_LENGTH];
	char value[MAX_TOKEN_LENGTH];

	do
	{
		if ( !ReadKeyValue( key, value ) )
		{
			m_BlockName[0] = '\0';
			return;
		}
	} while ( std::strcmp( value, "{" ) );

	CopyString( m_BlockName, key, sizeof( m_BlockName ) );
}

const char *CVPhysicsKeyParser::GetCurrentBlockName()
{
	return m_pText ? m_BlockName : nullptr;
}

bool CVPhysicsKeyParser::Finished()
{
	return !m_pText;
}

void CVPhysicsKeyParser::ParseSolid( solid_t *pSolid, IVPhysicsKeyHandler *unknownKeyHandler )
{
	if ( unknownKeyHandler )
		unknownKeyHandler->SetDefaults( pSolid );
	else
		std::memset( static_cast<void *>( pSolid ), 0, sizeof( *pSolid ) );

	pSolid->params.enableCollisions = false;

	char key[MAX_TOKEN_LENGTH];
	char value[MAX_TOKEN_LENGTH];

	while ( ReadKeyValue( key, value ) )
	{
		if ( key[0] == '}' )
		{
			NextBlock();
			return;
		}

		if ( EqualsCaseInsensitive( key, "index" ) )
			pSolid->index = std::atoi( value );
		else if ( EqualsCaseInsensitive( key, "name" ) )
			CopyString( pSolid->name, value, sizeof( pSolid->name ) );
		else if ( EqualsCaseInsensitive( key, "parent" ) )
			CopyString( pSolid->parent, value, sizeof( pSolid->parent ) );
		else if ( EqualsCaseInsensitive( key, "surfaceprop" ) )
			CopyString( pSolid->surfaceprop, value, sizeof( pSolid->surfaceprop ) );
		else if ( EqualsCaseInsensitive( key, "mass" ) )
			pSolid->params.mass = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "massCenterOverride" ) )
		{
			pSolid->massCenterOverride = ReadVector( value );
			pSolid->params.massCenterOverride = &pSolid->massCenterOverride;
		}
		else if ( EqualsCaseInsensitive( key, "inertia" ) )
			pSolid->params.inertia = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "damping" ) )
			pSolid->params.damping = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "rotdamping" ) )
			pSolid->params.rotdamping = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "volume" ) )
			pSolid->params.volume = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "drag" ) )
			pSolid->params.dragCoefficient = ReadFloat( value );
		else if ( !EqualsCaseInsensitive( key, "rollingdrag" ) && unknownKeyHandler )
			unknownKeyHandler->ParseKeyValue( pSolid, key, value );
	}
}

void CVPhysicsKeyParser::ParseFluid( fluid_t *pFluid, IVPhysicsKeyHandler *unknownKeyHandler )
{
	pFluid->index = -1;

	if ( unknownKeyHandler )
	{
		unknownKeyHandler->SetDefaults( pFluid );
	}
	else
	{
		std::memset( static_cast<void *>( pFluid ), 0, sizeof( *pFluid ) );
		CopyString( pFluid->surfaceprop, "water", sizeof( pFluid->surfaceprop ) );
	}

	char key[MAX_TOKEN_LENGTH];
	char value[MAX_TOKEN_LENGTH];

	while ( ReadKeyValue( key, value ) )
	{
		if ( key[0] == '}' )
		{
			NextBlock();
			return;
		}

		fluidparams_t &params = pFluid->params;
		if ( EqualsCaseInsensitive( key, "index" ) )
			pFluid->index = std::atoi( value );
		else if ( EqualsCaseInsensitive( key, "damping" ) )
			params.damping = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "surfaceplane" ) )
			params.surfacePlane = ReadVector4D( value );
		else if ( EqualsCaseInsensitive( key, "currentvelocity" ) )
			params.currentVelocity = ReadVector( value );
		else if ( EqualsCaseInsensitive( key, "contents" ) )
			params.contents = std::atoi( value );
		else if ( EqualsCaseInsensitive( key, "surfaceprop" ) )
			CopyString( pFluid->surfaceprop, value, sizeof( pFluid->surfaceprop ) );
		else if ( unknownKeyHandler )
			unknownKeyHandler->ParseKeyValue( pFluid, key, value );
	}
}

void CVPhysicsKeyParser::ParseRagdollConstraint( constraint_ragdollparams_t *pConstraint, IVPhysicsKeyHandler *unknownKeyHandler )
{
	if ( unknownKeyHandler )
	{
		unknownKeyHandler->SetDefaults( pConstraint );
	}
	else
	{
		std::memset( static_cast<void *>( pConstraint ), 0, sizeof( *pConstraint ) );
		pConstraint->parentIndex = -1;
		pConstraint->childIndex = -1;
	}

	pConstraint->useClockwiseRotations = true;

	char key[MAX_TOKEN_LENGTH];
	char value[MAX_TOKEN_LENGTH];

	while ( ReadKeyValue( key, value ) )
	{
		if ( key[0] == '}' )
		{
			NextBlock();
			return;
		}

		constraint_axislimit_t *axes = pConstraint->axes;
		if ( EqualsCaseInsensitive( key, "parent" ) )
			pConstraint->parentIndex = std::atoi( value );
		else if ( EqualsCaseInsensitive( key, "child" ) )
			pConstraint->childIndex = std::atoi( value );
		else if ( EqualsCaseInsensitive( key, "xmin" ) )
			axes[0].minRotation = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "xmax" ) )
			axes[0].maxRotation = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "xfriction" ) )
		{
			axes[0].angularVelocity = 0.0f;
			axes[0].torque = ReadFloat( value );
		}
		else if ( EqualsCaseInsensitive( key, "ymin" ) )
			axes[1].minRotation = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "ymax" ) )
			axes[1].maxRotation = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "yfriction" ) )
		{
			axes[1].angularVelocity = 0.0f;
			axes[1].torque = ReadFloat( value );
		}
		else if ( EqualsCaseInsensitive( key, "zmin" ) )
			axes[2].minRotation = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "zmax" ) )
			axes[2].maxRotation = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "zfriction" ) )
		{
			axes[2].angularVelocity = 0.0f;
			axes[2].torque = ReadFloat( value );
		}
		else if ( unknownKeyHandler )
			unknownKeyHandler->ParseKeyValue( pConstraint, key, value );
	}
}

void CVPhysicsKeyParser::ParseSurfaceTable( int *table, IVPhysicsKeyHandler * )
{
	char key[MAX_TOKEN_LENGTH];
	char value[MAX_TOKEN_LENGTH];

	while ( ReadKeyValue( key, value ) )
	{
		if ( key[0] == '}' )
		{
			NextBlock();
			return;
		}

		const int nSurfaceIndex = g_PhysicsSurfaceProps.GetSurfaceIndex( key );
		const unsigned int nTableIndex = static_cast<unsigned int>( std::atoi( value ) );
		if ( nTableIndex < 128 )
			table[nTableIndex] = nSurfaceIndex;
	}
}

void CVPhysicsKeyParser::ParseCustom( void *pCustom, IVPhysicsKeyHandler *unknownKeyHandler )
{
	if ( unknownKeyHandler )
		unknownKeyHandler->SetDefaults( pCustom );

	char key[MAX_TOKEN_LENGTH];
	char value[MAX_TOKEN_LENGTH];
	int nDepth = 0;

	while ( ReadKeyValue( key, value ) )
	{
		if ( !m_pText )
			continue;

		if ( key[0] == '{' )
		{
			++nDepth;
			continue;
		}

		if ( value[0] == '{' )
		{
			++nDepth;
		}
		else if ( key[0] == '}' )
		{
			if ( --nDepth < 0 )
			{
				NextBlock();
				return;
			}
			continue;
		}

		if ( unknownKeyHandler )
			unknownKeyHandler->ParseKeyValue( pCustom, key, value );
	}
}

void CVPhysicsKeyParser::ParseVehicle( vehicleparams_t *pVehicle, IVPhysicsKeyHandler *unknownKeyHandler )
{
	if ( unknownKeyHandler )
		unknownKeyHandler->SetDefaults( pVehicle );
	else
		std::memset( static_cast<void *>( pVehicle ), 0, sizeof( *pVehicle ) );

	char key[MAX_TOKEN_LENGTH];
	char value[MAX_TOKEN_LENGTH];

	while ( ReadKeyValue( key, value ) )
	{
		if ( key[0] == '}' )
		{
			NextBlock();
			return;
		}

		if ( value[0] == '{' )
		{
			if ( EqualsCaseInsensitive( key, "axle" ) )
			{
				if ( static_cast<unsigned int>( pVehicle->axleCount ) < VEHICLE_MAX_AXLE_COUNT )
				{
					ParseAxle( pVehicle->axles[pVehicle->axleCount] );
					++pVehicle->axleCount;
				}
			}
			else if ( EqualsCaseInsensitive( key, "body" ) )
				ParseBody( pVehicle->body );
			else if ( EqualsCaseInsensitive( key, "engine" ) )
				ParseEngine( pVehicle->engine );
			else if ( EqualsCaseInsensitive( key, "steering" ) )
				ParseSteering( pVehicle->steering );
			else
				SkipBlock();
		}
		else if ( EqualsCaseInsensitive( key, "wheelsperaxle" ) )
		{
			pVehicle->wheelsPerAxle = std::atoi( value );
		}
	}
}

void CVPhysicsKeyParser::ParseAxle( vehicle_axleparams_t &axle )
{
	std::memset( static_cast<void *>( &axle ), 0, sizeof( axle ) );

	char key[MAX_TOKEN_LENGTH];
	char value[MAX_TOKEN_LENGTH];

	while ( ReadKeyValue( key, value ) )
	{
		if ( key[0] == '}' )
			return;

		if ( value[0] == '{' )
		{
			if ( EqualsCaseInsensitive( key, "wheel" ) )
				ParseWheel( axle.wheels );
			else if ( EqualsCaseInsensitive( key, "suspension" ) )
				ParseSuspension( axle.suspension );
			else
				SkipBlock();
		}
		else if ( EqualsCaseInsensitive( key, "offset" ) )
			axle.offset = ReadVector( value );
		else if ( EqualsCaseInsensitive( key, "wheeloffset" ) )
			axle.wheelOffset = ReadVector( value );
		else if ( EqualsCaseInsensitive( key, "torquefactor" ) )
			axle.torqueFactor = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "brakefactor" ) )
			axle.brakeFactor = ReadFloat( value );
	}
}

void CVPhysicsKeyParser::ParseWheel( vehicle_wheelparams_t &wheel )
{
	char key[MAX_TOKEN_LENGTH];
	char value[MAX_TOKEN_LENGTH];

	while ( ReadKeyValue( key, value ) )
	{
		if ( key[0] == '}' )
			return;

		if ( EqualsCaseInsensitive( key, "radius" ) )
			wheel.radius = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "mass" ) )
			wheel.mass = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "inertia" ) )
			wheel.inertia = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "damping" ) )
			wheel.damping = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "rotdamping" ) )
			wheel.rotdamping = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "frictionscale" ) )
			wheel.frictionScale = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "material" ) )
			wheel.materialIndex = g_PhysicsSurfaceProps.GetSurfaceIndex( value );
		else if ( EqualsCaseInsensitive( key, "skidmaterial" ) )
			wheel.skidMaterialIndex = g_PhysicsSurfaceProps.GetSurfaceIndex( value );
		else if ( EqualsCaseInsensitive( key, "brakematerial" ) )
			wheel.brakeMaterialIndex = g_PhysicsSurfaceProps.GetSurfaceIndex( value );
	}
}

void CVPhysicsKeyParser::ParseSuspension( vehicle_suspensionparams_t &suspension )
{
	char key[MAX_TOKEN_LENGTH];
	char value[MAX_TOKEN_LENGTH];

	while ( ReadKeyValue( key, value ) )
	{
		if ( key[0] == '}' )
			return;

		if ( EqualsCaseInsensitive( key, "springconstant" ) )
			suspension.springConstant = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "springdamping" ) )
			suspension.springDamping = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "stabilizerconstant" ) )
			suspension.stabilizerConstant = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "springdampingcompression" ) )
			suspension.springDampingCompression = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "maxbodyforce" ) )
			suspension.maxBodyForce = ReadFloat( value );
	}
}

void CVPhysicsKeyParser::ParseBody( vehicle_bodyparams_t &body )
{
	char key[MAX_TOKEN_LENGTH];
	char value[MAX_TOKEN_LENGTH];

	while ( ReadKeyValue( key, value ) )
	{
		if ( key[0] == '}' )
			return;

		if ( EqualsCaseInsensitive( key, "massCenterOverride" ) )
			body.massCenterOverride = ReadVector( value );
		else if ( EqualsCaseInsensitive( key, "addgravity" ) )
			body.addGravity = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "maxAngularVelocity" ) )
			body.maxAngularVelocity = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "massOverride" ) )
			body.massOverride = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "tiltforce" ) )
			body.tiltForce = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "tiltforceheight" ) )
			body.tiltForceHeight = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "countertorquefactor" ) )
			body.counterTorqueFactor = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "keepuprighttorque" ) )
			body.keepUprightTorque = ReadFloat( value );
	}
}

void CVPhysicsKeyParser::ParseEngine( vehicle_engineparams_t &engine )
{
	char key[MAX_TOKEN_LENGTH];
	char value[MAX_TOKEN_LENGTH];

	while ( ReadKeyValue( key, value ) )
	{
		if ( key[0] == '}' )
			return;

		if ( value[0] == '{' )
		{
			if ( EqualsCaseInsensitive( key, "boost" ) )
				ParseBoost( engine );
			else
				SkipBlock();
		}
		else if ( EqualsCaseInsensitive( key, "gear" ) )
		{
			if ( static_cast<unsigned int>( engine.gearCount ) < VEHICLE_MAX_GEAR_COUNT )
			{
				engine.gearRatio[engine.gearCount] = ReadFloat( value );
				++engine.gearCount;
			}
		}
		else if ( EqualsCaseInsensitive( key, "horsepower" ) )
			engine.horsepower = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "maxSpeed" ) )
			engine.maxSpeed = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "maxReverseSpeed" ) )
			engine.maxRevSpeed = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "axleratio" ) )
			engine.axleRatio = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "maxRPM" ) )
			engine.maxRPM = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "throttleTime" ) )
			engine.throttleTime = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "AutoTransmission" ) )
			engine.isAutoTransmission = std::atoi( value ) != 0;
		else if ( EqualsCaseInsensitive( key, "shiftUpRPM" ) )
			engine.shiftUpRPM = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "shiftDownRPM" ) )
			engine.shiftDownRPM = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "autobrakeSpeedGain" ) )
			engine.autobrakeSpeedGain = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "autobrakeSpeedFactor" ) )
			engine.autobrakeSpeedFactor = ReadFloat( value );
	}
}

void CVPhysicsKeyParser::ParseBoost( vehicle_engineparams_t &engine )
{
	char key[MAX_TOKEN_LENGTH];
	char value[MAX_TOKEN_LENGTH];

	while ( ReadKeyValue( key, value ) )
	{
		if ( key[0] == '}' )
			return;

		if ( EqualsCaseInsensitive( key, "force" ) )
			engine.boostForce = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "duration" ) )
			engine.boostDuration = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "delay" ) )
			engine.boostDelay = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "maxspeed" ) )
			engine.boostMaxSpeed = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "torqueboost" ) )
			engine.torqueBoost = std::atoi( value ) != 0;
	}
}

void CVPhysicsKeyParser::ParseSteering( vehicle_steeringparams_t &steering )
{
	char key[MAX_TOKEN_LENGTH];
	char value[MAX_TOKEN_LENGTH];

	while ( ReadKeyValue( key, value ) )
	{
		if ( key[0] == '}' )
			return;

		if ( EqualsCaseInsensitive( key, "degreesSlow" ) )
			steering.degreesSlow = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "degreesFast" ) )
			steering.degreesFast = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "degreesBoost" ) )
			steering.degreesBoost = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "fastcarspeed" ) )
			steering.speedFast = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "slowcarspeed" ) )
			steering.speedSlow = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "slowsteeringrate" ) )
			steering.steeringRateSlow = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "faststeeringrate" ) )
			steering.steeringRateFast = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "steeringRestRateSlow" ) )
			steering.steeringRestRateSlow = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "steeringRestRateFast" ) )
			steering.steeringRestRateFast = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "throttleSteeringRestRateFactor" ) )
			steering.throttleSteeringRestRateFactor = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "boostSteeringRestRateFactor" ) )
			steering.boostSteeringRestRateFactor = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "boostSteeringRateFactor" ) )
			steering.boostSteeringRateFactor = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "steeringExponent" ) )
			steering.steeringExponent = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "turnThrottleReduceSlow" ) )
			steering.turnThrottleReduceSlow = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "turnThrottleReduceFast" ) )
			steering.turnThrottleReduceFast = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "brakeSteeringRateFactor" ) )
			steering.brakeSteeringRateFactor = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "powerSlideAccel" ) )
			steering.powerSlideAccel = ReadFloat( value );
		else if ( EqualsCaseInsensitive( key, "skidallowed" ) )
			steering.isSkidAllowed = std::atoi( value ) != 0;
		else if ( EqualsCaseInsensitive( key, "dustcloud" ) )
			steering.dustCloud = std::atoi( value ) != 0;
	}
}

void CVPhysicsKeyParser::SkipBlock()
{
	ParseCustom( nullptr, nullptr );
}
#endif


//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose:
//
// $NoKeywords: $
//
//=============================================================================//
//#include "cbase.h"

#include "tier1/strtools.h"
#include "vphysics/constraints.h"
#include "vphysics/vehicles.h"
#include "filesystem_helpers.h"
#include "bspfile.h"
#include "utlbuffer.h"
#include "vphysics/collision_set.h"
// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

static void ReadVector( const char *pString, Vector &out )
{
	float x, y, z;
	sscanf( pString, "%f %f %f", &x, &y, &z );
	out[0] = x;
	out[1] = y;
	out[2] = z;
}

static void ReadAngles( const char *pString, QAngle &out )
{
	float x, y, z;
	sscanf( pString, "%f %f %f", &x, &y, &z );
	out[0] = x;
	out[1] = y;
	out[2] = z;
}

static void ReadVector4D( const char *pString, Vector4D &out )
{
	float x, y, z, w;
	sscanf( pString, "%f %f %f %f", &x, &y, &z, &w );
	out[0] = x;
	out[1] = y;
	out[2] = z;
	out[3] = w;
}

static constexpr size_t MAX_TOKEN_LENGTH = 1024;

class CVPhysicsParse : public IVPhysicsKeyParser
{
public:
	~CVPhysicsParse() {}

	CVPhysicsParse( const char *pKeyData );
	void NextBlock( void );

	const char *GetCurrentBlockName( void );
	bool Finished( void );
	void ParseSolid( solid_t *pSolid, IVPhysicsKeyHandler *unknownKeyHandler );
	void ParseFluid( fluid_t *pFluid, IVPhysicsKeyHandler *unknownKeyHandler );
	void ParseRagdollConstraint( constraint_ragdollparams_t *pConstraint, IVPhysicsKeyHandler *unknownKeyHandler );
	void ParseSurfaceTable( int *table, IVPhysicsKeyHandler *unknownKeyHandler );
	void ParseSurfaceTablePacked( CUtlVector<char> &out );
	void ParseVehicle( vehicleparams_t *pVehicle, IVPhysicsKeyHandler *unknownKeyHandler );
	void ParseCustom( void *pCustom, IVPhysicsKeyHandler *unknownKeyHandler );

	void SkipBlock( void ) { ParseCustom( NULL, NULL ); }

	//lwss add
	void ParseCollisionRules( ragdollcollisionrules_t *pRules, IVPhysicsKeyHandler *unknownKeyHandler );
	void ParseRagdollAnimatedFriction( ragdollanimatedfriction_t *pFriction, IVPhysicsKeyHandler *unknownKeyHandler );
	//lwss end

private:
	void ParseVehicleAxle( vehicle_axleparams_t &axle );
	void ParseVehicleWheel( vehicle_wheelparams_t &wheel );
	void ParseVehicleSuspension( vehicle_suspensionparams_t &suspension );
	void ParseVehicleBody( vehicle_bodyparams_t &body );
	void ParseVehicleEngine( vehicle_engineparams_t &engine );
	void ParseVehicleEngineBoost( vehicle_engineparams_t &engine );
	void ParseVehicleSteering( vehicle_steeringparams_t &steering );

	const char *m_pText;
	char m_blockName[MAX_TOKEN_LENGTH];
};

CVPhysicsParse::CVPhysicsParse( const char *pKeyData )
{
	m_pText = pKeyData;
	NextBlock();
}

void CVPhysicsParse::NextBlock( void )
{
	char key[MAX_TOKEN_LENGTH ], value[MAX_TOKEN_LENGTH ];
	while ( m_pText )
	{
		m_pText = ParseKeyValue( m_pText, key, value, MAX_TOKEN_LENGTH );
		if ( !Q_strcmp( value, "{" ) )
		{
			V_strcpy_safe( m_blockName, key );
			return;
		}
	}

	// Make sure m_blockName is initialized -- should this be done?
	m_blockName[0] = 0;
}

const char *CVPhysicsParse::GetCurrentBlockName( void )
{
	if ( m_pText )
		return m_blockName;

	return NULL;
}

bool CVPhysicsParse::Finished( void )
{
	if ( m_pText )
		return false;

	return true;
}

void CVPhysicsParse::ParseSolid( solid_t *pSolid, IVPhysicsKeyHandler *unknownKeyHandler )
{
	char key[MAX_TOKEN_LENGTH ], value[MAX_TOKEN_LENGTH ];
	key[0] = 0;

	if ( unknownKeyHandler )
	{
		unknownKeyHandler->SetDefaults( pSolid );
	}
	else
	{
		memset( pSolid, 0, sizeof( *pSolid ) );
	}

	// disable these until the ragdoll is created
	pSolid->params.enableCollisions = false;

	while ( m_pText )
	{
		m_pText = ParseKeyValue( m_pText, key, value, MAX_TOKEN_LENGTH );
		if ( key[0] == '}' )
		{
			NextBlock();
			return;
		}

		if ( !Q_stricmp( key, "index" ) )
		{
			pSolid->index = atoi( value );
		}
		else if ( !Q_stricmp( key, "name" ) )
		{
			Q_strncpy( pSolid->name, value, sizeof( pSolid->name ) );
		}
		else if ( !Q_stricmp( key, "parent" ) )
		{
			Q_strncpy( pSolid->parent, value, sizeof( pSolid->parent ) );
		}
		else if ( !Q_stricmp( key, "surfaceprop" ) )
		{
			Q_strncpy( pSolid->surfaceprop, value, sizeof( pSolid->surfaceprop ) );
		}
		else if ( !Q_stricmp( key, "mass" ) )
		{
			pSolid->params.mass = atof( value );
		}
		else if ( !Q_stricmp( key, "massCenterOverride" ) )
		{
			ReadVector( value, pSolid->massCenterOverride );
			pSolid->params.massCenterOverride = &pSolid->massCenterOverride;
		}
		else if ( !Q_stricmp( key, "inertia" ) )
		{
			pSolid->params.inertia = atof( value );
		}
		else if ( !Q_stricmp( key, "damping" ) )
		{
			pSolid->params.damping = atof( value );
		}
		else if ( !Q_stricmp( key, "rotdamping" ) )
		{
			pSolid->params.rotdamping = atof( value );
		}
		else if ( !Q_stricmp( key, "volume" ) )
		{
			pSolid->params.volume = atof( value );
		}
		else if ( !Q_stricmp( key, "drag" ) )
		{
			pSolid->params.dragCoefficient = atof( value );
		}
		else if ( !Q_stricmp( key, "rollingdrag" ) )
		{
			//pSolid->params.rollingDrag = atof(value);
		}
		else
		{
			if ( unknownKeyHandler )
			{
				unknownKeyHandler->ParseKeyValue( pSolid, key, value );
			}
		}
	}
}

void CVPhysicsParse::ParseRagdollConstraint( constraint_ragdollparams_t *pConstraint, IVPhysicsKeyHandler *unknownKeyHandler )
{
	char key[MAX_TOKEN_LENGTH ], value[MAX_TOKEN_LENGTH ];

	key[0] = 0;
	if ( unknownKeyHandler )
	{
		unknownKeyHandler->SetDefaults( pConstraint );
	}
	else
	{
		memset( pConstraint, 0, sizeof( *pConstraint ) );
		pConstraint->childIndex = -1;
		pConstraint->parentIndex = -1;
	}

	// BUGBUG: xmin/xmax, ymin/ymax, zmin/zmax specify clockwise rotations.
	// BUGBUG: HL rotations are counter-clockwise, so reverse these limits at some point!!!
	pConstraint->useClockwiseRotations = true;

	while ( m_pText )
	{
		m_pText = ParseKeyValue( m_pText, key, value, MAX_TOKEN_LENGTH );
		if ( key[0] == '}' )
		{
			NextBlock();
			return;
		}

		if ( !Q_stricmp( key, "parent" ) )
		{
			pConstraint->parentIndex = atoi( value );
		}
		else if ( !Q_stricmp( key, "child" ) )
		{
			pConstraint->childIndex = atoi( value );
		}
		else if ( !Q_stricmp( key, "xmin" ) )
		{
			pConstraint->axes[0].minRotation = atof( value );
		}
		else if ( !Q_stricmp( key, "xmax" ) )
		{
			pConstraint->axes[0].maxRotation = atof( value );
		}
		else if ( !Q_stricmp( key, "xfriction" ) )
		{
			pConstraint->axes[0].angularVelocity = 0;
			pConstraint->axes[0].torque = atof( value );
		}
		else if ( !Q_stricmp( key, "ymin" ) )
		{
			pConstraint->axes[1].minRotation = atof( value );
		}
		else if ( !Q_stricmp( key, "ymax" ) )
		{
			pConstraint->axes[1].maxRotation = atof( value );
		}
		else if ( !Q_stricmp( key, "yfriction" ) )
		{
			pConstraint->axes[1].angularVelocity = 0;
			pConstraint->axes[1].torque = atof( value );
		}
		else if ( !Q_stricmp( key, "zmin" ) )
		{
			pConstraint->axes[2].minRotation = atof( value );
		}
		else if ( !Q_stricmp( key, "zmax" ) )
		{
			pConstraint->axes[2].maxRotation = atof( value );
		}
		else if ( !Q_stricmp( key, "zfriction" ) )
		{
			pConstraint->axes[2].angularVelocity = 0;
			pConstraint->axes[2].torque = atof( value );
		}
		else
		{
			if ( unknownKeyHandler )
			{
				unknownKeyHandler->ParseKeyValue( pConstraint, key, value );
			}
		}
	}
}

void CVPhysicsParse::ParseFluid( fluid_t *pFluid, IVPhysicsKeyHandler *unknownKeyHandler )
{
	char key[MAX_TOKEN_LENGTH ], value[MAX_TOKEN_LENGTH ];

	key[0] = 0;
	pFluid->index = -1;
	if ( unknownKeyHandler )
	{
		unknownKeyHandler->SetDefaults( pFluid );
	}
	else
	{
		memset( pFluid, 0, sizeof( *pFluid ) );
		// HACKHACK: This is a reasonable default even though it is hardcoded
		V_strcpy_safe( pFluid->surfaceprop, "water" );
	}

	while ( m_pText )
	{
		m_pText = ParseKeyValue( m_pText, key, value, MAX_TOKEN_LENGTH );
		if ( key[0] == '}' )
		{
			NextBlock();
			return;
		}

		if ( !Q_stricmp( key, "index" ) )
		{
			pFluid->index = atoi( value );
		}
		else if ( !Q_stricmp( key, "damping" ) )
		{
			pFluid->params.damping = atof( value );
		}
		else if ( !Q_stricmp( key, "surfaceplane" ) )
		{
			ReadVector4D( value, pFluid->params.surfacePlane );
		}
		else if ( !Q_stricmp( key, "currentvelocity" ) )
		{
			ReadVector( value, pFluid->params.currentVelocity );
		}
		else if ( !Q_stricmp( key, "contents" ) )
		{
			pFluid->params.contents = atoi( value );
		}
		else if ( !Q_stricmp( key, "surfaceprop" ) )
		{
			Q_strncpy( pFluid->surfaceprop, value, sizeof( pFluid->surfaceprop ) );
		}
		else
		{
			if ( unknownKeyHandler )
			{
				unknownKeyHandler->ParseKeyValue( pFluid, key, value );
			}
		}
	}
}

void CVPhysicsParse::ParseSurfaceTable( int *table, IVPhysicsKeyHandler *unknownKeyHandler )
{
	char key[MAX_TOKEN_LENGTH ], value[MAX_TOKEN_LENGTH ];

	key[0] = 0;
	while ( m_pText )
	{
		m_pText = ParseKeyValue( m_pText, key, value, MAX_TOKEN_LENGTH );
		if ( key[0] == '}' )
		{
			NextBlock();
			return;
		}

		int propIndex = g_PhysicsSurfaceProps.GetSurfaceIndex( key );
		int tableIndex = atoi( value );
		if ( tableIndex >= 0 && tableIndex < 128 )
		{
			table[tableIndex] = propIndex;
		}
	}
}

void CVPhysicsParse::ParseSurfaceTablePacked( CUtlVector<char> &out )
{
	char key[MAX_TOKEN_LENGTH ], value[MAX_TOKEN_LENGTH ];

	key[0] = 0;
	int lastIndex = 0;
	while ( m_pText )
	{
		m_pText = ParseKeyValue( m_pText, key, value, MAX_TOKEN_LENGTH );
		if ( key[0] == '}' )
		{
			NextBlock();
			return;
		}

		int len = Q_strlen( key );
		int outIndex = out.AddMultipleToTail( len + 1 );
		memcpy( &out[outIndex], key, len + 1 );
		int tableIndex = atoi( value );
		Assert( tableIndex == lastIndex + 1 );
		lastIndex = tableIndex;
	}
}

void CVPhysicsParse::ParseVehicleAxle( vehicle_axleparams_t &axle )
{
	char key[MAX_TOKEN_LENGTH ], value[MAX_TOKEN_LENGTH ];

	memset( &axle, 0, sizeof( axle ) );
	key[0] = 0;
	while ( m_pText )
	{
		m_pText = ParseKeyValue( m_pText, key, value, MAX_TOKEN_LENGTH );
		if ( key[0] == '}' )
			return;

		// parse subchunks
		if ( value[0] == '{' )
		{
			if ( !Q_stricmp( key, "wheel" ) )
			{
				ParseVehicleWheel( axle.wheels );
			}
			else if ( !Q_stricmp( key, "suspension" ) )
			{
				ParseVehicleSuspension( axle.suspension );
			}
			else
			{
				SkipBlock();
			}
		}
		else if ( !Q_stricmp( key, "offset" ) )
		{
			ReadVector( value, axle.offset );
		}
		else if ( !Q_stricmp( key, "wheeloffset" ) )
		{
			ReadVector( value, axle.wheelOffset );
		}
		else if ( !Q_stricmp( key, "torquefactor" ) )
		{
			axle.torqueFactor = atof( value );
		}
		else if ( !Q_stricmp( key, "brakefactor" ) )
		{
			axle.brakeFactor = atof( value );
		}
	}
}

void CVPhysicsParse::ParseVehicleWheel( vehicle_wheelparams_t &wheel )
{
	char key[MAX_TOKEN_LENGTH ], value[MAX_TOKEN_LENGTH ];

	key[0] = 0;
	while ( m_pText )
	{
		m_pText = ParseKeyValue( m_pText, key, value, MAX_TOKEN_LENGTH );
		if ( key[0] == '}' )
			return;

		if ( !Q_stricmp( key, "radius" ) )
		{
			wheel.radius = atof( value );
		}
		else if ( !Q_stricmp( key, "mass" ) )
		{
			wheel.mass = atof( value );
		}
		else if ( !Q_stricmp( key, "inertia" ) )
		{
			wheel.inertia = atof( value );
		}
		else if ( !Q_stricmp( key, "damping" ) )
		{
			wheel.damping = atof( value );
		}
		else if ( !Q_stricmp( key, "rotdamping" ) )
		{
			wheel.rotdamping = atof( value );
		}
		else if ( !Q_stricmp( key, "frictionscale" ) )
		{
			wheel.frictionScale = atof( value );
		}
		else if ( !Q_stricmp( key, "material" ) )
		{
			wheel.materialIndex = g_PhysicsSurfaceProps.GetSurfaceIndex( value );
		}
		else if ( !Q_stricmp( key, "skidmaterial" ) )
		{
			wheel.skidMaterialIndex = g_PhysicsSurfaceProps.GetSurfaceIndex( value );
		}
		else if ( !Q_stricmp( key, "brakematerial" ) )
		{
			wheel.brakeMaterialIndex = g_PhysicsSurfaceProps.GetSurfaceIndex( value );
		}
	}
}

void CVPhysicsParse::ParseVehicleSuspension( vehicle_suspensionparams_t &suspension )
{
	char key[MAX_TOKEN_LENGTH ], value[MAX_TOKEN_LENGTH ];

	key[0] = 0;
	while ( m_pText )
	{
		m_pText = ParseKeyValue( m_pText, key, value, MAX_TOKEN_LENGTH );
		if ( key[0] == '}' )
			return;

		if ( !Q_stricmp( key, "springconstant" ) )
		{
			suspension.springConstant = atof( value );
		}
		else if ( !Q_stricmp( key, "springdamping" ) )
		{
			suspension.springDamping = atof( value );
		}
		else if ( !Q_stricmp( key, "stabilizerconstant" ) )
		{
			suspension.stabilizerConstant = atof( value );
		}
		else if ( !Q_stricmp( key, "springdampingcompression" ) )
		{
			suspension.springDampingCompression = atof( value );
		}
		else if ( !Q_stricmp( key, "maxbodyforce" ) )
		{
			suspension.maxBodyForce = atof( value );
		}
	}
}

void CVPhysicsParse::ParseVehicleBody( vehicle_bodyparams_t &body )
{
	char key[MAX_TOKEN_LENGTH ], value[MAX_TOKEN_LENGTH ];

	key[0] = 0;
	while ( m_pText )
	{
		m_pText = ParseKeyValue( m_pText, key, value, MAX_TOKEN_LENGTH );
		if ( key[0] == '}' )
			return;

		if ( !Q_stricmp( key, "massCenterOverride" ) )
		{
			ReadVector( value, body.massCenterOverride );
		}
		else if ( !Q_stricmp( key, "addgravity" ) )
		{
			body.addGravity = atof( value );
		}
		else if ( !Q_stricmp( key, "maxAngularVelocity" ) )
		{
			body.maxAngularVelocity = atof( value );
		}
		else if ( !Q_stricmp( key, "massOverride" ) )
		{
			body.massOverride = atof( value );
		}
		else if ( !Q_stricmp( key, "tiltforce" ) )
		{
			body.tiltForce = atof( value );
		}
		else if ( !Q_stricmp( key, "tiltforceheight" ) )
		{
			body.tiltForceHeight = atof( value );
		}
		else if ( !Q_stricmp( key, "countertorquefactor" ) )
		{
			body.counterTorqueFactor = atof( value );
		}
		else if ( !Q_stricmp( key, "keepuprighttorque" ) )
		{
			body.keepUprightTorque = atof( value );
		}
	}
}

void CVPhysicsParse::ParseVehicleEngineBoost( vehicle_engineparams_t &engine )
{
	char key[MAX_TOKEN_LENGTH ], value[MAX_TOKEN_LENGTH ];

	key[0] = 0;
	while ( m_pText )
	{
		m_pText = ParseKeyValue( m_pText, key, value, MAX_TOKEN_LENGTH );
		if ( key[0] == '}' )
			return;
		// parse subchunks
		if ( !Q_stricmp( key, "force" ) )
		{
			engine.boostForce = atof( value );
		}
		else if ( !Q_stricmp( key, "duration" ) )
		{
			engine.boostDuration = atof( value );
		}
		else if ( !Q_stricmp( key, "delay" ) )
		{
			engine.boostDelay = atof( value );
		}
		else if ( !Q_stricmp( key, "maxspeed" ) )
		{
			engine.boostMaxSpeed = atof( value );
		}
		else if ( !Q_stricmp( key, "torqueboost" ) )
		{
			engine.torqueBoost = atoi( value ) != 0 ? true : false;
		}
	}
}

void CVPhysicsParse::ParseVehicleEngine( vehicle_engineparams_t &engine )
{
	char key[MAX_TOKEN_LENGTH ], value[MAX_TOKEN_LENGTH ];

	key[0] = 0;
	while ( m_pText )
	{
		m_pText = ParseKeyValue( m_pText, key, value, MAX_TOKEN_LENGTH );
		if ( key[0] == '}' )
			return;
		// parse subchunks
		if ( value[0] == '{' )
		{
			if ( !Q_stricmp( key, "boost" ) )
			{
				ParseVehicleEngineBoost( engine );
			}
			else
			{
				SkipBlock();
			}
		}
		else if ( !Q_stricmp( key, "gear" ) )
		{
			// Protect against exploits/overruns
			if ( engine.gearCount < ARRAYSIZE( engine.gearRatio ) )
			{
				engine.gearRatio[engine.gearCount] = atof( value );
				engine.gearCount++;
			}
			else
			{
				Assert( 0 );
			}
		}
		else if ( !Q_stricmp( key, "horsepower" ) )
		{
			engine.horsepower = atof( value );
		}
		else if ( !Q_stricmp( key, "maxSpeed" ) )
		{
			engine.maxSpeed = atof( value );
		}
		else if ( !Q_stricmp( key, "maxReverseSpeed" ) )
		{
			engine.maxRevSpeed = atof( value );
		}
		else if ( !Q_stricmp( key, "axleratio" ) )
		{
			engine.axleRatio = atof( value );
		}
		else if ( !Q_stricmp( key, "maxRPM" ) )
		{
			engine.maxRPM = atof( value );
		}
		else if ( !Q_stricmp( key, "throttleTime" ) )
		{
			engine.throttleTime = atof( value );
		}
		else if ( !Q_stricmp( key, "AutoTransmission" ) )
		{
			engine.isAutoTransmission = atoi( value ) != 0 ? true : false;
		}
		else if ( !Q_stricmp( key, "shiftUpRPM" ) )
		{
			engine.shiftUpRPM = atof( value );
		}
		else if ( !Q_stricmp( key, "shiftDownRPM" ) )
		{
			engine.shiftDownRPM = atof( value );
		}
		else if ( !Q_stricmp( key, "autobrakeSpeedGain" ) )
		{
			engine.autobrakeSpeedGain = atof( value );
		}
		else if ( !Q_stricmp( key, "autobrakeSpeedFactor" ) )
		{
			engine.autobrakeSpeedFactor = atof( value );
		}
	}
}

void CVPhysicsParse::ParseVehicleSteering( vehicle_steeringparams_t &steering )
{
	char key[MAX_TOKEN_LENGTH ], value[MAX_TOKEN_LENGTH ];

	key[0] = 0;
	while ( m_pText )
	{
		m_pText = ParseKeyValue( m_pText, key, value, MAX_TOKEN_LENGTH );
		if ( key[0] == '}' )
			return;
		// parse subchunks
		if ( !Q_stricmp( key, "degreesSlow" ) )
		{
			steering.degreesSlow = atof( value );
		}
		else if ( !Q_stricmp( key, "degreesFast" ) )
		{
			steering.degreesFast = atof( value );
		}
		else if ( !Q_stricmp( key, "degreesBoost" ) )
		{
			steering.degreesBoost = atof( value );
		}
		else if ( !Q_stricmp( key, "fastcarspeed" ) )
		{
			steering.speedFast = atof( value );
		}
		else if ( !Q_stricmp( key, "slowcarspeed" ) )
		{
			steering.speedSlow = atof( value );
		}
		else if ( !Q_stricmp( key, "slowsteeringrate" ) )
		{
			steering.steeringRateSlow = atof( value );
		}
		else if ( !Q_stricmp( key, "faststeeringrate" ) )
		{
			steering.steeringRateFast = atof( value );
		}
		else if ( !Q_stricmp( key, "steeringRestRateSlow" ) )
		{
			steering.steeringRestRateSlow = atof( value );
		}
		else if ( !Q_stricmp( key, "steeringRestRateFast" ) )
		{
			steering.steeringRestRateFast = atof( value );
		}
		else if ( !Q_stricmp( key, "throttleSteeringRestRateFactor" ) )
		{
			steering.throttleSteeringRestRateFactor = atof( value );
		}
		else if ( !Q_stricmp( key, "boostSteeringRestRateFactor" ) )
		{
			steering.boostSteeringRestRateFactor = atof( value );
		}
		else if ( !Q_stricmp( key, "boostSteeringRateFactor" ) )
		{
			steering.boostSteeringRateFactor = atof( value );
		}
		else if ( !Q_stricmp( key, "steeringExponent" ) )
		{
			steering.steeringExponent = atof( value );
		}
		else if ( !Q_stricmp( key, "turnThrottleReduceSlow" ) )
		{
			steering.turnThrottleReduceSlow = atof( value );
		}
		else if ( !Q_stricmp( key, "turnThrottleReduceFast" ) )
		{
			steering.turnThrottleReduceFast = atof( value );
		}
		else if ( !Q_stricmp( key, "brakeSteeringRateFactor" ) )
		{
			steering.brakeSteeringRateFactor = atof( value );
		}
		else if ( !Q_stricmp( key, "powerSlideAccel" ) )
		{
			steering.powerSlideAccel = atof( value );
		}
		else if ( !Q_stricmp( key, "skidallowed" ) )
		{
			steering.isSkidAllowed = atoi( value ) != 0 ? true : false;
		}
		else if ( !Q_stricmp( key, "dustcloud" ) )
		{
			steering.dustCloud = atoi( value ) != 0 ? true : false;
		}
	}
}

void CVPhysicsParse::ParseVehicle( vehicleparams_t *pVehicle, IVPhysicsKeyHandler *unknownKeyHandler )
{
	char key[MAX_TOKEN_LENGTH ], value[MAX_TOKEN_LENGTH ];

	key[0] = 0;
	if ( unknownKeyHandler )
	{
		unknownKeyHandler->SetDefaults( pVehicle );
	}
	else
	{
		memset( pVehicle, 0, sizeof( *pVehicle ) );
	}

	while ( m_pText )
	{
		m_pText = ParseKeyValue( m_pText, key, value, MAX_TOKEN_LENGTH );
		if ( key[0] == '}' )
		{
			NextBlock();
			return;
		}

		// parse subchunks
		if ( value[0] == '{' )
		{
			if ( !Q_stricmp( key, "axle" ) )
			{
				// Protect against exploits/overruns
				if ( pVehicle->axleCount < ARRAYSIZE( pVehicle->axles ) )
				{
					ParseVehicleAxle( pVehicle->axles[pVehicle->axleCount] );
					pVehicle->axleCount++;
				}
				else
				{
					Assert( 0 );
				}
			}
			else if ( !Q_stricmp( key, "body" ) )
			{
				ParseVehicleBody( pVehicle->body );
			}
			else if ( !Q_stricmp( key, "engine" ) )
			{
				ParseVehicleEngine( pVehicle->engine );
			}
			else if ( !Q_stricmp( key, "steering" ) )
			{
				ParseVehicleSteering( pVehicle->steering );
			}
			else
			{
				SkipBlock();
			}
		}
		else if ( !Q_stricmp( key, "wheelsperaxle" ) )
		{
			pVehicle->wheelsPerAxle = atoi( value );
		}
	}
}

void CVPhysicsParse::ParseCustom( void *pCustom, IVPhysicsKeyHandler *unknownKeyHandler )
{
	char key[MAX_TOKEN_LENGTH ], value[MAX_TOKEN_LENGTH ];

	key[0] = 0;
	int indent = 0;
	if ( unknownKeyHandler )
	{
		unknownKeyHandler->SetDefaults( pCustom );
	}

	while ( m_pText )
	{
		m_pText = ParseKeyValue( m_pText, key, value, MAX_TOKEN_LENGTH );

		if ( m_pText )
		{
			if ( key[0] == '{' )
			{
				indent++;
			}
			else if ( value[0] == '{' )
			{
				// They've got a named block here
				// Increase our indent, and let them parse the key
				indent++;
				if ( unknownKeyHandler )
				{
					unknownKeyHandler->ParseKeyValue( pCustom, key, value );
				}
			}
			else if ( key[0] == '}' )
			{
				indent--;
				if ( indent < 0 )
				{
					NextBlock();
					return;
				}
			}
			else
			{
				if ( unknownKeyHandler )
				{
					unknownKeyHandler->ParseKeyValue( pCustom, key, value );
				}
			}
		}
	}
}

IVPhysicsKeyParser *CreateVPhysicsKeyParser( const char *pKeyData )
{
	return new CVPhysicsParse( pKeyData );
}

void DestroyVPhysicsKeyParser( IVPhysicsKeyParser *pParser )
{
	delete pParser;
}

//-----------------------------------------------------------------------------
// Helper functions for parsing script file
//-----------------------------------------------------------------------------
/*
const char *ParseKeyValue( const char *pBuffer, char ( &key )[MAX_TOKEN_LENGTH ], char ( &value )[MAX_TOKEN_LENGTH ] )
{
	// Make sure value is always null-terminated.
	value[0] = 0;

	pBuffer = ParseFile( pBuffer, key, MAX_TOKEN_LENGTH , NULL );

	// no value on a close brace
	if ( key[0] == '}' && key[1] == 0 )
	{
		value[0] = 0;
		return pBuffer;
	}

	Q_strlower( key );

	pBuffer = ParseFile( pBuffer, value, MAX_TOKEN_LENGTH , NULL );

	Q_strlower( value );

	return pBuffer;
}*/

//lwss add
void CVPhysicsParse::ParseCollisionRules( ragdollcollisionrules_t *pRules, IVPhysicsKeyHandler *unknownKeyHandler )
{
	char key[MAX_TOKEN_LENGTH ], value[MAX_TOKEN_LENGTH ], temp[MAX_TOKEN_LENGTH ];
	key[0] = 0;

	while ( m_pText )
	{
		m_pText = ParseKeyValue( m_pText, key, value, MAX_TOKEN_LENGTH );

		if ( key[0] == '}' )
		{
			NextBlock();
			return;
		}

		if ( !Q_stricmp( key, "selfcollisions" ) )
		{
			pRules->bSelfCollisions = 0;
		}
		else if ( !Q_stricmp( key, "collisionpair" ) )
		{
			if ( pRules->bSelfCollisions )
			{
				const char *token = nexttoken( temp, value, ',' );
				int tokenValue = atoi( temp );
				nexttoken( temp, token, ',' );
				int tokenValue2 = atoi( temp );
				pRules->pCollisionSet->EnableCollisions( tokenValue, tokenValue2 );
			}
		}
		else
		{
			if ( unknownKeyHandler )
			{
				unknownKeyHandler->ParseKeyValue( pRules, key, value );
			}
		}
	}
}

void CVPhysicsParse::ParseRagdollAnimatedFriction( ragdollanimatedfriction_t *pFriction, IVPhysicsKeyHandler *unknownKeyHandler )
{
	char key[MAX_TOKEN_LENGTH ], value[MAX_TOKEN_LENGTH ];
	key[0] = 0;

	if ( unknownKeyHandler )
	{
		unknownKeyHandler->SetDefaults( pFriction );
	}
	else
	{
		memset( pFriction, 0, sizeof( *pFriction ) );
	}

	while ( m_pText )
	{
		m_pText = ParseKeyValue( m_pText, key, value, MAX_TOKEN_LENGTH );
		if ( key[0] == '}' )
		{
			NextBlock();
			return;
		}

		if ( !Q_stricmp( key, "animfrictionmin" ) )
		{
			pFriction->minFriction = atof( value );
		}
		else if ( !Q_stricmp( key, "animfrictionmax" ) )
		{
			pFriction->maxFriction = atof( value );
		}
		else if ( !Q_stricmp( key, "animfrictiontimein" ) )
		{
			pFriction->timeIn = atof( value );
		}
		else if ( !Q_stricmp( key, "animfrictiontimeout" ) )
		{
			pFriction->timeOut = atof( value );
		}
		else if ( !Q_stricmp( key, "animfrictiontimehold" ) )
		{
			pFriction->timeHold = atof( value );
		}
		else
		{
			if ( unknownKeyHandler )
			{
				unknownKeyHandler->ParseKeyValue( pFriction, key, value );
			}
		}
	}
}

//lwss end
