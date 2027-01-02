// This is an open source non-commercial project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java: http://www.viva64.com
/*
 *    This file is part of RCBot.
 *
 *    RCBot by Paul Murphy adapted from botman's template 3.
 *
 *    RCBot is free software; you can redistribute it and/or modify it
 *    under the terms of the GNU General Public License as published by the
 *    Free Software Foundation; either version 2 of the License, or (at
 *    your option) any later version.
 *
 *    RCBot is distributed in the hope that it will be useful, but
 *    WITHOUT ANY WARRANTY; without even the implied warranty of
 *    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *    General Public License for more details.
 *
 *    You should have received a copy of the GNU General Public License
 *    along with RCBot; if not, write to the Free Software Foundation,
 *    Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 *    In addition, as a special exception, the author gives permission to
 *    link the code of this program with the Half-Life Game Engine ("HL
 *    Engine") and Modified Game Libraries ("MODs") developed by Valve,
 *    L.L.C ("Valve").  You must obey the GNU General Public License in all
 *    respects for all of the code used other than the HL Engine and MODs
 *    from Valve.  If you modify this file, you may extend this exception
 *    to your version of the file, but you are not obligated to do so.  If
 *    you do not wish to do so, delete this exception statement from your
 *    version.
 *
 */

 //////////////////////////////////////////////////
 // RCBOT : Paul Murphy @ {cheeseh@rcbot.net}
 //
 // (http://www.rcbot.net)
 //
 // Based on botman's High Ping Bastard bot
 //
 // (http://planethalflife.com/botman/)
 //
 // bot.cpp
 //
 //////////////////////////////////////////////////
 //
 // Bot functions
 //

#include "extdll.h"

#ifndef RCBOT_META_BUILD
#include "util.h"
#else
#include "h_export_meta.h"
#include "meta_api.h"
#endif
#include "cbase.h" // Need CBASE for classify()
//#include "player.h"
#include "bot_const.h"
#include "bot.h"
#include "bot_ns.h"
#include "waypoint.h"
#include "bot_weapons.h"
#include "perceptron.h"
#include "bot_visibles.h"
//#include "megahal.h"
#include "actionutility.h"
#include "rc_compress.h"

#include "usercmd.h"

#include <sys/types.h>
#include <sys/stat.h>

// for logging
#include <algorithm>
#include <ctime>

// BOT GLOBALS

// engine functions
extern DLL_FUNCTIONS gFunctionTable;

// quick waypoint access
extern CWaypointLocations WaypointLocations;

extern CBotGlobals gBotGlobals; // defined in DLL.CPP

// Op4 Desert Eagle laser sight toggle, off by default - see BOT_EAGLE_LASER_CVAR
extern cvar_t bot_eagle_laser_cvar; // defined in DLL.CPP [APG]RoboCop[CL]

// all waypoints
extern WAYPOINTS waypoints;

// Science and Industry
extern bot_research_t g_Researched[2][NUM_RESEARCH_OPTIONS];

namespace
{
	// Working switch route, -1 until confirmed. See CBot::TSSendWeaponSelect() - [APG]RoboCop[CL]
	int g_iTSSwitchMethod = -1;

	// Consecutive failures on the settled route. TS swaps weapon itself when one is used up,
	// so a route can be credited by mistake - [APG]RoboCop[CL]
	int g_iTSSwitchFailures = 0;

	// Failed switches since the server started (changelevel doesn't reset these),
	// and whether we've stopped asking - [APG]RoboCop[CL]
	int g_iTSTotalSwitchFailures = 0;
	bool g_bTSSwitchImpossible = false;


	// Real entity classnames of TS weapons, learned from the weapon entities a
	// bot owns, indexed by weapon id - [APG]RoboCop[CL]
	char g_szTSWeaponClassname[MAX_WEAPONS][32] = {};
}

// safe - freeing... ??
// shove in the POINTER to the pointer to free, so we can (nullify)
// not used yet (I'm scared :P)
// it works though...
void safefree(void** p)
{
	if (!p)
		return;
	if (!*p)
		return;
	std::free(*p);

	// nullify freed pointer
	*p = nullptr;
}

// BOT CLASS FUNCTIONS
//

// sets bots edict to pEdict, sets pev etc, sets-up so it can work :p
void CBot::SetEdict(edict_t* pSetEdict)
{
	if (pSetEdict == nullptr)
	{
		// initialising bot? / problem?
		// reset pev etc
		m_pEdict = nullptr;
		pev = nullptr;

		m_iRespawnState = RESPAWN_NEED_TO_RESPAWN;
	}
	else
	{
		m_pEdict = pSetEdict;
		pev = &m_pEdict->v;
		pev->flags |= FL_FAKECLIENT;
	}
}

// Commanding can be done when NS 3 is out maybe
// (use hotkeys?)
void CBot::BotCommand()
// Commanding not yet complete
{
	//	static bool s_bIssueCommand;
	//	static Vector s_vCommandOrigin;
	//	static edict_t *iPlayerToSelect;
	/*
	typedef struct usercmd_s
{
	short	lerp_msec;      // Interpolation time on client
	byte	msec;           // Duration in ms of command
	vec3_t	viewangles;     // Command view angles.

// intended velocities
	float	forwardmove;    // Forward velocity.
	float	sidemove;       // Sideways velocity.
	float	upmove;         // Upward velocity.
	byte	lightlevel;     // Light level at spot where we are standing.
	unsigned short  buttons;  // Attack buttons
	byte    impulse;          // Impulse command issued.
	byte	weaponselect;	// Current weapon id

// Experimental player impact stuff.
	int		impact_index;
	vec3_t	impact_position;
} usercmd_t;
*/
//usercmd_t pCommandMove;

	// this function is not used yet.. dont even know if it works!!

	pev->impulse = 0;
	pev->button = 0;

	m_CurrentTask = m_Tasks.CurrentTask();

	if (m_fHoldAttackTime > gpGlobals->time)
		PrimaryAttack();

	if (m_CurrentTask)
	{
		int iScheduleId;
		switch (m_CurrentTask->Task())
		{
		case BOT_COMMAND_TASK_MOVE_TO_VECTOR:
		{
			Vector vMoveTo = m_CurrentTask->TaskVector();

			SET_ORIGIN(m_pEdict, vMoveTo);

			//pev->flags &= ~FL_ONGROUND;
			//pev->origin.x = vMoveTo.x;
			//pev->origin.y = vMoveTo.y;

			m_Tasks.FinishedCurrentTask();
		}
		break;
		case BOT_COMMAND_TASK_SELECT_POINT:
		{
			PrimaryAttack();

			m_Tasks.FinishedCurrentTask();
		}
		break;
		case BOT_COMMAND_TASK_SELECT_AREA:
		{
			const float fRange = m_CurrentTask->TaskFloat();

			Vector vOrigin = m_CurrentTask->TaskVector();
			vOrigin.z = pev->origin.z;

			Vector vMinOrigin = vOrigin;
			vMinOrigin.x -= fRange;
			vMinOrigin.y -= fRange;

			Vector vMaxOrigin = vOrigin;
			vMaxOrigin.x += fRange;
			vMaxOrigin.y += fRange;

			iScheduleId = m_CurrentTask->GetScheduleId();

			m_Tasks.FinishedCurrentTask();

			m_fHoldAttackTime = gpGlobals->time + 1.0f;

			AddPriorityTask(CBotTask(BOT_COMMAND_TASK_MOVE_TO_VECTOR, iScheduleId, nullptr, 0, 0, vMinOrigin));
			AddPriorityTask(CBotTask(BOT_COMMAND_TASK_SELECT_POINT, iScheduleId));
			AddPriorityTask(CBotTask(BOT_COMMAND_TASK_MOVE_TO_VECTOR, iScheduleId, nullptr, 0, 0, vMaxOrigin));
			AddPriorityTask(CBotTask(BOT_COMMAND_TASK_SELECT_POINT, iScheduleId));
		}
		break;
		case BOT_COMMAND_TASK_BUILD_OBJECT:
		{
			Impulse(m_CurrentTask->TaskInt());

			iScheduleId = m_CurrentTask->GetScheduleId();

			m_Tasks.FinishedCurrentTask();

			AddPriorityTask(CBotTask(BOT_COMMAND_TASK_MOVE_TO_VECTOR, iScheduleId, nullptr, 0, 0, m_CurrentTask->TaskVector()));
			AddPriorityTask(CBotTask(BOT_COMMAND_TASK_ISSUE_COMMAND, iScheduleId, nullptr, 0, 0, m_CurrentTask->TaskVector()));
		}
		break;
		case BOT_COMMAND_TASK_ISSUE_COMMAND:
		{
			SecondaryAttack();

			m_Tasks.FinishedCurrentTask();
		}
		break;
		case BOT_TASK_WAIT:
		{
			// let go of buttons & impulse
			pev->button = 0;
			pev->impulse = 0;
			m_Tasks.FinishedCurrentTask();
		}
		break;
		default:
			break;
		}
	}
	else
	{
		static CStructures pBases;

		if (m_bCommInit)
		{
			pBases.FreeLocalMemory();

			m_bCommInit = false;
		}
		else
		{
			int iUnderAttackPriority;

			//			edict_t *pNewbuilding = BotFunc_NS_MarineBuild();

			pBases.Tick(&iUnderAttackPriority);
		}

		// Not got certain buildings built yet......?

		// find out from setTech net message(s) ...??? what happened to em?
	}
}

bool CBot::FacingIdeal() const
{
	// looking within "2.0" degrees of target?
	return std::fabs(UTIL_AngleDiff(pev->ideal_yaw, pev->v_angle.y)) < 2.0f &&
		std::fabs(UTIL_AngleDiff(pev->idealpitch, pev->v_angle.x)) < 2.0f;
}

void CBot::ProcessLaserToggle()
{
	// Handle delayed laser toggle for Eagle weapon in Opposing Force.
	if (!m_bNeedToToggleLaser || m_fToggleLaserTime >= gpGlobals->time)
		return;

	// Verify the Eagle is actually the current weapon before toggling - the bot
	// may well have switched away during the deploy delay.
	if (!m_pCurrentWeapon ||
		m_pCurrentWeapon->GetID() != static_cast<int>(GearboxWeapon::EAGLE))
	{
		m_bNeedToToggleLaser = false;
		m_fLaserPressTime = 0.0f;
		return;
	}

	if (m_fLaserPressTime > 0.0f && m_fLastCallRunPlayerMove >= m_fLaserPressTime)
	{
		m_bNeedToToggleLaser = false;
		m_fLaserPressTime = 0.0f;
		return;
	}

	pev->button |= IN_ATTACK2;

	if (m_fLaserPressTime <= 0.0f)
		m_fLaserPressTime = gpGlobals->time;
}

void CBot::UseWeaponLaser()
{
	// See BOT_EAGLE_LASER_CVAR [APG]RoboCop[CL]
	if (bot_eagle_laser_cvar.value <= 0.0f)
		return;

	// Schedule a laser toggle after weapon deploy animation completes
	m_bNeedToToggleLaser = true;
	m_fToggleLaserTime = gpGlobals->time + 1.0f; // Increased from 0.3s to 1.0s -JK-Botti
}

// get distance between edict1 and edict2
float BotFunc_DistanceBetweenEdicts(const edict_t* pEdict1, const edict_t* pEdict2)
{
	// Check if either pointer is null - [APG]RoboCop[CL]
	if (pEdict1 == nullptr || pEdict2 == nullptr)
	{
		// Handle the error case, e.g., return a special value or throw an exception
		return -1.0f; // Returning -1.0f as an indication of an error
	}
	return (pEdict1->v.origin - pEdict2->v.origin).Length();
}

bool CBot::IsInVisibleList(edict_t* pEntity) const
{
	return m_pVisibles->isVisible(ENTINDEX(pEntity));
}

void CBot::BotEvent_Leaving()
{
	BotChat(BOT_CHAT_LEAVEGAME, nullptr, true);
}

void CBot::BotEvent_TaskFail() const
{
	if (m_CurrentTask && gBotGlobals.IsDebugLevelOn(BOT_DEBUG_THINK_LEVEL))
	{
		DebugMessage(BOT_DEBUG_THINK_LEVEL, gBotGlobals.m_pListenServerEdict, 0,
			R"(%s failed task "%s" part of schedule "%s")", m_szBotName,
			m_CurrentTask->getTaskDescription(), m_CurrentTask->getScheduleDescription());
	}
}

void CBot::BotEvent_TaskComplete() const
{
	if (m_CurrentTask && gBotGlobals.IsDebugLevelOn(BOT_DEBUG_THINK_LEVEL))
	{
		DebugMessage(BOT_DEBUG_THINK_LEVEL, gBotGlobals.m_pListenServerEdict, 0,
			R"(%s finished task "%s" part of schedule "%s")", m_szBotName,
			m_CurrentTask->getTaskDescription(), m_CurrentTask->getScheduleDescription());
	}
}

void CBot::BotEvent_HearTeammateDie(edict_t* pInfo)
{
	if (!m_pEnemy)
		AddPriorityTask(CBotTask(BOT_TASK_FACE_EDICT, 0, pInfo, 0, 1.0f));
}

void CBot::BotEvent_SeeTeammateDie(edict_t* pInfo, edict_t* pExtInfo)
{
	const CClient* pClient = gBotGlobals.m_Clients.GetClientByEdict(pInfo);
	const CClient* pExtClient = gBotGlobals.m_Clients.GetClientByEdict(pExtInfo);

	// Can I see the guy that killed my teammate?
	if (IsInVisibleList(pExtInfo))
	{
		// is it an enemy?
		if (IsEnemy(pExtInfo))
		{
			// Attack the enemy
			m_pEnemy = pExtInfo;
			AddPriorityTask(CBotTask(BOT_TASK_NORMAL_ATTACK, m_Tasks.GetNewScheduleId(), pExtInfo));
		}
		// team kill
		else if (pClient && pExtClient)
		{
			// like the team mate
			if (m_Profile.m_Rep.GetClientRep(pClient) > BOT_MID_REP)
			{
				const int iRep = m_Profile.m_Rep.GetClientRep(pExtClient);

				// like the team killer less
				if (BotFunc_DecreaseRep(iRep))
				{
					m_Profile.m_Rep.DecreaseRep(pExtClient->GetPlayerRepId());
					//BotChat(BOT_CHAT_KILLED,pInfo);
				}
			}
		}
	}
	else
	{
		// cant see the enemy, remember it.
		RememberPosition(EntityOrigin(pExtInfo), pExtInfo, BOT_REMEMBER_LOST_ENEMY);
	}
}

void CBot::BotEvent_KillSelf()
{
	if (RANDOM_LONG(0, 100) < gBotGlobals.m_iBotChatPercent)
	{
		// I like a lot of people on the server so lets laugh
		if (m_Profile.m_Rep.AverageRepOnServer() >= BOT_MID_REP)
		{
			BotChat(BOT_CHAT_LAUGH);
			havingFun();
		}
		else // I don't think laughing would help my esteem... curse!
		{
			BotChat(BOT_CHAT_KILLED);
			gettingBored();
		}
	}
}

void CBot::BotEvent_SeePlayerDie(edict_t* pInfo, edict_t* pExtInfo)
{
	const CClient* pClient = gBotGlobals.m_Clients.GetClientByEdict(pInfo);
	const CClient* pExtClient = gBotGlobals.m_Clients.GetClientByEdict(pExtInfo);

	if (!pClient || !pExtClient)
		return;

	const int iRep = m_Profile.m_Rep.GetClientRep(pExtClient);

	// dont like this player much
	if (m_Profile.m_Rep.GetClientRep(pClient) < BOT_MID_REP)
	{
		if (BotFunc_IncreaseRep(iRep, BotFunc_DistanceBetweenEdicts(pInfo, pExtInfo), static_cast<float>(m_Profile.m_iSkill)))
		{
			m_Profile.m_Rep.IncreaseRep(pExtClient->GetPlayerRepId());
			BotChat(BOT_CHAT_LAUGH, pInfo);
			havingFun();
		}
	}
	// like this player a bit
	else if (m_Profile.m_Rep.GetClientRep(pClient) > BOT_MID_REP)
	{
		// decrease rep upon killer
		if (BotFunc_DecreaseRep(iRep, BotFunc_DistanceBetweenEdicts(pInfo, pExtInfo), static_cast<float>(m_Profile.m_iSkill)))
		{
			m_Profile.m_Rep.DecreaseRep(pExtClient->GetPlayerRepId());
			BotChat(BOT_CHAT_LAUGH, pInfo);
			havingFun();
		}
	}
}

void CBot::BotEvent_SeeEnemyKill(edict_t* pInfo, edict_t* pExtInfo)
{
	const CClient* pClient = gBotGlobals.m_Clients.GetClientByEdict(pInfo);
	const CClient* pExtClient = gBotGlobals.m_Clients.GetClientByEdict(pExtInfo);

	// saw an enemy kill another player or one of my team
	// attack this guy

	if (IsEnemy(pInfo))
	{
		m_pEnemy = pInfo;
		AddPriorityTask(CBotTask(BOT_TASK_NORMAL_ATTACK, m_Tasks.GetNewScheduleId(), pInfo));
	}

	if (!pClient || !pExtClient)
		return;

	const int iRep = m_Profile.m_Rep.GetClientRep(pExtClient);

	if (m_Profile.m_Rep.GetClientRep(pClient) > BOT_MID_REP)
	{
		// enemy killed a player i liked
		if (BotFunc_DecreaseRep(iRep))
		{
			m_Profile.m_Rep.DecreaseRep(pExtClient->GetPlayerRepId());
			gettingBored();
		}
	}
}

void CBot::BotEvent_Kill(edict_t* pInfo)
{
	const CClient* pClient = gBotGlobals.m_Clients.GetClientByEdict(pInfo);

	// make bot taunt or something
	m_pKilledEdict = pInfo;

	if (RANDOM_LONG(0, 100) < gBotGlobals.m_iBotChatPercent)
	{
		BotChat(BOT_CHAT_KILLS, pInfo);

		havingFun();
	}
	else
	{
		if (m_fNextUseSayMessage < gpGlobals->time)
		{
			m_fNextUseSayMessage = gpGlobals->time + RANDOM_FLOAT(10, 20);

			switch (gBotGlobals.m_iCurrentMod)
			{
			case MOD_BUMPERCARS:
				pev->impulse = 108; // taunt message
				break;
			case MOD_NS:
				if (IsAlien())
					pev->impulse = SAYING_1;
				else if (IsMarine())
					pev->impulse = SAYING_3;
				break;
			}
		}
	}

	if (m_pKilledEdict && pClient && m_Profile.m_Rep.GetClientRep(pClient) < BOT_MID_REP)
	{
		const int iRep = m_Profile.m_Rep.GetClientRep(pClient);
		// killed a player i didn't like, are we even?

		// if i got him (by making him want to decrease his rep)
		if (BotFunc_IncreaseRep(iRep, DistanceFromEdict(m_pKilledEdict), static_cast<float>(m_Profile.m_iSkill)))
		{
			m_Profile.m_Rep.IncreaseRep(pClient->GetPlayerRepId());
		}
	}
}

void CBot::BotEvent_Died(edict_t* pInfo)
{
	m_pKillerEdict = pInfo;
	gettingBored(); // argh why did i put this in

	if (gBotGlobals.IsNS() && IsGorge())
	{
		// if bot is a gorge, try ignoring part of the path ..
		// as it can dodge areas where it died next time.
		if (m_iCurrentWaypointIndex != -1 && m_iPrevWaypointIndex != -1)
		{
			PATH* pPath = BotNavigate_FindPathFromTo(m_iPrevWaypointIndex, m_iCurrentWaypointIndex, GetTeam());

			if (pPath)
				m_stFailedPaths.AddFailedPath(pPath);
		}
	}

	if (gBotGlobals.IsMod(MOD_GEARBOX))
	{
		if (m_bHasFlag && m_pFlag)
		{
			RememberPosition(m_pFlag->v.origin, nullptr);
			m_seenFlagPos.SetVector(m_pFlag->v.origin);
		}
	}

	// got killed off someone
	if (m_pKillerEdict)
	{
		// chat to the guy
		if (RANDOM_LONG(0, 100) < gBotGlobals.m_iBotChatPercent)
			BotChat(BOT_CHAT_KILLED, pInfo);

		const CClient* pKillerClient = gBotGlobals.m_Clients.GetClientByEdict(m_pKillerEdict);

		if (pKillerClient)
		{
			if (m_pKillerEdict->v.team != 0 && m_pKillerEdict->v.team == pev->team)
			{
				m_Profile.m_Rep.DecreaseRep(pKillerClient->GetPlayerRepId());
			}
			else
			{
				if (m_pKillerEdict != m_pEdict)
				{
					const int iRep = m_Profile.m_Rep.GetClientRep(pKillerClient);
					if (BotFunc_DecreaseRep(iRep, DistanceFromEdict(m_pKillerEdict), static_cast<float>(m_Profile.m_iSkill)))
					{
						m_Profile.m_Rep.DecreaseRep(pKillerClient->GetPlayerRepId());
					}
				}
			}
		}
	}
}

void CBot::BotEvent(const eBotEvent iEvent, edict_t* pInfo, edict_t* pExtInfo, float* pFloatInfo)
// a type of event happens on the bot
{
	switch (iEvent)
	{
	case BOT_EVENT_LEAVING:
		BotEvent_Leaving();
		break;
	case BOT_EVENT_FAIL_TASK:
		BotEvent_TaskFail();
		break;
	case BOT_EVENT_COMPLETE_TASK:
		BotEvent_TaskComplete();
		break;
	case BOT_EVENT_HEAR_TEAMMATE_DIE:
		BotEvent_HearTeammateDie(pInfo);
		break;
	case BOT_EVENT_SEE_TEAMMATE_DIE:
		BotEvent_SeeTeammateDie(pInfo, pExtInfo);
		break;
	case BOT_EVENT_KILL_SELF:
		BotEvent_KillSelf();
		break;
	case BOT_EVENT_SEE_PLAYER_DIE:
	case BOT_EVENT_SEE_ENEMY_DIE:
		BotEvent_SeePlayerDie(pInfo, pExtInfo);
		break;
	case BOT_EVENT_SEE_TEAMMATE_KILL:
		break;
	case BOT_EVENT_SEE_ENEMY_KILL:
		BotEvent_SeeEnemyKill(pInfo, pExtInfo);
		break;
	case BOT_EVENT_KILL:
		BotEvent_Kill(pInfo);
		break;
	case BOT_EVENT_DIED:
		BotEvent_Died(pInfo);
		break;
	case BOT_EVENT_HURT:
		m_pHurtEdict = pInfo;

		if (pFloatInfo != nullptr)
		{
			m_vHurtOrigin = Vector(pFloatInfo[0], pFloatInfo[1], pFloatInfo[2]);
			m_fHurtTime = gpGlobals->time;

			// An enemy already in view outranks a guess about where a bullet came
			// from, and so does anything the bot is deliberately aiming at - [APG]RoboCop[CL]
			if (m_pEnemy == nullptr &&
				(m_CurrentLookTask == BOT_LOOK_TASK_NEXT_WAYPOINT ||
				 m_CurrentLookTask == BOT_LOOK_TASK_LOOK_AROUND ||
				 m_CurrentLookTask == BOT_LOOK_TASK_NONE))
				m_CurrentLookTask = BOT_LOOK_TASK_FACE_HURT_ORIGIN;
		}
		break;
	default:
		break;
	}
}

bool BotFunc_IncreaseRep(const int iRep, const float fInfo, const float fSkill)
// Basically More chance of increasing rep if current
// rep is good.
{
	if (iRep == -1)
		return false;

	return !BotFunc_DecreaseRep(iRep, fInfo, fSkill);//( RANDOM_LONG(0,100) <= (iRep*10) );
}

bool BotFunc_DecreaseRep(const int iRep, float fInfo, const float fSkill)
// more chance of decreasing rep if current rep
// is bad.
// input the distance of enemy
{
	if (iRep == -1)
		return false;

	if (fInfo >= 0)
	{
		const float iSkill = fSkill / MAX_BOT_SKILL;

		fInfo /= 800.0f;

		fInfo = std::min(fInfo, 1.0f);

		// more chance decresing rep if i have crap skill!!
		if (fInfo >= iSkill)
			return RANDOM_LONG(0, 100) >= iRep * 10;
	}
	else // more chance decreasing rep if it's already low
		return RANDOM_LONG(0, 100) >= iRep * 10;

	return false;
}

void CBot::EnemyDown(edict_t* pEnemy)
{
	//RemoveCondition(BOT_CONDITION_SEE_ENEMY);

	m_vRememberedPositions.removePosition(pEnemy);
}

void CBot::EnemyFound(edict_t* pEnemy)
// called when a new enemy is found
{
	UpdateCondition(BOT_CONDITION_SEE_ENEMY);

	m_fStrafeSpeed = 1;
	m_fStrafeTime = RANDOM_FLOAT(2.0f, 6.0f);

	m_pEnemy = pEnemy;

	if (pEnemy == nullptr)
		return;

	m_fFirstSeeEnemyTime = gpGlobals->time;

	/*if (gBotGlobals.IsMod(MOD_TFC))
	{
		if (m_pSpySpotted && pEnemy == m_pSpySpotted)
		{
			m_fSeeSpyTime = gpGlobals->time + RANDOM_FLOAT(5.0f, 10.0f);
		}
		// fighting a spy, not diguised?
		else if (pEnemy->v.playerclass == TFC_CLASS_SPY)
			SawSpy(pEnemy);
	}*/

	if (IsSquadLeader())
	{
		// back to normal
		m_stSquad->ChangeFormation(SQUAD_FORM_WEDGE);
		m_stSquad->SetCombatType(COMBAT_COMBAT);
	}

	RememberPosition(EntityOrigin(pEnemy), pEnemy, BOT_REMEMBER_1ST_SEE_ENEMY);

	m_fInvestigateSoundTime = gpGlobals->time + 2.0f;

	//if (std::strstr(STRING(pEnemy->v.classname), "osprey"))
	//	UpdateCondition(BOT_CONDITION_ENEMY_IS_OSPREY);
	//else
	//	RemoveCondition(BOT_CONDITION_ENEMY_IS_OSPREY);

	if (!gBotGlobals.m_BotCam.BotHasEnemy())
	{
		gBotGlobals.m_BotCam.SetCurrentBot(this);
	}

	/*if (gBotGlobals.IsMod(MOD_TFC))
	{
		if (!ThrowingGrenade() && !RANDOM_LONG(0, 4))
			ThrowGrenade(pEnemy);

		if (pEnemy->v.flags & FL_MONSTER)
		{
			if (FStrEq(STRING(pEnemy->v.classname), "building_sentrygun"))
				RememberPosition(pEnemy->v.origin, pEnemy, BOT_REMEMBER_SENTRY);
		}
	}*/

	if (m_fNextUseSayMessage > gpGlobals->time)
		return;

	m_fNextUseSayMessage = gpGlobals->time + RANDOM_FLOAT(4.0f, 8.0f);

	// do something when an enemy is found
	switch (gBotGlobals.m_iCurrentMod)
	{
	case MOD_BUMPERCARS:
		// beep the horn!
		Impulse(109);
		break;
	case MOD_NS:
		if (IsMarine() && EntityIsAlien(pEnemy))
			Impulse(SAYING_7);
		else if (IsAlien() && EntityIsMarine(pEnemy))
			Impulse(SAYING_4);
		break;
	case MOD_TS:
		FakeClientCommand(m_pEdict, "usepowerup");

		// more chance of using special if good skilled
		if (m_pCurrentWeapon && m_pCurrentWeapon->GetID() != static_cast<int>(TSWeapon::KungFu) && DistanceFrom(pEnemy->v.origin) > 200 && RANDOM_LONG(0, 100) < m_Profile.m_iSkill)
		{
			// this won't work anyway.. why was it put in ;P
			pev->button |= IN_ALT1;
		}

		break;
	}
}

bool CBot::HasSeenEnemy(const edict_t* pEnemy) const
// returns if we have seen this enemy
{
	return m_pLastEnemy == pEnemy;
}

void CBot::ReplyToMessage(char* szMessage, edict_t* pSender, const int iTeamOnly)
// make a reply using megaHAL from a message by another player
{
	char m_TempMessage[BOT_CHAT_MESSAGE_LENGTH];

	if (m_Tasks.HasTask(BOT_TASK_TYPE_MESSAGE))
	{
		return;
	}

	m_TempMessage[0] = 0;

	BotChatReply(this, szMessage, pSender, m_TempMessage);

	// got a reply?
	if (m_TempMessage[0])
	{
		std::strncpy(m_szChatString, m_TempMessage, sizeof(m_szChatString) - 1);
		m_szChatString[sizeof(m_szChatString) - 1] = '\0'; // Ensure null-termination - [APG]RoboCop[CL]

		AddPriorityTask(CBotTask(BOT_TASK_TYPE_MESSAGE, 0, pSender, iTeamOnly));
	}
}

CLearnedHeader::CLearnedHeader(const int iId)
{
	std::strncpy(this->szBotVersion, BOT_VER, 31);
	szBotVersion[31] = 0;

	iDataVersion = LEARNED_FILE_VER;
	iProfileId = iId;
}

bool CLearnedHeader::operator == (const CLearnedHeader& other) const
{
	return !std::strcmp(szBotVersion, other.szBotVersion) &&
		iProfileId == other.iProfileId &&
		iDataVersion == other.iDataVersion;
}

void CBot::loadLearnedData() const
{
	char tmp_filename[64];
	char filename[256];

	snprintf(tmp_filename, sizeof(tmp_filename), "%d.rld", m_Profile.m_iProfileId);

	UTIL_BuildFileName(filename, BOT_PROFILES_FOLDER, tmp_filename);

	// Use std::unique_ptr with a custom deleter for FILE*
	auto fileDeleter = [](std::FILE* file) {
		if (file) {
			std::fclose(file);
		}
	};

	// Try reading as compressed file first
	if (RCZ_IsCompressedFile(filename))
	{
		unsigned char* pDecompressed = nullptr;
		uint32_t decompSize = 0;

		if (!RCZ_DecompressFileToMemory(filename, &pDecompressed, &decompSize))
			return;

		// Create a temporary file from decompressed data for the existing load logic
		const std::unique_ptr<std::FILE, decltype(fileDeleter)> tmpfp(std::tmpfile(), fileDeleter);
		if (!tmpfp)
		{
			std::free(pDecompressed);
			return;
		}

		std::fwrite(pDecompressed, 1, decompSize, tmpfp.get());
		std::fseek(tmpfp.get(), 0, SEEK_SET);
		std::free(pDecompressed);

		CLearnedHeader header = CLearnedHeader(m_Profile.m_iProfileId);
		const CLearnedHeader checkheader = CLearnedHeader(m_Profile.m_iProfileId);

		std::fread(&header, sizeof(CLearnedHeader), 1, tmpfp.get());

		if (checkheader != header) {
			BotMessage(nullptr, 0, "Bots learned data for %s (profile %d) header mismatch", tmp_filename, m_Profile.m_iProfileId);
			return;
		}

		if (std::feof(tmpfp.get()))
			return;

		if (m_GASurvival != nullptr)
			m_GASurvival->load(tmpfp.get(), 16);
		if (dec_attackElectrified != nullptr)
			dec_attackElectrified->load(tmpfp.get());
		if (dec_flapWings != nullptr)
			dec_flapWings->load(tmpfp.get());
		if (dec_runForCover != nullptr)
			dec_runForCover->load(tmpfp.get());
		if (dec_faceHurtOrigin != nullptr)
			dec_faceHurtOrigin->load(tmpfp.get());
		if (dec_jump != nullptr)
			dec_jump->load(tmpfp.get());
		if (dec_duck != nullptr)
			dec_duck->load(tmpfp.get());
		if (dec_strafe != nullptr)
			dec_strafe->load(tmpfp.get());
		if (m_pPersonalGAVals != nullptr)
			m_pPersonalGAVals->load(tmpfp.get(), 22);
		if (m_personalGA != nullptr)
			m_personalGA->load(tmpfp.get(), 22);
		if (m_pFlyGA != nullptr)
			m_pFlyGA->load(tmpfp.get(), 6);
		if (m_pFlyGAVals != nullptr)
			m_pFlyGAVals->load(tmpfp.get(), 6);
		if (dec_followEnemy != nullptr)
			dec_followEnemy->load(tmpfp.get());
		if (m_pTSWeaponSelect != nullptr)
			m_pTSWeaponSelect->load(tmpfp.get(), 8 /*+MAX_WEAPONS*/);
		if (dec_stunt != nullptr)
			dec_stunt->load(tmpfp.get());
		if (m_pCombatBits != nullptr)
			m_pCombatBits->load(tmpfp.get(), 1);
		return;
	}

	// Fall back to reading uncompressed file
	const std::unique_ptr<std::FILE, decltype(fileDeleter)> bfp(std::fopen(filename, "rb"), fileDeleter);
	if (!bfp) {
		return; // File could not be opened
	}

	CLearnedHeader header = CLearnedHeader(m_Profile.m_iProfileId);
	const CLearnedHeader checkheader = CLearnedHeader(m_Profile.m_iProfileId);

	std::fread(&header, sizeof(CLearnedHeader), 1, bfp.get());

	if (checkheader != header) {
		BotMessage(nullptr, 0, "Bots learned data for %s (profile %d) header mismatch", tmp_filename, m_Profile.m_iProfileId);

		return;
	}

	if (std::feof(bfp.get())) {
		return;
	}

	// Load data
	if (m_GASurvival != nullptr)
		m_GASurvival->load(bfp.get(), 16);
	if (dec_attackElectrified != nullptr)
		dec_attackElectrified->load(bfp.get());
	if (dec_flapWings != nullptr)
		dec_flapWings->load(bfp.get());
	if (dec_runForCover != nullptr)
		dec_runForCover->load(bfp.get());
	if (dec_faceHurtOrigin != nullptr)
		dec_faceHurtOrigin->load(bfp.get());
	if (dec_jump != nullptr)
		dec_jump->load(bfp.get());
	if (dec_duck != nullptr)
		dec_duck->load(bfp.get());
	if (dec_strafe != nullptr)
		dec_strafe->load(bfp.get());
	if (m_pPersonalGAVals != nullptr)
		m_pPersonalGAVals->load(bfp.get(), 22);
	if (m_personalGA != nullptr)
		m_personalGA->load(bfp.get(), 22);
	if (m_pFlyGA != nullptr)
		m_pFlyGA->load(bfp.get(), 6);
	if (m_pFlyGAVals != nullptr)
		m_pFlyGAVals->load(bfp.get(), 6);
	if (dec_followEnemy != nullptr)
		dec_followEnemy->load(bfp.get());
	if (m_pTSWeaponSelect != nullptr)
		m_pTSWeaponSelect->load(bfp.get(), 8 /*+MAX_WEAPONS*/);
	if (dec_stunt != nullptr)
		dec_stunt->load(bfp.get());
	if (m_pCombatBits != nullptr)
		m_pCombatBits->load(bfp.get(), 1);
	// No need to explicitly call std::fclose; std::unique_ptr will handle it
}

void CBot::saveLearnedData() const
{
	char tmp_filename[64];
	char filename[256];

	snprintf(tmp_filename, sizeof(tmp_filename), "%d.rld", m_Profile.m_iProfileId);

	UTIL_BuildFileName(filename, BOT_PROFILES_FOLDER, tmp_filename);

	// Use std::unique_ptr with a custom deleter for FILE*
	auto fileDeleter = [](std::FILE* file) {
		if (file) {
			std::fclose(file);
		}

	};

	// Write all data to a temporary file first, then compress
	const std::unique_ptr<std::FILE, decltype(fileDeleter)> tmpfp(std::tmpfile(), fileDeleter);
	if (!tmpfp) {
		return;
	}

	const CLearnedHeader header = CLearnedHeader(m_Profile.m_iProfileId);

	std::fwrite(&header, sizeof(CLearnedHeader), 1, tmpfp.get());

	// MUST BE IN SAME ORDER AS LOADING!
	if (m_GASurvival != nullptr)
		m_GASurvival->save(tmpfp.get());
	if (dec_attackElectrified != nullptr)
		dec_attackElectrified->save(tmpfp.get());
	if (dec_flapWings != nullptr)
		dec_flapWings->save(tmpfp.get());
	if (dec_runForCover != nullptr)
		dec_runForCover->save(tmpfp.get());
	if (dec_faceHurtOrigin != nullptr)
		dec_faceHurtOrigin->save(tmpfp.get());
	if (dec_jump != nullptr)
		dec_jump->save(tmpfp.get());
	if (dec_duck != nullptr)
		dec_duck->save(tmpfp.get());
	if (dec_strafe != nullptr)
		dec_strafe->save(tmpfp.get());
	if (m_pPersonalGAVals != nullptr)
		m_pPersonalGAVals->save(tmpfp.get());
	if (m_personalGA != nullptr)
		m_personalGA->save(tmpfp.get());
	if (m_pFlyGA != nullptr)
		m_pFlyGA->save(tmpfp.get());
	if (m_pFlyGAVals != nullptr)
		m_pFlyGAVals->save(tmpfp.get());
	if (dec_followEnemy != nullptr)
		dec_followEnemy->save(tmpfp.get());
	if (m_pTSWeaponSelect != nullptr)
		m_pTSWeaponSelect->save(tmpfp.get());
	if (dec_stunt != nullptr)
		dec_stunt->save(tmpfp.get());
	if (m_pCombatBits != nullptr)
		m_pCombatBits->save(tmpfp.get());

	// Get the size of the uncompressed data
	const long dataSize = std::ftell(tmpfp.get());
	if (dataSize <= 0)
		return;

	std::fseek(tmpfp.get(), 0, SEEK_SET);

	// Read all data into a buffer
	unsigned char* pData = static_cast<unsigned char*>(std::malloc(static_cast<size_t>(dataSize)));
	if (!pData)
		return;

	if (std::fread(pData, 1, static_cast<size_t>(dataSize), tmpfp.get()) != static_cast<size_t>(dataSize))
	{
		std::free(pData);
		return;
	}

	// Write compressed file
	if (!RCZ_CompressToFile(filename, pData, static_cast<uint32_t>(dataSize)))
	{
		// Fall back to uncompressed write
		const std::unique_ptr<std::FILE, decltype(fileDeleter)> bfp(std::fopen(filename, "wb"), fileDeleter);
		if (bfp)
			std::fwrite(pData, 1, static_cast<size_t>(dataSize), bfp.get());
	}

	std::free(pData);
}

void CBot::FreeLocalMemory()
{
	// Free all stacks/queues...
	/*
	if ( m_pAimingGA != NULL )
	{
		m_pAimingGA->freeGlobalMemory();
		delete m_pAimingGA;
		m_pAimingGA;
	}
	if ( m_pAimingGAVals != NULL )
	{
		delete m_pAimingGAVals;
		m_pAimingGAVals = NULL;
	}

	if ( m_pAiming != NULL )
	{
		delete m_pAiming;
		m_pAiming = NULL;
	}
	//*/

	if (m_GASurvival != nullptr)
	{
		m_GASurvival->freeMemory();
		delete m_GASurvival;
		m_GASurvival = nullptr;
	}

	if (m_pCombatBits)
	{
		delete m_pCombatBits;
		m_pCombatBits = nullptr;
	}

	if (m_pVisibles != nullptr)
	{
		m_pVisibles->freeMemory();
		delete m_pVisibles;
		m_pVisibles = nullptr;
	}

	if (dec_attackElectrified != nullptr)
	{
		delete dec_attackElectrified;
		dec_attackElectrified = nullptr;
	}
	if (dec_flapWings != nullptr)
	{
		delete dec_flapWings;
		dec_flapWings = nullptr;
	}
	if (dec_runForCover != nullptr)
	{
		delete dec_runForCover;
		dec_runForCover = nullptr;
	}
	if (dec_faceHurtOrigin != nullptr)
	{
		delete dec_faceHurtOrigin;
		dec_faceHurtOrigin = nullptr;
	}
	if (dec_jump != nullptr)
	{
		delete dec_jump;
		dec_jump = nullptr;
	}
	if (dec_duck != nullptr)
	{
		delete dec_duck;
		dec_duck = nullptr;
	}
	if (dec_strafe != nullptr)
	{
		delete dec_strafe;
		dec_strafe = nullptr;
	}

	if (m_pPersonalGAVals != nullptr)
	{
		delete m_pPersonalGAVals;
		m_pPersonalGAVals = nullptr;
	}

	if (m_personalGA != nullptr)
	{
		m_personalGA->freeGlobalMemory();
		delete m_personalGA;
		m_personalGA = nullptr;
	}

	if (m_pFlyGA != nullptr)
	{
		m_pFlyGA->freeGlobalMemory();
		delete m_pFlyGA;
		m_pFlyGA = nullptr;
	}

	if (m_pFlyGAVals != nullptr)
	{
		delete m_pFlyGAVals;
		m_pFlyGAVals = nullptr;
	}

	if (dec_followEnemy != nullptr)
	{
		delete dec_followEnemy;
		dec_followEnemy = nullptr;
	}

	if (m_pTSWeaponSelect != nullptr)
	{
		delete m_pTSWeaponSelect;
		m_pTSWeaponSelect = nullptr;
	}

	if (dec_stunt != nullptr)
	{
		delete dec_stunt;
		dec_stunt = nullptr;
	}

	/*if ( dec_firepercent != NULL )
	{
		delete dec_firepercent;
		dec_firepercent = NULL;
	}*/

	m_stBotPaths.Destroy();
	//m_stBotVisibles.Destroy();
	m_stFailedPaths.ClearFailedPaths();

	m_Tasks.FlushTasks();

	m_Profile.m_Rep.Destroy();

	sOpenList.Clear();
	//sOpenList.Destroy();

	m_FailedGoals.Destroy();

	if (m_Profile.m_HAL)
	{
		FreeHALBrain(&m_Profile);

		//		if (m_Profile.m_HAL != NULL)
		std::free(m_Profile.m_HAL);

		m_Profile.m_HAL = nullptr;
	}
}

bool CBot::WantToLeaveGame() const
{
	/*

			Cheeseh's leave the game formula!

			  leave game prob = (255-Boredom)*(m_fJoinGameTime)

		*/
	const float fTimelimit = CVAR_GET_FLOAT("mp_timelimit");
	const float fBoredompercent = static_cast<float>(255 - static_cast<int>(m_iBoredom)) / 255;
	const float fLongGameTime = 1.0f - (fTimelimit * 60.0f - (gpGlobals->time - m_fJoinServerTime)) / (fTimelimit * 60.0f);

	//long game time = 0 to 1 number, 0 meaning 0% of time spent on server,
	//1 means 100% of time spent on server
	return fBoredompercent * fLongGameTime > RANDOM_FLOAT(0.75f, 1.0f); // 75% or more of wanting to leave
}

void CBot::Init()
// Initialise everything required.
{
	// Zero the whole object before re-initialising. This is load-bearing on
	// changelevel: ServerDeactivate() calls Init() to recycle a used CBot slot,
	// and Init() does NOT explicitly re-assign every member — so without this,
	// stale state (entity/model pointers, m_szBotName, m_iRespawnState, current
	// weapon, etc.) carries over to the next map, making rejoined bots spawn
	// wrong: invisible bodies, "unnamed", broken spawns. Was wrongly commented
	// out as "Not required?". Safe: CBot has no STL members or vtable, so a
	// flat zero is well-defined (this matches b13, which shipped it working).
	// [APG]RoboCop[CL]
	std::memset(this, 0, sizeof(CBot));
	//*this = CBot();

	m_iBoredom = 127;

	m_bCommInit = true;

	//m_MegaHALTalkEdict = NULL;

	//m_bSelectedCar = false;

	//m_Profile.m_HAL = NULL;

	//m_iNextWaypoint = -1;

	//	m_GoalTasks.Destroy();

	//m_WptObjectiveTask = CBotTask(BOT_TASK_NONE);
	sOpenList.Clear();

	//sOpenList.Init();

	m_fCombatFitness = 0.0f;
	m_fTurnSpeed = gBotGlobals.m_fTurnSpeed;//BOT_DEFAULT_TURN_SPEED;
	m_fMaxSpeed = 290.0f;

	m_iWaypointGoalIndex = -1;
	m_iCurrentWaypointIndex = -1;

	m_fPrevWaypointDist = 4096.0f;

	m_szBotName = nullptr;

	m_Profile.m_Rep.Init();

	m_Profile.m_iNumGames = 0;
	m_Profile.m_iFavMod = 1;   // any mod
	m_Profile.m_iFavTeam = 5;  // any team
	m_Profile.m_szFavMap = nullptr; // no map
	m_Profile.m_iSkill = DEF_BOT_SKILL; // mid skill
	m_Profile.m_szSpray = nullptr; // no spray
	m_Profile.m_szBotName = BOT_DEFAULT_NAME; // rcbot default name (PREFERRED NAME)

	m_Profile.m_iProfileId = 0;

	////////////////////////////////
	// NS STUFF

	m_Profile.m_GorgePercent = 50;
	m_Profile.m_LerkPercent = 50;
	m_Profile.m_FadePercent = 50;
	m_Profile.m_OnosPercent = 50;

	m_iTeam = TEAM_AUTOTEAM;

	m_fReactionTime = BOT_DEFAULT_REACTION_TIME;
	m_fThinkTime = BOT_DEFAULT_THINK_TIME;

	m_bIsUsed = false;

	m_iRespawnState = RESPAWN_NEED_TO_RESPAWN;

	m_CurrentTask = nullptr;

	m_bHasOrder = false;

	m_fSecDelTime = BOT_DEF_MSECDELTIME;

	m_FailedGoals.Destroy();
	//m_iLastFailedGoalWaypoint = -1;

	m_pVisibles = nullptr;
	dec_flapWings = nullptr;
	m_GASurvival = nullptr;

	m_pCombatBits = nullptr;
	dec_runForCover = nullptr;
	dec_faceHurtOrigin = nullptr;
	dec_followEnemy = nullptr;
	dec_attackElectrified = nullptr;
	dec_jump = nullptr;
	dec_duck = nullptr;
	dec_stunt = nullptr;
	dec_strafe = nullptr;
	m_pPersonalGAVals = nullptr;
	m_personalGA = nullptr;
	m_pFlyGAVals = nullptr;
	m_pFlyGA = nullptr;
	m_pTSWeaponSelect = nullptr;

	SpawnInit(true);
}

// Seed the lerk fly GA with its 6 starting values. Kept in one place because
// the count must stay in step with m_pFlyGAVals->load(fp, 6) in loadLearnedData()
// and the same seed is needed whenever a fly run is restarted. [APG]RoboCop[CL]
void CBot::SeedFlyGAValues() const
{
	if (m_pFlyGAVals == nullptr)
		return;

	m_pFlyGAVals->clear();

	// custom : lerk hold & flap time
	m_pFlyGAVals->add(RANDOM_FLOAT(0.0f, 0.2f)); // 0
	m_pFlyGAVals->add(RANDOM_FLOAT(0.0f, 0.2f)); // 1

	for (int i = 0; i < 4; i++) // 2-5
		m_pFlyGAVals->add(0.3f - RANDOM_FLOAT(0, 6));
}

// Seed the TS weapon-select GA with its 8 starting values. The count must stay
// in step with m_pTSWeaponSelect->load(fp, 8) in loadLearnedData(), and the same
// seed is needed again when a bot re-picks its loadout. [APG]RoboCop[CL]
void CBot::SeedTSWeaponSelectValues() const
{
	if (m_pTSWeaponSelect == nullptr)
		return;

	m_pTSWeaponSelect->clear();

	for (int i = 0; i < 3; i++) // 0-2 : max 3 weapons
		m_pTSWeaponSelect->add(RANDOM_FLOAT(0, 1));

	for (int i = 0; i < 5; i++) // 3-7 : stunt (TS)
		m_pTSWeaponSelect->add(RANDOM_FLOAT(-1, 1));

	//for ( int i = 0; i < MAX_WEAPONS; i ++ )
	//	m_pTSWeaponSelect->add(RANDOM_FLOAT(0,1)); // start 8 num 37, 7+37 = 44 (45)// fire percent
}

void CBot::setupDataStructures()
{
	/*
	if ( m_pAimingGA == NULL )
		m_pAimingGA = new CGA(10);
	if ( m_pAiming == NULL )
		m_pAiming = new NN(3,3,3,2);
	if ( m_pAimingGAVals == NULL )
	{
		vector <ga_value> weights;
		m_pAimingGAVals = new CBotGAValues();
		m_pAiming->getWeights(&weights);
		m_pAimingGAVals->setVector(weights);
	}
	//*/

	if (m_pVisibles == nullptr)
		m_pVisibles = new CBotVisibles();

	if (dec_flapWings == nullptr)
	{
		dec_flapWings = new CPerceptron(4);
		//	dec_flapWings->load("fwp",m_Profile.m_iProfileId);
	}
	// energy & +ve/-ve height & onground & zvelocity

	if (m_GASurvival == nullptr)
	{
		m_GASurvival = new CBotGAValues();
		//	m_GASurvival->loadForBot("gas",m_Profile.m_iProfileId);
	}

	if (!m_pCombatBits)
	{
		m_pCombatBits = new CIntGAValues(0);
	}

	//if ( dec_firepercent == NULL )
//		dec_firepercent = new CPerceptron(MAX_WEAPONS);

	if (dec_runForCover == nullptr)
	{
		dec_runForCover = new CPerceptron(3);
		//	dec_runForCover->load("rfcp",m_Profile.m_iProfileId);
	}

	if (dec_faceHurtOrigin == nullptr)
	{
		dec_faceHurtOrigin = new CPerceptron(3);
		//	dec_faceHurtOrigin->load("fhop",m_Profile.m_iProfileId);
	}

	if (dec_followEnemy == nullptr)
	{
		dec_followEnemy = new CPerceptron(3);
		//	dec_followEnemy->load("fep",m_Profile.m_iProfileId);
	}

	if (dec_attackElectrified == nullptr)
	{
		dec_attackElectrified = new CPerceptron(7);
		//	dec_attackElectrified->load("aep",m_Profile.m_iProfileId);
	}

	if (dec_jump == nullptr)
	{
		dec_jump = new CPerceptron(4);
		//	dec_jump->load("jp",m_Profile.m_iProfileId);
	}

	if (dec_duck == nullptr)
	{
		dec_duck = new CPerceptron(4);
		//dec_duck->load("dp",m_Profile.m_iProfileId);
	}

	if (dec_stunt == nullptr)
	{
		dec_stunt = new CPerceptron(5);
	}

	if (dec_strafe == nullptr)
	{
		dec_strafe = new CPerceptron(4);
		//dec_strafe->load("strp",m_Profile.m_iProfileId);
	}

	if (m_pPersonalGAVals == nullptr)
	{
		m_pPersonalGAVals = new CBotGAValues();
		//m_pPersonalGAVals->loadForBot("pga",m_Profile.m_iProfileId);
	}
	//if ( dec_feign == NULL )
	//	dec_feign = new CPerceptron(3);
	if (m_personalGA == nullptr)
	{
		m_personalGA = new CGA(5);
		//m_personalGA->loadBotGA("perga",m_Profile.m_iProfileId);
	}

	if (m_pFlyGAVals == nullptr)
	{
		m_pFlyGAVals = new CBotGAValues();
	}

	SeedFlyGAValues();

	//m_pFlyGAVals->loadForBot("fgaval",m_Profile.m_iProfileId);

	if (m_pFlyGA == nullptr)
	{
		m_pFlyGA = new CGA(6);
		//m_pFlyGA->loadBotGA("flyga",m_Profile.m_iProfileId);
	}

	if (m_pTSWeaponSelect == nullptr)
	{
		m_pTSWeaponSelect = new CBotGAValues();
	}

	SeedTSWeaponSelectValues();

	/*	if ( m_pAiming == NULL )
	{
		m_pAiming = new NNGATrained (3, 6, 3, 3 );

		vector<CNNTrainSet>
	}*/

	loadLearnedData();
}

void CBot::SpawnInit(const bool bInit)
{
	m_bNeedToToggleLaser = false;
	m_fToggleLaserTime = 0.0f;
	m_fLaserPressTime = 0.0f;
	m_bHasLongJump = false;
	m_iCTFRunes = 0;

	m_fLastPlaceDetpack = 0.0f;
	m_fNextShootButton = 0.0f;
	m_bNearestRememberPointVisible = false;
	m_bZoom = false;
	//m_bSelectedGun = 0;
	RemoveCondition(BOT_CONDITION_SELECTED_GUN);
	m_fPrevFlyHeight = 0.0f;
	m_pTank = nullptr;
	m_pElectricEnemy = nullptr;
	m_bUsedMelee = false;

	m_bPlacedPipes = false;
	//m_pSpySpotted = NULL;
	//m_bIsDisguised = false;
	m_fGrenadePrimeTime = 0.0f;
	m_iGrenadeHolding = 0;

	m_bAcceptHealth = false;

	m_fNextUseScientist = 0.0f;
	m_fNextUseBarney = 0.0f;

	m_fNextGetEnemyTime = 0.0f;

	m_vAvoidMoveTo = Vector(0, 0, 0);
	m_fAvoidTime = 0.0f;

	m_fUpgradeTime = 0.0f;

	m_fHoldAttackTime = 0.0f;

	// The Specialists weapon handling - [APG]RoboCop[CL]
	m_fTSLastWeaponSwitch = 0.0f;
	m_fTSNextBurstTime = 0.0f;
	m_fTSNextIdleWeaponCheck = 0.0f;
	m_fTSReloadStartTime = 0.0f;

	m_iTSReloadWeaponId = 0;
	m_iTSPendingWeaponId = 0;
	m_fTSSwitchOrderTime = 0.0f;
	m_iTSSwitchAttempts = 0;
	m_iTSPrevWeaponId = 0;
	m_iTSConfirmedWeaponId = 0;

	m_fTSGrenadeThrowTime = 0.0f;

	m_vTSGrenadeTarget = Vector(0, 0, 0);

	m_bTSGrenadeSeen = false;

	m_fTSEvadeUntil = 0.0f;

	m_szTSLastUnknownModel = nullptr;
	m_vTSPunchPeak = Vector(0, 0, 0);

	m_iTSPunchWeaponId = 0;
	m_iTSPunchSamples = 0;

	m_fTSPunchLastSeen = 0.0f;

	m_iTSShotsFired = 0;
	m_iTSPunchBurstShots = 0;

	m_bTSPunchSeen = false;
	m_bTSPunchReported = false;
	m_bTSSwitchUnverified = false;

	m_iTSLastSwitchMethod = TS_SWITCH_WEAPONSELECT;

	m_fTSLastFirePress = 0.0f;
	m_fTSFireHeldSince = 0.0f;
	m_fTSLastShotTime = 0.0f;
	m_iTSBurstStartShots = 0;
	m_fTSWeaponAdoptedTime = 0.0f;
	m_fTSWeaponLostTime = 0.0f;

	m_iTSCreditMethod = -1;

	m_fTSCreditTime = 0.0f;

	m_iTSPendingSelectSend = 0;
	m_fTSNextOwnedScan = 0.0f;

	m_iGear = 0;

	m_bNotFollowingWaypoint = false;

	m_fLastNoMove = 0.0f;

	m_iVisUpdateRevs = 0;

	m_fUpTime = 0.0f;
	m_fAttemptEvolveTime = 0.0f;
	m_fLookForBuildableTime = 0.0f;
	//	m_iLastCurrentWaypoint = -1;
	m_fNextBuildTime = 0.0f;
	m_fNextUseVGUI = 0.0f;

	m_bSaidInPosition = false;
	m_bSaidMoveOut = false;

	m_fNextClearFailedGoals = 0.0f;

	// Science and Industry per-bot state
	m_iSICarryType = SI_CARRY_NONE;
	m_iSIMaxArmor = 0;

	// bInit is true upon constructors (DONT DESTROY ANYTHING!)
	if (!bInit)
	{
		m_bHasAskedForOrder = false;
		m_fRespawnTime = 0.0f;

		// TS re-sends WeaponInfo for each gun picked up on spawn, so forget last life's guns
		// or a dry rifle from before death still skews weapon choice - [APG]RoboCop[CL]
		if (gBotGlobals.IsMod(MOD_TS))
			m_Weapons.RemoveWeapons();

		CBotTask TypeMessageTask;

		if (!m_Tasks.NoTasksLeft())
			m_Tasks.GetTask(BOT_TASK_TYPE_MESSAGE, &TypeMessageTask);

		m_Tasks.FlushTasks();

		if (!HasCondition(BOT_CONDITION_DONT_CLEAR_OBJECTIVES))
		{
			m_TSObjectives.Clear();
			/*
			while ( !m_TSObjectives.empty() )
			{
				//	delete m_TSObjectives.top();
				m_TSObjectives.pop();
			}*/
		}

		clearUsedTeleporters();

		m_fChatMessageTime = gpGlobals->time + RANDOM_FLOAT(10, 20);//Use RANDOM_FLOAT instead? [APG]RoboCop[CL]

		if (gBotGlobals.IsMod(MOD_BG))
		{
			if (pev && pev->maxspeed > m_fMaxSpeed)
				m_fMaxSpeed = pev->maxspeed;
		}
		else if (gBotGlobals.IsMod(MOD_SI))
		{
			const int iTeam = UTIL_GetTeam(m_pEdict);

			if (iTeam >= 0 && iTeam <= 1)
			{
				// get longjump from research
				if (g_Researched[iTeam][RESEARCH_LEGS_2].researched ||
					g_Researched[iTeam][RESEARCH_LEGS_2].stolen)
					m_bHasLongJump = true;
			}
		}
		else if (gBotGlobals.IsNS()) // quicker check
		{
			if (m_OrderTask.Task() != BOT_TASK_NONE)
			{
				AddPriorityTask(m_OrderTask);
			}
		}

		if (TypeMessageTask.Task() != BOT_TASK_NONE)
			AddPriorityTask(TypeMessageTask);

		//		m_iNextWaypoint = -1;
		m_stBotPaths.Destroy();     // the bot will be at a different
		// position most likely after spawning so clear its paths
		//m_stBotVisibles.Destroy();  // free the list of visible entities
		//	m_stBotVisibles.Destroy();

		sOpenList.Clear();
		//sOpenList.Destroy();

		int team = GetTeam();

		if (team < 0 || team >= MAX_TEAMS)
			team = 0;

		if (m_personalGA->canPick())
		{
			IIndividual* ind = m_personalGA->pick();

			m_pPersonalGAVals->freeMemory();
			delete m_pPersonalGAVals;

			m_pPersonalGAVals = static_cast<CBotGAValues*>(ind);
			m_pPersonalGAVals->setFitness(0);
		}
		else
		{
			m_pPersonalGAVals->clear();
			// weights

			// jump
			m_pPersonalGAVals->add(RANDOM_FLOAT(-1, 1)); // 0
			m_pPersonalGAVals->add(RANDOM_FLOAT(-1, 1)); // 1
			m_pPersonalGAVals->add(RANDOM_FLOAT(-1, 1)); // 2
			m_pPersonalGAVals->add(RANDOM_FLOAT(-1, 1)); // 3
			m_pPersonalGAVals->add(RANDOM_FLOAT(-1, 1)); // 4

			// duck
			m_pPersonalGAVals->add(RANDOM_FLOAT(-1, 1)); // 5
			m_pPersonalGAVals->add(RANDOM_FLOAT(-1, 1)); // 6
			m_pPersonalGAVals->add(RANDOM_FLOAT(-1, 1)); // 7
			m_pPersonalGAVals->add(RANDOM_FLOAT(-1, 1)); // 8
			m_pPersonalGAVals->add(RANDOM_FLOAT(-1, 1)); // 9

			// strafe
			m_pPersonalGAVals->add(RANDOM_FLOAT(-1, 1)); // 10
			m_pPersonalGAVals->add(RANDOM_FLOAT(-1, 1)); // 11
			m_pPersonalGAVals->add(RANDOM_FLOAT(-1, 1)); // 12
			m_pPersonalGAVals->add(RANDOM_FLOAT(-1, 1)); // 13
			m_pPersonalGAVals->add(RANDOM_FLOAT(-1, 1)); // 14

			// electric enemy
			m_pPersonalGAVals->add(RANDOM_FLOAT(-1, 1)); // 15
			m_pPersonalGAVals->add(RANDOM_FLOAT(-1, 1)); // 16
			m_pPersonalGAVals->add(RANDOM_FLOAT(-1, 1)); // 17
			m_pPersonalGAVals->add(RANDOM_FLOAT(-1, 1)); // 18
			m_pPersonalGAVals->add(RANDOM_FLOAT(-1, 1)); // 19
			m_pPersonalGAVals->add(RANDOM_FLOAT(-1, 1)); // 20
			m_pPersonalGAVals->add(RANDOM_FLOAT(-1, 1)); // 21
		}

		dec_attackElectrified->setWeights(m_pPersonalGAVals, 15, 7);

		if (gBotGlobals.m_enemyCostGAsForTeam[team].canPick())
		{
			IIndividual* costs = gBotGlobals.m_enemyCostGAsForTeam[team].pick();

			m_GASurvival->freeMemory();
			delete m_GASurvival;

			m_GASurvival = static_cast<CBotGAValues*>(costs);
			m_GASurvival->setFitness(0);
		}
		else
		{
			m_GASurvival->clear();
			// friendly cost
			m_GASurvival->add(RANDOM_FLOAT(-1, 1)); // 0
			// enemy cost
			m_GASurvival->add(RANDOM_FLOAT(-1, 1)); // 1
			// inanimate cost
			m_GASurvival->add(RANDOM_FLOAT(-1, 1)); // 2
			// grenade cost
			m_GASurvival->add(RANDOM_FLOAT(-1, 1)); // 3

			// run cover bias weight
			m_GASurvival->add(RANDOM_FLOAT(-1, 1)); // 4
			// health lost
			m_GASurvival->add(RANDOM_FLOAT(-1, 1)); // 5
			// health now
			m_GASurvival->add(RANDOM_FLOAT(-1, 1)); // 6
			// distance weight
			m_GASurvival->add(RANDOM_FLOAT(-1, 1)); // 7

			// face hurt origin bias weight
			m_GASurvival->add(RANDOM_FLOAT(-1, 1)); // 8
			// health lost
			m_GASurvival->add(RANDOM_FLOAT(-1, 1)); // 9
			// health now
			m_GASurvival->add(RANDOM_FLOAT(-1, 1)); // 10
			// distance weight
			m_GASurvival->add(RANDOM_FLOAT(-1, 1)); // 11

			// follow enemy bias weight
			m_GASurvival->add(RANDOM_FLOAT(-1, 1)); // 12
			// follow enemy distance
			m_GASurvival->add(RANDOM_FLOAT(-1, 1)); // 13
			// health now weight
			m_GASurvival->add(RANDOM_FLOAT(-1, 1)); // 14
			// enemy size
			m_GASurvival->add(RANDOM_FLOAT(-1, 1)); // 15

			///// custom
			// tfc-bias
		/*m_GASurvival->add(RANDOM_FLOAT(-1,1)); // 16
			// tfc-health
			m_GASurvival->add(RANDOM_FLOAT(-1,1)); // 17
			// tfc-disguised
			m_GASurvival->add(RANDOM_FLOAT(-1,1)); // 18
			m_GASurvival->add(RANDOM_FLOAT(-1,1));*/
		}
	}

	m_iBotWeapons = 0;
	m_pCurrentWeapon = nullptr;

	m_fNextCheckCover = 0.0f;

	m_pLastEnemy = nullptr;

	//m_pNearestAmmoDisp = NULL;

	m_iLastFailedWaypoint = -1;

	//m_fMaxDangerFactor = 0.0f;
	//m_fMinDangerFactor = 0.0f;

	m_fListenToSoundTime = 0.0f;

	//m_bGotEnemyPath = false;

	m_fLastCallRunPlayerMove = 0.0f;

	m_pPickupEntity = nullptr;

	m_fLastUpdateConditions = 0.0f;

	m_CurrentTask = nullptr;

	m_fLastThinkTime = 0.0f;

	//m_vStuckSampleOrigin = Vector(0, 0, 0);
	//m_fStuckSampleTime = 0.0f;
	//m_fMeasured3dSpeed = 0.0f;
	//m_fMeasured2dSpeed = 0.0f;

	m_fUpdateWaypointTime = 0.0f;

	//    m_pSound = NULL;
	m_bKill = false;
	//    m_bShotFailed = false;
	m_bCanUseAmmoDispenser = true;

	//  m_bCurrentLookDirIsValid = false;
	m_fLastLookTime = 0.0f;

	m_bMoveToIsValid = false;       // Is false When bot has no waypoint.

	/////////////////////////////
	// NAVIGATION RELATED

	m_iWaypointGoalIndex = -1;
	//	m_iPrevWaypointGoalIndex = -1;
	m_iCurrentWaypointIndex = -1;
	m_iPrevWaypointIndex = -1;
	m_iCurrentWaypointFlags = 0;
	m_fPrevWaypointDist = 4096.0f;
	m_fLastSeeWaypoint = 0.0f;

	m_fStuckTime = 0.0f;
	m_fMoveSpeed = 0.0f;
	m_fUpSpeed = 0.0f;
	m_fStrafeSpeed = 0.0f;

	m_fStrafeTime = 0.0f;

	m_fStartJumpTime = 0.0f;
	m_fEndJumpTime = 0.0f;
	m_fStartDuckTime = 0.0f;
	m_fEndDuckTime = 0.0f;

	m_fWallAtLeftTime = 0.0f;
	m_fWallAtRightTime = 0.0f;

	m_fUpdateVisiblesTime = 0.0f;

	////////////////////////////
	// NATURAL SELECTION RELATED

	// Bot died, lost upgrades
	//	m_siLastGestationState = 0;
	//	m_siCurrentUpgrades = 0;

	///////////////////////////
	// TASK RELATED

	// Keep unfinished tasks untouched for now

	////////////////////////////
	// ENEMY RELATED

	m_pEnemy = nullptr;

	m_fFirstSeeEnemyTime = 0.0f;
	m_fGetAimVectorTime = 0.0f;

	m_pEnemyRep = nullptr;

	////////////////////////////
	// Science and Industry

	////////////////////////////
	// MISCELLANEOUS

	//	m_siLadderDir = LADDER_UNKNOWN;

	if (HasCondition(BOT_CONDITION_DONT_CLEAR_OBJECTIVES))
		m_ibBotConditions = BOT_CONDITION_DONT_CLEAR_OBJECTIVES;
	else
		m_ibBotConditions = 0;

	//m_Tasks.FlushTasks();
	m_fFindPathTime = 0.0f;

	m_pAvoidEntity = nullptr;

	m_bNeedToInit = false;

	//Vector m_vCurrentLookDir = Vector(0, 0, 0);
	//    m_bCurrentLookDirIsValid = false;

	m_vMoveToVector = Vector(0, 0, 0);

	m_CurrentLookTask = BOT_LOOK_TASK_NEXT_WAYPOINT;
	m_fLastLookTime = 0.0f;

	m_pHurtEdict = nullptr;
	m_fNextPrimaryFireTime = 0.0f;
	m_fNextSecondaryFireTime = 0.0f;
	m_vHurtOrigin = Vector(0, 0, 0);
	m_fHurtTime = 0.0f;

	m_fGetAimVectorTime = 0.0f;

	m_fNextUseSayMessage = 0.0f;

	m_fIdealMoveSpeed = m_fMaxSpeed;
}

int CBot::GetTeam() const
{
	return UTIL_GetTeam(m_pEdict);
}

/*bool CBot::EvolveInto(const int iSpecies) const
{
	return UTIL_EvolveInto(m_pEdict, iSpecies);
}*/

int CBot::SpeciesOnTeam(const int iSpecies) const
{
	return UTIL_SpeciesOnTeam(iSpecies, GetTeam());
}

/*int CBot::EvolvedSpeciesOnTeam(const int iSpecies) const
{
	return UTIL_EvolvedSpeciesOnTeam(iSpecies, GetTeam(), true);
}*/

void CBot::BotChat(eBotChatType iChatType, edict_t* pChatEdict, const bool bSayNow)
// pChatEdict will be NULL if not directly talking to someone
{
	const CClient* pClient = nullptr;
	int iTeamOnly = 0;

	if (!FBitSet(gBotGlobals.m_iConfigSettings, BOT_CONFIG_CHATTING))
		return;

	if (m_Tasks.HasTask(BOT_TASK_TYPE_MESSAGE))
		return; // already trying to talk to someone...

	dataUnconstArray <char*>* pChatArray = nullptr;

	int iArrayNum = -1;

	if (pChatEdict)
	{
		if (pChatEdict->v.flags & FL_CLIENT)
		{
			pClient = gBotGlobals.m_Clients.GetClientByEdict(pChatEdict);
		}

		if (pClient == nullptr)
		{
			BugMessage(nullptr, "Caution : BotChat() Can't find pClient to talk to (Probably a bot fell/drowned/died from worldspawn)");
		}

		// lots of repetitive coding here, but I'd like bots to chat as much as possible ;)
		// i.e. even if its not chatting to a client as long as the message it wants to say
		// is kind of generic.

		if (pClient == nullptr)
			iArrayNum = BotFunc_GetRepArrayNum(m_Profile.m_Rep.AverageRepOnServer());
		else if (pChatEdict->v.flags & FL_CLIENT)
		{
			iArrayNum = BotFunc_GetRepArrayNum(m_Profile.m_Rep.GetClientRep(pClient));
		}
	}

	switch (iChatType)
	{
	case BOT_CHAT_LEAVEGAME:
	{
		pChatArray = &gBotGlobals.m_BotChat.m_LeaveGame[iArrayNum];
	}
	break;
	case BOT_CHAT_KILLS:
		//if ( pClient == NULL )
		//	pChatArray = &gBotGlobals.m_BotChat.m_Kills[1];
		//else if ( pChatEdict->v.flags & FL_CLIENT )
	{
		//	iArrayNum = BotFunc_GetRepArrayNum(m_Profile.m_Rep.GetClientRep(pClient));
		pChatArray = &gBotGlobals.m_BotChat.m_Kills[iArrayNum];
	}
	break;
	case BOT_CHAT_KILLED:
		//if ( pClient == NULL )
		//	pChatArray = &gBotGlobals.m_BotChat.m_Killed[1];
		//else if ( pChatEdict->v.flags & FL_CLIENT )
	{
		//	iArrayNum = BotFunc_GetRepArrayNum(m_Profile.m_Rep.GetClientRep(pClient));
		pChatArray = &gBotGlobals.m_BotChat.m_Killed[iArrayNum];
	}
	break;
	case BOT_CHAT_IDLE:
		pChatArray = &gBotGlobals.m_BotChat.m_Idle;
		break;
	case BOT_CHAT_THANKS:
		//if ( pClient == NULL )
		//	pChatArray = &gBotGlobals.m_BotChat.m_Thanks[1];
		//else if ( pChatEdict->v.flags & FL_CLIENT )
	{
		//	iArrayNum = BotFunc_GetRepArrayNum(m_Profile.m_Rep.GetClientRep(pClient));
		pChatArray = &gBotGlobals.m_BotChat.m_Thanks[iArrayNum];
	}
	break;
	case BOT_CHAT_GREETINGS:
		//if ( pClient == NULL )
		//	pChatArray = &gBotGlobals.m_BotChat.m_Greetings[1];
		//else if ( pChatEdict->v.flags & FL_CLIENT )

	{
		const int iIndex = ENTINDEX(pChatEdict) - 1;

		if (iIndex < 0 || iIndex >= MAX_PLAYERS)
			return;

		if (!(m_iSaidGreetingsTo & 1u << iIndex))
		{
			m_iSaidGreetingsTo |= 1u << iIndex;

			iArrayNum = BotFunc_GetRepArrayNum(m_Profile.m_Rep.GetClientRep(pClient));
			pChatArray = &gBotGlobals.m_BotChat.m_Greetings[iArrayNum];
		}
		else
			return; // Already greeted this player!
	}
	break;
	case BOT_CHAT_LAUGH:
		//if ( pClient == NULL )
		//	pChatArray = &gBotGlobals.m_BotChat.m_Laugh[1];
		//else if ( pChatEdict->v.flags & FL_CLIENT )
	{
		//	iArrayNum = BotFunc_GetRepArrayNum(m_Profile.m_Rep.GetClientRep(pClient));
		pChatArray = &gBotGlobals.m_BotChat.m_Laugh[iArrayNum];
	}
	break;
	case BOT_CHAT_MAX:
		break;
	case BOT_CHAT_HELP:
		iTeamOnly = 1;
		pChatArray = &gBotGlobals.m_BotChat.m_Help;
		break;
	case BOT_CHAT_UNKNOWN:
		break;
	//default:
	//	return;
	}

	if (pChatArray == nullptr)
		return;

	if (pChatArray->IsEmpty())
		return;

	// ahhh!
	assert(pChatArray->Size() > 0);

	const char* pChatStr = pChatArray->Random();

	if (pChatStr == nullptr)
		return;

	std::strncpy(m_szChatString, pChatStr, BOT_CHAT_MESSAGE_LENGTH - 1);
	m_szChatString[BOT_CHAT_MESSAGE_LENGTH - 1] = 0;

	// fill in talking player
	if (std::strstr(m_szChatString, "%n"))
	{
		if (pChatEdict == nullptr)
			return;
		if (!(pChatEdict->v.flags & FL_CLIENT))
			return;
		char szName[80];

		RemoveNameTags(STRING(pChatEdict->v.netname), szName);

		if (!BotFunc_FillString(m_szChatString, "%n", szName, BOT_CHAT_MESSAGE_LENGTH))
			return;
	}

	// fill in a random player name
	if (std::strstr(m_szChatString, "%r"))
	{
		const char* szPlayerName;

		if ((szPlayerName = BotFunc_GetRandomPlayerName(this, 0)) == nullptr)
		{
			return;
		}

		char szName[80];

		RemoveNameTags(szPlayerName, szName);

		if (!BotFunc_FillString(m_szChatString, "%r", szName, BOT_CHAT_MESSAGE_LENGTH))
			return;
	}

	// fill in a player name I like
	if (std::strstr(m_szChatString, "%g"))
	{
		const char* szPlayerName;

		if ((szPlayerName = BotFunc_GetRandomPlayerName(this, 1)) == nullptr)
		{
			return;
		}

		char szName[80];

		RemoveNameTags(szPlayerName, szName);

		if (!BotFunc_FillString(m_szChatString, "%g", szName, BOT_CHAT_MESSAGE_LENGTH))
			return;
	}

	// fill in a player name I don't like
	if (std::strstr(m_szChatString, "%b"))
	{
		const char* szPlayerName;

		if ((szPlayerName = BotFunc_GetRandomPlayerName(this, -1)) == nullptr)
		{
			return;
		}

		char szName[80];

		RemoveNameTags(szPlayerName, szName);

		if (!BotFunc_FillString(m_szChatString, "%b", szName, BOT_CHAT_MESSAGE_LENGTH))
			return;
	}

	// fill in a random enemy's name
	if (std::strstr(m_szChatString, "%e"))
	{
		const char* szPlayerName;

		if ((szPlayerName = BotFunc_GetRandomPlayerName(this, 2)) == nullptr)
		{
			return;
		}

		char szName[80];

		RemoveNameTags(szPlayerName, szName);

		if (!BotFunc_FillString(m_szChatString, "%e", szName, BOT_CHAT_MESSAGE_LENGTH))
			return;
	}

	// fill in the map name
	if (!BotFunc_FillString(m_szChatString, "%m", STRING(gpGlobals->mapname), BOT_CHAT_MESSAGE_LENGTH))
		return;

	if (m_szChatString[0])
	{
		// shouldn't happen anyway after adding max len to FillString
		/*if ( std::strlen(m_szChatString) > (BOT_CHAT_MESSAGE_LENGTH-1) )
		{
			m_szChatString[BOT_CHAT_MESSAGE_LENGTH-1] = 0;

			BotMessage(NULL,1,"\nERROR: Memory Overflow upon filling bot chat message \"%s\"\n[%s] Chat line may be too long on some circumstances",m_szChatString,BOT_TAG);
			BotMessage(NULL,1,"\nGame has ceased, look for the message in the %s file and decrease the length of that line",BOT_CHAT_FILE);
			return;
		}*/
		if (bSayNow)
			AddPriorityTask(CBotTask(BOT_TASK_TYPE_MESSAGE, 0, nullptr, iTeamOnly));
		else
			AddTask(CBotTask(BOT_TASK_TYPE_MESSAGE, 0, nullptr, iTeamOnly));
	}
}

bool CBot::BotCanUseBuiltStructure(const edict_t* structure) const // TODO: Experimental [APG]RoboCop[CL]
{
	if (!structure || FNullEnt(structure))
		return false;

	if (structure->v.owner != m_pEdict)
		return false;

	if (structure->v.health <= 0.0f)
		return false;

	return true;
}

const char* BotFunc_GetRandomPlayerName(CBot* pBot, const int iState)
// Get a random playername, depending on iState...
	// iState 0 will return any random player name
	// iState -1 will return a random bad rep player name
	// iState 1 will return a random good rep player name
	// iState 2 will return a random ENEMY player name
{
	dataUnconstArray<const char*> arrayNames;

	const edict_t* pEdict = pBot->m_pEdict;

	CClient* pClient;

	int iGotRep;

	arrayNames.Init();

	for (int i = 1; i <= gpGlobals->maxClients; i++)
	{
		edict_t* pPlayer = INDEXENT(i);

		if (FNullEnt(pPlayer))
			continue;
		if (!*STRING(pPlayer->v.netname))
			continue;
		if (pPlayer == pEdict)
			continue;
		switch (iState)
		{
		case -1:
			// Clients stored as ENTINDEX() of Players -1 so
			// this should work to get the correct CClient*
			pClient = gBotGlobals.m_Clients.GetClientByIndex(i - 1);

			if ((iGotRep = pBot->m_Profile.m_Rep.GetClientRep(pClient)) != -1)
			{
				if (iGotRep < 3)
					arrayNames.Add(STRING(pPlayer->v.netname));
			}
			break;
		case 0:
			arrayNames.Add(STRING(pPlayer->v.netname));
			break;
		case 1:
			pClient = gBotGlobals.m_Clients.GetClientByIndex(i - 1);

			if ((iGotRep = pBot->m_Profile.m_Rep.GetClientRep(pClient)) != -1)
			{
				if (iGotRep > 6)
					arrayNames.Add(STRING(pPlayer->v.netname));
			}
			break;
		case 2:
			if (pBot->IsEnemy(pPlayer))
				arrayNames.Add(STRING(pPlayer->v.netname));
			break;
		}
	}

	// no names left to use!?
	if (!arrayNames.IsEmpty())
	{
		assert(arrayNames.Size() > 0);

		const char* pName = arrayNames.Random();

		arrayNames.Clear();

		return pName;
	}

	return nullptr;
}

// Fill string, a neat function I made
// fills the points of a string with %l, %r, %whatever with readable text
bool BotFunc_FillString(char* string, const char* fill_point, const char* fill_with, const size_t max_len)
{
	// keep a big string to make sure everything fits
	size_t len = std::strlen(string) + 1;

	// store before and after strings, well put these in the final string

	if (fill_with == nullptr)
		return false;

	char* ptr = string;

	// Calculate the length of fill_point once before the loop
	const size_t fill_point_length = std::strlen(fill_point);

	// Keep searching for a point in the string
	while ((ptr = std::strstr(ptr, fill_point)) != nullptr)
	{
		static char temp[1024];
		// found a point
		char* before = static_cast<char*>(std::malloc(sizeof(char) * len));
		char* after = static_cast<char*>(std::malloc(sizeof(char) * len));

		if (before == nullptr || after == nullptr) {
			if (before != nullptr) {
				std::free(before);
				before = nullptr;
			}
			if (after != nullptr) {
				std::free(after);
				after = nullptr;
			}
			// handle the error, e.g., by throwing an exception or returning [APG]RoboCop[CL]
			throw std::bad_alloc();
		}

		// initialize them to empty (don't need to null terminate at the right point)
		std::memset(before, 0, len);
		std::memset(after, 0, len);

		//const int start = reinterpret_cast<int>(ptr) - reinterpret_cast<int>(string);
		const ptrdiff_t start = ptr - string;
		std::strncpy(before, string, start);

		// always null terminate the last possible character
		string[start] = 0;

		// Use fill_point_length inside the loop
		const size_t end = start + fill_point_length;
		std::strncpy(after, &string[end], len - end);
		after[len - end] = 0;

		// fill in new string and..
		// update len (string size may have INCREASED
		// if by more than 2* normal string size, could have overwritten
		// some precious memory!)
		len = snprintf(temp, sizeof(temp), "%s%s%s", before, fill_with, after);

		// fill string now with maximum length for string
		std::strncpy(string, temp, max_len - 1);
		string[max_len - 1] = 0;

		// MUST reset ptr incase new ptr is outside the string (if
		// string size was reduced)
		ptr = string;

		// free memory used
		std::free(before);

		before = nullptr;

		std::free(after);

		after = nullptr;
		/*

				int len = std::strlen(ptr+2);

				temp = NULL;

				if ( len > 0 )
				{
					// allocate the string size, will use less space and wont crash if too big :p
					temp = (char*)std::malloc(len + 1);
					std::strcpy(temp,ptr+2);
				}

				string[(int)ptr - (int)&string[0]] = 0;

				std::strcat(string,fill_with);

				if ( temp )
				{
					std::strcat(string,temp);
					std::free(temp);
				}
		*/
	}

	return true; // no point found (nothing to add) return true (string can be used)
}

bool CBot::builtTeleporterEntrance() const
{
	edict_t* pent = nullptr;

	while ((pent = UTIL_FindEntityByClassname(pent, "building_teleporter")) != nullptr)
	{
		if (pent->v.iuser1 == 1 && pent->v.euser2 == m_pEdict)
			return true;
	}

	return false;
}

bool CBot::builtTeleporterExit() const
{
	return getTeleporterExit() != nullptr;
}

edict_t* CBot::getTeleporterExit() const
{
	edict_t* pent = nullptr;

	while ((pent = UTIL_FindEntityByClassname(pent, "building_teleporter")) != nullptr)
	{
		if (pent->v.iuser1 == 2 && pent->v.euser2 == m_pEdict)
			return pent;
	}

	return pent;
}

int CBot::GetLadderDir(const bool bCheckWaypoint) const
// Get ladder direction: determines if the bot
// wants to go up, down, or stay.
// Returns -1 (down), 0 (stay), 1 (up).
{
	constexpr float CLIMB_THRESHOLD = 8.0f; // Threshold for climbing adjustments
	constexpr int INVALID_WAYPOINT = -1;    // Invalid waypoint identifier

	// Helper lambda to determine direction based on z-coordinates
	auto getDirection = [](const float targetZ, const float currentZ, const float threshold) -> int {
		if (targetZ > currentZ - threshold)
			return 1; // Up
		if (targetZ < currentZ)
			return -1; // Down
		return 0; // Stay
		};

	// Check if we should use the next waypoint
	if (bCheckWaypoint)
	{
		const int iNextWaypoint = GetNextWaypoint();
		if (iNextWaypoint != INVALID_WAYPOINT)
		{
			const Vector& vNextWptOrigin = waypoints[iNextWaypoint].origin;
			return getDirection(vNextWptOrigin.z, pev->origin.z, CLIMB_THRESHOLD);
		}
	}

	// Default to using the move-to vector
	return getDirection(m_vMoveToVector.z, pev->origin.z, CLIMB_THRESHOLD);
}

/*void CBot::TFC_UpdateFlagInfo()
{
	if (m_fUpdateFlagTime < gpGlobals->time)
	{
		m_fUpdateFlagTime = gpGlobals->time + 0.5f;
	}
	else
	{
		m_pFlag = UTIL_TFC_PlayerHasFlag(m_pEdict);
		m_bHasFlag = m_pFlag != nullptr;
	}
}*/

bool CBot::NotStartedGame()
// return false if bot hasn't been able to join the game yet
// if it cant join, it wont think, if it wont think it wont do anything except keep
// trying to join.
{
	// keep checking in NS if we havent joined a team because
	// a new round could have started and we will be back in the ready room!
	m_iTeam = GetTeam();

	if (m_bStartedGame == false)
		return true;

	switch (gBotGlobals.m_iCurrentMod)
	{
		/*case MOD_TFC:
			return FBitSet(pev->flags, FL_SPECTATOR) || !m_bChoseClass;
			//return !m_bChoseClass || (pev->max_health == 1.0);
			break;*/
	case MOD_HL_RALLY:
		return !m_bSelectedCar;
	case MOD_NS:

		// Not joined a team yet.
		if (m_iTeam != TEAM_MARINE && m_iTeam != TEAM_ALIEN)
		{
			return true;
		}

		return IsInReadyRoom();
	case MOD_BG:
		return !pev->playerclass && !pev->team;
	case MOD_WW:
		// If bot ended up in observer mode after joining, force re-join (HPB #22)
		if (pev->iuser1)
		{
			m_bStartedGame = false;
			return true;
		}
		return false;
	case MOD_SI:
		// If bot ended up in observer/spectator after joining, force re-join
		if (pev->iuser1 || FBitSet(pev->flags, FL_SPECTATOR))
		{
			m_bStartedGame = false;
			return true;
		}
		return false;
	case MOD_TS:
	case MOD_AHL: // AHL behaves like TS for join/observer flow
		return false;
		//case MOD_COUNTERSTRIKE:
		//	break;
	default:
		break;
	}

	// a generic check...
	return FBitSet(pev->flags, FL_SPECTATOR);
}

void CBot::StartGame()
// do the neccesary stuff to start the game or join a team
// e.g, select vgui menus etc
{
	switch (gBotGlobals.m_iCurrentMod)
	{
		/*	case MOD_RS: // how the hell do you start a game in rival species!!!?!??
		switch ( this->m_iVguiMenu )
		{
		case 255:
		//FakeClientCommand(m_pEdict, "jointeam %d", gBotGlobals.TFC_getBestTeam(m_Profile.m_iFavTeam));
		break;
		}
			break;*/
	case MOD_HL_RALLY:

		/*if ( !m_bSelectedCar )
		{
		FakeClientCommand(m_pEdict,"menuselect 1");
		FakeClientCommand(m_pEdict,"menuselect %d",RANDOM_LONG(1,8));
		FakeClientCommand(m_pEdict,"menuselect 4");

		  FakeClientCommand(m_pEdict,"menuselect 1");
		  FakeClientCommand(m_pEdict,"menuselect 1");

			m_bSelectedCar = true;
		}*/

		break;
	case MOD_GEARBOX: // Support for OP4CTF [APG]RoboCop[CL]

		if (std::strncmp("op4ctf_", STRING(gpGlobals->mapname), 7) == 0 ||
			std::strncmp("op4cp_", STRING(gpGlobals->mapname), 6) == 0)
		{
			FakeClientCommand(m_pEdict, "jointeam 3");
			FakeClientCommand(m_pEdict, "selectchar 7");
			m_bStartedGame = true;
		}
		break;

		// team fortress
	/*case MOD_TFC:
	{
		switch (this->m_iVguiMenu)
		{
		case VGUI_MENU_TFC_TEAM_SELECT:

			if (m_fJoinServerTime + 5.0f < gpGlobals->time)
			{
				FakeClientCommand(m_pEdict, "jointeam %d", RANDOM_LONG(1, 4));
				// hack for team select bug
				this->m_iVguiMenu = VGUI_MENU_TFC_CLASS_SELECT;
			}

			FakeClientCommand(m_pEdict, "jointeam %d", gBotGlobals.TFC_getBestTeam(m_Profile.m_iFavTeam));
			break;
			//	default:
		case VGUI_MENU_TFC_CLASS_SELECT:
		{
			int iclass = gBotGlobals.TFC_getBestClass(m_Profile.m_iClass, pev->team);

			FakeClientCommand(m_pEdict, gBotGlobals.TFC_getClassName(iclass));

			m_bChoseClass = true;
		}
		break;
		case 0:

			if (m_fJoinServerTime + 5.0f < gpGlobals->time)
			{
				// hack for team select bug
				this->m_iVguiMenu = VGUI_MENU_TFC_TEAM_SELECT;
			}

			if (RANDOM_LONG(0, 10) == 0)
				PrimaryAttack();
			break;
		}
	}
	break;*/
	case MOD_BUMPERCARS:
	{
		FakeClientCommand(m_pEdict, "changeclass %d", RANDOM_LONG(1, 20));
		break;
	}
	// natural selection
	case MOD_NS:
	{
		// Find a team to join

		// setup bots final upgrade (e.g. grenade gun/hmg or onos/fade)
		/*m_iCombatInfo = (1<<(RANDOM_LONG(0,2)));

		// setup extra, e.g. wanting jetpack or armor
		switch ( RANDOM_LONG(0,2) )
		{
		case 1:
			SetWantCombatItem(BOT_COMBAT_WANT_JETPACK,true);
			break;
		case 2:
			SetWantCombatItem(BOT_COMBAT_WANT_ARMOR,true);
			break;
		default:
			break;
		}

		if ( RANDOM_LONG(0,1) )
			SetWantCombatItem(BOT_COMBAT_WANT_RESUPPLY,true);

		if ( RANDOM_LONG(0,1) )
			SetWantCombatItem(BOT_COMBAT_WANT_WELDER,true);

		if ( RANDOM_LONG(0,1) )
			SetWantCombatItem(BOT_COMBAT_WANT_MINES,true);*/

		if (gBotGlobals.IsCombatMap())
		{
			if (m_fCombatFitness > 0.0f)
			{
				if (m_pCombatBits != nullptr)
				{
					m_pCombatBits->setFitness(m_fCombatFitness);
					gBotGlobals.m_pCombatGA[m_iCombatTeam].addToPopulation(m_pCombatBits->copy());
					m_fCombatFitness = 0.0f;

					delete m_pCombatBits;
					m_pCombatBits = nullptr;
				}
			}
		}

		// allow time for bots to join after each other
		if (gBotGlobals.m_fNextJoinTeam > gpGlobals->time)
			return;

		if (m_Profile.m_iFavTeam == TEAM_AUTOTEAM)
		{
			FakeClientCommand(m_pEdict, "autoassign");
		}
		else
		{
			switch (m_Profile.m_iFavTeam)
			{
			case TEAM_ALIEN:
				FakeClientCommand(m_pEdict, "jointeamtwo");

				// if balance teams is set for bot then set fav team to other team
				// incase it can't join to balance the teams
				if (gBotGlobals.IsConfigSettingOn(BOT_CONFIG_BALANCE_TEAMS))
					m_Profile.m_iFavTeam = TEAM_MARINE;
				break;
			case TEAM_MARINE:
				FakeClientCommand(m_pEdict, "jointeamone");

				if (gBotGlobals.IsConfigSettingOn(BOT_CONFIG_BALANCE_TEAMS))
					m_Profile.m_iFavTeam = TEAM_ALIEN;

				break;
			}
		}

		m_iCombatTeam = 0;

		if (IsAlien())
			m_iCombatTeam = 1;

		if (gBotGlobals.IsCombatMap())
		{
			if (gBotGlobals.m_pCombatGA[m_iCombatTeam].canPick())
			{
				//				if (m_pCombatBits)
				delete m_pCombatBits;

				m_pCombatBits = static_cast<CIntGAValues*>(gBotGlobals.m_pCombatGA[m_iCombatTeam].pick());

				m_iCombatInfo = m_pCombatBits->get();
			}
			else
			{
				if (!m_pCombatBits || !m_pCombatBits->get() || m_iCombatInfo == m_pCombatBits->get())
				{
					m_iCombatInfo = RANDOM_LONG(0, BOT_COMBAT_WANT_SENUP3 * 2 - 1);

					//					if (m_pCombatBits)
					delete m_pCombatBits;

					m_pCombatBits = new CIntGAValues(m_iCombatInfo);
				}
				else
					m_iCombatInfo = m_pCombatBits->get();
			}
		}

		gBotGlobals.m_fNextJoinTeam = gpGlobals->time + 1.0f;

		SpawnInit(false);

		m_bStartedGame = true;

		return;
	}
	// international online soccer
	case MOD_IOS:
	{
		// was going to do IOS but bots came out on ios 3.0 :P
		switch (this->m_iVguiMenu)
		{
		case VGUI_MENU_IOS_SELECT_TEAM:
			break;
		case VGUI_MENU_IOS_SELECT_POSITION:
			break;
		}
	}
	break;
	case MOD_TS:
	case MOD_AHL: // AHL auto-joins like TS
	{
		m_bStartedGame = true;
	}

	break;
	// battle grounds
	case MOD_BG:
	{
		// dont use vgui every frame.
		if (m_fNextUseVGUI > gpGlobals->time)
			break;

		m_fNextUseVGUI = gpGlobals->time + 1.0f;

		switch (this->m_iVguiMenu)
		{
		case VGUI_MENU_BG_SELECT_TEAM:
			// select the bots favourite/designated team
		{
			int iTeam = m_Profile.m_iFavTeam;

			// if team isn't valid then make iTeam 5. (keep it 1, 2 or 5 )
			if (iTeam < 1 || iTeam > 5 || iTeam == 3 || iTeam == 4)
				iTeam = 5;

			FakeClientCommand(m_pEdict, "jointeam %d", iTeam);
		}
		break;
		case VGUI_MENU_BG_SELECT_AMERICAN_CLASS:
		case VGUI_MENU_BG_SELECT_BRITISH_CLASS:
			// select a random class
			FakeClientCommand(m_pEdict, "joinclass %d", RANDOM_LONG(1, 3));
			// should have started the game now
			m_bStartedGame = true;

			m_fNextUseVGUI = gpGlobals->time + 3.0f;
			break;
		}
	}
	break;
	case MOD_DMC:
		FakeClientCommand(m_pEdict, "_firstspawn");
		m_bStartedGame = true;
		return;
	case MOD_WW:
	{
		if (m_fNextUseVGUI > gpGlobals->time)
			break;

		m_fNextUseVGUI = gpGlobals->time + 1.0f;

		switch (this->m_iVguiMenu)
		{
		case VGUI_MENU_WW_TEAM_SELECT:
		{
			// Let the mod auto-assign if no preferred team, else pick 1-4 or 5 (auto)
			int iTeam = m_Profile.m_iFavTeam;
			if (iTeam < 1 || iTeam > 5)
				iTeam = 5;
			FakeClientCommand(m_pEdict, "jointeam %d", iTeam);
		}
		break;
		case VGUI_MENU_WW_CLASS_SELECT:
		{
			// Pick a random Wizard Wars class (1=Wind .. 10=Archmage)
			int iClass = m_Profile.m_iClass;
			if (iClass < 1 || iClass > static_cast<int>(WWCLASS_ARCHMAGE))
				iClass = RANDOM_LONG(1, static_cast<int>(WWCLASS_ARCHMAGE));
			FakeClientCommand(m_pEdict, "changeclass %d", iClass);
			m_bStartedGame = true;
		}
		break;
		default:
			// No VGUI menu yet; wait for the mod to send one, nudge with team select
			if (m_fJoinServerTime + 3.0f < gpGlobals->time)
			{
				FakeClientCommand(m_pEdict, "jointeam 5");
			}
			break;
		}
	}
	break;
	case MOD_SI:
	{
		// Use a state machine for joining, matching GraveBot's approach
		// m_iVguiMenu starts at 0, so first entry goes to default -> set to MSG_SI_IDLE
		switch (this->m_iVguiMenu)
		{
		case MSG_SI_IDLE:
		{
			// Go into spectator mode first to fix rejoin bug
			if (m_pEdict->v.view_ofs != g_vecZero)
				FakeClientCommand(m_pEdict, "spectate");

			// Wait 1 second after creation before selecting team
			if (m_fJoinServerTime + 1.0f <= gpGlobals->time)
				this->m_iVguiMenu = MSG_SI_TEAM_SELECT;
			break;
		}
		case MSG_SI_TEAM_SELECT:
		{
			this->m_iVguiMenu = MSG_SI_MODEL_SELECT;

			int iTeam = m_Profile.m_iFavTeam;

			// If preferred team isn't valid (1=MCL, 2=AFD, 3=auto), default to auto
			if (iTeam < 1 || iTeam > 3)
			{
				// Pick team with fewest players
				const int iTeam1Players = UTIL_PlayersOnTeam(0);
				const int iTeam2Players = UTIL_PlayersOnTeam(1);

				if (iTeam1Players == iTeam2Players)
					iTeam = 3; // auto-assign
				else if (iTeam1Players < iTeam2Players)
					iTeam = 1;
				else
					iTeam = 2;
			}

			FakeClientCommand(m_pEdict, "setteam %d", iTeam);
			break;
		}
		case MSG_SI_MODEL_SELECT:
		{
			this->m_iVguiMenu = MSG_SI_IDLE;

			// Random model (1-6)
			const int iModel = RANDOM_LONG(1, 6);
			FakeClientCommand(m_pEdict, "setmodel %d", iModel);

			m_fJoinServerTime = gpGlobals->time;
			m_bStartedGame = true;
			break;
		}
		default:
			// First entry - initialize the state machine
			this->m_iVguiMenu = MSG_SI_IDLE;
			break;
		}
		return;
	}
	//break;
	}

	// generic case, just press fire :)
	if (RANDOM_LONG(0, 100) < 50)
	{
		PrimaryAttack();
		m_bStartedGame = true;
		// set the boolean to say we've joined the game.
	}
}

eClimbType CBot::GetClimbType() const
// return a type of climbing or flying info
// if it is not BOT_CLIMB_NONE then the bot is
// trying to climb or fly
{
	if (m_pEnemy != nullptr)
		return BOT_CLIMB_NONE;

	switch (gBotGlobals.m_iCurrentMod)
	{
	case MOD_NS:
		if (IsSkulk())
		{
			// if bot is sticking to a wall
			if (IsWallSticking())
				return BOT_CLIMB_WALL_STICKING;
			if (m_iCurrentWaypointIndex != -1 && m_iCurrentWaypointFlags & W_FL_WALL_STICK)
				return BOT_CLIMB_TRYING_WALL_STICK;
		}
		else if (IsLerk())
		{
			if (m_iCurrentWaypointIndex != -1)
			{
				if (m_iCurrentWaypointFlags & W_FL_LADDER)
					return BOT_CLIMB_FLYING;
				if (m_iCurrentWaypointFlags & W_FL_FLY)
					return BOT_CLIMB_FLYING;
				if (m_iCurrentWaypointFlags & W_FL_WALL_STICK)
					return BOT_CLIMB_FLYING;
			}
		}
		else if (IsFade())
		{
			if (m_iCurrentWaypointIndex != -1)
			{
				if (m_iCurrentWaypointFlags & W_FL_FLY)
					return BOT_CLIMB_FLYING;
				if (m_iCurrentWaypointFlags & W_FL_WALL_STICK)
					return BOT_CLIMB_FLYING;
			}
		}
		break;
	case MOD_GEARBOX:
		// Op4 Grapple: treat Fly waypoints as flying when bot has the Grapple weapon - [APG]RoboCop[CL]
		if (m_iCurrentWaypointIndex != -1 && m_iCurrentWaypointFlags & W_FL_FLY)
		{
			if (HasWeapon(static_cast<int>(GearboxWeapon::GRAPPLE)))
				return BOT_CLIMB_FLYING;

			return BOT_CLIMB_NOT_FLYING;
		}
		break;
	default:
		break;
	}

	// bot is already climbing a ladder
	if (IsOnLadder())
		return BOT_CLIMB_CLIMBING;

	// bot is about to climb a ladder but not on it yet
	if (m_iCurrentWaypointIndex != -1 && m_iCurrentWaypointFlags & W_FL_LADDER)
	{
		if (gBotGlobals.IsNS() && IsSkulk())
		{
			return BOT_CLIMB_TRYING_WALL_STICK;
		}

		return BOT_CLIMB_NOT_TOUCHING;
	}

	return BOT_CLIMB_NONE;
}

void CBot::Think()
// Bot think
// without this function... bots will do nothing!
{
	static TraceResult tr;

	m_f3dVelocity = (pev->velocity + pev->basevelocity).Length();
	m_f2dVelocity = (pev->velocity + pev->basevelocity).Length2D();

	m_bLookForNewTasks = true;

	// Reset bots main forward move speed
	m_fMoveSpeed = 0.0f;

	// If stuck code has not overidden upspeed (while swimming)
	// reset it to 0
	if (m_fUpTime < gpGlobals->time)
		m_fUpSpeed = 0.0f;

	// Save last buttons held in incase some need to be held in after
	// resetting (for ladder climbing etc)
	m_iLastButtons = pev->button;

	// Bots must have this flag set at all times
	pev->flags |= FL_FAKECLIENT;

	// Reset the bots squad leader (even if it has a squad it will be updated after)
	m_pSquadLeader = nullptr;

	// If not started the game (e.g. not chosen team or class yet)
	// do it before continuing.
	if (NotStartedGame())
	{
		StartGame();

		return;
	}

	// Haven't added another goal waypoint to our list of failed waypoint goals
	// Clear the list so we have a chance of checking them again to see if we dont
	// fail them next time
	if (!m_FailedGoals.IsEmpty() && m_fNextClearFailedGoals < gpGlobals->time)
	{
		m_FailedGoals.Destroy();
		//m_fNextClearFailedGoals
	}

	// Does bot have a squad?
	if (m_stSquad)
	{
		// If I am not the leader of the squad update the squad leader
		if (!m_stSquad->IsLeader(m_pEdict))
			m_pSquadLeader = m_stSquad->GetLeader();
		else
		{
			// See if I have to say some stuff to my squad if I am leader
			// e.g. "let's move out!"
			if (!m_bSaidMoveOut && m_fNextUseSayMessage < gpGlobals->time)
			{
				switch (gBotGlobals.m_iCurrentMod)
				{
				case MOD_NS:
					Impulse(SAYING_8);
					break;
				case MOD_AHL:
					// AHL's Host_Say crashes on fake clients (segfault in ahl_i386.so) [APG]RoboCop[CL]
					break;
				default:
					FakeClientCommand(m_pEdict, "say_team \"Let's go!\"");
					break;
				}

				m_bSaidMoveOut = true;
				m_fNextUseSayMessage = gpGlobals->time + 5.0f;
			}
		}

		// If I am following a leader, check the conditions
		if (m_pSquadLeader)
		{
			// If the leader is alive update the condition, if it's a commander in NS
			// then we can't follow so assume not alive too...
			if (EntityIsAlive(m_pSquadLeader))
			{
				if ((gBotGlobals.IsNS() && EntityIsCommander(m_pSquadLeader)) || IsEnemy(m_pSquadLeader))
					UpdateCondition(BOT_CONDITION_SQUAD_LEADER_DEAD);
				else
					RemoveCondition(BOT_CONDITION_SQUAD_LEADER_DEAD);
			}
			else
				UpdateCondition(BOT_CONDITION_SQUAD_LEADER_DEAD);
		}
	}

	// Update condition if bot wants to leave the game
	if (!HasCondition(BOT_CONDITION_WANT_TO_LEAVE_GAME) && gBotGlobals.IsConfigSettingOn(BOT_CONFIG_BOTS_LEAVE_AND_JOIN))
	{
		if (WantToLeaveGame())
			UpdateCondition(BOT_CONDITION_WANT_TO_LEAVE_GAME);
	}

	//	try
	//	{
	m_fCombatFitness = pev->frags / static_cast<float>(m_iNumDeaths);

	// Not alive anymore
	if (!IsAlive())
	{
		constexpr bool feigned = false;

		/*if (gBotGlobals.IsMod(MOD_TFC))
		{
			feigned = pev->iuser3 == 1 && pev->playerclass == TFC_CLASS_SPY;
		}*/

		if constexpr (!feigned)
		{
			if (m_bNeedToInit)
			{
				m_iNumDeaths++;
				m_fSurvivalTime = gpGlobals->time - m_fSpawnTime;
				const int fragsSinceDeath = pev->frags - m_iNumFragsSinceDeath;
				int team = GetTeam();

				if (team < 0 || team >= MAX_TEAMS)
					team = 0;

				const int teamScoreSinceDeath = gBotGlobals.m_iTeamScores[team] - m_iPrevTeamScore;
				m_iPrevTeamScore = gBotGlobals.m_iTeamScores[team];

				const float fFitness = m_fSurvivalTime * 0.001f + static_cast<float>(fragsSinceDeath) * 0.2f + static_cast<float>(teamScoreSinceDeath) * 0.2f;

				m_GASurvival->setFitness(fFitness);

				if (gBotGlobals.IsMod(MOD_TS))
				{
					m_pTSWeaponSelect->setFitness(fFitness);

					gBotGlobals.m_TSWeaponChoices.addToPopulation(m_pTSWeaponSelect->copy());
				}

				CGA* ga = &gBotGlobals.m_enemyCostGAsForTeam[team];

				IIndividual* newCopy = m_GASurvival->copy();

				ga->addToPopulation(newCopy);

				if (m_bUsedMelee)
				{
					ga = m_personalGA;

					m_pPersonalGAVals->setFitness(fFitness);

					newCopy = m_pPersonalGAVals->copy();

					ga->addToPopulation(newCopy);
					m_bUsedMelee = false;
				}

				SpawnInit(false);

				m_fSpawnTime = 0;

				/// doesn't work... ??
				if (gBotGlobals.IsMod(MOD_TS))
				{
					FakeClientCommand(m_pEdict, "buy");
					FakeClientCommand(m_pEdict, "menuselect 7"); // buy random
				}
			}

			if (gBotGlobals.IsMod(MOD_TS))
			{
				if (m_fRespawnTime < gpGlobals->time)
				{
					FakeClientCommand(m_pEdict, "respawn");
					m_fRespawnTime = gpGlobals->time + 5.0f;
				}
			}

			// keep pressing attack occasionally releasing attack key
			if (RANDOM_LONG(0, 1))
				pev->button = IN_ATTACK;
			else
				pev->button = 0;

			return;
		}
		//else
		//m_CurrentLookTask = BOT_LOOK_TASK_NONE;
	}

	if (m_fSpawnTime == 0.0f)
	{
		m_fSpawnTime = gpGlobals->time;
		m_iNumFragsSinceDeath = pev->frags;
		m_fPrevHealth = pev->health;

		m_vSpawnPosition.SetVector(pev->origin);
	}

	//	}
	//	catch (...)
	//	{
	//		BugMessage(NULL,"GOTCHA!!!! (respawn)");
	//	}

		//m_iLastCurrentWaypoint = m_iCurrentWaypointIndex;

	m_bNeedToInit = true;

	//if (gBotGlobals.IsMod(MOD_TFC))
	//	m_fMaxSpeed = pev->maxspeed;

	if (m_stSquad)
	{
		if (m_stSquad->IsStealthMode())
			m_fIdealMoveSpeed = m_fMaxSpeed / 2;
	}

	if (gBotGlobals.IsNS() && IsCommander())
	{
		this->BotCommand();
		return;
	}

	// do some stuck check code...
	// (cant do if bot is an NS commander)
	// A commander still wants to have think time and press buttons

	//////////////////////
	// MOVE/LOOK CODE

	WorkViewAngles();

	WorkMoveDirection();

	//////////////////////////////////////////////
	// Check if stuck and do stuff to get unstuck
	// if need be
	CheckStuck();
	///////////////////////////////////////////

	//// Thought a brief moment ago
	if (m_fLastThinkTime >= gpGlobals->time)
	{
		return;
	}

	m_fLastThinkTime = gpGlobals->time + m_fThinkTime;

	if (!HasCondition(BOT_CONDITION_SELECTED_GUN))
	{
		if (gBotGlobals.IsMod(MOD_TS))
		{
			if (gBotGlobals.m_TSWeaponChoices.canPick())
			{
				IIndividual* costs = gBotGlobals.m_TSWeaponChoices.pick();

				m_pTSWeaponSelect->freeMemory();
				delete m_pTSWeaponSelect;

				m_pTSWeaponSelect = static_cast<CBotGAValues*>(costs);
				m_pTSWeaponSelect->setFitness(0);

				if (gBotGlobals.IsConfigSettingOn(BOT_CONFIG_DISABLE_WEAPON_LEARN))
				{
					m_pTSWeaponSelect->set(0, RANDOM_FLOAT(0, 1));
					m_pTSWeaponSelect->set(1, RANDOM_FLOAT(0, 1));
					m_pTSWeaponSelect->set(2, RANDOM_FLOAT(0, 1));
				}
				else
				{
					for (int i = 0; i < 3; i++)
					{
						const float fval = m_pTSWeaponSelect->get(i);

						if (fval < 0.0f)
							m_pTSWeaponSelect->set(i, 0.0f);
						else if (fval > 1.0f)
							m_pTSWeaponSelect->set(i, 1.0f);
					}
				}
			}
			else
			{
				SeedTSWeaponSelectValues();
			}

			if (!gBotGlobals.IsConfigSettingOn(BOT_CONFIG_TS_KUNGFU))
			{
				// one primary + one pistol (+ maybe a light extra), weight-capped
				TSBuyLoadout();
			}

			RemoveCondition(BOT_CONDITION_DONT_CLEAR_OBJECTIVES);
			UpdateCondition(BOT_CONDITION_SELECTED_GUN);
		}
	}

	// Reset ideal move speed to max speed, can be changed in some tasks.
	m_fIdealMoveSpeed = m_fMaxSpeed;

	UpdateConditions();

	//try
	//{
	if (m_fUpdateVisiblesTime < gpGlobals->time)
	{
		m_fUpdateVisiblesTime = gpGlobals->time + m_Profile.m_fVisionTime;

		if (!UpdateVisibles())
		{
			if (m_fNextWorkRangeCosts < gpGlobals->time)
				m_fNextWorkRangeCosts = gpGlobals->time + 1.0f;
		}
	}

	//}
	//catch(...)
	//{
	//	BugMessage(NULL,"GOTCHA!!!! (update visibles)");
	//}

	// if no new buttons pressed before this statement
	// reset buttons
	if (m_iLastButtons == pev->button)
		pev->button = 0;

	////////////////////////////////////
	// MOD Specific set-up / per-frame
	//
	switch (gBotGlobals.m_iCurrentMod)
	{
		/*case MOD_TFC:

			if (pev->playerclass == TFC_CLASS_SPY && m_bIsDisguised)
			{
				if (ThrowingGrenade())
					StopMoving();
			}
			else if (!m_bHasFlag && pev->playerclass == TFC_CLASS_ENGINEER)
			{
				if (m_fNextCheckTeleporterExitTime < gpGlobals->time)
				{
					if (builtTeleporterExit() && !m_Tasks.HasSchedule(BOT_SCHED_MAKE_NEW_TELE_EXIT))
					{
						CRememberPosition* pos = m_vRememberedPositions.positionNearest(gBotGlobals.TFCGoals[m_iTeam].GetVector(), GetGunPosition());

						if (pos)
						{
							Vector v_dest = pos->getVector();
							float h = (v_dest - gBotGlobals.TFCGoals[m_iTeam].GetVector()).Length() + (v_dest - GetGunPosition()).Length();
							float g = (m_vTeleporter - gBotGlobals.TFCGoals[m_iTeam].GetVector()).Length() + (m_vTeleporter - GetGunPosition()).Length();

							if (h + 256.0f < g)
							{
								int iWpt = WaypointLocations.GetCoverWaypoint(v_dest, v_dest, &m_FailedGoals);

								if (iWpt != -1)
								{
									int iNewScheduleId = m_Tasks.GetNewScheduleId();

									//eBotTask iTask, int iScheduleId = 0, edict_t *pInfo = NULL, int iInfo = 0, float fInfo = 0, Vector vInfo = Vector(0,0,0), float fTimeToComplete = -1.0
									AddPriorityTask(CBotTask(BOT_TASK_TFC_BUILD_TELEPORT_EXIT, iNewScheduleId, NULL, 0, 0, Vector(0, 0, 0), 120.0));
									AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, NULL, iWpt, -1));
									AddPriorityTask(CBotTask(BOT_TASK_TFC_DETONATE_EXIT_TELEPORT, iNewScheduleId));

									m_Tasks.GiveSchedIdDescription(iNewScheduleId, BOT_SCHED_MAKE_NEW_TELE_EXIT);
								}
							}
						}
					}

					m_fNextCheckTeleporterExitTime = gpGlobals->time + 10.0;
				}
			}

			if (
				DistanceFrom(pev->origin + pev->velocity.Normalize() * DistanceFrom(m_vMoveToVector, true), true) < 32.0f
				&& pev->velocity.Length2D() > 300
				&& (m_bHasFlag || (pev->playerclass == TFC_CLASS_SCOUT || pev->playerclass == TFC_CLASS_MEDIC)))
			{
				if (pev->movetype == MOVETYPE_WALK && !pev->waterlevel && pev->flags & FL_ONGROUND)
				{
					if (RANDOM_LONG(0, 5) == 0)
						Jump(); // bunny hop
				}
			}

			if ( (pev->playerclass == TFC_CLASS_SPY) && (m_fNextCheckFeignTime < gpGlobals->time) )
			{
				m_fNextCheckFeignTime = gpGlobals->time+1.0;

				vector<ga_value> weights;

				weights.emplace_back(m_GASurvival->get(16));
				weights.emplace_back(m_GASurvival->get(17));
				weights.emplace_back(m_GASurvival->get(18));
				weights.emplace_back(m_GASurvival->get(19));

				dec_feign->setWeights(weights);
				vector<ga_value> inputs;
				inputs.emplace_back(pev->health/pev->max_health);
				inputs.emplace_back((float)m_bIsDisguised);
				inputs.emplace_back((float)pev->iuser3);
				dec_feign->input(inputs);
				dec_feign->execute();

				if ( gBotGlobals.m_enemyCostGAsForTeam[team].canPick() )
				{
					IIndividual *costs = gBotGlobals.m_enemyCostGAsForTeam[team].pick();

					m_GASurvival->freeMemory();
					delete m_GASurvival;

					m_GASurvival = (CBotGAValues*)costs;
					m_GASurvival->setFitness(0);
				}

				if ( dec_feign->fired() )
					AddPriorityTask(BOT_TASK_TFC_FEIGN_DEATH);
			}
			TFC_UpdateFlagInfo();

			if (m_fNextUseSayMessage < gpGlobals->time)
			{
				// Shout for medic if less than 50% health
				if (pev->health < pev->max_health * 0.5)
				{
					FakeClientCommand(m_pEdict, "saveme");
					m_bAcceptHealth = true;
					m_fNextUseSayMessage = gpGlobals->time + RANDOM_FLOAT(11.0, 13.0);
				}
			}
			break;*/
			//Sven Co-op 5.xx no longer supports Metamod [APG]RoboCop[CL]
			/*case MOD_SVENCOOP:
			{
				// check if im using the minigun
				// if its out of ammo then drop it as it will just slow me down
				if (m_pCurrentWeapon)
				{
					if (m_pCurrentWeapon->HasWeapon(m_pEdict))
					{
						if (m_pCurrentWeapon->GetID() == SVEN_WEAPON_MINIGUN)
						{
							// need to drop mini gun if out of ammo or trying to jump...
							if (m_pCurrentWeapon->OutOfAmmo() || pev->button & IN_JUMP || m_iCurrentWaypointFlags & W_FL_JUMP || m_iCurrentWaypointFlags & W_FL_CROUCHJUMP)
							{
								FakeClientCommand(m_pEdict, "drop");
							}
						}
					}
				}

				// keep checking for cover and shout for grenades
				if (m_pAvoidEntity && m_fNextCheckCover < gpGlobals->time)
				{
					char* szClassname = const_cast<char*>(STRING(m_pAvoidEntity->v.classname));
					bool is_grenade = UTIL_IsGrenadeRocket(m_pAvoidEntity);

					// run for cover from grenades and exploding robo grunts
					if (is_grenade || m_pAvoidEntity->v.deadflag != DEAD_NO && std::strcmp(szClassname, "monster_robogrunt") == 0)
					{
						// say "take cover" message
						FakeClientCommand(m_pEdict, "grenade");
						m_fNextUseSayMessage = gpGlobals->time + RANDOM_FLOAT(8.0, 12.0);

						is_grenade = m_pAvoidEntity->v.owner == NULL ||
							m_pAvoidEntity->v.owner == m_pEdict ||
							!(m_pAvoidEntity->v.owner->v.flags & FL_CLIENT);
						// guess final position of grenade

						Vector v_src = EntityOrigin(m_pAvoidEntity);

						if (is_grenade)
						{
							//UTIL_TraceLine(v_src,v_src+m_pAvoidEntity->v.velocity*5.0,ignore_monsters,dont_ignore_glass,m_pAvoidEntity,&tr);
							//UTIL_TraceLine(tr.vecEndPos,tr.vecEndPos-Vector(0,0,800),ignore_monsters,dont_ignore_glass,m_pAvoidEntity,&tr);
							BotFunc_TraceToss(m_pAvoidEntity, NULL, &tr);

							RunForCover(tr.vecEndPos, true);
						}
						else
							RunForCover(v_src, true);

						int iCoverWpt = WaypointLocations.GetCoverWaypoint(pev->origin,tr.vecEndPos,&m_FailedGoals);

						if ( iCoverWpt != -1 )
						{
							AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH,0,NULL,iCoverWpt,-2));
							m_fNextCheckCover = gpGlobals->time + 1.0;
						}
					}
				}

				if (m_fNextUseSayMessage < gpGlobals->time)
				{
					// Shout for medic if less than 50% health
					if (pev->health < pev->max_health * 0.5)
					{
						FakeClientCommand(m_pEdict, "medic");
						m_bAcceptHealth = true;
						m_fNextUseSayMessage = gpGlobals->time + RANDOM_FLOAT(11.0, 13.0);
					}
				}
			}
			break;*/
	case MOD_NS:
	{
		const int iSpecies = pev->iuser3;

		// clamatius : getting Resources
		m_iResources = pev->vuser4.z / 100.0f;
		// clamatius : getting Experience
		m_iExperience = pev->vuser4.z;
		// ns get level from experience
		m_iLevel = NS_GetPlayerLevel(m_iExperience);

		if (IsGestating())
			return; // dont think if gestating

		if (gBotGlobals.IsNS() && m_iCurrentWaypointIndex != -1 && !(m_iCurrentWaypointFlags & W_FL_WALL_STICK))
		{
			if (IsWallSticking()) // dont want to wall stick if waypoint i want to use is not a wall stick waypoint
				Duck();
		}

		if (IsAlien())
		{
			if (m_iLastSpecies != iSpecies)
			{
				// changed species, might as well flush tasks for bot to get
				// more species specific tasks.
				m_Tasks.FlushTasks();
			}
			m_iLastSpecies = iSpecies;
		}

		edict_t* pCommander;

		if (IsMarine())
		{
			if (!gBotGlobals.IsCombatMap() && (pCommander = gBotGlobals.GetCommander()) != nullptr)
			{
				if (m_fNextUseSayMessage < gpGlobals->time)
				{
					// Shout for medic if less than 50% health
					if (pev->health < pev->max_health * 0.25f)
					{
						Impulse(10);
						m_fNextUseSayMessage = gpGlobals->time + RANDOM_FLOAT(18.0f, 26.0f);

						// check out commander, give him a tip

						if (CClient* pClient = gBotGlobals.m_Clients.GetClientByEdict(pCommander))
							pClient->AddNewToolTip(BOT_TOOL_TIP_COMMANDER_HEALTH);
					}
				}
			}
			/*
			// keep checking for cover and shout for grenades
			if ( (m_fNextCheckCover < gpGlobals->time) && m_pAvoidEntity )
			{
				char *szClassname = (char*)STRING(m_pAvoidEntity->v.classname);

				// run for cover from grenades and exploding robo grunts
				if ( std::strcmp(szClassname,"sporegunprojectile") )
				{
					// say "take cover" message
					FakeClientCommand(m_pEdict,"grenade");
					m_fNextUseSayMessage = gpGlobals->time + RANDOM_FLOAT(8.0,12.0);

					int iCoverWpt = WaypointLocations.GetCoverWaypoint(pev->origin,EntityOrigin(m_pAvoidEntity),&m_FailedGoals);

					if ( iCoverWpt != -1 )
					{
						AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH,0,NULL,iCoverWpt,-2));
						m_fNextCheckCover = gpGlobals->time + 1.0;
					}
				}
			}*/
		}
	}
	break;
	case MOD_TS:
	{
		// keep checking for cover
		if (m_pAvoidEntity && m_fNextCheckCover < gpGlobals->time)
		{
			//char *szClassname = (char*)STRING(m_pAvoidEntity->v.classname);

			// run for cover from grenades and exploding robo grunts
			if (UTIL_IsGrenadeRocket(m_pAvoidEntity))
			{
				TraceResult traceResult;
				BotFunc_TraceToss(m_pAvoidEntity, nullptr, &traceResult);
				RunForCover(traceResult.vecEndPos, /* immediate */ true);
			}

			// Hurt with no enemy in sight: look around. The Damage message (all mods) already
			// turns the bot towards the real origin - [APG]RoboCop[CL]
			if (!m_pEnemy && pev->health < m_fPrevHealth &&
				m_fHurtTime + BOT_FACE_HURT_TIME < gpGlobals->time &&
				m_CurrentLookTask == BOT_LOOK_TASK_NEXT_WAYPOINT)
				m_CurrentLookTask = BOT_LOOK_TASK_LOOK_AROUND;
		}

		// Ammo housekeeping: swap guns on a dry clip, reload when it's quiet, shed empty guns.
		// See TSWeaponThink() - [APG]RoboCop[CL]
		TSWeaponThink();
	}
	break;
	case MOD_GEARBOX:
	{
		// Auto-toggle Desert Eagle laser sight ON after spawn.
		// The laser defaults to OFF; toggle it once per life for better accuracy.
		if (m_pCurrentWeapon &&
			m_pCurrentWeapon->GetID() == static_cast<int>(GearboxWeapon::EAGLE) &&
			!m_bNeedToToggleLaser &&
			m_fToggleLaserTime < 0.1f) // Use threshold instead of == 0.0f
		{
			UseWeaponLaser();
		}
	}
	break;
	default:
		break;
	}

	///////////////////////////////////
	// per-frame condition updates
	//

	// Update see Waypoint condition
	if (m_iCurrentWaypointIndex == -1 || !(m_iCurrentWaypointFlags & W_FL_LADDER))
	{
		UTIL_TraceLine(pev->origin, m_vMoveToVector, ignore_monsters, ignore_glass, m_pEdict, &tr);

		if (tr.flFraction >= 1.0f)
		{
			UpdateCondition(BOT_CONDITION_SEE_NEXT_WAYPOINT);
			m_fLastSeeWaypoint = 0.0f;
		}
		else
		{
			bool bRemove = true;

			if (tr.pHit)
			{
				// waypoint through a door I can walk through
				if (std::strcmp(STRING(tr.pHit->v.classname), "worldspawn") != 0)
					// not worldspawn
				{
					// if entity is moving or is a door...
					if (BotFunc_EntityIsMoving(&tr.pHit->v) ||
						std::strncmp(STRING(tr.pHit->v.classname), "func_door", 8) == 0)
						bRemove = false;
				}
			}

			if (bRemove)
			{
				if (HasCondition(BOT_CONDITION_SEE_NEXT_WAYPOINT))
					m_fLastSeeWaypoint = gpGlobals->time;

				RemoveCondition(BOT_CONDITION_SEE_NEXT_WAYPOINT);
			}
			else
			{
				UpdateCondition(BOT_CONDITION_SEE_NEXT_WAYPOINT);
				m_fLastSeeWaypoint = 0.0f;
			}
		}
	}
	else if (m_bMoveToIsValid)
		m_fLastSeeWaypoint = 0.0f;

	m_CurrentTask = m_Tasks.CurrentTask();

	bool bFollowLeader = true;

	bool bCanUpgrade = true;

	if (m_CurrentTask)
	{
		edict_t* pTaskEdict;

		if ((pTaskEdict = m_CurrentTask->TaskEdict()) != nullptr)
		{
			UTIL_TraceLine(pev->origin, EntityOrigin(pTaskEdict), ignore_monsters, ignore_glass, m_pEdict, &tr);

			if (tr.flFraction >= 1.0f)
				UpdateCondition(BOT_CONDITION_SEE_TASK_EDICT);
			else
				RemoveCondition(BOT_CONDITION_SEE_TASK_EDICT);
		}

		bFollowLeader = m_CurrentTask->Task() != BOT_TASK_FIND_PATH;

		if (m_CurrentTask->Task() == BOT_TASK_NORMAL_ATTACK)
		{
			if (m_pCurrentWeapon && m_pCurrentWeapon->IsMelee())
				bFollowLeader = false;

			// don't upgrade while attacking
			bCanUpgrade = false;
		}
	}

	//
	///////////////////////////////////////////////////

	// keep checking upgrades
	if (gBotGlobals.IsNS() && bCanUpgrade && gBotGlobals.IsCombatMap() && m_fUpgradeTime < gpGlobals->time)
	{
		AddPriorityTask(CBotTask(BOT_TASK_COMBAT_UPGRADE, 0));
		m_fUpgradeTime = gpGlobals->time + RANDOM_FLOAT(5.0f, 10.0f);
	}

	if (bFollowLeader && m_stSquad && m_pSquadLeader && HasCondition(BOT_CONDITION_SEE_SQUAD_LEADER) && !HasCondition(BOT_CONDITION_SQUAD_LEADER_DEAD))
	{
		// Dont follow waypoints if following a leader.

		const Vector vMoveTo = m_stSquad->GetFormationVector(m_pEdict);

		if (DistanceFrom(vMoveTo, true) > m_stSquad->GetSpread())
			SetMoveVector(vMoveTo);
		else
		{
			if (!UTIL_OnGround(&m_pSquadLeader->v))
				touchedWpt();
			StopMoving();
		}
	}
	else
	{
		if (IsSquadLeader())
			BotSquadLeaderThink();

		// Check if it's time to update the waypoint
		if (m_fUpdateWaypointTime < gpGlobals->time)
		{
			if (const bool waypointUpdated = BotNavigate_UpdateWaypoint(this); !waypointUpdated)
			{
				// TODO: Investigate potential crash here [APG]RoboCopCL]
				// Consider enabling StopMoving() if necessary to prevent further issues
				// StopMoving();
				m_fUpdateWaypointTime = gpGlobals->time + 0.5f;
			}
		}
	}

	if (m_pEnemy == nullptr)
	{
		// Make sure the bot's not shooting an enemy before listening to sounds.
		edict_t* pPlayer;

		if (GetClimbType() == BOT_CLIMB_NONE && (!PlayerStandingOnMe() && !StandingOnPlayer()) && m_fListenToSoundTime < gpGlobals->time && !m_iOrderType)
		{
			m_fListenToSoundTime = gpGlobals->time + m_fReactionTime + RANDOM_FLOAT(0.3f, 0.75f);

			if ((pPlayer = UTIL_UpdateSounds(pev)) != nullptr)
			{
				if (!m_Tasks.HasTask(BOT_TASK_LISTEN_TO_SOUND))
				{
					AddPriorityTask(CBotTask(BOT_TASK_LISTEN_TO_SOUND, 0, pPlayer, 0, RANDOM_FLOAT(2.0f, 3.0f)));
				}
			}
		}
		else if (m_fChatMessageTime < gpGlobals->time)
		{
			if (!m_Tasks.HasTask(BOT_TASK_TYPE_MESSAGE))
			{
				m_fChatMessageTime = gpGlobals->time + RANDOM_FLOAT(10, 20);//Use RANDOM_FLOAT instead? [APG]RoboCop[CL]

				if (RANDOM_LONG(0, 100) < gBotGlobals.m_iBotChatPercent)
				{
					BotChat(BOT_CHAT_IDLE, nullptr);
					gettingBored();
				}
			}
		}
		else
		{
			// Check if it's safe to reload
			if (m_fLastSeeEnemyTime > 0 && m_fLastSeeEnemyTime + 5.0f < gpGlobals->time) {

				// Clip empty with rounds in reserve - [APG]RoboCop[CL]
				if (m_pCurrentWeapon && m_pCurrentWeapon->NeedToReload()) {
					AddPriorityTask(CBotTask(BOT_TASK_RELOAD));
					m_fLastSeeEnemyTime = 0.0f;
				}
				else {
					m_fLastSeeEnemyTime = 0.0f;
				}
			}
		}
	}
	else
	{
		m_fChatMessageTime = gpGlobals->time + 5.0f;
		m_fLastSeeEnemyTime = gpGlobals->time;
	}

	if (m_stSquad)
	{
		if (m_stSquad->IsProneMode())
		{
			// if isn't proning then prone , depending on mod
			if (m_iTS_State != TS_State_Stunt && gBotGlobals.IsMod(MOD_TS))
				AltButton();
		}

		if (m_stSquad->IsCrouchMode())
		{
			Duck();
		}

		if (!m_stSquad->SquadCanShoot())
		{
			UpdateCondition(BOT_CONDITION_CANT_SHOOT);
		}
		else
			RemoveCondition(BOT_CONDITION_CANT_SHOOT);
	}

	// Remove this condition, will be updated in tasks
	RemoveCondition(BOT_CONDITION_CANT_SHOOT);
	///////////////////////
	// Reset enemy
	//
	// Reset enemy so we can make sure it loses enemy if normal_attack cant update it
	m_pEnemy = nullptr;
	////////////////////////////////
	// Task Code
	DoTasks();

	// done tasks
	RemoveCondition(BOT_CONDITION_TASK_EDICT_PAIN);

	//try
	//{
	///////////////////////////////
	// Get New Task
	if (m_bLookForNewTasks)
	{
		LookForNewTasks();
	}
	//}

	//catch(...)
	//{
	//	BugMessage(NULL,"GOTCHA!!!! (m_bLookForNewTasks)");
	//}

	/*try
	{*/

	///////////////////////
	// Find an enemy
	if (WantToFindEnemy())
	{
		// we can find an enemy...
		m_pEnemy = FindEnemy();
	}
	else
		m_pEnemy = nullptr;
	//}

	/*catch(...)
	{
		BugMessage(NULL,"GOTCHA!!!! (FindEnemy)");
	}*/

	if (gBotGlobals.IsNS())
	{
		// check my last species in NS
		// this is so we can check if we have evolved successfully.
		m_iLastSpecies = pev->iuser3;
	}

	// Last thing before RunPlayerMove hands pev->button to the engine.
	ProcessLaserToggle();

	/*
		if ( bAimStopMoving )
			StopMoving();
	*/
	//return;
}

bool CBot::WantToFindEnemy() const
{
	if (gBotGlobals.IsMod(MOD_TS)) {
		return !gBotGlobals.IsConfigSettingOn(BOT_CONFIG_DONT_SHOOT);
	}
	// can't shoot, bot don't shoot setting is on?
	if (HasCondition(BOT_CONDITION_CANT_SHOOT) ||
		gBotGlobals.IsConfigSettingOn(BOT_CONFIG_DONT_SHOOT)) {
		return false;
	}
	// Always find enemy in bumpercars, whatever the problem ;-P
	if (gBotGlobals.IsMod(MOD_BUMPERCARS)) {
		return true;
	}
	// Have a weapon?
	if (!HasCondition(BOT_CONDITION_HAS_WEAPON)) {
		return false;
	}
	/*if (gBotGlobals.IsMod(MOD_TFC))
	{
		if (m_bHasFlag)
		{
			// only shoot if heading to somewhere (keep running)
			if (m_stBotPaths.IsEmpty() || m_fPrevHealth > pev->health)
			{
				return false;
			}
		}
		else if (pev->playerclass == TFC_CLASS_SPY && pev->iuser3 == 1 && m_fPrevHealth > pev->health + 10)
		{
			return false;
		}
	}*/

	return true;
}

void CBot::LookForNewTasks()
{
	// Do a big check for new tasks
	bool bRoam = false;

	StopMoving();

	// Find a new task for the bot
	Vector vOrigin;

	int iBestStructureToBuild = 0;

	dataStack<edict_t*> tempStack;
	edict_t* pEntity;
	entvars_t* pEntitypev;

	float fDistance = 0.0f;

	float fNearestScientistDist = 0.0f;

	float fNearestBuildableDist = 0.0f;
	float fNearestAmmoDispDist = 0.0f;
	float fNearestWeldableDist = 0.0f;
	float fNearestHealablePlayerDist = 0.0f;
	float fNearestCommandStationDist = 0.0f;
	float fNearestBuildPositionDist = 0.0f;
	float fNearestPickupEntityDist = 0.0f;
	float fNearestHiveDist = 0.0f;
	float fNearestResourceFountainDist = 0.0f;

	float fNearestHEVchargerDist = 0.0f;
	float fNearestHealthchargerDist = 0.0f;
	float fNearestButtonDist = 0.0f;

	edict_t* pNearestHEVcharger = nullptr;
	edict_t* pNearestHealthcharger = nullptr;
	edict_t* pNearestHealablePlayer = nullptr;
	edict_t* pNearestCommandStation = nullptr;
	edict_t* pNearestBuildable = nullptr;
	edict_t* pNearestAmmoDisp = nullptr;
	edict_t* pNearestWeldable = nullptr;
	// Nearest edict that an alien can build nearby
	edict_t* pNearestBuildEdict = nullptr;
	edict_t* pNearestPickupEntity = nullptr;
	edict_t* pNearestHive = nullptr;
	edict_t* pNearestResourceFountain = nullptr;
	edict_t* pNearestButton = nullptr;

	edict_t* pNearestScientist = nullptr;
	edict_t* pNearestBarney = nullptr;

	edict_t* pEnemyFlag = nullptr;

	bool bIsNS = gBotGlobals.IsNS();
	bool bIsMarine = bIsNS && IsMarine();
	bool bIsGorge = bIsNS && IsGorge();
	bool bCanBuild = bIsMarine || bIsGorge;
	bool bCanCommand = bIsMarine && gBotGlobals.GetCommander() == nullptr;
	bool bIsAlien = IsAlien();

	bool bNeedHealth = pev->health < pev->max_health * 0.75f;
	bool bNeedArmor = pev->armorvalue < static_cast<float>(VALVE_MAX_NORMAL_BATTERY) / 2;

	bool bCanUseScientist = !m_Tasks.HasSchedule(BOT_SCHED_USING_SCIENTIST);
	bool bCanUseBarney = !m_Tasks.HasSchedule(BOT_SCHED_USING_BARNEY);

	int iMod = gBotGlobals.m_iCurrentMod;

	char* szClassname;

	if (m_pLastEnemy && EntityIsAlive(m_pLastEnemy))
		m_CurrentLookTask = BOT_LOOK_TASK_SEARCH_FOR_LAST_ENEMY;
	else
		m_CurrentLookTask = BOT_LOOK_TASK_LOOK_AROUND;

	//tempStack = m_stBotVisibles;

	int iToBuild = 0;

	// Check Visibles for stuff right now
	m_pVisibles->resetIter();

	while ((pEntity = m_pVisibles->nextVisible()) != nullptr)
	{
		bool bCanBuildNearby;
		if (pEntity == m_pEdict)
			continue;

		bCanBuildNearby = false;

		pEntitypev = &pEntity->v;

		vOrigin = EntityOrigin(pEntity);

		fDistance = DistanceFrom(vOrigin);

		szClassname = const_cast<char*>(STRING(pEntitypev->classname));

		// --- new Tasks ---
		// MOD specific Stuff
		switch (iMod)
		{
		case MOD_DMC:
		{
			if (!pNearestPickupEntity || fDistance < fNearestPickupEntityDist)
			{
				if (CanPickup(pEntity))
				{
					fNearestPickupEntityDist = fDistance;
					pNearestPickupEntity = pEntity;
				}
			}
		}
		break;
		case MOD_BUMPERCARS:
			if (!pNearestPickupEntity || fDistance < fNearestPickupEntityDist) {
				if (CanPickup(pEntity)) {
					fNearestPickupEntityDist = fDistance;
					pNearestPickupEntity = pEntity;
				}
			}
			break;
			/*case MOD_TFC:
				if (pEntity->v.flags & FL_CLIENT && (HasWeapon(TF_WEAPON_MEDIKIT) && pEntitypev->health < pEntitypev->max_health * 0.5 && !pNearestHealablePlayer || fDistance < fNearestHealablePlayerDist))
				{
					pNearestHealablePlayer = pEntity;
					fNearestHealablePlayerDist = fDistance;
					continue;
				}

				if (m_fUseButtonTime < gpGlobals->time && (!pNearestButton || fNearestButtonDist < fDistance))
				{
					if (std::strncmp(szClassname, "func_door", 9) == 0 && pEntity->v.spawnflags & 256 || std::strstr(szClassname, "button") != NULL)
					{
						fNearestButtonDist = fDistance;
						pNearestButton = pEntity;
						continue;
					}
				}

				if (pEntitypev->flags & FL_MONSTER)
				{
					if (m_fNextBuildTime < gpGlobals->time && m_iTeam == gBotGlobals.TFC_getTeamViaColorMap(pEntity))
					{
						pNearestBuildable = pEntity;
						fNearestBuildableDist = fDistance;
					}
				}

				if (!pNearestPickupEntity || fDistance < fNearestPickupEntityDist)
				{
					if (CanPickup(pEntity))
					{
						fNearestPickupEntityDist = fDistance;
						pNearestPickupEntity = pEntity;
						continue;
					}
				}

				if (!pEnemyFlag)
				{
					// enemy flag?
					if (gBotGlobals.TFC_IsAvailableFlag(pEntity, pev->team, true))
					{
						pEnemyFlag = pEntity;
					}
				}

				break;
			case MOD_SVENCOOP:
				if (pEntity->v.waterlevel < 2 && pev->waterlevel < 2 && (HasWeapon(SVEN_WEAPON_MEDKIT) && pEntitypev->health < pEntitypev->max_health * 0.5 && !pNearestHealablePlayer || fDistance < fNearestHealablePlayerDist))
				{
					pNearestHealablePlayer = pEntity;
					fNearestHealablePlayerDist = fDistance;
					continue;
				}

				if (!pNearestPickupEntity || fDistance < fNearestPickupEntityDist)
				{
					if (CanPickup(pEntity))
					{
						fNearestPickupEntityDist = fDistance;
						pNearestPickupEntity = pEntity;
						continue;
					}
				}

				if (pEntity->v.frame == 0)
				{
					if (bNeedArmor && (!pNearestHEVcharger || fDistance < fNearestHEVchargerDist))
					{
						if (std::strcmp(szClassname, "func_recharge") == 0)
						{
							fNearestHEVchargerDist = fDistance;
							pNearestHEVcharger = pEntity;
						}
					}

					if (bNeedHealth && (!pNearestHealthcharger || fDistance < fNearestHealthchargerDist))
					{
						if (std::strcmp(szClassname, "func_healthcharger") == 0)
						{
							fNearestHealthchargerDist = fDistance;
							pNearestHealthcharger = pEntity;
						}
					}

					if (m_fUseButtonTime < gpGlobals->time && (!pNearestButton || fNearestButtonDist < fDistance))
					{
						if (std::strncmp(szClassname, "func_door", 9) == 0 && pEntity->v.spawnflags & 256 || std::strstr(szClassname, "button") != NULL)
						{
							fNearestButtonDist = fDistance;
							pNearestButton = pEntity;
							continue;
						}
					}
				}

				if (bCanUseScientist && m_fNextUseScientist < gpGlobals->time)
				{
					if (UTIL_EntityHasClassname(pEntity, "monster_scientist"))
					{
						//  if ( !UTIL_FriendlyHatesPlayer(pEntity,m_pEdict) )
						pNearestScientist = pEntity;
					}
				}

				if (bCanUseBarney && m_fNextUseBarney < gpGlobals->time)
				{
					if (UTIL_EntityHasClassname(pEntity, "monster_barney") || UTIL_EntityHasClassname(pEntity, "monster_otis"))
					{
						//  if ( !UTIL_FriendlyHatesPlayer(pEntity,m_pEdict) )
						pNearestBarney = pEntity;
					}
				}

				break;*/
		case MOD_TS:
		case MOD_AHL: // AHL shares TS-like ground-pickup behaviour
			if (!pNearestPickupEntity || fDistance < fNearestPickupEntityDist)
			{
				if (CanPickup(pEntity))
				{
					fNearestPickupEntityDist = fDistance;
					pNearestPickupEntity = pEntity;
				}
			}
			break;
		case MOD_GEARBOX:
			if (!pNearestPickupEntity || fDistance < fNearestPickupEntityDist)
			{
				if (CanPickup(pEntity))
				{
					fNearestPickupEntityDist = fDistance;
					pNearestPickupEntity = pEntity;
					continue;
				}
			}

			if (pEntity->v.frame == 0.0f)
			{
				if (bNeedArmor && (!pNearestHEVcharger || fDistance < fNearestHEVchargerDist))
				{
					if (std::strcmp(szClassname, "func_recharge") == 0)
					{
						fNearestHEVchargerDist = fDistance;
						pNearestHEVcharger = pEntity;
					}
				}

				if (bNeedHealth && (!pNearestHealthcharger || fDistance < fNearestHealthchargerDist))
				{
					if (std::strcmp(szClassname, "func_healthcharger") == 0)
					{
						fNearestHealthchargerDist = fDistance;
						pNearestHealthcharger = pEntity;
					}
				}

				if (m_fUseButtonTime < gpGlobals->time && (!pNearestButton || (fNearestButtonDist < fDistance)))
				{
					if (std::strncmp(szClassname, "func_door", 9) == 0 && pEntity->v.spawnflags & 256 ||
						(std::strstr(szClassname, "button") != nullptr))
					{
						fNearestButtonDist = fDistance;
						pNearestButton = pEntity;
					}
				}
			}
			break;
		case MOD_WW:
		{
			if (!pNearestPickupEntity || fDistance < fNearestPickupEntityDist)
			{
				if (CanPickup(pEntity))
				{
					fNearestPickupEntityDist = fDistance;
					pNearestPickupEntity = pEntity;
				}
			}
		}
		break;
		case MOD_SI:
			if (!pNearestPickupEntity || fDistance < fNearestPickupEntityDist)
			{
				if (CanPickup(pEntity))
				{
					fNearestPickupEntityDist = fDistance;
					pNearestPickupEntity = pEntity;
					continue;
				}
			}

			// Detect enemy scientists to steal (not on our team, alive)
			if (bCanUseScientist && m_fNextUseScientist < gpGlobals->time)
			{
				if (FStrEq(szClassname, "monster_scientist"))
				{
					const int iSciTeam = UTIL_GetTeam(pEntity);
					const int iBotTeam = GetTeam();

					// Only target enemy scientists (different team) that are alive
					if (iSciTeam != iBotTeam && EntityIsAlive(pEntity))
					{
						if (!pNearestScientist || fDistance < fNearestScientistDist)
						{
							fNearestScientistDist = fDistance;
							pNearestScientist = pEntity;
						}
					}
				}
			}

			if (pEntity->v.frame == 0.0f)
			{
				if (bNeedArmor && (!pNearestHEVcharger || fDistance < fNearestHEVchargerDist))
				{
					if (std::strcmp(szClassname, "func_recharge") == 0)
					{
						fNearestHEVchargerDist = fDistance;
						pNearestHEVcharger = pEntity;
					}
				}

				if (bNeedHealth && (!pNearestHealthcharger || fDistance < fNearestHealthchargerDist))
				{
					if (std::strcmp(szClassname, "func_healthcharger") == 0)
					{
						fNearestHealthchargerDist = fDistance;
						pNearestHealthcharger = pEntity;
					}
				}

				if (m_fUseButtonTime < gpGlobals->time && (!pNearestButton || (fNearestButtonDist < fDistance)))
				{
					if (std::strncmp(szClassname, "func_door", 9) == 0 && pEntity->v.spawnflags & 256 ||
						(std::strstr(szClassname, "button") != nullptr))
					{
						fNearestButtonDist = fDistance;
						pNearestButton = pEntity;
					}
				}
			}
			break;
		case MOD_FLF:
			break;
		case MOD_NS:

			if (bCanBuild)
			{
				if (EntityIsBuildable(pEntity))
				{
					if (!pNearestBuildable || fDistance < fNearestBuildableDist)
					{
						pNearestBuildable = pEntity;
						fNearestBuildableDist = fDistance;
					}
				}
			}

			if (bIsMarine)
			{
				if (pEntitypev->iuser3 == AVH_USER3_ARMORY || pEntitypev->iuser3 == AVH_USER3_ADVANCED_ARMORY)
				{
					if (!pNearestAmmoDisp || fDistance < fNearestAmmoDispDist)
					{
						pNearestAmmoDisp = pEntity;
						fNearestAmmoDispDist = fDistance;
						continue;
					}
				}

				if (!pNearestWeldable || fDistance < fNearestWeldableDist)
				{
					if (EntityIsWeldable(pEntity))
					{
						pNearestWeldable = pEntity;
						fNearestWeldableDist = fDistance;
						continue;
					}
				}

				if (bCanCommand && pEntitypev->iuser3 == AVH_USER3_COMMANDER_STATION)
				{
					if (!pNearestCommandStation || fDistance < fNearestCommandStationDist)
					{
						pNearestCommandStation = pEntity;
						fNearestCommandStationDist = fDistance;
					}
				}
			}
			else if (bIsAlien)
			{
				if (bIsGorge)
				{
					if (m_fNextBuildTime < gpGlobals->time && (!pNearestBuildEdict || fDistance < fNearestBuildPositionDist))
					{
						iToBuild = BotFunc_GetStructureForGorgeBuild(pev, pEntitypev);

						if (iToBuild)
						{
							iBestStructureToBuild = iToBuild;
							pNearestBuildEdict = pEntity;
							fNearestBuildPositionDist = fDistance;
						}
					}

					if (EntityIsAlive(pEntity) && EntityIsAlien(pEntity) && pEntitypev->health < pEntitypev->max_health * 0.75f && (!pNearestHealablePlayer || fDistance < fNearestHealablePlayerDist))
					{
						// If not a structure, OK
						// if is a structure, must currently be built
						if (!EntityIsAlienStruct(pEntity) || !EntityIsBuildable(pEntity))
						{
							pNearestHealablePlayer = pEntity;
							fNearestHealablePlayerDist = fDistance;
						}
					}
					else if (pEntitypev->iuser3 == AVH_USER3_FUNC_RESOURCE && (!pNearestResourceFountain || fDistance < fNearestResourceFountainDist))
					{
						if (!HasVisitedResourceTower(pEntity))
						{
							pNearestResourceFountain = pEntity;
							fNearestResourceFountainDist = fDistance;
						}
					}
				}

				// let gorge check for buildings it can build near hive too
				if (pEntitypev->iuser3 == AVH_USER3_HIVE && (!pNearestHive || fDistance < fNearestHiveDist))
				{
					pNearestHive = pEntity;
					fNearestHiveDist = fDistance;
				}

				/*if ( ...... pNearestBuildable == NULL ...... )
				{//blah......
				iBestStructureToBuild = AVH_USER3_OFFENSE_CHAMBER;
				//......
			}*/
			}

			break;
		}
	}

	// require new schedule identifier for new task
	int iNewScheduleId = m_Tasks.GetNewScheduleId();

	switch (iMod)
	{
	case MOD_TS:
		if (!gBotGlobals.IsConfigSettingOn(BOT_CONFIG_TS_DONT_PICKUP_WEAPONS) && pNearestPickupEntity)
		{
			AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestPickupEntity));
			AddTask(CBotTask(BOT_TASK_PICKUP_ITEM, iNewScheduleId, pNearestPickupEntity));
			AddTask(CBotTask(BOT_TASK_USE, iNewScheduleId, pNearestPickupEntity));

			break;
		}

		if (gBotGlobals.m_bTeamPlay || gBotGlobals.isMapType(NON_TS_TEAMPLAY))
		{
			int iWpt;

			if (!m_TSObjectives.IsEmpty())
			{
				TSObjective pObj = m_TSObjectives.Random();//m_TSObjectives.top();

				iWpt = WaypointLocations.NearestWaypoint(pObj.getOrigin(), REACHABLE_RANGE, m_iLastFailedWaypoint, false, false, true, nullptr);

				bRoam = (GetTeam() == 1 && !RANDOM_LONG(0, 2)) || (GetTeam() == 2 && !RANDOM_LONG(0, 10));

				if (!bRoam && iWpt != -1)
				{
					AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, nullptr, iWpt, -1));

					edict_t* pUse = nullptr;

					while ((pUse = UTIL_FindEntityInSphere(pUse, WaypointOrigin(iWpt), 100)) != nullptr)
					{
						// if classname is "ts_hack" or "ts_bomb"...
						if (std::strcmp("ts_hack", STRING(pUse->v.classname)) == 0 ||
							std::strcmp("ts_bomb", STRING(pUse->v.classname)) == 0) {
							break;
						}
					}

					if (GetTeam() == 1)
						AddTask(CBotTask(BOT_TASK_DEFEND, iNewScheduleId));
					else if (pUse)
						AddTask(CBotTask(BOT_TASK_USE, iNewScheduleId, pUse, 0, 9, Vector(0, 0, 0)));

					break;
				}
			}
			//else
			//	ALERT(at_console,"WTF??? %s has no objectives\n",m_szBotName);

			iWpt = WaypointFindRandomGoal(pev->origin, m_pEdict, 4096.0f, -1, W_FL_ENDLEVEL, &m_FailedGoals);

			if (m_iCurrentWaypointIndex != iWpt && iWpt != -1)
			{
				AddTask(CBotTask(BOT_TASK_FIND_PATH, 0, nullptr, iWpt, -1));
				break;
			}

			//W_FL_ENDLEVEL
		}

		bRoam = true;

		break;
	case MOD_BUMPERCARS:
		if (pNearestPickupEntity)
		{
			AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestPickupEntity));
			AddTask(CBotTask(BOT_TASK_PICKUP_ITEM, iNewScheduleId, pNearestPickupEntity));
			break;
		}

		bRoam = true;

		break;
	case MOD_NS:
		if (bIsMarine)
		{
			// can I see a buildable object?
			if (pNearestBuildable)
			{
				// TODO:::Use real SCHEDULES.. arghhh!!!
				AddPriorityTask(CBotTask(BOT_TASK_BUILD, iNewScheduleId, pNearestBuildable));
				AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestBuildable, 0, 0, Vector(0, 0, 0), 30.0f));

				m_Tasks.GiveSchedIdDescription(iNewScheduleId, BOT_SCHED_BUILD);
				//m_Tasks.SetTimeToCompleteSchedule(iNewScheduleId,60.0f);

				break;
			}
			// can I use an ammo disp?
			if (pNearestAmmoDisp &&
				m_pCurrentWeapon &&
				m_pCurrentWeapon->HasWeapon(m_pEdict) &&
				m_pCurrentWeapon->CanGetMorePrimaryAmmo())
			{
				AddPriorityTask(CBotTask(BOT_TASK_USE_AMMO_DISP, iNewScheduleId, pNearestAmmoDisp, 0, 0, EntityOrigin(pNearestAmmoDisp)));
				AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestAmmoDisp));
				break;
			}
			// Got something to weld?
			if (pNearestWeldable && HasWeapon(static_cast<int>(NSWeapon::WELDER)))
			{
				AddPriorityTask(CBotTask(BOT_TASK_WELD_OBJECT, iNewScheduleId, pNearestWeldable, 0, 0, EntityOrigin(pNearestWeldable)));
				AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestWeldable));
				break;
			}
			// no commanding yet
			/*else if ( gBotGlobals.IsConfigSettingOn(BOT_CONFIG_COMMANDING) && pNearestCommandStation )
			{
			AddPriorityTask(CBotTask(BOT_TASK_USE,iNewScheduleId,pNearestCommandStation,0,0,EntityOrigin(pNearestCommandStation)));
			AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH,iNewScheduleId,pNearestCommandStation));
		}*/
		// Nothing else to do...?
			else if (gBotGlobals.GetCommander())// a commander is in the console
			{
				if (gBotGlobals.IsConfigSettingOn(BOT_CONFIG_WAIT_FOR_ORDERS))
				{
					if (!m_bHasAskedForOrder)
					{
						if (m_fNextUseSayMessage < gpGlobals->time)
						{
							// Ask for a new order...
							Impulse(ORDER_REQUEST);
							// Asked for an order now, so don't try for another while.
							m_bHasAskedForOrder = true;
							// look around for some thing to do.
							m_CurrentLookTask = BOT_LOOK_TASK_LOOK_AROUND;

							m_fNextUseSayMessage = gpGlobals->time + RANDOM_FLOAT(8.0f, 12.0f);

							if (CClient* pClient = gBotGlobals.m_Clients.GetClientByEdict(gBotGlobals.GetCommander()))
							{
								pClient->AddNewToolTip(BOT_TOOL_TIP_COMMANDER_MARINE_ORDER);
							}
						}
					}

					// Let the bot wait for his next order
					//AddPriorityTask(CBotTask(BOT_TASK_WAIT_FOR_ORDERS,0));
					StopMoving();

					break;
				}
			}

			bRoam = true;
		}
		else if (IsAlien())
		{
			bool bNotCombatMap = !gBotGlobals.IsCombatMap();

			m_bHasGestated = !IsSkulk();

			if (bIsGorge)
			{
				CActionUtilities actions;

				int iNumResourceFountains = UTIL_CountEntities("func_resource");
				int iNumAlienResourceTowers = UTIL_CountEntities("alienresourcetower");
				float fNumResourceTowers = 1.0f;

				if (iNumResourceFountains > 0)
					fNumResourceTowers = 1.0f - static_cast<float>(iNumAlienResourceTowers) / iNumResourceFountains;

				//-au2

				float fHiveResources = static_cast<float>(m_iResources) / NS_HIVE_RESOURCES;
				float fStructResources = static_cast<float>(m_iResources) / (NS_DEFENSE_CHAMBER_RESOURCES * 2);
				float fResTowerResources = static_cast<float>(m_iResources) / NS_RESOURCE_TOWER_RESOURCES;
				float fBuildableHealth = 0.0f;
				float fHealHealthUtility = 0.0f;

				/*
				gBotGlobals.m_fHiveImportance = 1.0f;
				gBotGlobals.m_fResTowerImportance = 0.7f;
				gBotGlobals.m_fHealingImportance = 0.75f;
				gBotGlobals.m_fStructureBuildingImportance = 0.4f;
				gBotGlobals.m_fRefillStructureImportance = 0.5f;
				*/
				fStructResources = std::min(fStructResources, 1.0f);

				fStructResources *= gBotGlobals.m_fStructureBuildingImportance;//0.4f;

				/*if ( iBestStructureToBuild )
				{
					switch ( iBest
					UTIL_CountEntitiesInRange();
				}*/

				fResTowerResources = std::min(fResTowerResources, 1.0f);

				fResTowerResources *= fNumResourceTowers * gBotGlobals.m_fResTowerImportance;//0.7);//0.75f;

				fHiveResources = std::min(fHiveResources, 1.0f);

				fHiveResources *= gBotGlobals.m_fHiveImportance;

				if (pNearestBuildable)
					fBuildableHealth = 1.0f - pNearestBuildable->v.fuser1 / 1000;

				fBuildableHealth *= gBotGlobals.m_fRefillStructureImportance;//0.5;

				if (pNearestHealablePlayer)
					fHealHealthUtility = (1.0f - pNearestHealablePlayer->v.health / pNearestHealablePlayer->v.max_health) * 0.5f;

				fHealHealthUtility *= gBotGlobals.m_fHealingImportance;//0.75;

				actions.add(BOT_CAN_HEAL, iNumAlienResourceTowers && pNearestHealablePlayer != nullptr, fHealHealthUtility);
				actions.add(BOT_CAN_BUILD_HIVE, iNumAlienResourceTowers && !gBotGlobals.IsCombatMap() && pNearestHive && UTIL_CanBuildHive(&pNearestHive->v), fHiveResources);
				actions.add(BOT_CAN_REFILL_STRUCT, !gBotGlobals.IsCombatMap() && pNearestBuildable != nullptr, fBuildableHealth);
				actions.add(BOT_CAN_BUILD_STRUCT, iNumAlienResourceTowers && !gBotGlobals.IsCombatMap() && iBestStructureToBuild, fStructResources);
				actions.add(BOT_CAN_BUILD_RESOURCE, !gBotGlobals.IsCombatMap() && pNearestResourceFountain, fResTowerResources);

				eCanDoStuff action = actions.getBestAction();

				/*
				int iRand;
				dataUnconstArray<eCanDoStuff> iThingsICanDo;

				// heal a player
				if ( pNearestHealablePlayer )
				{
					iThingsICanDo.Add(BOT_CAN_HEAL);
				}

				if ( bNotCombatMap )
				{
					//if ( iNumResourceTowers >= 2 )
					//{
					if ( pNearestHive )
					{
						if ( UTIL_CanBuildHive(&pNearestHive->v))
						{
							iThingsICanDo.Add(BOT_CAN_BUILD_HIVE);
						}
					}

					if ( iBestStructureToBuild != 0 )
					{
						iThingsICanDo.Add(BOT_CAN_BUILD_STRUCT);
					}
					//}

					if ( pNearestBuildable )
						// build a non-built offensechamber etc..
					{
						iThingsICanDo.Add(BOT_CAN_REFILL_STRUCT);
					}

					if ( pNearestResourceFountain )
					{
						if ( !UTIL_FuncResourceIsOccupied(pNearestResourceFountain) )
						{
							iThingsICanDo.Add(BOT_CAN_BUILD_RESOURCE);
						}
					}
				}
				*/
				// stop going gorge, look for a new species to evolve into
				if (bNotCombatMap && UTIL_SpeciesOnTeam(AVH_USER3_ALIEN_PLAYER2, true) > UTIL_PlayersOnTeam(TEAM_ALIEN) * gBotGlobals.m_fGorgeAmount)
				{
					m_bHasGestated = false;
				}
				else if (action != BOT_CAN_NONE)//!iThingsICanDo.IsEmpty() )
				{
					switch (action)//iThingsICanDo.Random() )
					{
					case BOT_CAN_BUILD_HIVE:
						if (bNotCombatMap)
						{
							//see if hive is undefended...
							AddTask(CBotTask(BOT_TASK_WAIT_FOR_RESOURCES, iNewScheduleId, nullptr, NS_HIVE_RESOURCES));
							AddTask(CBotTask(BOT_TASK_BUILD_ALIEN_STRUCTURE, iNewScheduleId, pNearestHive, ALIEN_BUILD_HIVE));

							m_Tasks.GiveSchedIdDescription(iNewScheduleId, BOT_SCHED_BUILD);
							m_Tasks.SetTimeToCompleteSchedule(iNewScheduleId, RANDOM_FLOAT(55.0f, 65.0f));
						}
						break;
					case BOT_CAN_BUILD_RESOURCE:
						if (bNotCombatMap)
						{
							AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestResourceFountain, NS_RESOURCE_TOWER_RESOURCES));
							AddTask(CBotTask(BOT_TASK_WAIT_FOR_RESOURCES, iNewScheduleId, nullptr, NS_RESOURCE_TOWER_RESOURCES));
							AddTask(CBotTask(BOT_TASK_BUILD_ALIEN_STRUCTURE, iNewScheduleId, pNearestResourceFountain, ALIEN_BUILD_RESOURCES));
							m_Tasks.GiveSchedIdDescription(iNewScheduleId, BOT_SCHED_BUILD);
						}
						break;
					case BOT_CAN_REFILL_STRUCT: // already built but needs health
						if (bNotCombatMap)
						{
							AddPriorityTask(CBotTask(BOT_TASK_BUILD, iNewScheduleId, pNearestBuildable));
							AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestBuildable));
							m_Tasks.GiveSchedIdDescription(iNewScheduleId, BOT_SCHED_BUILD);

							// should be nearby and shouldn't take to long to complete
							// if takes too long then forget it for now (set the time)
							m_Tasks.SetTimeToCompleteSchedule(iNewScheduleId, RANDOM_FLOAT(25.0f, 35.0f));
							break;
						}
						break;
					case BOT_CAN_BUILD_STRUCT:
						if (bNotCombatMap)
						{
							if (fNearestBuildPositionDist < 96) // too close
								AddPriorityTask(CBotTask(BOT_TASK_AVOID_OBJECT, iNewScheduleId, pNearestBuildEdict, 0, 2.0f));

							AddPriorityTask(CBotTask(BOT_TASK_BUILD_ALIEN_STRUCTURE, iNewScheduleId, nullptr, iBestStructureToBuild));

							switch (iBestStructureToBuild)
							{
							case ALIEN_BUILD_OFFENSE_CHAMBER:
								AddPriorityTask(CBotTask(BOT_TASK_WAIT_FOR_RESOURCES, iNewScheduleId, nullptr, NS_OFFENSE_CHAMBER_RESOURCES));
								break;
							case ALIEN_BUILD_DEFENSE_CHAMBER:
								AddPriorityTask(CBotTask(BOT_TASK_WAIT_FOR_RESOURCES, iNewScheduleId, nullptr, NS_DEFENSE_CHAMBER_RESOURCES));
								break;
							case ALIEN_BUILD_SENSORY_CHAMBER:
								AddPriorityTask(CBotTask(BOT_TASK_WAIT_FOR_RESOURCES, iNewScheduleId, nullptr, NS_SENSORY_CHAMBER_RESOURCES));
								break;
							case ALIEN_BUILD_MOVEMENT_CHAMBER:
								AddPriorityTask(CBotTask(BOT_TASK_WAIT_FOR_RESOURCES, iNewScheduleId, nullptr, NS_MOVEMENT_CHAMBER_RESOURCES));
							}

							m_Tasks.GiveSchedIdDescription(iNewScheduleId, BOT_SCHED_BUILD);
							m_Tasks.SetTimeToCompleteSchedule(iNewScheduleId, RANDOM_FLOAT(30.0f, 40.0f));
							break;
						}
						break;
					case BOT_CAN_HEAL:
						if (pNearestHealablePlayer == nullptr)
							break;

						AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestHealablePlayer));

						if (UTIL_EntityIsHive(pNearestHealablePlayer))
						{
							AddTask(CBotTask(BOT_TASK_MOVE_TO_VECTOR, iNewScheduleId, nullptr, 0, 32.0f, UTIL_GetGroundVector(pNearestHealablePlayer) + Vector(0, 0, pev->size.z / 2)));
						}

						AddTask(CBotTask(BOT_TASK_HEAL_PLAYER, iNewScheduleId, pNearestHealablePlayer));
						break;
					case BOT_CAN_NONE:
						break;
					default:;
					}
				}
				else
				{
					CActionUtilities buildactions;

					/*float fNumHives = 1.0f - (float)UTIL_GetNumHives()/3;
					float fHiveUtility = ((float)m_iResources/NS_HIVE_RESOURCES);
					float fResTowerUtility = ((float)m_iResources/NS_RESOURCE_TOWER_RESOURCES);
					float fHealHealthUtility = 0.0f;

					  if ( fResTowerUtility > 1.0f )
					  fResTowerUtility = 1.0f;

						//fResTowerUtility *= 0.75f;

						  if ( fHiveUtility > 1.0f )
						  fHiveUtility = 1.0f;

							fHiveUtility *= fNumHives;
							fResTowerUtility *= (fNumResourceTowers*0.7);
					*/
					if (fHiveResources == 0.0f && UTIL_GetNumHives() < 3)
						fHiveResources = gBotGlobals.m_fHiveImportance / static_cast<float>(UTIL_GetNumHives() + 1);
					if (fResTowerResources == 0.0f)
						fResTowerResources = gBotGlobals.m_fResTowerImportance / static_cast<float>(UTIL_CountEntities("alienresourcetower") + 1);

					actions.add(BOT_CAN_BUILD_HIVE, iNumAlienResourceTowers && !gBotGlobals.IsCombatMap(), fHiveResources);//fHiveUtility);
					actions.add(BOT_CAN_BUILD_RESOURCE, !gBotGlobals.IsCombatMap(), fResTowerResources);//fResTowerUtility);

					action = actions.getBestAction();

					int iRand = 0;

					if (action == BOT_CAN_NONE)
						iRand = RANDOM_LONG(1, 2);
					/*
					int iRand;
					// capture 3 resource towers before attempting hive
					if ( iNumResourceTowers >= 3 )
						iRand = RANDOM_LONG(0,1);
					else
						iRand = 1;
					*/
					// Find un-built Hives/resource fountains
					if (action == BOT_CAN_BUILD_HIVE || iRand == 1)//iRand == 0 )
					{
						if (UTIL_GetNumHives() < 3)
						{
							if (edict_t* pHive = UTIL_GetRandomUnbuiltHive())
							{
								AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pHive));
								AddTask(CBotTask(BOT_TASK_WAIT_FOR_RESOURCES, iNewScheduleId, pHive, NS_HIVE_RESOURCES));
								AddTask(CBotTask(BOT_TASK_BUILD_ALIEN_STRUCTURE, iNewScheduleId, pHive, ALIEN_BUILD_HIVE));

								m_Tasks.GiveSchedIdDescription(iNewScheduleId, BOT_SCHED_BUILD);
								m_Tasks.SetTimeToCompleteSchedule(iNewScheduleId, RANDOM_FLOAT(55.0f, 65.0f));
							}
						}
					}
					else// if ( (action == BOT_CAN_BUILD_RESOURCE) || (iRand == 2) )
					{
						if (edict_t* pFuncResource = UTIL_FindRandomUnusedFuncResource(this))
						{
							AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pFuncResource));
							AddTask(CBotTask(BOT_TASK_WAIT_FOR_RESOURCES, iNewScheduleId, pFuncResource, NS_RESOURCE_TOWER_RESOURCES));
							AddTask(CBotTask(BOT_TASK_BUILD_ALIEN_STRUCTURE, iNewScheduleId, pFuncResource, ALIEN_BUILD_RESOURCES));

							m_Tasks.GiveSchedIdDescription(iNewScheduleId, BOT_SCHED_BUILD);
							m_Tasks.SetTimeToCompleteSchedule(iNewScheduleId, RANDOM_FLOAT(70.0f, 80.0f));
						}
					}
				}
			}
			else if (IsFade())
			{
				if (pev->health < pev->max_health)
				{
					AddPriorityTask(CBotTask(BOT_TASK_HEAL_PLAYER, 0, m_pEdict));
					break;
				}
			}

			if (!m_pLastEnemy && m_fAttemptEvolveTime < gpGlobals->time)
			{
				if (bNotCombatMap && !m_bHasGestated)
				{
					int iRand = RANDOM_LONG(0, 100);

					// Not enough gorges on team?
					bool bGoGorge = true;

					if (UTIL_SpeciesOnTeam(AVH_USER3_ALIEN_PLAYER2) >= UTIL_PlayersOnTeam(TEAM_ALIEN) *
						gBotGlobals.m_fGorgeAmount)
						bGoGorge = false;
					//else if (this->m_Profile.m_GorgePercent > 0)
					//	bGoGorge = true;

					if (bGoGorge)
					{
						if (m_iResources < NS_GORGE_RESOURCES)
							bGoGorge = false;
					}

					if (bGoGorge /*&& !gBotGlobals.IsCombatMap()*/)
					{
						AddPriorityTask(CBotTask(BOT_TASK_ALIEN_EVOLVE, 0, nullptr, ALIEN_LIFEFORM_TWO));
						m_fAttemptEvolveTime = gpGlobals->time + 1.0f;
						break;
					}
					// pick a new species to go..
					if (m_iResources >= NS_ONOS_RESOURCES && iRand <= this->m_Profile.m_OnosPercent)
					{
						AddPriorityTask(CBotTask(BOT_TASK_ALIEN_EVOLVE, 0, nullptr, ALIEN_LIFEFORM_FIVE));
						m_fAttemptEvolveTime = gpGlobals->time + 1.0f;
						break;
					}
					if (m_iResources >= NS_FADE_RESOURCES && iRand <= this->m_Profile.m_FadePercent)
					{
						AddPriorityTask(CBotTask(BOT_TASK_ALIEN_EVOLVE, 0, nullptr, ALIEN_LIFEFORM_FOUR));
						m_fAttemptEvolveTime = gpGlobals->time + 1.0f;
						break;
					}
					if (m_iResources >= NS_LERK_RESOURCES && iRand <= this->m_Profile.m_LerkPercent)
					{
						AddPriorityTask(CBotTask(BOT_TASK_ALIEN_EVOLVE, 0, nullptr, ALIEN_LIFEFORM_THREE));
						m_fAttemptEvolveTime = gpGlobals->time + 1.0f;
						break;
					}
				}

				if (gBotGlobals.m_bCanUpgradeDef)
				{
					if (!HasUpgraded(BOT_UPGRADE_DEF))
					{
						AddPriorityTask(CBotTask(BOT_TASK_ALIEN_UPGRADE, 0, nullptr, BOT_UPGRADE_DEF));
						m_fAttemptEvolveTime = gpGlobals->time + 1.0f;
						break;
					}
				}

				if (gBotGlobals.m_bCanUpgradeMov)
				{
					if (!HasUpgraded(BOT_UPGRADE_MOV))
					{
						AddPriorityTask(CBotTask(BOT_TASK_ALIEN_UPGRADE, 0, nullptr, BOT_UPGRADE_MOV));
						m_fAttemptEvolveTime = gpGlobals->time + 1.0f;
						break;
					}
				}

				if (gBotGlobals.m_bCanUpgradeSens)
				{
					if (!HasUpgraded(BOT_UPGRADE_SEN))
					{
						AddPriorityTask(CBotTask(BOT_TASK_ALIEN_UPGRADE, 0, nullptr, BOT_UPGRADE_SEN));
						m_fAttemptEvolveTime = gpGlobals->time + 1.0f;
						break;
					}
				}
			}

			bRoam = m_Tasks.NoTasksLeft();
		}
		break;
		/*case MOD_TFC:

			if (m_bHasFlag)
			{
				bRoam = true;
				break;
			}

			switch (pev->playerclass)
			{
			case TFC_CLASS_DEMOMAN:

				if (m_bPlacedPipes)
				{
				}
				else if (pEnemyFlag)
				{
					AddTask(CBotTask(BOT_TASK_TFC_PLACE_PIPES, iNewScheduleId, pEnemyFlag, 0, 0, EntityOrigin(pEnemyFlag)));
				}

				if (m_fLastPlaceDetpack + 60.0f < gpGlobals->time && !iDetPackWaypoints.IsEmpty())
				{
					int wpt = iDetPackWaypoints.Random();
					AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, NULL, wpt, -1));
					AddTask(CBotTask(BOT_TASK_TFC_PLACE_DETPACK, iNewScheduleId));
				}

				break;
			case TFC_CLASS_ENGINEER:

				if (getSentry() && SentryNeedsRepaired())
				{
					RepairSentry(iNewScheduleId);
				}
				else if (pNearestBuildable)
				{
					AddTask(CBotTask(BOT_TASK_TFC_REPAIR_BUILDABLE, iNewScheduleId, pNearestBuildable));
				}

				break;
				case TFC_CLASS_MEDIC:
				{
					if (pNearestHealablePlayer && pNearestHealablePlayer != m_pEdict)
					{
						CBotWeapon* pWeapon = m_Weapons.GetWeapon(TF_WEAPON_MEDIKIT);

						// check if I've got the medkit
						if (pWeapon)
						{
							AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestHealablePlayer));
							AddTask(CBotTask(BOT_TASK_HEAL_PLAYER, iNewScheduleId, pNearestHealablePlayer));
							break;
						}
					}
				}
				break;
				case TFC_CLASS_SNIPER:

					break;
				case TFC_CLASS_SPY:

					if (!m_bIsDisguised)
					{
						if (m_pLastEnemy && pev->iuser3 != 1 && pev->waterlevel == 0)
							AddTask(CBotTask(BOT_TASK_TFC_FEIGN_DEATH, iNewScheduleId));

						// disguise
						AddTask(CBotTask(BOT_TASK_TFC_DISGUISE, iNewScheduleId));
					}
					else if (m_bIsDisguised && pev->iuser3 == 1)
						AddTask(CBotTask(BOT_TASK_TFC_FEIGN_DEATH, iNewScheduleId));
					else
					{
						CRememberPosition* position = m_vRememberedPositions.getSentryPosition();

						if (position && position->getEntity())
						{
							Vector vPos = position->getEntity()->v.origin;
							int iCoverWpt = WaypointLocations.GetCoverWaypoint(vPos, vPos, &m_FailedGoals);

							if (iCoverWpt != -1)
							{
								AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, NULL, iCoverWpt, -1));
								AddTask(CBotTask(BOT_TASK_THROW_GRENADE, iNewScheduleId, NULL, 0, 0, vPos));

								if (position->getEntity())
									AddTask(CBotTask(BOT_TASK_NORMAL_ATTACK, iNewScheduleId, position->getEntity()));
							}
						}
					}
					break;
			default:
				break;
			}

			// A button nearby?
			if (pNearestButton)
			{
				AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestButton));
				AddTask(CBotTask(BOT_TASK_USE, iNewScheduleId, pNearestButton));

				m_fUseButtonTime = gpGlobals->time + 5.0;

				break;
			}

			// need health and a health waypoint nearby ?
			if (bNeedHealth)
			{
				int iWpt = WaypointFindNearestGoal(pev->origin, m_pEdict, 2000.0, -1, W_FL_HEALTH, &m_FailedGoals);

				if (m_iCurrentWaypointIndex != iWpt && iWpt != -1)
				{
					AddTask(CBotTask(BOT_TASK_FIND_PATH, 0, NULL, iWpt, -1));
					break;
				}
			}

			if (pNearestPickupEntity)
			{
				AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestPickupEntity));
				AddTask(CBotTask(BOT_TASK_PICKUP_ITEM, iNewScheduleId, pNearestPickupEntity));
				break;
			}

			bRoam = m_Tasks.NoTasksLeft();
			break;
			case MOD_SVENCOOP:
				// If bot NEEDS some weapons to kill something
				if (HasCondition(BOT_CONDITION_NEED_WEAPONS))
				{
					// look for weapons

					int i;
					char* szWeapon;
					CWeapon* pWeapon;
					edict_t* pSearchWeapon;
					edict_t* pFoundWeapon = NULL;
					float fWeaponDist;
					float fNearestWeaponDist = 4096;

					// find a weapon in my list of weapons I need
					for (i = 1; i < MAX_WEAPONS; i++)
					{
						if (m_iWeaponsNeeded[i] == 1)
						{
							pWeapon = gBotGlobals.m_Weapons.GetWeapon(i);

							if (!pWeapon)
								continue;

							szWeapon = pWeapon->GetClassname();

							if (!szWeapon)
								continue;

							pSearchWeapon = NULL;

							// find a weapon I need
							while ((pSearchWeapon = UTIL_FindEntityByClassname(pSearchWeapon, szWeapon)) != NULL)
							{
								if (!CanPickup(pSearchWeapon))
									continue;

								if ((fWeaponDist = DistanceFromEdict(pSearchWeapon)) < fNearestWeaponDist)
								{
									fNearestWeaponDist = fWeaponDist;
									pFoundWeapon = pSearchWeapon;
								}
							}
						}
					}

					// found?
					if (pFoundWeapon)
					{
						int iNewScheduleId = m_Tasks.GetNewScheduleId();
						int iWpt = WaypointLocations.NearestWaypoint(EntityOrigin(pFoundWeapon), REACHABLE_RANGE, m_iLastFailedWaypoint, true, false, true, &m_FailedGoals);

						if (iWpt != -1)
						{
							// get it
							AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pFoundWeapon));
							RemoveCondition(BOT_CONDITION_NEED_WEAPONS);
							break; // done got a task...
						}
					}
				}

				// Found a guy to heal?
				if (pNearestHealablePlayer && pNearestHealablePlayer != m_pEdict)
				{
					CBotWeapon* pWeapon = m_Weapons.GetWeapon(SVEN_WEAPON_MEDKIT);

					// check if I've got the medkit
					if (pWeapon && !pWeapon->OutOfAmmo())
					{
						AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestHealablePlayer));
						AddTask(CBotTask(BOT_TASK_HEAL_PLAYER, iNewScheduleId, pNearestHealablePlayer));
						break;
					}
				}

				// something I can pick up?
				if (pNearestPickupEntity)
				{
					AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestPickupEntity));
					AddTask(CBotTask(BOT_TASK_PICKUP_ITEM, iNewScheduleId, pNearestPickupEntity));
					break;
				}

				// Hev charger nearby and I need armour...?
				if (pNearestHEVcharger)
				{
					AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestHEVcharger));
					AddTask(CBotTask(BOT_TASK_USE_HEV_CHARGER, iNewScheduleId, pNearestHEVcharger));
					break;
				}

				// Health charger nearby and need armour?
				if (pNearestHealthcharger)
				{
					AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestHealthcharger));
					AddTask(CBotTask(BOT_TASK_USE_HEALTH_CHARGER, iNewScheduleId, pNearestHealthcharger));
					break;
				}

				// A button nearby?
				if (pNearestButton)
				{
					AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestButton));

					if (std::strncmp(STRING(pNearestButton->v.classname), "momentary", 9))
						AddTask(CBotTask(BOT_TASK_USE, iNewScheduleId, pNearestButton));
					else
						AddTask(CBotTask(BOT_TASK_USE, iNewScheduleId, pNearestButton, 0, RANDOM_FLOAT(10.0, 15.0)));

					m_fUseButtonTime = gpGlobals->time + 5.0;

					break;
				}

				// Haven't got a weapon???
				if (!HasCondition(BOT_CONDITION_HAS_WEAPON))
				{
					// find one
					int iWpt = WaypointFindNearestGoal(pev->origin, m_pEdict, 4096.0, -1, W_FL_WEAPON, &m_FailedGoals);

					// waypoint valid?
					if (m_iCurrentWaypointIndex != iWpt && iWpt != -1)
					{
						AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, NULL, iWpt, -1));
						break;
					}
				}

				if (pNearestScientist)
				{
					int iWpt;

					//get nearest Scientist point waypoint

					iWpt = WaypointFindNearestGoal(GetGunPosition(), m_pEdict, 3000.0, -1, W_FL_SCIENTIST_POINT, &m_FailedGoals);

					if (iWpt != -1)
					{
						char* szClassnames[1] = { "monster_scientist" };

						edict_t* pSci = UTIL_FindNearestEntity(szClassnames, 1, WaypointOrigin(iWpt), 64.0, true);

						m_fNextUseScientist = gpGlobals->time + RANDOM_FLOAT(10.0, 20.0);

						if (pSci == NULL)
						{
							AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestScientist));
							AddTask(CBotTask(BOT_TASK_USE, iNewScheduleId, pNearestScientist));
							AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestScientist));

							m_Tasks.GiveSchedIdDescription(iNewScheduleId, BOT_SCHED_USING_SCIENTIST);

							break;
						}
					}
					else
						m_fNextUseScientist = gpGlobals->time + RANDOM_FLOAT(5.0, 10.0);
				}

				if (pNearestBarney)
				{
					int iWpt;

					//get nearest Scientist point waypoint

					iWpt = WaypointFindNearestGoal(GetGunPosition(), m_pEdict, 3000.0, -1, W_FL_BARNEY_POINT, &m_FailedGoals);

					if (iWpt != -1)
					{
						char* szClassnames[2] = { "monster_barney","monster_otis" };

						edict_t* pBarney = UTIL_FindNearestEntity(szClassnames, 2, WaypointOrigin(iWpt), 64.0, true);

						m_fNextUseBarney = gpGlobals->time + RANDOM_FLOAT(10.0, 20.0);

						if (pBarney == NULL)
						{
							AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestBarney));
							AddTask(CBotTask(BOT_TASK_USE, iNewScheduleId, pNearestBarney));
							AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestBarney));

							m_Tasks.GiveSchedIdDescription(iNewScheduleId, BOT_SCHED_USING_BARNEY);

							break;
						}
					}
					else
						m_fNextUseBarney = gpGlobals->time + RANDOM_FLOAT(5.0, 10.0);
				}

				// need health and a health waypoint nearby ?
				if (bNeedHealth)
				{
					int iWpt = WaypointFindNearestGoal(pev->origin, m_pEdict, 2000.0, -1, W_FL_HEALTH, &m_FailedGoals);

					if (m_iCurrentWaypointIndex != iWpt && iWpt != -1)
					{
						AddTask(CBotTask(BOT_TASK_FIND_PATH, 0, NULL, iWpt, -1));
						break;
					}
				}

				if (pNearestScientist)
				{
					//if ( UTIL_EntityHasClassname(pEntity,"monster_scientist") )
					//{
					m_fNextUseScientist = gpGlobals->time + RANDOM_FLOAT(10.0, 20.0);
					//}
				}

				if (pNearestBarney)
				{
					//if ( UTIL_EntityHasClassname(pEntity,"monster_barney") || UTIL_EntityHasClassname(pEntity,"monster_otis") )
					//{
					m_fNextUseScientist = gpGlobals->time + RANDOM_FLOAT(10.0, 20.0);
					//}
				}

				// need armor and batteries/hev charger (armor waypoint) near?
				if (bNeedArmor)
				{
					int iWpt = WaypointFindNearestGoal(pev->origin, m_pEdict, 2000.0, -1, W_FL_ARMOR, &m_FailedGoals);

					if (m_iCurrentWaypointIndex != iWpt && iWpt != -1)
					{
						AddTask(CBotTask(BOT_TASK_FIND_PATH, 0, NULL, iWpt, -1));
						break;
					}
				}

				bRoam = true;

				break;*/
	case MOD_HL_RALLY:
	{
		int iWpt;

		if (m_iCurrentWaypointIndex != -1)
		{
			if (WaypointFlags(m_iCurrentWaypointIndex) & W_FL_ENDLEVEL)
			{
				iWpt = WaypointFindNearestGoal(pev->origin, m_pEdict, 4096.0f, -1, W_FL_IMPORTANT, &m_FailedGoals);

				if (m_iCurrentWaypointIndex != iWpt && iWpt != -1)
				{
					AddTask(CBotTask(BOT_TASK_FIND_PATH, 0, nullptr, iWpt, -1));
					break;
				}
			}
		}

		iWpt = WaypointFindNearestGoal(pev->origin, m_pEdict, 4096.0f, -1, W_FL_ENDLEVEL, &m_FailedGoals);

		if (m_iCurrentWaypointIndex != iWpt && iWpt != -1)
		{
			AddTask(CBotTask(BOT_TASK_FIND_PATH, 0, nullptr, iWpt, -1));
			break;
		}
	}
	break;
	case MOD_GEARBOX:
	{
		if (m_bHasFlag)//Important? [APG]RoboCop[CL]
		{
			bRoam = true;
			break;
		}

		// Pickups before the goal, as for TS: a CTF goal is always in range, so bots walked past
		// runes. Runes already carried aren't wanted, so the goal search still follows - [APG]RoboCop[CL]
		if (pNearestPickupEntity)
		{
			AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestPickupEntity));
			AddTask(CBotTask(BOT_TASK_PICKUP_ITEM, iNewScheduleId, pNearestPickupEntity));
			break;
		}

		int iWpt = WaypointFindNearestGoal(pev->origin, m_pEdict, 4096.0f, -1, W_FL_IMPORTANT, &m_FailedGoals);

		if (m_iCurrentWaypointIndex != iWpt && iWpt != -1)
		{
			AddTask(CBotTask(BOT_TASK_FIND_PATH, 0, nullptr, iWpt, -1));
			break;
		}

		if (pNearestHEVcharger)
		{
			AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestHEVcharger));
			AddTask(CBotTask(BOT_TASK_USE_HEV_CHARGER, iNewScheduleId, pNearestHEVcharger));
			break;
		}

		// Health charger (func_healthcharger) nearby and bot needs health
		if (pNearestHealthcharger)
		{
			AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestHealthcharger));
			AddTask(CBotTask(BOT_TASK_USE_HEALTH_CHARGER, iNewScheduleId, pNearestHealthcharger));
			break;
		}

		// need health and a health waypoint nearby ?
		if (bNeedHealth)
		{
			int iHealthWpt = WaypointFindNearestGoal(pev->origin, m_pEdict, 2000.0f, -1, W_FL_HEALTH, &m_FailedGoals);

			if (m_iCurrentWaypointIndex != iHealthWpt && iHealthWpt != -1)
			{
				AddTask(CBotTask(BOT_TASK_FIND_PATH, 0, nullptr, iHealthWpt, -1));
				break;
			}
		}

		bRoam = m_Tasks.NoTasksLeft(); //Important in order for bots to keep capping [APG]RoboCop[CL]
		break;
	}
	case MOD_DMC:
		// need health and a health waypoint nearby ?
		if (bNeedHealth)
		{
			int iWpt = WaypointFindNearestGoal(pev->origin, m_pEdict, 2000.0f, -1, W_FL_HEALTH, &m_FailedGoals);

			if (m_iCurrentWaypointIndex != iWpt && iWpt != -1)
			{
				AddTask(CBotTask(BOT_TASK_FIND_PATH, 0, nullptr, iWpt, -1));
				break;
			}
		}
		// something I can pick up?
		if (pNearestPickupEntity)
		{
			AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestPickupEntity));
			AddTask(CBotTask(BOT_TASK_PICKUP_ITEM, iNewScheduleId, pNearestPickupEntity));
			break;
		}
		bRoam = true;
		break;
	case MOD_SI:
	{
		// SI core gameplay: steal enemy scientists and bring them to own GMan (info_administrator)
		// Also: use health/armour chargers, pick up weapons - [APG]RoboCop[CL]

		// If carrying a scientist or resource, take it to our own team's GMan
		if (m_iSICarryType == SI_CARRY_SCI || m_iSICarryType == SI_CARRY_RSRC)
		{
			const int iBotTeam = GetTeam();

			edict_t* pGman = nullptr;
			edict_t* pNearestGman = nullptr;
			float fNearestGmanDist = 0.0f;

			while ((pGman = UTIL_FindEntityByClassname(pGman, "info_administrator")) != nullptr)
			{
				// deliver to ours, not theirs
				if (UTIL_GetTeam(pGman) != iBotTeam)
					continue;

				if (const float fDist = DistanceFromEdict(pGman);
					pNearestGman == nullptr || fDist < fNearestGmanDist)
				{
					pNearestGman = pGman;
					fNearestGmanDist = fDist;
				}
			}

			int iGmanWpt = -1;

			if (pNearestGman != nullptr)
				iGmanWpt = WaypointFindNearest(pNearestGman, 512.0f, iBotTeam);

			// No administrator entity, or none with a waypoint near enough: fall
			// back to a hand-flagged GMan waypoint if the map has one
			if (iGmanWpt == -1)
				iGmanWpt = WaypointFindNearestGoal(pev->origin, m_pEdict, 8192.0f, iBotTeam, W_FL_BARNEY_POINT, &m_FailedGoals);

			if (iGmanWpt != -1 && m_iCurrentWaypointIndex != iGmanWpt)
			{
				AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, nullptr, iGmanWpt, -1));
				break;
			}
		}

		// A button nearby?
		if (pNearestButton)
		{
			AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestButton));
			AddTask(CBotTask(BOT_TASK_USE, iNewScheduleId, pNearestButton));
			m_fUseButtonTime = gpGlobals->time + 5.0f;
			break;
		}

		// Haven't got a weapon? Find one
		if (!HasCondition(BOT_CONDITION_HAS_WEAPON))
		{
			const int iWeaponWpt = WaypointFindNearestGoal(pev->origin, m_pEdict, 4096.0f, -1, W_FL_WEAPON, &m_FailedGoals);

			if (m_iCurrentWaypointIndex != iWeaponWpt && iWeaponWpt != -1)
			{
				AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, nullptr, iWeaponWpt, -1));
				break;
			}
		}

		// Found an enemy scientist nearby — go steal it with briefcase
		if (pNearestScientist)
		{
			// No m_fNextUseScientist cooldown here: it also gates spotting and would blind the bot - [APG]RoboCop[CL]

			// Navigate to the scientist — combat system handles briefcase attack
			AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestScientist));

			m_Tasks.GiveSchedIdDescription(iNewScheduleId, BOT_SCHED_USING_SCIENTIST);
			break;
		}

		// No scientist visible — try navigating to an enemy scientist waypoint
		if (bCanUseScientist && m_fNextUseScientist < gpGlobals->time)
		{
			// Team-specific: bot goes to the ENEMY team's scientist area
			const int iEnemyTeam = (GetTeam() == 0) ? 1 : 0;
			const int iSciWpt = WaypointFindNearestGoal(pev->origin, m_pEdict, 8192.0f, iEnemyTeam, W_FL_SCIENTIST_POINT, &m_FailedGoals);

			if (iSciWpt != -1 && m_iCurrentWaypointIndex != iSciWpt)
			{
				AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, nullptr, iSciWpt, -1));
				m_fNextUseScientist = gpGlobals->time + RANDOM_FLOAT(15.0f, 30.0f);
				break;
			}
		}

		// Pickup nearby items (weapons, etc.)
		if (pNearestPickupEntity)
		{
			AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestPickupEntity));
			AddTask(CBotTask(BOT_TASK_PICKUP_ITEM, iNewScheduleId, pNearestPickupEntity));
			break;
		}

		// Only use chargers when actually low — not just slightly depleted
		// Use health charger if critically low (below 40%)
		if (pNearestHealthcharger && pev->health < pev->max_health * 0.4f)
		{
			AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestHealthcharger));
			AddTask(CBotTask(BOT_TASK_USE_HEALTH_CHARGER, iNewScheduleId, pNearestHealthcharger));
			break;
		}

		// Use armor charger if critically low (below 25%)
		if (pNearestHEVcharger && pev->armorvalue < static_cast<float>(VALVE_MAX_NORMAL_BATTERY) * 0.25f)
		{
			AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestHEVcharger));
			AddTask(CBotTask(BOT_TASK_USE_HEV_CHARGER, iNewScheduleId, pNearestHEVcharger));
			break;
		}

		// Need health? Go to health waypoint
		if (bNeedHealth)
		{
			const int iHealthWpt = WaypointFindNearestGoal(pev->origin, m_pEdict, 2000.0f, -1, W_FL_HEALTH, &m_FailedGoals);

			if (m_iCurrentWaypointIndex != iHealthWpt && iHealthWpt != -1)
			{
				AddTask(CBotTask(BOT_TASK_FIND_PATH, 0, nullptr, iHealthWpt, -1));
				break;
			}
		}

		// Need armor? Go to armor waypoint
		if (bNeedArmor)
		{
			const int iArmorWpt = WaypointFindNearestGoal(pev->origin, m_pEdict, 2000.0f, -1, W_FL_ARMOR, &m_FailedGoals);

			if (m_iCurrentWaypointIndex != iArmorWpt && iArmorWpt != -1)
			{
				AddTask(CBotTask(BOT_TASK_FIND_PATH, 0, nullptr, iArmorWpt, -1));
				break;
			}
		}

		bRoam = m_Tasks.NoTasksLeft();
		break;
	}
	default:
		bRoam = true;
	}

	//  if ( m_Tasks.NoTasksLeft() )
	//  {
	//      AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH,NULL,-1,-1));
	//  }

	// nothing specific I can do... ROAM ... ("rambo"!)
	// If I an roam around...
	if (bRoam)
	{
		// in a squad, follow leader.
		if (m_pSquadLeader)
		{
			AddTask(CBotTask(BOT_TASK_FOLLOW_LEADER, iNewScheduleId));
		}
		else
		{
			//int iIndex;
			m_bLookingForEnemy = false;

			// flip a coin between finding enemy or doing something else constructive (random_long(0,1)
			bool bCheckEnemy = RANDOM_LONG(0, 1) && (!IsGorge() && m_vRememberedPositions.gotPosition());

			if (bCheckEnemy)
			{
				/*if (gBotGlobals.IsMod(MOD_TFC))
				{
					if (m_bHasFlag)
						bCheckEnemy = false;
					else
					{
						switch (pev->playerclass)
						{
						case TFC_CLASS_SNIPER:
							bCheckEnemy = RANDOM_LONG(0, 4) == 0;
							break;
						case TFC_CLASS_ENGINEER:
							if (getSentry() && getSentry()->v.euser1 && UTIL_SentryLevel(getSentry()) < 3)
								bCheckEnemy = false;
							else
								bCheckEnemy = RANDOM_LONG(0, 4) == 0;
							break;
						case TFC_CLASS_SCOUT:
							bCheckEnemy = false;
							break;
						case TFC_CLASS_MEDIC:
							bCheckEnemy = RANDOM_LONG(0, 2) == 0;
							break;
						}
					}
				}*/
			}

			// iIndex determines the enemy position I have stored
			// if -1 it is invalid

			// dont look for enemy positions as a gorge...
			/*if (( gBotGlobals.IsNS() ) && (IsGorge()) )
			iIndex = -1; // make invalid
			else
			iIndex = RANDOM_LONG(0,(int)m_iEnemyPositions) - 1;
			*/
			if (!bCheckEnemy) //iIndex == -1 )
			{
				// mod specific stuff again...
				switch (gBotGlobals.m_iCurrentMod)
				{
					/*case MOD_SVENCOOP:
					{
						int iWpt;

						// Find the end of the level
						iWpt = WaypointFindRandomGoal(m_pEdict, -1, W_FL_ENDLEVEL, &m_FailedGoals);

						bRoam = false;

						if (iWpt != -1)
						{
							// found, go there
							AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, NULL, iWpt, -1));
						}
						else
							bRoam = true;

						if (bRoam)
						{
							// Try finding a changelevel entity
							edict_t* pChangeLevel;

							pChangeLevel = UTIL_FindEntityByClassname(static_cast<edict_t*>(NULL), "trigger_changelevel");

							if (pChangeLevel)
							{
								if ((iWpt = WaypointLocations.NearestWaypoint(EntityOrigin(pChangeLevel), pChangeLevel->v.size.Length(), -1)) != -1)
								{
									if (!m_FailedGoals.IsMember(iWpt))
										AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, NULL, iWpt, -1));
								}
							}
							else
							{
								// hmm... try...
								// findind something that triggers a game_end entity...

								edict_t* pGameEnd = UTIL_FindEntityByClassname(static_cast<edict_t*>(NULL), "game_end");

								if (pGameEnd)
								{
									const char* szTargetname = STRING(pGameEnd->v.targetname);

									pChangeLevel = UTIL_FindEntityByTarget(static_cast<edict_t*>(NULL), szTargetname);

									if (pChangeLevel)
									{
										if ((iWpt = WaypointLocations.NearestWaypoint(EntityOrigin(pChangeLevel), pChangeLevel->v.size.Length(), -1)) != -1)
										{
											if (!m_FailedGoals.IsMember(iWpt))
												AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, NULL, iWpt, -1));
										}
									}
									else
									{
										pChangeLevel = BotFunc_FindNearestButton(pev->origin, &pGameEnd->v);

										if (pChangeLevel)
										{
											if ((iWpt = WaypointLocations.NearestWaypoint(EntityOrigin(pChangeLevel), pChangeLevel->v.size.Length(), -1)) != -1)
											{
												if (!m_FailedGoals.IsMember(iWpt))
													AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, NULL, iWpt, -1));
											}
										}
									}
								}
							}
						}
					}
					break;*/
				case MOD_GEARBOX:
				{
					if (hasFlag())
					{
						// Find the waypoint for the capture point
						int iWpt = WaypointFindNearestGoal(pev->origin, m_pEdict, 4096.0f, -1, W_FL_RESCUE, &m_FailedGoals);

						bRoam = false;

						if (m_iCurrentWaypointIndex != iWpt && iWpt != -1)
						{
							// Add a task to go to the capture point
							AddTask(CBotTask(BOT_TASK_FIND_PATH, 0, nullptr, iWpt, -1));
							return;
						}
					}
				}
				break;
				case MOD_DMC:
				{
					// go for a new weapon
					int iWpt = WaypointFindRandomGoal(m_pEdict, -1, W_FL_WEAPON, &m_FailedGoals);

					if (iWpt != -1)
					{
						AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, nullptr, iWpt, -1));
					}
				}
				break;
				case MOD_WW:
				{
					//TODO: Might need to use Op4CTF code for capping [APG]RoboCop[CL]
					// go for a capture point
					int iWpt = WaypointFindRandomGoal(m_pEdict, -1, W_FL_IMPORTANT, &m_FailedGoals);

					bRoam = false;

					if (iWpt != -1)
					{
						// wait for 8 seconds or something for capture
						AddPriorityTask(CBotTask(BOT_TASK_WAIT, iNewScheduleId, nullptr, 0, RANDOM_FLOAT(8.0f, 12.0f)));
						AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, nullptr, iWpt, -1));
					}
				}
				break;
				case MOD_HL_DM:
				{
					// go for a new weapon
					int iWpt = WaypointFindRandomGoal(m_pEdict, -1, W_FL_WEAPON, &m_FailedGoals);

					if (iWpt != -1)
					{
						AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, nullptr, iWpt, -1));
					}
				}
				break;
				case MOD_BG:
				{
					// go for a capture point
					int iWpt = WaypointFindRandomGoal(m_pEdict, -1, W_FL_ENDLEVEL, &m_FailedGoals);

					bRoam = false;

					if (iWpt != -1)
					{
						// wait for 8 seconds or something for capture
						AddPriorityTask(CBotTask(BOT_TASK_WAIT, iNewScheduleId, nullptr, 0, RANDOM_FLOAT(8.0f, 12.0f)));
						AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, nullptr, iWpt, -1));
					}
				}
				break;
				case MOD_NS:
					// marine specific (go to a hive)
					if (IsMarine())
					{
						if (gBotGlobals.IsConfigSettingOn(BOT_CONFIG_ABNORMAL_GAME))
						{
							edict_t* pEnt = nullptr;

							while ((pEnt = UTIL_FindEntityByClassname(pEnt, "team_command")) != nullptr)
							{
								if (pEnt->v.team != pev->team)
									break;
							}

							if (pEnt)
							{
								int iWpt = WaypointLocations.NearestWaypoint(EntityOrigin(pEnt), REACHABLE_RANGE, -1, false);

								if (iWpt != -1)
								{
									AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, nullptr, iWpt, -1));
									break;
								}
							}
						}
						else
						{
							// find a random hive

							if (edict_t* pHive = BotFunc_FindRandomEntity("team_hive"))
							{
								int iWpt = WaypointLocations.NearestWaypoint(EntityOrigin(pHive), REACHABLE_RANGE, -1, false);

								if (iWpt != -1)
								{
									AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, nullptr, iWpt, -1));
								}
							}
						}
					}
					else if (IsAlien())  // go to marine spawn and bite some marine ass :P
					{
						if (gBotGlobals.IsConfigSettingOn(BOT_CONFIG_ABNORMAL_GAME))
						{
							edict_t* pEnt = nullptr;

							while ((pEnt = UTIL_FindEntityByClassname(pEnt, "team_hive")) != nullptr)
							{
								if (pEnt->v.team != pev->team)
									break;
							}

							if (pEnt)
							{
								int iWpt = WaypointLocations.NearestWaypoint(EntityOrigin(pEnt), REACHABLE_RANGE, -1, false);

								if (iWpt != -1)
								{
									AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, nullptr, iWpt, -1));
									break;
								}
							}
						}
						else if (gBotGlobals.m_pMarineStart && (!IsGorge() || gBotGlobals.IsCombatMap()) && RANDOM_LONG(0, 100) > 50)
						{
							// goto the marine start to fight some marines...!
							int iWpt = WaypointLocations.NearestWaypoint(EntityOrigin(gBotGlobals.m_pMarineStart), REACHABLE_RANGE, -1, false);

							if (iWpt != -1)
							{
								AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, nullptr, iWpt, -1));
								break;
							}
						}
					}

					break;
				default:
					break;
				}

				// Nothing else to do.... at all
				if (m_Tasks.NoTasksLeft())
				{
					// Can I make a squad..?
					bool bCanMakeSquad = !gBotGlobals.IsConfigSettingOn(BOT_CONFIG_DISABLE_BOT_SQUADS) && (m_fLookForSquadTime < gpGlobals->time &&
						//gBotGlobals.m_iCurrentMod != MOD_SVENCOOP &&
						gBotGlobals.m_iCurrentMod != MOD_RC &&
						gBotGlobals.m_iCurrentMod != MOD_RC2 &&
						gBotGlobals.m_iCurrentMod != MOD_BUMPERCARS &&
						gBotGlobals.m_iCurrentMod != MOD_NS &&
						gBotGlobals.m_iCurrentMod != MOD_DMC &&
						gBotGlobals.m_iCurrentMod != MOD_SI &&
						gBotGlobals.m_iCurrentMod != MOD_TS &&
						gBotGlobals.m_iCurrentMod != MOD_WW &&
						gBotGlobals.m_iCurrentMod != MOD_FLF &&
						gBotGlobals.m_iCurrentMod != MOD_GEARBOX &&
						gBotGlobals.m_iCurrentMod != MOD_HL_DM &&  // pure DM - no teams [APG]RoboCop[CL]
						gBotGlobals.m_iCurrentMod != MOD_AHL);     // AHL DM - teams may not exist [APG]RoboCop[CL]

					// Belt & braces: even in mods we allow above, never form squads when teamplay is off.
					// Without teamplay, UTIL_GetTeam returns 0 for everyone so the squad-search treats
					// the human player and rival bots as friends. [APG]RoboCop[CL]
					if (bCanMakeSquad && !gBotGlobals.m_bTeamPlay && !gBotGlobals.isMapType(NON_TS_TEAMPLAY))
						bCanMakeSquad = false;
					//gBotGlobals.m_iCurrentMod != MOD_TFC

				/*if ( gBotGlobals.IsMod(MOD_TFC) )
				{
				// assemble squad on civilian on hunted maps
				if ( gBotGlobals.IsMapType(
		}*/

		// if Natural Selction is the MOD..
					if (bCanMakeSquad && gBotGlobals.IsNS())
					{
						if (IsFade())
						{
							// fades with all abilities always attack
							if (pev->iuser4 & MASK_UPGRADE_11 &&
								pev->iuser4 & MASK_UPGRADE_13 &&
								pev->iuser4 & MASK_UPGRADE_15)
							{
								bCanMakeSquad = false;
							}
						}
						else
						{
							// onos' always attack
							// gorges always defend and build
							bCanMakeSquad = !IsOnos() && !IsGorge();
						}
					}

					if (bCanMakeSquad)
					{
						// Get bot to look for other players to group
						AddTask(CBotTask(BOT_TASK_ASSEMBLE_SQUAD, iNewScheduleId));
						m_fLookForSquadTime = gpGlobals->time + RANDOM_FLOAT(10.0f, 20.0f);
					}
					else
						AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, nullptr, -1, -1));
				}
			}
			// Check a remembered position
			else //if ( m_iEnemyPositions > 0 )
			{
				Vector vPos;
				CRememberPosition* position = m_vRememberedPositions.getNewest();
				vPos = position->getVector();
				Vector vSpottedOrigin = vPos;

				int iWpt = WaypointLocations.NearestWaypoint(vPos, REACHABLE_RANGE, -1);

				if (iWpt == -1)
				{
					vPos = position->getVisibleOrigin();
					iWpt = WaypointLocations.NearestWaypoint(vPos, REACHABLE_RANGE, -1);
				}

				if (iWpt != -1)
				{
					bool bNormal = true;
					// saw a sentry at this point
					// throw a gren at it from a safe point and attack
					if (position->hasFlags(BOT_REMEMBER_SENTRY))
					{
						//killSentry(position->getEntity());
						// Find nearest cover waypoint to vPOS and from vPOS location
						int iCoverWpt = WaypointLocations.GetCoverWaypoint(vPos, vPos, &m_FailedGoals);

						if (iCoverWpt != -1)
						{
							AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, nullptr, iCoverWpt, -1));
							AddTask(CBotTask(BOT_TASK_THROW_GRENADE, iNewScheduleId, nullptr, 0, 0, vPos));

							if (position->getEntity())
								AddTask(CBotTask(BOT_TASK_NORMAL_ATTACK, iNewScheduleId, position->getEntity()));

							bNormal = false;
						}
					}

					if (bNormal && !m_FailedGoals.IsMember(iWpt))
					{
						// find most recent spot

						if (vSpottedOrigin != vPos)
						{
							AddPriorityTask(CBotTask(BOT_TASK_WAIT_AND_FACE_VECTOR, iNewScheduleId, nullptr, 0, 1.0f, vSpottedOrigin));
						}

						AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, nullptr, iWpt, -1));

						m_bLookingForEnemy = true;

						///////// pre-lim
						/*if ( pev->playerclass == TFC_CLASS_ENGINEER )
						{
						AddTask(CBotTask(BOT_TASK_BUILD_SENTRY));
					}*/
					///////////
					}
				}

				/*
				// Look for a place where we saw an enemy last...
				int iWpt = WaypointLocations.NearestWaypoint(m_vEnemyPositions[iIndex].GetVector(),REACHABLE_RANGE,-1);
				int i = 0;

				  if ( iWpt != -1 )
				  {
				  if ( !m_FailedGoals.IsMember(iWpt) )
				  {
				  AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH,iNewScheduleId,NULL,iWpt,-1));
				  m_bLookingForEnemy = true;
				  }
				  }

					i = iIndex;

					  // Remove this position from the list so we dont
					  // keep returning to the same places
					  m_vEnemyPositions[i].SetVector(Vector(0,0,0));

						// so we dont go out bounds of array here
						m_iEnemyPositions--;

						  // moving them down a slot
						  while ( i < m_iEnemyPositions )
						  {
						  m_vEnemyPositions[i].SetVector(m_vEnemyPositions[i+1].GetVector());
						  i++;
						  }

							// free the rest
							while ( i < MAX_REMEMBER_POSITIONS )
				m_vEnemyPositions[i++].SetVector(Vector(0,0,0));*/
			}

			// totally lost now...
			if (m_Tasks.NoTasksLeft())
			{
				// go anywhere, i don't care!
				AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, nullptr, -1, -1));
			}

			if (m_bLookingForEnemy)
			{
				// Have a look for an enemy there since we are going to an enemy position
				AddTask(CBotTask(BOT_TASK_SEARCH_FOR_ENEMY, iNewScheduleId));

				if (gBotGlobals.IsNS())
				{
					if (IsMarine() && HasWeapon(static_cast<int>(NSWeapon::MINE)))
						AddTask(CBotTask(BOT_TASK_DEPLOY_MINES, iNewScheduleId, nullptr, 0, 0, Vector(0, 0, 0), 10.0f));
				}
				/*else if (gBotGlobals.IsMod(MOD_TFC))
				{
					if (!m_bPlacedPipes && pev->playerclass == TFC_CLASS_DEMOMAN)
					{
						AddTask(CBotTask(BOT_TASK_TFC_PLACE_PIPES, iNewScheduleId, NULL, 0, 0, vPos));
					}
				}*/
			}
		}

		if (IsGorge() && hasWeb())
			AddTask(CBotTask(BOT_TASK_WEB, iNewScheduleId)); // do a little webbing
	}
}

bool CBot::UpdateVisibles()
//
// Update the bots visible list with the entities it can see
//
{
	unsigned char* pvs;
	unsigned char* pas;

	Vector vOrigin;

	//
	// static variables for concurrency
	//

	static edict_t* pNearestBuildable = nullptr;
	static float fNearestBuildableDist = 0;

	// Lots of stuff for quick bot reactions

	static float fDistance = 0.0f;
	static float fNearestAvoidEntity = 0.0f;
	static float fPlayerAvoidDist = 0.0f;
	static bool bLookForBuildable = false;

	static edict_t* pNearestResourceFountain = nullptr;
	static float fNearestResourceFountainDist = 0.0f;

	static edict_t* pNearestBuildEdict = nullptr;
	static float fNearestBuildPositionDist = 0.0f;

	static int iToBuild = 0;
	static int iBestStructureToBuild = 0;
	static edict_t* pTeleporter = nullptr;
	//float fNearestTeleporter = 0.0f;

	//bool bIsTFC = gBotGlobals.IsMod(MOD_TFC);
	const bool bIsNS = gBotGlobals.IsNS();
	const bool bIsGorge = bIsNS && IsGorge();
	bool bSeeLeader = false;
	//edict_t* pNearestSentry = nullptr;
	//float fNearestSentry = 0;
	// dont go back to leader if checking out hive / structure
	const bool bNeedToFollowLeader = !m_Tasks.HasTask(BOT_TASK_FOLLOW_LEADER) && m_pSquadLeader &&
		!m_Tasks.HasSchedule(BOT_SCHED_NS_CHECK_HIVE) &&
		!m_Tasks.HasSchedule(BOT_SCHED_NS_CHECK_STRUCTURE);

	static edict_t* pNearestHive = nullptr;
	static float fNearestHiveDist = 0;
	int iNeededmetal = 0;

	// used for setting up engine visibility
	pvs = nullptr;
	pas = nullptr;

	bool bWorkEnemyCosts = false;

	// initialise

	// only build if not currently trying to build
	// [update each time]
	bLookForBuildable = !m_Tasks.HasSchedule(BOT_SCHED_BUILD) &&
		(
			(bIsGorge || IsMarine()) && gBotGlobals.IsNS()
			&& m_fLookForBuildableTime < gpGlobals->time);

	// Trying to do a bit of the list each frame so keep info until we've
	// searched everything...

	// Bot restarting visible check from beginning of entity list
	if (m_iVisUpdateRevs == 0)
	{
		// free all the objects in the current visible list.
		//m_stBotVisibles.Destroy();
		m_iVisUpdateRevs = 1; // start from 1
		fDistance = 0.0f;
		m_pAvoidEntity = nullptr;

		fPlayerAvoidDist = pev->size.Length2D() * 3;

		// Remove conditions related to seeing.
		RemoveCondition(BOT_CONDITION_SEE_ENEMY);
		RemoveCondition(BOT_CONDITION_SEE_ENEMY_HEAD);

		pNearestBuildable = nullptr;
		fNearestBuildableDist = 0.0f;

		pNearestResourceFountain = nullptr;
		fNearestResourceFountainDist = 0.0f;

		pNearestBuildEdict = nullptr;
		fNearestBuildPositionDist = 0.0f;

		pNearestHive = nullptr;
		fNearestHiveDist = 0.0f;

		pTeleporter = nullptr;

		iToBuild = 0;
		iBestStructureToBuild = 0;

		if (bLookForBuildable)
			m_fLookForBuildableTime = gpGlobals->time + 1.0f;

		TraceResult tr;

		UTIL_MakeVectors(pev->v_angle);

		const Vector v_src = GetGunPosition();

		UTIL_TraceLine(v_src, v_src + gpGlobals->v_forward * 768, dont_ignore_monsters, dont_ignore_glass, m_pEdict, &tr);

		m_fDistanceFromWall = (tr.vecEndPos - v_src).Length();

		bWorkEnemyCosts = true;

		clearEnemyCosts();
	}

	m_CurrentTask = m_Tasks.CurrentTask();

	if (bIsNS)
	{
		// If NS, is a marine and standing on an infantry portal, move
		// out of its way, marines will spawn here...
		if (IsMarine() && pev->groundentity)
		{
			if (pev->groundentity->v.iuser3 == AVH_USER3_INFANTRYPORTAL)
				m_pAvoidEntity = pev->groundentity;
		}
	}

	// Setup the bots visibility, for quick vis checking
	(*gFunctionTable.pfnSetupVisibility)(nullptr, m_pEdict, &pvs, &pas);

	// the maximum entity index we will look at this run
	int iMax = m_iVisUpdateRevs + m_Profile.m_iVisionRevs;//gBotGlobals.m_iMaxVisUpdateRevs;

	// if it's bigger than the max allowed then cap it.
	iMax = std::min(iMax, gpGlobals->maxEntities);

	// quick access to pev
	bool bFinished = false;
	//return true;

	CRememberPosition* pos = m_vRememberedPositions.positionNearest(m_vGoalOrigin.GetVector(), pev->origin);

	if (pos != nullptr)
	{
		// quick visible checking
		//pvs = ENGINE_SET_PVS ( (float *)&(pos->getVector()) ); // No longer required? [APG]RoboCop[CL]

		if (ENGINE_CHECK_VISIBILITY(m_pEdict, pvs))
		{
			m_vNearestRememberPoint.SetVector(pos->getVector());
			m_bNearestRememberPointVisible = true;
		}

		//m_bNearestRememberPointVisible = false;
	}
	else
	{
		m_bNearestRememberPointVisible = false;
	}

	// Players are checked on every vision update. The rolling sweep only reached each entity
	// about once every five updates, so bots walked past enemies in plain view - [APG]RoboCop[CL]
	const int iNumPlayers = gpGlobals->maxClients;
	const int iChunkStart = std::max(m_iVisUpdateRevs, iNumPlayers + 1);
	const int iChunkCount = std::max(0, iMax - iChunkStart + 1);

	// search through the entities we want
	for (int iStep = 0; iStep < iNumPlayers + iChunkCount; iStep++)
	{
		const int i = iStep < iNumPlayers ? iStep + 1 : iChunkStart + (iStep - iNumPlayers);

		edict_t* pEntity = INDEXENT(i);

		if (!pEntity)
		{
			m_pVisibles->setVisible(i, false);
			continue;
		}
		if (pEntity->free)
		{
			m_pVisibles->setVisible(i, false);
			continue;
		}

		if (FNullEnt(pEntity))
		{
			m_pVisibles->setVisible(i, false);
			continue;
		}
		// it's invisible?
		if (pEntity->v.effects & EF_NODRAW)
		{
			m_pVisibles->setVisible(i, false);
			continue;
		}

		vOrigin = EntityOrigin(pEntity);

		fDistance = DistanceFrom(vOrigin);

		if (fDistance > BOT_VIEW_DISTANCE)
		{
			m_pVisibles->setVisible(i, false);
			continue;
		}

		bool bCheckInFOV = true;

		if (bIsGorge)
		{
			// make gorges always see hive
			bCheckInFOV = pEntity->v.iuser3 != AVH_USER3_HIVE;
		}
		else if (bIsNS && pEntity->v.iuser3 == AVH_USER3_BREAKABLE)
			bCheckInFOV = false;

		if (bCheckInFOV)
		{
			// use FInViewCone to check if the object in the view cone
			if (!FInViewCone(&vOrigin))
			{
				m_pVisibles->setVisible(i, false);
				continue;
			}
		}

		// quick visible checking
		pvs = ENGINE_SET_PVS(reinterpret_cast<float*>(&vOrigin));

		if (!ENGINE_CHECK_VISIBILITY(m_pEdict, pvs))
		{
			m_pVisibles->setVisible(i, false);
			continue;
		}

		// Use the bots vision to advantage
		// and add the structures it sees in NS to the hivemind
		if (bIsNS && EntityIsAlienStruct(pEntity))
			gBotGlobals.m_HiveMind.AddStructure(pEntity, i);

		// finally run a traceline
		if (!FVisible(pEntity))
		{
			m_pVisibles->setVisible(i, false);
			continue;
		}

		// I see my enemy
		if (pEntity == m_pEnemy)
		{
			// update the condition
			UpdateCondition(BOT_CONDITION_SEE_ENEMY);
		}

		if ((!m_pAvoidEntity || fDistance < fNearestAvoidEntity) && !(m_iCurrentWaypointFlags & W_FL_JUMP))
		{
			if (CanAvoid(pEntity, fDistance, fPlayerAvoidDist) && m_fAvoidTime < gpGlobals->time)
			{
				fNearestAvoidEntity = fDistance;
				// something to avoid walking into
				m_pAvoidEntity = pEntity;
			}
		}

		// Only search for things to do in this function if bot already has a task
		// if it doesnt have a task it will check when tasks are empty anyway
		if (m_CurrentTask && bLookForBuildable)
		{
			// update entity pev in here, not used elsewhere
			const entvars_t* pEntitypev = &pEntity->v;

			if (CanBuild(pEntity, &iNeededmetal))
			{
				if (!pNearestBuildable || fDistance < fNearestBuildableDist)
				{
					fNearestBuildableDist = fDistance;
					pNearestBuildable = pEntity;
				}
			}
			// don't build in combat map, man
			else if (bIsGorge && !gBotGlobals.IsCombatMap())
			{
				// Check buildings I see
				if (m_fNextBuildTime < gpGlobals->time && (!pNearestBuildEdict || fDistance < fNearestBuildPositionDist))
				{
					iToBuild = BotFunc_GetStructureForGorgeBuild(pev, &pEntity->v);

					if (iToBuild)
					{
						iBestStructureToBuild = iToBuild;
						pNearestBuildEdict = pEntity;
						fNearestBuildPositionDist = fDistance;
					}
				}

				if (pEntitypev->iuser3 == AVH_USER3_HIVE && (!pNearestHive || fDistance < fNearestHiveDist))
				{
					pNearestHive = pEntity;
					fNearestHiveDist = fDistance;
				}

				if (pEntity->v.iuser3 == AVH_USER3_FUNC_RESOURCE && (!pNearestResourceFountain || fDistance < fNearestResourceFountainDist))
				{
					if (!HasVisitedResourceTower(pEntity))
					{
						pNearestResourceFountain = pEntity;
						fNearestResourceFountainDist = fDistance;
					}
				}
			}
			else if (IsMarine() && !gBotGlobals.IsCombatMap() && gBotGlobals.IsConfigSettingOn(BOT_CONFIG_WAIT_AT_RESOURCES))
			{
				if (pEntity->v.iuser3 == AVH_USER3_FUNC_RESOURCE && (!pNearestResourceFountain || fDistance < fNearestResourceFountainDist))
				{
					pNearestResourceFountain = pEntity;
					fNearestResourceFountainDist = fDistance;
				}
			}
		}

		/*if (bIsTFC)
		{
			// if I see the flag then pick it up.
			if (gBotGlobals.TFC_IsAvailableFlag(pEntity, pev->team))
			{
				m_seenFlagPos.SetVector(EntityOrigin(pEntity));

				if (!m_Tasks.HasSchedule(BOT_SCHED_PICKUP_FLAG))
				{
					int iScheduleId = m_Tasks.GetNewScheduleId();

					AddPriorityTask(CBotTask(BOT_TASK_PICKUP_ITEM, iScheduleId, pEntity));
					AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iScheduleId, pEntity));

					m_Tasks.GiveSchedIdDescription(iScheduleId, BOT_SCHED_PICKUP_FLAG);
					m_Tasks.SetTimeToCompleteSchedule(iScheduleId, RANDOM_FLOAT(15.0, 30.0));
				}
			}
			else if (!m_bHasFlag && std::strcmp(STRING(pEntity->v.classname), "building_teleporter") == 0 && !m_Tasks.HasTask(BOT_TASK_USE_TELEPORTER))
			{
				if (pEntity->v.iuser1 == 1 && pEntity->v.euser1)
				{
					if (DistanceFrom(pEntity->v.origin) < DistanceFrom(pEntity->v.euser1->v.origin))
					{
						if (!m_vGoalOrigin.IsVectorSet() || (pEntity->v.euser1->v.origin - m_vGoalOrigin.GetVector()).Length() + 256.0 < (pev->origin - m_vGoalOrigin.GetVector()).Length())
						{
							if (!pTeleporter || fDistance < fNearestTeleporter)
							{
								if (!hasUsedTeleporter(pTeleporter))
								{
									if (!UTIL_PlayerStandingOnEntity(pTeleporter, m_iTeam, m_pEdict))
									{
										if (pev->team == gBotGlobals.TFC_getTeamViaColorMap(pEntity))
										{
											fNearestTeleporter = fDistance;
											pTeleporter = pEntity;
										}
									}
								}
							}
						}
					}
				}
			}

			if (pev->playerclass != TFC_CLASS_ENGINEER)
			{
				if (gBotGlobals.TFC_getTeamViaColorMap(pEntity) == pev->team) || ((pev->playerclass == TFC_CLASS_SPY) && m_bIsDisguised ) )
				{
					if (FStrEq(STRING(pEntity->v.classname), "building_sentrygun_base"))
					{
						if (!pNearestSentry || fDistance < fNearestSentry)
						{
							pNearestSentry = pEntity;
							fNearestSentry = fDistance;
						}
					}
				}
			}
		}*/

		// Update the fact that I saw my squad leader
		if (!bSeeLeader && m_pSquadLeader == pEntity)
			bSeeLeader = true;

		m_pVisibles->setVisible(i, true);

		//m_stBotVisibles.Push(pEntity);

		if (bWorkEnemyCosts)
			workEnemyCosts(pEntity, vOrigin, fDistance);
	}

	// Update the start of the entitiy list check for next run
	if (iMax >= gpGlobals->maxEntities)
	{
		m_iVisUpdateRevs = 0;
		bFinished = true;
	}
	else
		m_iVisUpdateRevs = iMax + 1;

	//int iNumResourceTowers = UTIL_CountEntities("alienresourcetower");

	// possible tasks we found by seeing stuff
	if (bLookForBuildable && !gBotGlobals.IsCombatMap())
	{
		if (gBotGlobals.IsNS())
		{
			CActionUtilities actions;

			const int iNumResourceFountains = UTIL_CountEntities("func_resource");
			const int iNumAlienResourceTowers = UTIL_CountEntities("alienresourcetower");

			float fNumResourceTowers = 1.0f;

			if (iNumResourceFountains > 0)
				fNumResourceTowers = 1.0f - static_cast<float>(iNumAlienResourceTowers) / static_cast<float>(iNumResourceFountains);

			/*
			gBotGlobals.m_fHiveImportance = 1.0f;
			gBotGlobals.m_fResTowerImportance = 0.7f;
			gBotGlobals.m_fHealingImportance = 0.75f;
			gBotGlobals.m_fStructureBuildingImportance = 0.4f;
			gBotGlobals.m_fRefillStructureImportance = 0.5f;
			*/
			//-au1

			float fHiveResources = static_cast<float>(m_iResources) / NS_HIVE_RESOURCES;
			float fStructResources = static_cast<float>(m_iResources) / (NS_DEFENSE_CHAMBER_RESOURCES * 2);
			float fResTowerResources = static_cast<float>(m_iResources) / NS_RESOURCE_TOWER_RESOURCES;
			float fBuildableHealth = 0.0f;

			fStructResources = std::min(fStructResources, 1.0f);

			fStructResources *= gBotGlobals.m_fStructureBuildingImportance;//0.4f;

			fResTowerResources = std::min(fResTowerResources, 1.0f);

			fResTowerResources *= fNumResourceTowers * gBotGlobals.m_fResTowerImportance;//0.6;//0.75f;

			fHiveResources = std::min(fHiveResources, 1.0f);

			fHiveResources *= gBotGlobals.m_fHiveImportance;

			if (pNearestBuildable)
				fBuildableHealth = 1.0f - pNearestBuildable->v.fuser1 / 1000;

			fBuildableHealth *= gBotGlobals.m_fRefillStructureImportance;

			actions.add(BOT_CAN_BUILD_HIVE, iNumAlienResourceTowers && !gBotGlobals.IsCombatMap() && bIsGorge && pNearestHive && UTIL_CanBuildHive(&pNearestHive->v), fHiveResources);
			actions.add(BOT_CAN_REFILL_STRUCT, !gBotGlobals.IsCombatMap() && pNearestBuildable != nullptr, fBuildableHealth);
			actions.add(BOT_CAN_BUILD_STRUCT, iNumAlienResourceTowers && !gBotGlobals.IsCombatMap() && bIsGorge && iBestStructureToBuild, fStructResources);
			actions.add(BOT_CAN_BUILD_RESOURCE, !gBotGlobals.IsCombatMap() && bIsGorge && pNearestResourceFountain, fResTowerResources);

			const eCanDoStuff action = actions.getBestAction();
			/*
						dataUnconstArray<eCanDoStuff> iThingsICanDo;

						if ( bIsGorge && pNearestHive )
						{
							if ( UTIL_CanBuildHive(&pNearestHive->v) )
							{
								iThingsICanDo.Add(BOT_CAN_BUILD_HIVE);
							}
							//see if hive is undefended...
						}

						if ( pNearestBuildable )
						{
							iThingsICanDo.Add(BOT_CAN_REFILL_STRUCT);
							//m_Tasks.SetTimeToCompleteSchedule(iNewScheduleId,60.0);
						}
						else if ( bIsGorge )
						{
							//			if ( iNumResourceTowers >= 2 )
							//			{
							if ( iBestStructureToBuild != 0 )
							{
								iThingsICanDo.Add(BOT_CAN_BUILD_STRUCT);
							}
							//			}

							if ( pNearestResourceFountain )
							{
								if ( !UTIL_FuncResourceIsOccupied(pNearestResourceFountain) )
								{
									iThingsICanDo.Add(BOT_CAN_BUILD_RESOURCE);
								}
							}
						}

						if ( !iThingsICanDo.IsEmpty() )
						{*/
			const int iNewScheduleId = m_Tasks.GetNewScheduleId();

			switch (action)// iThingsICanDo.Random() )
			{
			case BOT_CAN_BUILD_HIVE:
				AddTask(CBotTask(BOT_TASK_WAIT_FOR_RESOURCES, iNewScheduleId, nullptr, NS_HIVE_RESOURCES));
				AddTask(CBotTask(BOT_TASK_BUILD_ALIEN_STRUCTURE, iNewScheduleId, pNearestHive, ALIEN_BUILD_HIVE));

				m_Tasks.GiveSchedIdDescription(iNewScheduleId, BOT_SCHED_BUILD);
				m_Tasks.SetTimeToCompleteSchedule(iNewScheduleId, RANDOM_FLOAT(55.0f, 65.0f));
				break;
			case BOT_CAN_BUILD_RESOURCE:
				AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestResourceFountain, NS_RESOURCE_TOWER_RESOURCES));
				AddTask(CBotTask(BOT_TASK_WAIT_FOR_RESOURCES, iNewScheduleId, nullptr, NS_RESOURCE_TOWER_RESOURCES));
				AddTask(CBotTask(BOT_TASK_BUILD_ALIEN_STRUCTURE, iNewScheduleId, pNearestResourceFountain, ALIEN_BUILD_RESOURCES));

				m_Tasks.GiveSchedIdDescription(iNewScheduleId, BOT_SCHED_BUILD);
				break;
			case BOT_CAN_REFILL_STRUCT: // already built but needs health
				m_Tasks.AddTaskToFront(CBotTask(BOT_TASK_BUILD, iNewScheduleId, pNearestBuildable));
				m_Tasks.AddTaskToFront(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestBuildable));
				m_Tasks.GiveSchedIdDescription(iNewScheduleId, BOT_SCHED_BUILD);
				break;
			case BOT_CAN_BUILD_STRUCT:
				if (fNearestBuildPositionDist < 85) // too close
				{
					// avoid the object first
					AddPriorityTask(CBotTask(BOT_TASK_AVOID_OBJECT, iNewScheduleId, pNearestBuildEdict, 0, 2.0f));
				}

				AddPriorityTask(CBotTask(BOT_TASK_BUILD_ALIEN_STRUCTURE, iNewScheduleId, nullptr, iBestStructureToBuild));

				switch (iBestStructureToBuild)
				{
				case ALIEN_BUILD_OFFENSE_CHAMBER:
					AddPriorityTask(CBotTask(BOT_TASK_WAIT_FOR_RESOURCES, iNewScheduleId, nullptr, NS_OFFENSE_CHAMBER_RESOURCES));
					break;
				case ALIEN_BUILD_DEFENSE_CHAMBER:
					AddPriorityTask(CBotTask(BOT_TASK_WAIT_FOR_RESOURCES, iNewScheduleId, nullptr, NS_DEFENSE_CHAMBER_RESOURCES));
					break;
				case ALIEN_BUILD_SENSORY_CHAMBER:
					AddPriorityTask(CBotTask(BOT_TASK_WAIT_FOR_RESOURCES, iNewScheduleId, nullptr, NS_SENSORY_CHAMBER_RESOURCES));
					break;
				case ALIEN_BUILD_MOVEMENT_CHAMBER:
					AddPriorityTask(CBotTask(BOT_TASK_WAIT_FOR_RESOURCES, iNewScheduleId, nullptr, NS_MOVEMENT_CHAMBER_RESOURCES));
				}

				m_Tasks.GiveSchedIdDescription(iNewScheduleId, BOT_SCHED_BUILD);
				m_Tasks.SetTimeToCompleteSchedule(iNewScheduleId, RANDOM_FLOAT(55.0f, 65.0f));
				break;
			default:
				if (!EntityIsCommander(nullptr) && pNearestResourceFountain && IsMarine() && !gBotGlobals.IsCombatMap() && gBotGlobals.IsConfigSettingOn(BOT_CONFIG_WAIT_AT_RESOURCES))
				{
					if (!UTIL_FuncResourceIsOccupied(pNearestResourceFountain) && !m_Tasks.HasTask(BOT_TASK_WAIT_FOR_RESOURCE_TOWER_BUILD))
					{
						//AddPriorityTask(CBotTask(BOT_TASK_IMPULSE,iNewScheduleId,NULL,(int)ORDER_REQUEST));
						AddPriorityTask(CBotTask(BOT_TASK_WAIT_FOR_RESOURCE_TOWER_BUILD, iNewScheduleId, pNearestResourceFountain));
						AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestResourceFountain));
					}
				}
			}
			/*	}

				// Free memory used
				iThingsICanDo.Clear();*/
		}
		/*else if (gBotGlobals.IsMod(MOD_TFC))
		{
			if (!m_bHasFlag && pev->playerclass == TFC_CLASS_ENGINEER)
			{
				if (pNearestBuildable && !m_Tasks.HasTask(BOT_TASK_TFC_REPAIR_BUILDABLE))
				{
					int iNewScheduleId = m_Tasks.GetNewScheduleId();

					AddPriorityTask(CBotTask(BOT_TASK_TFC_REPAIR_BUILDABLE, iNewScheduleId, pNearestBuildable));
					AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestBuildable));

					CBotWeapon* pSpanner = m_Weapons.GetWeapon(TF_WEAPON_SPANNER);

					if (pSpanner && pSpanner->PrimaryAmmo() < iNeededmetal)
						NeedMetal(false, true, iNewScheduleId);
				}
			}
		}*/
	}

	// Ohh... can I see my squad leader and I lost sight of him earlier
	// begin to follow him again.
	if (bSeeLeader && bNeedToFollowLeader)
	{
		// make sure he didn't suddenly turn against him
		if (!IsEnemy(m_pSquadLeader))
		{
			AddPriorityTask(CBotTask(BOT_TASK_FOLLOW_LEADER, m_Tasks.GetNewScheduleId(), m_pSquadLeader));

			// re-say "in position" when he gets back in position of the squad
			m_bSaidInPosition = false;
		}
	}

	if (pTeleporter)
	{
		const int iSched = m_Tasks.GetNewScheduleId();

		AddPriorityTask(CBotTask(BOT_TASK_USE_TELEPORTER, iSched, pTeleporter->v.euser1, reinterpret_cast<int>(pTeleporter), 0,
			pTeleporter->v.origin));
		AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iSched, pTeleporter));

		m_Tasks.SetTimeToCompleteSchedule(iSched, 15.0f);
	}

	/*if (pNearestSentry && !m_Tasks.HasTask(BOT_TASK_TFC_DISCARD))
	{
		AddPriorityTask(CBotTask(BOT_TASK_TFC_DISCARD, 0, nullptr, 0, 0, pNearestSentry->v.origin));
	}*/

	return bFinished;
}

bool CBot::CanAvoid(edict_t* pEntity, const float fDistanceToEntity, const float fAvoidDistance) const
// return
{
	char* szClassname;

	assert(pEntity != NULL);

	// if the bot is walking along a func_wall or something, ignore it.
	if (pev->groundentity == pEntity)
		return false;

	// Reliability checking...
	if (pEntity == nullptr)
		return false;
	// dont avoid yourself!
	if (pEntity == m_pEdict)
		return false;
	// cant see it...
	if (pEntity->v.effects & EF_NODRAW)
		return false;
	if (m_stSquad)
	{
		// dont avoid squad members
		if (m_stSquad->IsMember(pEntity))
		{
			return false;
		}
	}
	if (pEntity == m_pEnemy && m_pCurrentWeapon && m_pCurrentWeapon->IsMelee())
	{
		// trying to melee an enemy (Don't avoid, I want to hit it, man!)
		return false;
	}

	szClassname = const_cast<char*>(STRING(pEntity->v.classname));

	//bool bIsSvenCoop = gBotGlobals.IsMod(MOD_SVENCOOP);
	// check for grenades.

	if (gBotGlobals.IsMod(MOD_HL_DM))
	{
		//	if ( bIsSvenCoop )
		//	{
				//if ( pEntity->v.movetype != MOVETYPE_WALK ) // ? ?why was this here?
				//{
				//bool bAvoid = true;

				// NOT a weapon or ammo (strncmp will return -1 or 1)... save time!
		if (std::strncmp(szClassname, "weapon_", 7) != 0 &&
			std::strncmp(szClassname, "ammo_", 5) != 0)
		{
			// oh crap, a grenade!
			if (UTIL_IsGrenadeRocket(pEntity))//std::strstr(szClassname,"grenade") != NULL )
			{
				if (fDistanceToEntity > 512.0f)
					return false;

				TraceResult tr;

				UTIL_TraceLine(pEntity->v.origin, pEntity->v.origin + pEntity->v.velocity * 3 - Vector(0, 0, 200), ignore_monsters, dont_ignore_glass, m_pEdict, &tr);

				if (DistanceFrom(tr.vecEndPos) < EXPLODE_RADIUS)
				{
					if (/*bIsSvenCoop &&*/pEntity->v.owner)
					{
						// Dont avoid a grenade if a player threw it (doesnt work?!)
						return pEntity->v.owner == m_pEdict || !(pEntity->v.owner->v.flags & FL_CLIENT);
					}
				}

				return true;
			}
		}
		//}
	//}

	// NOT a weapon or ammo (strncmp will return -1 or 1)
		if (std::strncmp(szClassname, "rpg_rocket", 10) != 0)
		{
			if (BotFunc_EntityIsMoving(&pEntity->v))
			{
				// rocket coming this way?
				if (DistanceFrom(pEntity->v.origin + pEntity->v.velocity * DistanceFromEdict(pEntity)) < EXPLODE_RADIUS)
				{
					if (/*bIsSvenCoop &&*/ pEntity->v.owner)
					{
						// Dont avoid a grenade if a player threw it (doesnt work?!)
						return (pEntity->v.owner->v.flags & FL_CLIENT) != FL_CLIENT;
					}

					return true;
				}
			}
		}
		//}
	}
	// Too far from me
	if (fDistanceToEntity > fAvoidDistance)
		return false;

	// dont avoid on a ladder
	if (IsOnLadder())
		return false;
	if (m_iCurrentWaypointFlags & W_FL_LADDER)
		return false;

	if (m_CurrentTask)
	{
		if (pEntity == m_CurrentTask->TaskEdict())
			return false;
	}

	// MOD specific...

	// bumper cars stuff atm.
	switch (gBotGlobals.m_iCurrentMod)
	{
	case MOD_BUMPERCARS:
	{
		// hurts and crashes.. TRY to avoid them
		if (std::strncmp("trigger_", szClassname, 8) == 0)
		{
			// if classname is "crash" or "hurt"...
			if (std::strcmp("crash", &szClassname[8]) == 0 ||
				std::strcmp("hurt", &szClassname[8]) == 0) {
				return true;
			}
		}
	}
	break;
	case MOD_TS:
		/*case MOD_TFC:
		{
			if (UTIL_IsGrenadeRocket(pEntity))//std::strstr(szClassname,"grenade") )
				return true;
		}
		break;*/
	default:
		break;
	}

	//  is the entity solid or not?
	if (pEntity->v.solid == SOLID_NOT)
		return false;
	// not solid again, can walk through it
	if (pEntity->v.solid == SOLID_TRIGGER)
		return false;

	if (std::strncmp(szClassname, "func_door", 9) == 0)
		return false; // we want to walk INTO doors

	if (pEntity->v.flags & FL_WORLDBRUSH)
	{
		if (m_iCurrentWaypointIndex != -1)
		{
			if (WaypointDistance(EntityOrigin(pEntity), m_iCurrentWaypointIndex) < 100)
			{
				return false;
			}
		}

		const Vector vEntOrigin = EntityOrigin(pEntity);
		// only if in front of me
		return DotProductFromOrigin(&vEntOrigin) > 0.9f;
	}

	return true;
}

void CBot::BotSquadLeaderThink()
// what does a bot want to do when leading
// a squad.. hmm.
{
	if (m_CurrentTask)
	{
		// get task
		switch (m_CurrentTask->Task())
		{
			// listening to sound
		case BOT_TASK_LISTEN_TO_SOUND:
		{
			edict_t* pEntity = m_CurrentTask->TaskEdict();

			if (pEntity && IsEnemy(pEntity))
			{
				// go stealth
				m_stSquad->ChangeFormation(SQUAD_FORM_VEE);
				//m_stSquad->SetCombatType(COMBAT_STEALTH);
			}
		}
		break;
		default:
			break;
		}
	}
	return;
}
/*
float CBot :: timeToPositionCrossHair ( Vector vTarget )
{
	float a;
	float b;
	float A;
	float W;

	UTIL_MakeVectors(pev->v_angle);

	Vector ideal_aim = vTarget - GetGunPosition();

	Vector angles = UTIL_VecToAngles(ideal_aim);

	UTIL_MakeVectors();

	a = m_fReactionTime;
	b = 0.96;
	A = Length2D()

	float MT = a + (b*log((2*A)/W));

	return MT;
}*/

Vector CBot::GetAimVector(const edict_t* pBotEnemy)
//
// Get the vector we want to aim at to attack the enemy
//
{
	Vector vEnemyOrigin;

	if (/*gBotGlobals.IsMod(MOD_SVENCOOP) &&*/ gBotGlobals.IsMod(MOD_GEARBOX) && pBotEnemy->v.flags & FL_MONSTER)
	{
		// shoot cockpit of the osprey

		//if (HasCondition(BOT_CONDITION_ENEMY_IS_OSPREY))
		//	vEnemyOrigin = pBotEnemy->v.origin + pBotEnemy->v.view_ofs;

		if (!HasCondition(BOT_CONDITION_SEE_ENEMY_BODY) && HasCondition(BOT_CONDITION_SEE_ENEMY_HEAD))
			vEnemyOrigin = pBotEnemy->v.origin + pBotEnemy->v.view_ofs;
		else if (HasCondition(BOT_CONDITION_SEE_ENEMY_HEAD))
		{
			vEnemyOrigin = pBotEnemy->v.origin + pBotEnemy->v.view_ofs;
			vEnemyOrigin.z -= pBotEnemy->v.size.z * 0.1f;
		}
		else
			vEnemyOrigin = pBotEnemy->v.origin + pBotEnemy->v.view_ofs / 2;

		if (IsCurrentWeapon(static_cast<int>(GearboxWeapon::RPG)))
		{
			UTIL_MakeVectors(pev->v_angle);

			vEnemyOrigin = vEnemyOrigin + pBotEnemy->v.velocity / 2 + gpGlobals->v_forward * RANDOM_FLOAT(0, 16);
		}
	}
	/*else if (gBotGlobals.IsMod(MOD_TFC) && (pev->playerclass == TFC_CLASS_SOLDIER && IsCurrentWeapon(TF_WEAPON_RPG) || pev->playerclass == TFC_CLASS_PYRO && IsCurrentWeapon(TF_WEAPON_IC) || pev->playerclass == TFC_CLASS_DEMOMAN && IsCurrentWeapon(TF_WEAPON_GL)))
	{
		vEnemyOrigin = pBotEnemy->v.origin - Vector(0, 0, pBotEnemy->v.size.z / 4);
		vEnemyOrigin = vEnemyOrigin + pBotEnemy->v.velocity / 2;//( (DistanceFromEdict(pBotEnemy)/RANDOM_FLOAT(400.0,500.0))*(pBotEnemy->v.velocity));
	}*/
	else
	{
		vEnemyOrigin = EntityOrigin(pBotEnemy);
	}

	switch (gBotGlobals.m_iCurrentMod)
	{
		//case MOD_TFC:
		//	break;
		//case MOD_SVENCOOP:
	case MOD_RC:
	case MOD_RC2:
		if (m_pCurrentWeapon)
		{
			if (m_pCurrentWeapon->GetID() == VALVE_WEAPON_HANDGRENADE)
			{
				const float zComp = (vEnemyOrigin.z - pev->origin.z) / 2;
				vEnemyOrigin = EntityOrigin(pBotEnemy);
				vEnemyOrigin = vEnemyOrigin + (vEnemyOrigin - pev->origin).Length() / 320 * pBotEnemy->v.velocity;
				vEnemyOrigin.z += zComp;

				// higher than jump distance
				// jump to throw grenade higher
				if (zComp > MAX_JUMP_HEIGHT)
				{
					Jump();
				}
			}
		}
		break;
	case MOD_DMC:
		if (m_pCurrentWeapon)
		{
			// aim at feet
			if (m_pCurrentWeapon->GetID() == static_cast<int>(DMCWeapon::ROCKET1))
			{
				TraceResult tr;

				const float fFootZ = vEnemyOrigin.z - pBotEnemy->v.size.z / 2 + 1.0f;

				UTIL_TraceLine(GetGunPosition(), Vector(vEnemyOrigin.x, vEnemyOrigin.y, fFootZ), ignore_monsters, m_pEdict, &tr);

				if (tr.flFraction >= 1.0f)
					vEnemyOrigin.z = fFootZ;
			}
		}
		break;
	case MOD_NS:
		break;
	default:
		break;
	}

	// time to update aim offset
	if (m_fGetAimVectorTime < gpGlobals->time)
	{
		float fSpeed;

		// Store the enemy details, instead of working them out each time
		// Get bot's reputation with this guy...

		if (m_pEnemyRep == nullptr) // Isn't a player (monster or breakable...)
		{
			// Aim factor dependant on skill
			m_fAimFactor = static_cast<float>(MAX_BOT_SKILL) - static_cast<float>(m_Profile.m_iSkill);
			// get a 0 to 1 representation factor.
			m_fAimFactor /= MAX_BOT_SKILL;

			fSpeed = 0.5f;
		}
		else
		{
			const int iRep = m_pEnemyRep->CurrentRep();
			// Aim factor dependant on skill and reputation.
			m_fAimFactor = static_cast<float>(MAX_BOT_SKILL) - static_cast<float>(m_Profile.m_iSkill) + static_cast<float>(BOT_MAX_REP - iRep);
			// get a 0 to 1 representation factor.
			m_fAimFactor /= MAX_BOT_SKILL + BOT_MAX_REP;

			fSpeed = static_cast<float>(iRep) / BOT_MAX_REP;

			if (fSpeed == 0.0f)
				fSpeed = 0.1f;
		}

		const Vector vEnemyFactors = pBotEnemy->v.size / 2 + pBotEnemy->v.velocity;

		// snipers better aim,
		//if (gBotGlobals.IsMod(MOD_TFC) && pev->playerclass == TFC_CLASS_SNIPER)
		//	vEnemyFactors = vEnemyFactors / 3;

		m_fAimFactor *= 1 - m_Profile.m_fAimSkill;

		const float fleX = m_fAimFactor * vEnemyFactors.x;
		const float fleY = m_fAimFactor * vEnemyFactors.y;
		const float fleZ = m_fAimFactor * vEnemyFactors.z;

		const float flX = RANDOM_FLOAT(-fleX, fleX);
		const float flY = RANDOM_FLOAT(-fleY, fleY);
		const float flZ = RANDOM_FLOAT(-fleZ, fleZ);

		m_vOffsetVector = Vector(flX, flY, flZ);

		if (m_bZoom)
			m_vOffsetVector = m_vOffsetVector * 0.5f;

		// Wait another while before picking up a new offset vector
		m_fGetAimVectorTime = gpGlobals->time + RANDOM_FLOAT(m_Profile.m_fAimTime - 0.2f, m_Profile.m_fAimTime + 0.2f) * fSpeed;
	}

	return vEnemyOrigin + m_vOffsetVector;
}

float CBot::DistanceFrom(const Vector& vOrigin, const bool twoD) const
{
	// get distance from origin

	if (twoD) // 2 d distance (x and y) only?
		return (vOrigin - GetGunPosition()).Length2D();

	return (vOrigin - GetGunPosition()).Length();
}

edict_t* CBot::BotCheckForWeldables()
{
	constexpr float MAX_WELDABLE_DISTANCE = 80.0f;
	edict_t* pWeldable = nullptr;

	// Iterate through all entities of type "func_weldable"
	while ((pWeldable = UTIL_FindEntityByClassname(pWeldable, "func_weldable")) != nullptr)
	{
		// Check if the weldable is damaged and visible
		if (pWeldable->v.health <= 0 || pWeldable->v.health >= pWeldable->v.max_health)
		{
			continue; // Skip invalid weldables
		}

		if (!FVisible(pWeldable))
		{
			continue; // Skip if not visible
		}

		// Check if the weldable is within the desired distance
		const float distance = DistanceFromEdict(pWeldable);

		if (distance < MAX_WELDABLE_DISTANCE)
		{
			return pWeldable; // Return the first valid weldable
		}
	}

	return nullptr; // No valid weldable found
}

float CBot::DistanceFromEdict(const edict_t* pEntity) const
{
	// edict distance this time
	return DistanceFrom(EntityOrigin(pEntity));
}

bool CBot::FVisible(const edict_t* pEntity)
{
	// is this edict visible?

	if (pEntity == m_pEnemy)
	{
		UpdateCondition(BOT_CONDITION_SEE_ENEMY_BODY);
		RemoveCondition(BOT_CONDITION_SEE_ENEMY_HEAD);
	}

	const Vector vOrigin = EntityOrigin(pEntity);

	TraceResult tr;

	// draw a Traceline
	UTIL_TraceLine(GetGunPosition(), vOrigin, dont_ignore_monsters, pev->pContainingEntity, &tr);

	// Hit something before the edict
	if (tr.flFraction < 1.0f)
	{
		if (tr.pHit == pEntity)
		{
			return true;
		}

		// this is my enemy, and i probably cant see his body area
		if (pEntity == m_pEnemy)
		{
			// condition...
			RemoveCondition(BOT_CONDITION_SEE_ENEMY_BODY);
		}

		// find out if we can see its head then

		// svencoop only
		/*if( (gBotGlobals.IsMod(MOD_SVENCOOP)) && (pEntity->v.flags & FL_MONSTER) )*/
		{
			bool bCanSeeHead = true;

			UTIL_TraceLine(GetGunPosition(), pEntity->v.origin + pEntity->v.view_ofs, dont_ignore_monsters, pev->pContainingEntity, &tr);

			if (tr.flFraction < 1.0f)
				bCanSeeHead = tr.pHit == pEntity;

			if (bCanSeeHead)
			{
				if (m_pEnemy == pEntity)
				{
					UpdateCondition(BOT_CONDITION_SEE_ENEMY_HEAD);
				}

				return true;
			}
		}
	}
	else
		return true;

	if (pEntity == m_pEnemy)
	{
		// see everything!
		RemoveCondition(BOT_CONDITION_SEE_ENEMY_BODY);
		RemoveCondition(BOT_CONDITION_SEE_ENEMY_HEAD);
		RemoveCondition(BOT_CONDITION_SEE_ENEMY);
	}

	return false;
}

bool CBot::FVisible(const Vector& vecOrigin) const
{
	// see if vector is visible, simple traceline ..
	TraceResult tr;

	UTIL_TraceLine(GetGunPosition(), vecOrigin, ignore_monsters, pev->pContainingEntity, &tr);

	return tr.flFraction >= 1.0f;
}

bool CBot::FInViewCone(Vector* pOrigin) const
{
	//if (gBotGlobals.IsMod(MOD_SVENCOOP))
	//{
	//	// Use 2d LOS for svencoop for seeing ospreys etc easier
	//	return BotFunc_FInViewCone(pOrigin, m_pEdict);
	//}

	// Cosine test: 0.5 is a 120 degree cone. Scaled by skill so sharper bots see a little
	// wider; the least skilled keep the old 120 degrees - [APG]RoboCop[CL]
	constexpr float fSkillRange = static_cast<float>(MAX_BOT_SKILL - MIN_BOT_SKILL);
	const float fSkill = std::clamp((static_cast<float>(m_Profile.m_iSkill) - MIN_BOT_SKILL) / fSkillRange, 0.0f, 1.0f);

	const float fDot = BOT_FOV_DOT_LOW_SKILL + (BOT_FOV_DOT_HIGH_SKILL - BOT_FOV_DOT_LOW_SKILL) * fSkill;

	return DotProductFromOrigin(pOrigin) > fDot;
}

float CBot::DotProductFromOrigin(const Vector* pOrigin) const
{
	static Vector vecLOS;
	static float flDot;

	// in fov? Check angle to edict
	UTIL_MakeVectors(pev->v_angle);

	vecLOS = *pOrigin - GetGunPosition();
	vecLOS = vecLOS.Normalize();

	flDot = DotProduct(vecLOS, gpGlobals->v_forward);

	return flDot;
}

// Update conditions that can be updated regularly
// cannot update enemy damage or heavy damage conditions etc.
void CBot::UpdateConditions()
{
	//int iWpn;

	//////////////////
	// Squad conditions - do every time a bot thinks...
	if (m_pSquadLeader)
	{
		TraceResult tr;

		UTIL_TraceLine(GetGunPosition(), EntityOrigin(m_pSquadLeader), ignore_monsters, ignore_glass, m_pEdict, &tr);

		if (tr.flFraction >= 1.0f)
			UpdateCondition(BOT_CONDITION_SEE_SQUAD_LEADER);
		else
			RemoveCondition(BOT_CONDITION_SEE_SQUAD_LEADER);
	}

	if (m_fLastUpdateConditions > gpGlobals->time)
		return;

	RemoveCondition(BOT_CONDITION_HAS_WEAPON);
	RemoveCondition(BOT_CONDITION_ENEMY_OCCLUDED);
	RemoveCondition(BOT_CONDITION_TASK_EDICT_NA);
	RemoveCondition(BOT_CONDITION_HAS_WEAPON);

	if (m_Weapons.GetBestWeaponId(this, nullptr) > 0)
	{
		//m_pBestWeaponId = m_Weapons.GetWeapon(iWpn);

		// bot has a weapon!
		UpdateCondition(BOT_CONDITION_HAS_WEAPON);
	}
	//m_pBestWeaponId = NULL;

	if (gBotGlobals.IsNS() && IsMarine())
	{
		m_iPrimaryWeaponId = m_Weapons.GetPrimaryWeaponId();
		m_iSecondaryWeaponId = m_Weapons.GetSecondaryWeaponId();
	}

	// Do i have an enemy
	if (m_pEnemy)
	{
		// can i see it?
		if (!HasCondition(BOT_CONDITION_SEE_ENEMY))
		{
			UpdateCondition(BOT_CONDITION_ENEMY_OCCLUDED);
		}
		else
		{
			// yep? is it dead?
			if (!EntityIsAlive(m_pEnemy))
			{
				// Enemy dead...
				// update time...

				UpdateCondition(BOT_CONDITION_ENEMY_DEAD);
			}
		}
	}

	// Have i got a task//?
	if ((m_CurrentTask = m_Tasks.CurrentTask()) != nullptr)
	{
		// check if task edict is valid
		edict_t* pTaskEdict;

		if ((pTaskEdict = m_CurrentTask->TaskEdict()) != nullptr)
		{
			if (FNullEnt(pTaskEdict))
			{
				// task edict not available anymore
				// i.e. edict died/exploded/whatever a while back
				// and doesnt exist anymore
				UpdateCondition(BOT_CONDITION_TASK_EDICT_NA);
				m_CurrentTask->SetEdict(nullptr);
			}
		}
	}

	// don't update conditions for another while
	m_fLastUpdateConditions = gpGlobals->time + m_fReactionTime;
}

// changes the bot's weapon
bool CBot::SwitchWeapon(const byte iId)
{
	// already using this weapon?
	// nothing to do
	if (IsCurrentWeapon(iId))
		return true; // "successful"

	if (gBotGlobals.IsMod(MOD_TS) || m_Weapons.HasWeapon(m_pEdict, iId))
	{
		if (gBotGlobals.IsMod(MOD_TS))
		{
			// Given up on changing weapon: say so rather than start another
			// order that will only time out
			if (g_bTSSwitchImpossible)
				return false;

			m_iTSLastSwitchMethod = g_iTSSwitchMethod >= 0 ? g_iTSSwitchMethod : TS_SWITCH_WEAPONSELECT;
			TSSendWeaponSelect(iId, m_iTSLastSwitchMethod);

			if (iId != m_iTSPendingWeaponId)
			{
				m_iTSPendingWeaponId = iId;
				m_fTSSwitchOrderTime = gpGlobals->time;
				m_iTSSwitchAttempts = 1;
				m_bTSSwitchUnverified = false;
				TSDebug("switch ordered: %d -> %d (viewmodel \"%s\")",
					m_pCurrentWeapon ? m_pCurrentWeapon->GetID() : 0, iId, STRING(pev->viewmodel));
			}

			// The game confirms the change through the view model, which TSSyncHeldWeapon() reads
			// every think. If the model can't be read, assume it worked but mark it unverified
			// so it can't credit a switch route - [APG]RoboCop[CL]
			if (TS_HeldWeaponIdFromModel(m_pEdict) == 0)
			{
				m_pCurrentWeapon = m_Weapons.GetWeapon(iId);
				if (m_pCurrentWeapon && m_pCurrentWeapon->GetID() == 0)
					m_pCurrentWeapon->SetWeapon(iId, nullptr);

				m_bTSSwitchUnverified = true;
			}
		}
		// DMC weapon switching
		// MUCH weirder than normal mods.
		else if (gBotGlobals.IsMod(MOD_DMC))
			// Different method of choosing weapon in DMC.
		{
			usercmd_t user;

			user.lerp_msec = 0;
			user.msec = 0;
			user.viewangles = pev->v_angle;
			user.forwardmove = 0;
			user.sidemove = 0;
			user.upmove = 0;
			user.lightlevel = 127;
			user.buttons = 0;
			user.impulse = 0;
			user.weaponselect = iId;
			user.impact_index = 0;
			user.impact_position = Vector(0, 0, 0);
			// send a client update command
#ifndef RCBOT_META_BUILD
			CmdStart(m_pEdict, &user, 0);
			CmdEnd(m_pEdict);
#else
			MDLL_CmdStart(m_pEdict, &user, 0);
			MDLL_CmdEnd(m_pEdict);
#endif
			// hack
			m_pCurrentWeapon = m_Weapons.GetWeapon(iId);
		}
		else
		{
			CBotWeapon* pWeapon;

			// simply see if the weapon exists...
			if ((pWeapon = m_Weapons.GetWeapon(iId)) != nullptr)
			{
				// get its class name from our list
				char* szClassname = pWeapon->GetClassname();

				// crap.. something wrong
				if (szClassname == nullptr)
					BugMessage(nullptr, "CBot::SwitchWeapon() : szClassname NULL (CBotWeapon::GetClassname() returned NULL)");
				else // yay, select our weapon!
					FakeClientCommand(m_pEdict, "%s\n", szClassname);
			}
		}
	}
	else
		return false;

	m_bZoom = false;

	return true;
}

void CBot::WorkViewAngles()
{
	m_CurrentTask = m_Tasks.CurrentTask();

	// We have a task for looking
	// what do we want to look at?
	switch (m_CurrentLookTask)
	{
		// nothing...
	case BOT_LOOK_TASK_NONE:
		break;
	case BOT_LOOK_TASK_FACE_ENTITY: //TODO: Experimental [APG]RoboCop[CL]
	{
		// face entity
		// get the edict
		const edict_t* pEdict = m_CurrentTask ? m_CurrentTask->TaskEdict() : nullptr;

		// check if the edict is valid and not a null entity
		if (pEdict && !FNullEnt(pEdict))
		{
			// if it is, face it
			SetViewAngles(pEdict->v.origin);
		}
		else
		{
			// if not, clear the task
			m_CurrentLookTask = BOT_LOOK_TASK_NONE;
		}
	}
	break;
	case BOT_LOOK_TASK_FACE_NEAREST_REMEMBER_POS:

		if (m_bNearestRememberPointVisible && !m_pEnemy && m_bLookingForEnemy)
		{
			SetViewAngles(m_vNearestRememberPoint.GetVector());
		}
		else
			m_CurrentLookTask = BOT_LOOK_TASK_NEXT_WAYPOINT;

		break;
	case BOT_LOOK_TASK_FACE_HURT_ORIGIN:

		// Spotting the shooter, or the shot going stale, ends it - [APG]RoboCop[CL]
		if (m_pEnemy != nullptr || m_fHurtTime + BOT_FACE_HURT_TIME < gpGlobals->time)
			m_CurrentLookTask = BOT_LOOK_TASK_NEXT_WAYPOINT;
		else
			SetViewAngles(m_vHurtOrigin);

		break;
	case BOT_LOOK_TASK_FACE_GROUND:
		SetViewAngles(pev->origin - Vector(0, 0, 4096.0f));
		break;
		// our next waypoint?
	case BOT_LOOK_TASK_NEXT_WAYPOINT:
	{
		/*	bool bLookAtCurrent = true;
			int iNextwpt;

			if ( (m_iCurrentWaypointIndex != -1) &&
				 ((iNextwpt=GetNextWaypoint()) != -1) )
			{
				if ( (WaypointFlags(m_iCurrentWaypointIndex) == 0) &&
					 (WaypointFlags(iNextwpt) == 0))
				{
					bLookAtCurrent = false;

					SetViewAngles(WaypointOrigin(iNextwpt));
				}
			}

			if ( bLookAtCurrent )*/
		SetViewAngles(m_vMoveToVector);
	}
	break;
	// look around for fun..
	case BOT_LOOK_TASK_LOOK_AROUND:
	{
		// slow looking speed
		//m_fTurnSpeed = 0.8f;

		if (m_fLastLookTime < gpGlobals->time)
		{
			m_fLastLookTime = gpGlobals->time + RANDOM_FLOAT(2.0f, 5.0f);

			float fIdealYaw = pev->ideal_yaw + (RANDOM_FLOAT(0.0f, 180.0f) - 90.0f);

			UTIL_FixFloatAngle(&fIdealYaw);

			UTIL_MakeVectors(Vector(0, fIdealYaw, 0));

			m_vCurrentLookDir = GetGunPosition() + gpGlobals->v_forward * 64;
		}

		SetViewAngles(m_vCurrentLookDir);
	}
	break;
	// look about the same area we saw an enemy
	case BOT_LOOK_TASK_SEARCH_FOR_LAST_ENEMY:

		if (m_fSearchEnemyTime < gpGlobals->time)
		{
			m_CurrentLookTask = BOT_LOOK_TASK_NEXT_WAYPOINT;
			break;
		}

		if (m_pLastEnemy == nullptr)
		{
			m_CurrentLookTask = BOT_LOOK_TASK_SEARCH_FOR_ENEMY;
		}
		else
		{
			SetViewAngles(m_vLastSeeEnemyPosition.GetVector());
		}
		break;
		// look around-ish
	case BOT_LOOK_TASK_SEARCH_FOR_ENEMY:

		if (m_fSearchEnemyTime < gpGlobals->time)
		{
			m_CurrentLookTask = BOT_LOOK_TASK_NEXT_WAYPOINT;
			break;
		}

		//		m_fTurnSpeed = 0.4; // Slow searching speed

		if (m_fLastLookTime < gpGlobals->time)
		{
			// Don't want to jitter all the time!
			// only set the view direction every few seconds
			// mainly dependant on bots skill.

			Vector vBaseLookOrigin;

			if (m_pLastEnemy != nullptr && EntityIsAlive(m_pLastEnemy))
			{
				//m_fTurnSpeed = 20.0f;

				vBaseLookOrigin = m_vLastSeeEnemyPosition.GetVector();
			}
			else if (m_bMoveToIsValid)
			{
				vBaseLookOrigin = m_vMoveToVector;
			}
			else
			{
				m_CurrentLookTask = BOT_LOOK_TASK_LOOK_AROUND;
				break;
			}

			Vector vRandom = Vector(RANDOM_FLOAT(0.0f, 128.0f) - 64.0f, RANDOM_FLOAT(0.0f, 128.0f) - 64.0f,
				RANDOM_FLOAT(0.0f, 128.0f) - 64.0f);
			vRandom = vRandom.Normalize();
			vRandom = vRandom * 64;

			m_vCurrentLookDir = vBaseLookOrigin + vRandom;
			m_fLastLookTime = gpGlobals->time + RANDOM_FLOAT(2.0f, 4.0f);
		}

		SetViewAngles(m_vCurrentLookDir);

		break;
		// gotta face the enemy to shoot the thing
	case BOT_LOOK_TASK_FACE_ENEMY:
		// erratic look behaviour so we sometimes miss
	{
		const float fTempspeed = m_fTurnSpeed;

		//m_fTurnSpeed = 10.0f *m_Profile.m_fAimSpeed;
		m_fTurnSpeed = 15 * (1 - m_Profile.m_fAimSpeed);
		if (m_fTurnSpeed <= 0.0f)
			m_fTurnSpeed = 1.0f;

		if (m_pEnemy)
		{
			// Get the aim vector of the enemy dependant
			// on the bots skill, enemy's size and speed.
			SetViewAngles(GetAimVector(m_pEnemy));
		}
		else
		{
			// Had an enemy but lost it or killed it
			// search for another/same enemy again
			m_CurrentLookTask = BOT_LOOK_TASK_SEARCH_FOR_LAST_ENEMY;
			m_fSearchEnemyTime = gpGlobals->time + RANDOM_FLOAT(5.0f, 8.0f);
		}

		m_fTurnSpeed = fTempspeed;
	}
	break;

	case BOT_LOOK_TASK_FACE_TEAMMATE:
		//SetViewAngles(m_CurrentLookTask.vLookVec);
		break;
	case BOT_LOOK_TASK_FACE_TASK_VECTOR:
		if (m_CurrentTask)
			SetViewAngles(m_CurrentTask->TaskVector());
		else
			m_CurrentLookTask = BOT_LOOK_TASK_NEXT_WAYPOINT;
		break;
		//try to face sound
	case BOT_LOOK_TASK_FACE_GOAL_OBJECT:
		//		if ( m_GoalTask.Task() != BOT_TASK_NONE )
		//		{
		//			SetViewAngles(m_GoalTask.TaskVector());
		//		}
		m_CurrentLookTask = BOT_LOOK_TASK_NEXT_WAYPOINT;
		break;
		// got a task with an edict stored that we need
		// to face? (e.g. a button to press it)
	case BOT_LOOK_TASK_FACE_TASK_EDICT:

		m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_VECTOR;

		if (m_CurrentTask)
		{
			edict_t* pTaskEdict;

			if ((pTaskEdict = m_CurrentTask->TaskEdict()) != nullptr)
			{
				Vector vOrigin = AbsOrigin(pTaskEdict); // EntityOrigin

				// could have problems for somethings
				if (IsMarine())
				{
					switch (m_CurrentTask->Task())
					{
						// if I want to build, don't face exact origin
					case BOT_TASK_BUILD:
					case BOT_TASK_USE_AMMO_DISP:
						// face origin of buildable but same height as my self
						vOrigin = pTaskEdict->v.origin;
						vOrigin.z = pev->origin.z;
						break;
					default:
						break;
					}
				}

				SetViewAngles(vOrigin);
				m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_EDICT;
			}
		}
		break;
	}
}

// ChangeAngles - adapted by Whistler (http://forums.bots-united.com/member.php?u=786)

void BotFunc_ChangeAngles(float* fSpeed, const float* fIdeal, float* fCurrent, float* fUpdate)
{
	float fCurrent180;  // current +/- 180 degrees

	// turn from the current v_angle yaw to the ideal_yaw by selecting
	// the quickest way to turn to face that direction

	// find the difference in the current and ideal angle
	const float fDiff = std::fabs(*fCurrent - *fIdeal);

	// check if the bot is already facing the ideal_yaw direction...
	if (fDiff <= 0.1f)
	{
		*fSpeed = fDiff;

		return;
	}

	// check if difference is less than the max degrees per turn
	*fSpeed = std::min(fDiff, *fSpeed); // just need to turn a little bit (less than max)

	// here we have four cases, both angle positive, one positive and
	// the other negative, one negative and the other positive, or
	// both negative.  handle each case separately...

	if (*fCurrent >= 0 && *fIdeal >= 0)  // both positive
	{
		if (*fCurrent > *fIdeal)
			*fCurrent -= *fSpeed;
		else
			*fCurrent += *fSpeed;
	}
	else if (*fCurrent >= 0 && *fIdeal < 0)
	{
		fCurrent180 = *fCurrent - 180;

		if (fCurrent180 > *fIdeal)
			*fCurrent += *fSpeed;
		else
			*fCurrent -= *fSpeed;
	}
	else if (*fCurrent < 0 && *fIdeal >= 0)
	{
		fCurrent180 = *fCurrent + 180;
		if (fCurrent180 > *fIdeal)
			*fCurrent += *fSpeed;
		else
			*fCurrent -= *fSpeed;
	}
	else  // (current < 0) && (ideal < 0)  both negative
	{
		if (*fCurrent > *fIdeal)
			*fCurrent -= *fSpeed;
		else
			*fCurrent += *fSpeed;
	}

	UTIL_FixFloatAngle(fCurrent);

	*fUpdate = *fCurrent;
}

void CBot::ChangeAngles(float* fSpeed, const float* fIdeal, float* fCurrent, float* fUpdate)
{
	BotFunc_ChangeAngles(fSpeed, fIdeal, fCurrent, fUpdate);
	/*
   float fCurrent180;  // current +/- 180 degrees
   float fDiff;

   // turn from the current v_angle yaw to the ideal_yaw by selecting
   // the quickest way to turn to face that direction

   // find the difference in the current and ideal angle
   fDiff = fabs(*fCurrent - *fIdeal);

   // check if the bot is already facing the ideal_yaw direction...
   if (fDiff <= 0.1)
   {
	*fSpeed = fDiff;

	  return;
   }

   // check if difference is less than the max degrees per turn
   if (fDiff < *fSpeed)
	  *fSpeed = fDiff;  // just need to turn a little bit (less than max)

   // here we have four cases, both angle positive, one positive and
   // the other negative, one negative and the other positive, or
   // both negative.  handle each case separately...

   if ((*fCurrent >= 0) && (*fIdeal >= 0))  // both positive
   {
	  if (*fCurrent > *fIdeal)
		 *fCurrent -= *fSpeed;
	  else
		 *fCurrent += *fSpeed;
   }
   else if ((*fCurrent >= 0) && (*fIdeal < 0))
   {
	  fCurrent180 = *fCurrent - 180;

	  if (fCurrent180 > *fIdeal)
		 *fCurrent += *fSpeed;
	  else
		 *fCurrent -= *fSpeed;
   }
   else if ((*fCurrent < 0) && (*fIdeal >= 0))
   {
	  fCurrent180 = *fCurrent + 180;
	  if (fCurrent180 > *fIdeal)
		 *fCurrent += *fSpeed;
	  else
		 *fCurrent -= *fSpeed;
   }
   else  // (current < 0) && (ideal < 0)  both negative
   {
	  if (*fCurrent > *fIdeal)
		 *fCurrent -= *fSpeed;
	  else
		 *fCurrent += *fSpeed;
   }

   UTIL_FixFloatAngle(fCurrent);

   *fUpdate = *fCurrent;*/
}
/*

void CBot :: ChangeAngles ( float *fSpeed, float *fIdeal, float *fCurrent, float *fUpdate )
{
   float fCurrent180;  // current +/- 180 degrees
   float fDiff;

   // turn from the current v_angle yaw to the ideal_yaw by selecting
   // the quickest way to turn to face that direction

   // find the difference in the current and ideal angle
   fDiff = fabs(*fCurrent - *fIdeal);

   // check if the bot is already facing the ideal_yaw direction...
   if (fDiff <= 0.1)
   {
	   *fSpeed = fDiff;

	  return;  // return number of degrees turned
   }

   // check if difference is less than the max degrees per turn
   if (fDiff < *fSpeed)
	  *fSpeed = fDiff;  // just need to turn a little bit (less than max)

   // here we have four cases, both angle positive, one positive and
   // the other negative, one negative and the other positive, or
   // both negative.  handle each case separately...

   if ((*fCurrent >= 0) && (*fIdeal >= 0))  // both positive
   {
	  if (*fCurrent > *fIdeal)
		 *fCurrent -= *fSpeed;
	  else
		 *fCurrent += *fSpeed;
   }
   else if ((*fCurrent >= 0) && (*fIdeal < 0))
   {
	  fCurrent180 = *fCurrent - 180;

	  if (fCurrent180 > *fIdeal)
		 *fCurrent += *fSpeed;
	  else
		 *fCurrent -= *fSpeed;
   }
   else if ((*fCurrent < 0) && (*fIdeal >= 0))
   {
	  fCurrent180 = *fCurrent + 180;
	  if (fCurrent180 > *fIdeal)
		 *fCurrent += *fSpeed;
	  else
		 *fCurrent -= *fSpeed;
   }
   else  // (current < 0) && (ideal < 0)  both negative
   {
	  if (*fCurrent > *fIdeal)
		 *fCurrent -= *fSpeed;
	  else
		 *fCurrent += *fSpeed;
   }

   UTIL_FixFloatAngle(fCurrent);

   *fUpdate = *fCurrent;
}*/

void CBot::SetViewAngles(const Vector& pOrigin)
// make the bot face pOrigin.
{
	/*
	vector<ga_value> inputs;
	vector<ga_value> outputs;

	UTIL_MakeVectors(pev->v_angle);

	Vector v_comp = ((pOrigin-GetGunPosition()).Normalize() - gpGlobals->v_forward).Normalize();

	inputs.emplace_back(v_comp.x);
	inputs.emplace_back(v_comp.y);
	inputs.emplace_back(v_comp.z);

	vector <ga_value> weights;

	bool bGiveUpdate = false;

	bool bExecute = true;

	if ( bSetPrevAimOrigin == false )
	{
		bSetPrevAimOrigin = true;
		vPrevAimOrigin = pOrigin;
	}

	if ( m_fAimLearnTime < gpGlobals->time )
	{
		float fFitness = 8192.0f / ( (GetGunPosition()+(gpGlobals->v_forward*DistanceFrom(vPrevAimOrigin)))-pOrigin).Length();

		bAimStopMoving = (fFitness<750.0f);

		bGiveUpdate = true;

		m_pAimingGAVals->setFitness(fFitness);

		BotMessage(NULL,0,"Fitness : %0.2f",fFitness);

		m_pAimingGA->addToPopulation(m_pAimingGAVals->copy());

		if ( m_pAimingGA->canPick() )
		{
			IIndividual *ind = m_pAimingGA->pick();

			m_pAimingGAVals->freeMemory();
			delete m_pAimingGAVals;

			m_pAimingGAVals = (CBotGAValues*)ind;
			m_pAimingGAVals->setFitness(0);

			m_pAiming->trainOutputs(m_pAimingGAVals->returnVector());
		}
		else
		{
			vector<ga_value> weights;
			m_pAiming->randomize();

			m_pAimingGAVals->setVector(weights);
			m_pAimingGAVals->setFitness(0);
			m_pAiming->execute(&outputs,&inputs);

			m_pAiming->getOutputs(m_pAimingGAVals->returnVector());

			bExecute = false; // done already
		}

		//m_pAimingGAVals->getVector(&weights);

		//m_pAiming->setWeights(weights);

		vPrevAimOrigin = pOrigin;

		m_fAimLearnTime = gpGlobals->time + 0.333f;
	}

	if ( bExecute )
		m_pAiming->execute(&outputs,&inputs);

	pev->v_angle.x = (outputs[0]*360)-180.0f;
	pev->v_angle.y = (outputs[1]*360)-180.0f;

	if ( pev->v_angle.x < -90.0f )
		pev->v_angle.x = -90.0f;
	if ( pev->v_angle.x > 90.0f )
		pev->v_angle.x = 90.0f;

	if ( bGiveUpdate )
	{
		BotMessage(NULL,0,"x: %0.2f, y: %0.2f",pev->v_angle.x,pev->v_angle.y);
	}

	pev->angles.x = -pev->v_angle.x/3;
	pev->angles.y = pev->v_angle.y;

	UTIL_FixAngles(&pev->v_angle);
	UTIL_FixAngles(&pev->angles);//*/

	///*

	Vector vComponent;
	Vector vAngles;

	float fTurnSpeed;

	bool bUsePitch = false;
	const eClimbType iClimbType = GetClimbType();
	const bool bCanClimb = iClimbType != BOT_CLIMB_NONE;

	// if possible, stay looking one direction when climbing ladder ("ladder angles")
	// best results is 0
	if (constexpr double epsilon = 0.00001; std::abs(gBotGlobals.m_fUpdateLadderTime - (-1)) > epsilon && m_fUpdateLadderAngleTime < gpGlobals->time)
	{
		UnSetLadderAngleAndMovement();
		m_fUpdateLadderAngleTime = gpGlobals->time + gBotGlobals.m_fUpdateLadderTime;
	}

	if (IsSkulk() && (iClimbType == BOT_CLIMB_WALL_STICKING || // current wall-sticking
		iClimbType == BOT_CLIMB_TRYING_WALL_STICK) &&
		m_CurrentLookTask != BOT_LOOK_TASK_FACE_ENEMY) // trying to wall-stick
	{
		// stay facing the wall

		// let "move up" and "move down" do the work
		//vAngles.x = 0;

		vComponent = m_vMoveToVector - GetGunPosition();
		vAngles = UTIL_VecToAngles(vComponent);
		UTIL_FixAngles(&vAngles);
	}
	else if (bCanClimb && LadderAnglesSet())
	{
		vAngles = GetLadderAngles();

		bUsePitch = true;
		//	m_fTurnSpeed = 12.0f;
	}
	else
	{
		vComponent = pOrigin - GetGunPosition();

		vAngles = UTIL_VecToAngles(vComponent);

		UTIL_FixAngles(&vAngles);

		// ladder angles
		if (bCanClimb && m_CurrentLookTask == BOT_LOOK_TASK_NEXT_WAYPOINT)
		{
			constexpr float LADDER_ANGLE_UP = 40.0f;   // Angle of elevation
			constexpr float LADDER_ANGLE_DOWN = -40.0f; // Angle of depression

			const int iLadderDir = GetLadderDir(); // Ladder Direction

			// Set ladder angles based on direction
			if (iLadderDir == 1)
				vAngles.x = LADDER_ANGLE_UP;
			else if (iLadderDir == -1)
				vAngles.x = LADDER_ANGLE_DOWN;
			SetLadderAngles(vAngles);

			bUsePitch = true;

			// Ensure MAX_JUMP_HEIGHT is appropriate for turn speed
			m_fTurnSpeed = MAX_JUMP_HEIGHT;
		}
		else if (LadderAnglesSet())
			UnSetLadderAngleAndMovement();
	}

	m_CurrentTask = m_Tasks.CurrentTask();

	// get the current task name
	//if (m_CurrentTask != nullptr)
	//	eBotTask iCurrentTask = m_CurrentTask->Task();

	vAngles.z = 0;
	pev->v_angle.z = 0;

	float zComp = m_vMoveToVector.z - pev->origin.z;

	if (zComp < 0)
		zComp = -zComp;

	if (bUsePitch == false)
	{
		if (m_CurrentLookTask)
		{
			switch (m_CurrentLookTask)
			{
			case BOT_LOOK_TASK_SEARCH_FOR_ENEMY:
			case BOT_LOOK_TASK_FACE_ENEMY:
			case BOT_LOOK_TASK_FACE_TEAMMATE:
			case BOT_LOOK_TASK_FACE_GOAL_OBJECT:
			case BOT_LOOK_TASK_FACE_ENTITY:
			case BOT_LOOK_TASK_FACE_TASK_VECTOR:
			case BOT_LOOK_TASK_FACE_TASK_EDICT:
			case BOT_LOOK_TASK_SEARCH_FOR_LAST_ENEMY:
			case BOT_LOOK_TASK_FACE_GROUND:
			case BOT_LOOK_TASK_LOOK_AROUND:
				bUsePitch = true;
				break;
			default:
				bUsePitch = false;
				break;
			}
		}
	}

	if (bUsePitch == false)
	{
		// Bot is swimming need to look up/down.
		if (pev->waterlevel > 0)
		{
			bUsePitch = true;
		}
		else if (zComp > MAX_JUMP_HEIGHT)
			bUsePitch = true;
	}

	if (bUsePitch)
	{
		pev->idealpitch = -vAngles.x;
	}
	else
		pev->idealpitch = 0;

	pev->ideal_yaw = vAngles.y;

	// change angles smoothly
	const float yaw_diff = UTIL_AngleDiff(pev->ideal_yaw, pev->v_angle.y);
	fTurnSpeed = std::fabs(yaw_diff) / m_fTurnSpeed;
	ChangeAngles(&fTurnSpeed, &pev->ideal_yaw, &pev->v_angle.y, &pev->angles.y);

	const float pitch_diff = UTIL_AngleDiff(pev->idealpitch, pev->v_angle.x);
	fTurnSpeed = std::fabs(pitch_diff) / m_fTurnSpeed;
	ChangeAngles(&fTurnSpeed, &pev->idealpitch, &pev->v_angle.x, &pev->angles.x);

	// reset turn speed
	m_fTurnSpeed = gBotGlobals.m_fTurnSpeed;
	pev->angles.x = -pev->v_angle.x / 3;
	pev->angles.y = pev->v_angle.y;
}

void CBot::touchedWpt()
{
	if (gBotGlobals.IsNS() && m_bFlappedWings)
	{
		bool bLeaderWalking = false;

		if (m_pSquadLeader)
			bLeaderWalking = UTIL_OnGround(&m_pSquadLeader->v);
		//dec_flapWings->train(1.0f);
		m_bFlappedWings = false;

		if ((!bLeaderWalking && DistanceFrom(m_vMoveToVector) < BOT_WAYPOINT_TOUCH_DIST)
			|| (m_iCurrentWaypointFlags & (W_FL_WALL_STICK | W_FL_FLY | W_FL_LADDER)))
		{
			//BotMessage(NULL,0,"%s touched ma wpt",m_szBotName);

			m_pFlyGAVals->setFitness(1000.0f);

			m_pFlyGA->addToPopulation(m_pFlyGAVals->copy());

			if (m_pFlyGA->canPick())
			{
				IIndividual* ind = m_pFlyGA->pick();

				dec_flapWings->setTrained();

				m_pFlyGAVals->freeMemory();
				delete m_pFlyGAVals;

				m_pFlyGAVals = static_cast<CBotGAValues*>(ind);
				m_pFlyGAVals->setFitness(0);

				float x1 = m_pFlyGAVals->get(0);
				float x2 = m_pFlyGAVals->get(1);

				x1 = std::max(x1, 0.01f);
				x2 = std::max(x2, 0.01f);
				x1 = std::min(x1, 0.2f);
				x2 = std::min(x2, 0.2f);

				m_pFlyGAVals->set(0, x1);
				m_pFlyGAVals->set(1, x2);

				//BotMessage(NULL,0,"hold time : %0.4f",m_pFlyGAVals->get(0));
				//BotMessage(NULL,0,"let go time : %0.4f",m_pFlyGAVals->get(1));
			}
			else
			{
				SeedFlyGAValues();
			}
		}
	}
}

void CBot::gotStuck() // Handles the bot being stuck
{
	// Check if the bot is stuck and has a previous waypoint to revert to
	if (m_iCurrentWaypointIndex > 0)
	{
		--m_iCurrentWaypointIndex; // Move to the previous waypoint
	}
	m_bNotFollowingWaypoint = true; // Mark as not following the current waypoint
}

void CBot::WorkMoveDirection()
{
	// Move Direction Related To View Direction!!!

	//float angle;

	float fAngle;

	//Vector vAngle;

	bool bNullMove = false;

	// climbing/trying to climb/flying etc..?
	const eClimbType iCurrentClimbState = GetClimbType();

	if (!m_bNotFollowingWaypoint && iCurrentClimbState == BOT_CLIMB_NONE)
	{
		if (m_iCurrentWaypointIndex == -1)
		{
			/*	if ( !m_bMoveToIsValid )
				{
					if ( !HasCondition(BOT_CONDITION_SEE_SQUAD_LEADER) && DistanceFrom(m_vLowestEnemyCostVec) > BOT_WAYPOINT_TOUCH_DIST )
					{
						if ( UTIL_PointContents(m_vMoveToVector) == CONTENTS_SOLID )
							Duck();

						SetMoveVector(m_vLowestEnemyCostVec);
					}
				}*/
			if (DistanceFrom(m_vMoveToVector) < BOT_WAYPOINT_TOUCH_DIST)
			{
				// reached target, need to work out next move.
				StopMoving();
			}
		}
	}

	switch (gBotGlobals.m_iCurrentMod)
	{
	case MOD_NS:
	{
		const int iPrevWaypointFlags = WaypointFlags(m_iPrevWaypointIndex);

		bool bLeaderWalking = true;

		if (m_pSquadLeader && HasCondition(BOT_CONDITION_SEE_SQUAD_LEADER))
			bLeaderWalking = UTIL_OnGround(&m_pSquadLeader->v);

		if (m_iCurrentWaypointFlags & W_FL_FLY || iPrevWaypointFlags & W_FL_FLY ||
			m_iCurrentWaypointFlags & W_FL_LADDER || iPrevWaypointFlags & W_FL_LADDER ||
			m_iCurrentWaypointFlags & W_FL_WALL_STICK || iPrevWaypointFlags & W_FL_WALL_STICK ||
			!bLeaderWalking)
		{
			if (m_vMoveToVector.z > pev->absmin.z)
			{
				if ((IsLerk() || IsMarine()) && HasJetPack() && !(m_iCurrentWaypointFlags & W_FL_LADDER))
				{
					if (!onGround())
					{
						m_fPrevFlyHeight = std::max(pev->absmin.z - m_fStartFlyHeight, m_fPrevFlyHeight);

						m_bFlappedWings = true;
					}
					else
					{
						m_fStartFlyHeight = pev->absmin.z;

						if (m_bFlappedWings)
						{
							m_pFlyGAVals->setFitness(m_fPrevFlyHeight);

							IIndividual* newCopy = m_pFlyGAVals->copy();

							m_pFlyGA->addToPopulation(newCopy);

							if (m_pFlyGA->canPick())
							{
								IIndividual* ind = m_pFlyGA->pick();

								dec_flapWings->setTrained();

								m_pFlyGAVals->freeMemory();
								delete m_pFlyGAVals;

								m_pFlyGAVals = static_cast<CBotGAValues*>(ind);
								m_pFlyGAVals->setFitness(0);

								float x1 = m_pFlyGAVals->get(0);
								float x2 = m_pFlyGAVals->get(1);

								x1 = std::max(x1, 0.01f);
								x2 = std::max(x2, 0.01f);
								x1 = std::min(x1, 0.2f);
								x2 = std::min(x2, 0.2f);

								m_pFlyGAVals->set(0, x1);
								m_pFlyGAVals->set(1, x2);
							}
							else
							{
								SeedFlyGAValues();
							}
						}

						m_bFlappedWings = false;
						m_fPrevFlyHeight = 0.0f;
					}

					std::vector<ga_value> inputs;

					const float fEnergy = NS_AmountOfEnergy();

					inputs.emplace_back(fEnergy * 0.01f);
					inputs.emplace_back(m_vMoveToVector.z - pev->absmin.z);///(pev->size.z/2));
					inputs.emplace_back(pev->velocity.z);///(pev->maxspeed*0.33));
					inputs.emplace_back(m_pFlyGAVals->get(1));

					dec_flapWings->setWeights(m_pFlyGAVals, 2, 4);

					dec_flapWings->input(inputs);
					dec_flapWings->execute();

					if (fEnergy == 100.0f || (!dec_flapWings->trained() || dec_flapWings->fired()))//(NS_AmountOfEnergy()*0.01 > m_pFlyGAVals->get(2)) )//!dec_flapWings->trained() || dec_flapWings->fired () )
					{
						FlapWings();
						//BotMessage(NULL,0,"%s flappin ma wings",m_szBotName);
					}
					else
					{
						//BotMessage(NULL,0,"%s havin' a rest",m_szBotName);
						StopMoving();

						if (m_CurrentLookTask == BOT_LOOK_TASK_NEXT_WAYPOINT)
							m_CurrentLookTask = BOT_LOOK_TASK_LOOK_AROUND;
					}

					inputs.clear();
				}
				// check again
				/*else if ( !(m_iCurrentWaypointFlags & W_FL_LADDER) && (IsMarine() && HasJetPack()) )
				{
					// enough fuel?
					if ( NS_AmountOfEnergy() > 75 )
					{
						// hold in jump most of the time (use jetpack)
						if ( RANDOM_LONG(0,50) > 1 )
							Jump();
					}
					// Don't stop moving If I am trying to shoot an enemy with melee weapon
					else if ( !m_pEnemy || !m_pCurrentWeapon || !m_pCurrentWeapon->IsMelee() )
					{
						// get some jet pack fuel back first
						StopMoving();

						if ( m_CurrentLookTask == BOT_LOOK_TASK_NEXT_WAYPOINT )
							m_CurrentLookTask = BOT_LOOK_TASK_LOOK_AROUND;
					}
				}*/
			}
		}
	}
	break;
	case MOD_GEARBOX:
	{
		//w00tguy
		if (iCurrentClimbState == BOT_CLIMB_FLYING && m_CurrentTask && m_iCurrentWaypointIndex != -1) {
			const Vector wapointOri = WaypointOrigin(m_iCurrentWaypointIndex);
			const bool isAboveGrapplePoint = wapointOri.z < pev->origin.z;
			const bool reachedGrapplePoint = (wapointOri - pev->origin).Length() < 96;

			if (reachedGrapplePoint) {
				m_fHoldAttackTime = 0.0f;
			}

			if (!isAboveGrapplePoint && !reachedGrapplePoint) {
				StopMoving();

				const CBotTask grapTask = CBotTask(BOT_TASK_CHANGE_WEAPON, m_CurrentTask->GetScheduleId(), nullptr, static_cast<int>(GearboxWeapon::GRAPPLE), 0.0f, Vector(0, 0, 0), m_CurrentTask->TimeToComplete());
				if (!IsCurrentWeapon(static_cast<int>(GearboxWeapon::GRAPPLE)) && !m_Tasks.HasTask(grapTask)) {
					AddPriorityTask(grapTask);
				}
				else {
					PrimaryAttack();
					m_fHoldAttackTime = gpGlobals->time + 1.0f;
				}
			}
		}
		break;
	}
	default:
		break;
	}

	if (!m_bMoveToIsValid)
	{
		if (iCurrentClimbState == BOT_CLIMB_CLIMBING)
			bNullMove = false;
		else
		{
			// Hasn't got a waypoint or desired vector to move to
			bNullMove = true;

			if (IsMarine() && pev->groundentity)
			{
				if (pev->groundentity->v.iuser3 == AVH_USER3_INFANTRYPORTAL)
					bNullMove = false;
			}
		}
	}

	if ((m_vMoveToVector - pev->origin).Length() < 4) // close enough
		bNullMove = true;
	else if (m_bNotFollowingWaypoint)
		bNullMove = false;
	if (m_pAvoidEntity && m_bMoveToIsValid) // trying to avoid something
		bNullMove = false;

	if (bNullMove || pev->flags & FL_FROZEN)
	{
		m_fMoveSpeed = 0.0f;
		m_fStrafeSpeed = 0.0f;

		if (pev->waterlevel == 3)
			Jump();

		return;
	}

	if (iCurrentClimbState != BOT_CLIMB_NONE)
	{
		if (m_iCurrentWaypointIndex != -1)
		{
			m_CurrentLookTask = BOT_LOOK_TASK_NEXT_WAYPOINT;

			if (!IsSkulk())
				m_vMoveToVector = WaypointOrigin(m_iCurrentWaypointIndex);
		}
	}
	/*else if ( IsSkulk() && ((m_vMoveToVector.z - pev->origin.z) > MAX_JUMP_HEIGHT) )
	{
		m_CurrentLookTask = BOT_LOOK_TASK_NEXT_WAYPOINT;
		m_vMoveToVector = WaypointOrigin(m_iCurrentWaypointIndex);

		pev->button |= IN_FORWARD;
	}*/

	const bool bOnLadder = m_iCurrentWaypointFlags & W_FL_LADDER;
	// better ladder handling, man...
	if (m_iCurrentWaypointIndex != -1 && bOnLadder && IsLerk())
	{
		if (WaypointOrigin(m_iCurrentWaypointIndex).z > pev->origin.z)
		{
			m_fMoveSpeed = 0.0f;
			m_fStrafeSpeed = 0.0f;

			return;
		}
	}

	/*	else if ( bOnLadder && (m_iPrevWaypointIndex != -1) )
		{
		// better ladder climbing???
			Vector vMoveTo;
			Vector vComp;
			Vector vWptOrigin = WaypointOrigin(m_iCurrentWaypointIndex);
			Vector vTemp = WaypointOrigin(m_iPrevWaypointIndex);

			vTemp.z = vWptOrigin.z;
			vComp = (vWptOrigin - vTemp).Normalize();

			// make sure we WALK INTO the ladder ALWAYS
			// by finding the component from our previous waypoint.
			vMoveTo = (vWptOrigin+(vComp*32));

			fAngle = UTIL_YawAngleBetweenOrigin(pev,vMoveTo);
		}
		else*/

	if (m_pCurrentWeapon && m_pCurrentWeapon->IsMelee())
		m_pAvoidEntity = nullptr;

	if (m_pAvoidEntity)
	{
		if (m_fAvoidTime <= gpGlobals->time)
		{
			const bool bEnemy = IsEnemy(m_pAvoidEntity);
			if (bEnemy)
			{
				if (m_pAvoidEntity->v.velocity.x || m_pAvoidEntity->v.velocity.y)
				{
					// leave some space to walk by (my size plus a bit)
					m_vAvoidMoveTo = ((m_vMoveToVector - pev->origin).Normalize() + (pev->origin - EntityOrigin(m_pAvoidEntity)).Normalize()) * (pev->size.Length2D() * 1.1f);
					m_vAvoidMoveTo = pev->origin + m_vAvoidMoveTo;
					m_vAvoidMoveTo.z = pev->origin.z;

					// check again in 0.2 seconds...
					m_fAvoidTime = gpGlobals->time + 0.2f;
				}
			}
		}

		// avoiding enemy?
		if (m_fAvoidTime > gpGlobals->time)
			fAngle = UTIL_YawAngleBetweenOrigin(pev, m_vAvoidMoveTo); // move around enemy related to waypoint
		else
			fAngle = UTIL_GetAvoidAngle(m_pEdict, EntityOrigin(m_pAvoidEntity));
	}
	else
	{
		fAngle = UTIL_YawAngleBetweenOrigin(pev, m_vMoveToVector);
	}

	if (pev->waterlevel > 0)
	{
		if (m_fUpTime < gpGlobals->time)
		{
			if (m_vMoveToVector.z < pev->origin.z)
			{
				m_fUpSpeed = -m_fMaxSpeed;
			}
			else if (m_vMoveToVector.z > pev->origin.z)
			{
				m_fUpSpeed = m_fMaxSpeed;
			}
		}

		// If bot is trying to get back on land, decrease the up speed to water accelerate
		if (m_fUpSpeed > 0)
		{
			if (UTIL_PointContents(m_vMoveToVector) != CONTENTS_WATER)
			{
				pev->button &= ~IN_JUMP;
				m_fUpSpeed = m_vMoveToVector.z - pev->origin.z;

				m_fUpSpeed = std::min(m_fUpSpeed, m_fMaxSpeed);
			}
		}
	}
	// skulk wanting to climb?
	else if (IsSkulk() && iCurrentClimbState != BOT_CLIMB_NONE)
	{
		// use up-speed
		if (m_vMoveToVector.z < pev->origin.z)
		{
			m_fUpSpeed = -m_fMaxSpeed;
		}
		else if (m_vMoveToVector.z + pev->size.z / 2 > pev->origin.z)
		{
			m_fUpSpeed = m_fMaxSpeed;
		}
	}

	UTIL_FixFloatAngle(&fAngle);

	// botmans code! (me maths suxorz...sorta)
	const float radians = fAngle * static_cast<float>(M_PI) / 180.0f; // degrees to radians
	const float flMove = std::cos(radians);
	const float flSide = std::sin(radians);
	//

	/* // <-- add extra slash to uncomment this code
	// Spread the angle onto a scale from -1 to 1 (-1 being left, 1 being right)
	flSide = fAngle;

	if ( flSide < -90.0f )
	{
		while (flSide < -90.0f)
			flSide+=90.0f;

		flSide = -90.0f - flSide;
	}

	if ( flSide > 90.0f )
	{
		while (flSide > 90.0f)
			flSide-=90.0f;

		flSide = 90.0f - flSide;
	}

	flSide/=90.0f;

	// wrap angle onto a scale for -1 being backwards and 1 being forwards
	// Flip scale for forward/back

	if( fAngle >= 0.0f )
		flMove = 1 - (fAngle/90.0f);
	else
		flMove = 1 + (fAngle/90.0f);

	if( flMove < -1.0f )
		flMove += 1.0f;
	else if ( flMove  > 1.0f )
		flMove -= 1.0f;

	//*/

	m_fMoveSpeed = m_fIdealMoveSpeed * flMove;

	// dont want this to override strafe speed if we're trying
	// to strafe to avoid a wall for instance.
	if (m_fStrafeTime < gpGlobals->time)
		m_fStrafeSpeed = m_fIdealMoveSpeed * flSide;

	if (iCurrentClimbState == BOT_CLIMB_CLIMBING && !IsSkulk())//|| (IsSkulk()&&(iCurrentClimbState == BOT_CLIMB_NOT_TOUCHING)) )
	{
		// need to hold in forward button to make bot move on ladder
		pev->button |= IN_FORWARD;
	}

	float fMoveSpeed = m_fMoveSpeed;
	float fStrafeSpeed = m_fStrafeSpeed;

	if (fMoveSpeed < 0.0f)
		fMoveSpeed = -fMoveSpeed;
	if (fStrafeSpeed < 0.0f)
		fStrafeSpeed = -fStrafeSpeed;

	// moving less than 1.0 units/sec? just stop to
	// save bot jerking around..
	if (fMoveSpeed < 1.0f)
		m_fMoveSpeed = 0.0f;
	if (fStrafeSpeed < 1.0f)
		m_fStrafeSpeed = 0.0f;

	if (gBotGlobals.IsMod(MOD_HL_RALLY))
	{
		const float fSpeed = pev->velocity.Length2D();

		if (m_iGear < 5)
		{
			if (fSpeed < m_fIdealMoveSpeed)
			{
				FakeClientCommand(m_pEdict, "gearup");
				m_iGear++;
			}
		}

		if (m_iGear > 2)
		{
			if (fSpeed < m_fIdealMoveSpeed)
			{
				FakeClientCommand(m_pEdict, "geardown");
				m_iGear--;
			}
		}

		// go into reverse!!!
		if (m_iGear > -1)
		{
			if (m_fMoveSpeed < 0.0f)
			{
				FakeClientCommand(m_pEdict, "geardown");
				m_iGear--;

				m_fMoveSpeed = -m_fMoveSpeed;
			}
		}
	}
}

// CTF rune classname to its CTF_RUNE_* bit, or 0 - [APG]RoboCop[CL]
static int UTIL_GetCTFRuneFlag(const char* szClassname)
{
	if (FStrEq(szClassname, "item_ctfaccelerator"))
		return CTF_RUNE_ACCELERATOR;
	if (FStrEq(szClassname, "item_ctfbackpack"))
		return CTF_RUNE_BACKPACK;
	if (FStrEq(szClassname, "item_ctfportablehev"))
		return CTF_RUNE_PORTABLEHEV;
	if (FStrEq(szClassname, "item_ctfregeneration"))
		return CTF_RUNE_REGENERATION;

	return 0;
}

// One of each kind at most, so a rune already carried can't be picked up - [APG]RoboCop[CL]
bool CBot::WantsCTFRune(const char* szClassname) const
{
	if (FStrEq(szClassname, "item_ctflongjump"))
		return !m_bHasLongJump;

	const int iRune = UTIL_GetCTFRuneFlag(szClassname);

	return iRune != 0 && !(m_iCTFRunes & iRune);
}

// Searches the world, not the visible list: runes are rarely in view and vanish from it
// once taken - [APG]RoboCop[CL]
bool CBot::CTFRuneAvailableAt(const edict_t* pSpawnPoint) const
{
	// Carrying one of everything, so skip the search
	if (m_bHasLongJump && m_iCTFRunes == CTF_RUNE_ALL)
		return false;

	edict_t* pEnt = nullptr;

	while ((pEnt = UTIL_FindEntityInSphere(pEnt, pSpawnPoint->v.origin, CTF_RUNE_SPAWN_RADIUS)) != nullptr)
	{
		// EF_NODRAW means taken and waiting to respawn
		if (!(pEnt->v.effects & EF_NODRAW) && WantsCTFRune(STRING(pEnt->v.classname)))
			return true;
	}

	return false;
}

bool CBot::CanPickup(const edict_t* pPickup) const
{
	// if entity can be picked up by player return true,
	if (pPickup == nullptr)
		return false;

	if (m_fPickupItemTime > gpGlobals->time)
		return false;

	if (pPickup->v.effects & EF_NODRAW)
		return false;

	if (pPickup->v.origin.z > pev->origin.z + MAX_JUMP_HEIGHT)
		return false;
	// too high up

	switch (gBotGlobals.m_iCurrentMod)
	{
	case MOD_NS:
		if (IsMarine())
		{
			return pPickup->v.iuser3 == AVH_USER3_MARINEITEM;
		}
		break;
	case MOD_BUMPERCARS:
		if (std::strcmp("item_powerup", STRING(pPickup->v.netname)) == 0)
			return true;
		break;
		/*case MOD_TFC:
		{
			char* szClassname = const_cast<char*>(STRING(pPickup->v.classname));

			if (pev->playerclass == TFC_CLASS_ENGINEER)
			{
				if (FStrEq(szClassname, "weaponbox"))
					return true;
			}
			if (std::strncmp(szClassname, "item_armor", 10) == 0)
			{
				if (pev->armorvalue < UTIL_TFC_getMaxArmor(m_pEdict))
					return true;
			}
			else if (FStrEq(szClassname, "item_healthkit"))
				return pev->health < pev->max_health;
			else if (gBotGlobals.TFC_IsAvailableFlag(pPickup, pev->team))
				return true;
		}
		break;*/
	case MOD_RC:
	case MOD_RC2:
		/*case MOD_SVENCOOP:
		{
			char* szClassname = const_cast<char*>(STRING(pPickup->v.classname));

			// i can pick up weapons...
			if (std::strncmp(szClassname, "weapon_", 7) == 0)
			{
				if (!m_Weapons.HasWeapon(m_pEdict, szClassname))
					return true;
			}
			else if (std::strncmp(szClassname, "item_", 5) == 0)
			{
				if (FStrEq(&szClassname[5], "healthkit"))
					return pev->health < pev->max_health;
				else if (FStrEq(&szClassname[5], "longjump"))
				{
					// if bot doesnt have the longjump then pick it up.
					// otherwise, ignore it
					return !m_bHasLongJump;
				}
			}

			// ammo....?
		}
		break;*/
	case MOD_DMC:
	{
		const char* szClassname = const_cast<char*>(STRING(pPickup->v.classname));

		// quad damage etc..
		if (std::strncmp(szClassname, "item_artifact", 13) == 0)
			return true;
	}
	break;
	case MOD_TS:
	{
		const char* szClassname = const_cast<char*>(STRING(pPickup->v.classname));

		// quad damage etc..
		if (std::strncmp(szClassname, "ts_powerup", 10) == 0)
			return true;
		if (std::strcmp(szClassname, "ts_groundweapon") == 0)
			return TSWantsPickup(pPickup);
	}
	break;
	case MOD_AHL:
	{
		// Action Half-Life pickups [APG]RoboCop[CL]
		// TODO: confirm AHL entity classnames against a live server
		const char* szClassname = const_cast<char*>(STRING(pPickup->v.classname));

		// Standard HL-style weapons
		if (std::strncmp(szClassname, "weapon_", 7) == 0)
			return !m_Weapons.HasWeapon(m_pEdict, szClassname);
		// Ammo
		if (std::strncmp(szClassname, "ammo_", 5) == 0)
			return true;
		// Bandages — central to AHL gameplay (heals bleeding); pick up if not full health
		if (FStrEq(szClassname, "item_bandage"))
			return pev->health < pev->max_health;
		// Generic health/armor
		if (FStrEq(szClassname, "item_healthkit"))
			return pev->health < pev->max_health;
		if (std::strncmp(szClassname, "item_armor", 10) == 0 || FStrEq(szClassname, "item_battery"))
			return pev->armorvalue < 100;
	}
	break;
	case MOD_SI:
	{
		const char* szClassname = const_cast<char*>(STRING(pPickup->v.classname));

		// Pick up weapons we don't already have
		if (std::strncmp(szClassname, "weapon_", 7) == 0)
		{
			return !m_Weapons.HasWeapon(m_pEdict, szClassname);
		}
		// Pick up ammo
		if (std::strncmp(szClassname, "ammo_", 5) == 0)
			return true;
		// Pick up health kits if we need health
		if (FStrEq(szClassname, "item_healthkit"))
			return pev->health < pev->max_health;
		// Pick up generic items
		if (FStrEq(szClassname, "weapon_generic"))
			return true;
		// S&I core: loose resources on the floor (free for either team to grab and run home)
		if (FStrEq(szClassname, "item_resource"))
			return true;
	}
	break;
	case MOD_GEARBOX:
	{
		const char* szClassname = STRING(pPickup->v.classname);

		// Rune pickup diagnostic, on hold. Uncomment and use "rcbot debug see 1" - [APG]RoboCop[CL]
		/*
		if (gBotGlobals.IsDebugLevelOn(BOT_DEBUG_SEE_LEVEL) &&
			(std::strncmp(szClassname, "item_", 5) == 0 || std::strstr(szClassname, "ctf") != nullptr))
		{
			const int iRuneSeen = UTIL_GetCTFRuneFlag(szClassname);

			DebugMessage(BOT_DEBUG_SEE_LEVEL, nullptr, 0,
				"CanPickup() %s sees '%s' | rune bit %d | held runes %d | hasLongJump %d",
				m_szBotName, szClassname, iRuneSeen, m_iCTFRunes, m_bHasLongJump ? 1 : 0);
		}
		*/

		// Single player long jump module
		if (FStrEq(szClassname, "item_longjump"))
			return !m_bHasLongJump;

		// Powerup spawn marker, wanted while a rune we need rests by it. The marker has to be visible,
		// the rune doesn't. Turns false once the rune is taken, which ends BOT_TASK_PICKUP_ITEM.
		// Dropped runes aren't near a marker, so WantsCTFRune() below covers those - [APG]RoboCop[CL]
		if (FStrEq(szClassname, CTF_POWERUP_SPAWN_CLASSNAME))
			return CTFRuneAvailableAt(pPickup);

		if (WantsCTFRune(szClassname))
			return true;
	}
	break;
	case MOD_WW:
	{
		const char* szClassname = const_cast<char*>(STRING(pPickup->v.classname));

		// Spell books (mana/ammo pickups on the ground and in spawn rooms)
		if (FStrEq(szClassname, "ammo_spellbook"))
			return true;
		// Health kits
		if (FStrEq(szClassname, "item_healthkit"))
			return pev->health < pev->max_health;
		// Armor
		if (std::strncmp(szClassname, "item_armor", 10) == 0)
			return pev->armorvalue < 100;
		// CTF-style flags (item_tfgoal)
		if (FStrEq(szClassname, "item_tfgoal"))
			return true;
	}
	break;
	default:
		return false;
	}

	return false;
}

bool CBot::Touch(edict_t* pentTouched)
{
	const entvars_t* pentTouchedpev = &pentTouched->v;

	char* szClassname = const_cast<char*>(STRING(pentTouched->v.classname));

	// to avoid sticking to other bots..
	/*if (gBotGlobals.IsConfigSettingOn(BOT_CONFIG_UNSTICK))
	{
		// dont jump while holding minigun (forces bot to drop minigun)
		if (!IsHoldingMiniGun() && m_fMoveSpeed && pentTouchedpev->flags & FL_FAKECLIENT && pev->flags & FL_ONGROUND
			&& pentTouchedpev->flags & FL_ONGROUND && !IsOnLadder() && pev->groundentity != pentTouched)
		{
			if (!m_CurrentTask || m_CurrentTask->Task() != BOT_TASK_HUMAN_TOWER)
			{
				if (RANDOM_LONG(0, 1))
				{
					JumpAndDuck();
				}
				else
				{
					pev->button &= ~IN_JUMP;
					pev->button &= ~IN_DUCK;
				}
			}
		}
	}*/

	if (pentTouched->v.solid == SOLID_TRIGGER)
	{
		// update our long jump state so we know we have it.
		if (std::strcmp(szClassname, "item_longjump") == 0 ||
			std::strcmp(szClassname, "item_ctflongjump") == 0)
			m_bHasLongJump = true;
		else if (const int iRune = UTIL_GetCTFRuneFlag(szClassname); iRune != 0)
			m_iCTFRunes |= iRune;
		else if (!m_bHasFlag && std::strcmp(szClassname, "item_tfgoal") == 0)
			m_bHasFlag = true;
		else if (!m_bHasFlag && std::strcmp(szClassname, "item_ctfflag") == 0)
		{
			m_bHasFlag = true;
#ifdef RCBOT_META_BUILD
			MDLL_Touch(pentTouched, m_pEdict);
#else
			extern DLL_FUNCTIONS other_gFunctionTable;

			(*other_gFunctionTable.pfnTouch)(pentTouched, m_pEdict);
#endif
			if (pentTouched->v.owner == m_pEdict)
			{
				m_Tasks.FlushTasks();
				m_bHasFlag = true;
				m_stBotPaths.Destroy();

				m_pFlag = pentTouched;
			}

			return true;
		}
	}

	if (gBotGlobals.IsDebugLevelOn(BOT_DEBUG_TOUCH_LEVEL))
		DebugMessage(BOT_DEBUG_TOUCH_LEVEL, nullptr, 0, "Touch() %s touched %s", m_szBotName, szClassname);

	// touched the thing i want to pick up
	if (m_pPickupEntity == pentTouched)
	{
		if ((m_CurrentTask = m_Tasks.CurrentTask()) != nullptr)
		{
			if (m_CurrentTask->Task() == BOT_TASK_PICKUP_ITEM &&
				m_CurrentTask->TaskEdict() == m_pPickupEntity)
			{
				m_Tasks.FinishedCurrentTask();
			}
		}

		m_fPickupItemTime = gpGlobals->time + RANDOM_FLOAT(5.0f, 10.0f);

		m_pPickupEntity = nullptr;

		return false;
	}

	if (pentTouched->v.solid != SOLID_TRIGGER)
	{
		constexpr bool bIsMoving = false;
		const bool bIsDoor = std::strncmp(szClassname, "func_door", 9) == 0 || std::strncmp(szClassname, "func_plat", 9) == 0;

		if (bIsDoor)
		{
			if (bIsMoving == BotFunc_EntityIsMoving(pentTouchedpev))
				m_fLastSeeWaypoint = 0;
		}

		const bool bUsingLift = m_Tasks.HasSchedule(BOT_SCHED_USE_LIFT);

		if (bIsDoor && m_iCurrentWaypointIndex != -1)
		{
			// not still trying to use a lift
			if (pentTouched->v.movedir.z)
			{
				// traceline spammage
				if (WaypointOrigin(m_iCurrentWaypointIndex).z > GetGunPosition().z + MAX_JUMP_HEIGHT || !FVisible(m_vMoveToVector))
				{
					if (edict_t* pBestTarget = BotFunc_FindNearestButton(pev->origin, &pentTouched->v))
					{
						const int iNewScheduleId = m_Tasks.GetNewScheduleId();

						if constexpr (false)
							// lift is already moving, dont need to press the button anymore
							// remove the lift schedule
						{
							m_Tasks.FinishSchedule(BOT_SCHED_USE_LIFT);
						}
						else if (!bUsingLift)
							// Add the lift schedule
						{
							AddPriorityTask(CBotTask(BOT_TASK_USE, iNewScheduleId, pBestTarget));
							AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pBestTarget));
							m_Tasks.GiveSchedIdDescription(iNewScheduleId, BOT_SCHED_USE_LIFT);
							m_Tasks.SetTimeToCompleteSchedule(iNewScheduleId, RANDOM_FLOAT(10.0f, 15.0f));
						}
					}
					else
					{
						const float fRange = pentTouched->v.size.Length2D();

						const int iWpt = WaypointFindNearestGoal(GetGunPosition(), m_pEdict, fRange, -1, W_FL_LIFT, &m_FailedGoals);

						if (iWpt != -1)
						{
							char* szClassnames[3] = { "func_button","button_target","func_rot_button" };

							if (edict_t* pButton = UTIL_FindNearestEntity(szClassnames, 3, WaypointOrigin(iWpt), fRange, true))
							{
								const int iScheduleId = m_Tasks.GetNewScheduleId();

								const CBotTask* pCurrentTask = m_Tasks.CurrentTask();
								CBotTask CurrentTask = CBotTask(BOT_TASK_NONE);

								if (pCurrentTask)
									CurrentTask = *pCurrentTask;

								m_Tasks.FlushTasks();

								//AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH,
								AddTask(CBotTask(BOT_TASK_FIND_PATH, iScheduleId, pButton));
								AddTask(CBotTask(BOT_TASK_USE, iScheduleId, pButton));

								if (CurrentTask.Task() != BOT_TASK_NONE)
									AddTask(CurrentTask);

								m_Tasks.GiveSchedIdDescription(iScheduleId, BOT_SCHED_USE_LIFT);
							}
						}
					}
				}
			}
		}

		if (bIsDoor)
		{
			if constexpr (false)
			{
				bool bWait = true;

				if (m_iCurrentWaypointIndex != -1)
				{
					if (FVisible(WaypointOrigin(m_iCurrentWaypointIndex)))
					{
						float fZcomp = m_vMoveToVector.z - pev->origin.z;

						if (fZcomp < 0)
							fZcomp = -fZcomp;

						bWait = fZcomp >= 36;
					}
				}

				if (bWait)
				{
					if ((EntityOrigin(pentTouched) - pev->origin).Length2D() > pentTouchedpev->size.Length2D() / 3)
					{
						const Vector vPentOrigin = EntityOrigin(pentTouched);
						SetMoveVector(vPentOrigin);
					}
					else
					{
						StopMoving();
					}
				}
			}
			else
			{
				// Use only door
				if (gBotGlobals.IsMod(MOD_DMC) && (pentTouched->v.health > 0 || pentTouched->v.spawnflags & 256))
				{
					const Vector vOrigin = EntityOrigin(pentTouched);

					// If the door is blocking a path I can't walk by..
					if (vOrigin.z > pev->absmin.z + 16)
					{
						const CBotTask UseTask = CBotTask(BOT_TASK_USE, 0, pentTouched, -1);

						if (!m_Tasks.HasTask(UseTask))
							AddPriorityTask(UseTask);
					}
				}
			}
		}
	}

	// touching a hurt that hurst me (doesnt give health...)
	/*if ( (std::strcmp(szClassname,"trigger_hurt") == 0) && (pentTouched->v.dmg > 0) && (!m_pEnemy))
	{
		m_pAvoidEntity = pentTouched; // avoid it...
	}*/

	return false;
}

bool BotFunc_EntityIsMoving(const entvars_t* pev)
{
	const Vector velocity = pev->velocity;
	const Vector avelocity = pev->avelocity;

	return velocity.x || velocity.y || velocity.z ||
		avelocity.x || avelocity.y || avelocity.z;
}

void CBot::Blocked(const edict_t* pentBlocked)
{
	char* szClassname = const_cast<char*>(STRING(pentBlocked->v.classname));

	const entvars_t* pentBlockedpev = &pentBlocked->v;

	if (pentBlockedpev->flags & FL_WORLDBRUSH && pentBlockedpev->velocity.z)
	{
		this->m_bKill = true;
	}

	if (gBotGlobals.IsDebugLevelOn(BOT_DEBUG_BLOCK_LEVEL))
		DebugMessage(BOT_DEBUG_BLOCK_LEVEL, nullptr, 0, "Block() %s blocked by %s", szClassname, m_szBotName);
}

/*void CBot :: workButtons ()
{
}*/

bool CBot::hasBlink() const
{
	return m_Weapons.HasWeapon(m_pEdict, static_cast<int>(NSWeapon::BLINK));
}

void CBot::RunPlayerMove()
{
	UpdateMsec();

	//Fix by w00tguy https://github.com/wootguy/rcbot/commit/e3ebac2372b8639f8a2d56f51b32bc7bdb3543ea
	constexpr int MIN_MSEC_THRESHOLD = 10;

	if (m_iMsecVal < MIN_MSEC_THRESHOLD) {
		return; // wait for more time to pass to prevent slow motion at high framerates
	}

	m_fLastCallRunPlayerMove = gpGlobals->time;

	UTIL_FixAngles(&pev->angles);
	UTIL_FixAngles(&pev->v_angle);

	if (m_iCurrentWaypointFlags & W_FL_STAY_NEAR)
	{
		m_fIdealMoveSpeed = m_fMaxSpeed / 2;
	}
	else
		m_fIdealMoveSpeed = m_fMaxSpeed;

	//
	// If duck and jump times are in range then duck or jump!
	//{{
	// dont want skulks to accidently fall off walls (crouch lets them unwall stick)
	if ((!IsSkulk() && m_iCurrentWaypointFlags & W_FL_CROUCH) || (m_fStartDuckTime <= gpGlobals->time && m_fEndDuckTime > gpGlobals->time))
	{
		Duck();
	}

	if (m_fStartJumpTime <= gpGlobals->time && m_fEndJumpTime > gpGlobals->time) {
		Jump();
	}
	//}}

	// AHL stunt-dive prevention: pressing IN_DUCK + IN_JUMP together while moving
	// triggers AHL's stunt-dive in pm_shared, which applies a huge velocity boost
	// (visible as "speedhacking" — bot warps forward at 700+ vel against maxs=280).
	// When both buttons are set on the same tick in MOD_AHL, drop IN_DUCK so we
	// only get a regular jump. The bot's nav rarely needs both simultaneously
	// — anywhere it does, JUMP is the more important nav input. [APG]RoboCop[CL]
	if (gBotGlobals.IsMod(MOD_AHL) && (pev->button & IN_JUMP) && (pev->button & IN_DUCK))
	{
		pev->button &= ~IN_DUCK;
	}

	if (m_fHoldAttackTime > gpGlobals->time) {
		PrimaryAttack();
	}
	/*if (gBotGlobals.IsMod(MOD_TFC))
	{
		if (m_iGrenadeHolding && m_fGrenadePrimeTime <= gpGlobals->time)
		{
			if (m_iGrenadeHolding == 1)
			{
				//	FakeClientCommand(m_pEdict,"+gren1");
				FakeClientCommand(m_pEdict, "-gren1");
			}
			else if (m_iGrenadeHolding == 2)
			{
				//	FakeClientCommand(m_pEdict,"+gren2");
				FakeClientCommand(m_pEdict, "-gren2");
			}
		}
	}*/

	// A usercmd weapon change must reach the mod as a real client's does: CmdStart, the move,
	// then CmdEnd, with this frame's msec - [APG]RoboCop[CL]
	const bool bSendWeaponSelect = gBotGlobals.IsMod(MOD_TS) && m_iTSPendingSelectSend > 0;

	if (bSendWeaponSelect)
		TSSendPendingWeaponSelect();

	//TODO: Don't convert `pev->button` and `pev->impulse` into C++ casts
	//otherwise TS bots won't stunt dive [APG]RoboCop[CL]
	(*g_engfuncs.pfnRunPlayerMove)(m_pEdict, pev->angles, m_fMoveSpeed, m_fStrafeSpeed, m_fUpSpeed, pev->button,
		pev->impulse, m_iMsecVal);

	if (bSendWeaponSelect)
	{
#ifndef RCBOT_META_BUILD
		CmdEnd(m_pEdict);
#else
		MDLL_CmdEnd(m_pEdict);
#endif
		m_iTSPendingSelectSend = 0;
	}

	// Diagnostic: uncomment to see per-tick movement values for the first bot only.
	// Useful for chasing AHL-style stutter / speedhack symptoms. [APG]RoboCop[CL]
	//if (this == &gBotGlobals.m_Bots[0])
	//	BotMessage(nullptr, 0, "move t=%.2f msec=%u vel=%.0f maxs=%.0f move=%.0f strafe=%.0f btn=0x%X",
	//		gpGlobals->time, m_iMsecVal, pev->velocity.Length(), pev->maxspeed,
	//		m_fMoveSpeed, m_fStrafeSpeed, pev->button);
}

void CBot::ThrowGrenade(const edict_t* pEnemy, int preference, const bool bDontPrime)
{
	// choose error
	const float gren_speed = RANDOM_FLOAT(330.0f, 390.0f);
	const float dist = DistanceFromEdict(pEnemy);
	float ftime = dist / gren_speed;

	// wont reach before exploding
	if (!bDontPrime && ftime > 3.909f)
		return;

	if (!bDontPrime)
	{
		ftime = std::max(ftime, 0.4f);

		ftime = 3.909f - ftime;
	}
	else
		ftime = 0.1f;

	// time to hold grenade before releasing
	m_fGrenadePrimeTime = gpGlobals->time + ftime;

	if (preference == 0)
		preference = RANDOM_LONG(1, 2);

	/// TFC
	/*if (preference == 1)
	{
		FakeClientCommand(m_pEdict, "+gren1");
		m_iGrenadeHolding = 1;
	}
	else
	{
		FakeClientCommand(m_pEdict, "+gren2");
		m_iGrenadeHolding = 2;
	}*/

	if (dist < 200.0f)
	{
		RunForCover(EntityOrigin(pEnemy), true);
	}
}

bool CBot::ThrowingGrenade() const
{
	return m_iGrenadeHolding && m_fGrenadePrimeTime > gpGlobals->time;
}

void CBot::UpdateMsec()
{
	// Clamp BEFORE the cast — static_cast<unsigned char> on a float > 255 wraps,
	// turning e.g. a 256 ms gap into 0 ms (bot doesn't move) or 300 ms into 44 ms.
	// That manifests as occasional teleport-style stutters / "speedhacking". [APG]RoboCop[CL]
	float fMsec = (gpGlobals->time - m_fLastCallRunPlayerMove) * 1000.0f;
	fMsec = std::max(fMsec, 0.0f);
	fMsec = std::min(fMsec, 255.0f);
	m_iMsecVal = static_cast<unsigned char>(fMsec);

    m_iMsecVal = std::min(m_iMsecVal, static_cast<decltype(m_iMsecVal)>(255));
}

edict_t* CBot::FindEnemy()
// Search the bot visibles for a good enemy
// ie. nearby and isn't running fast..
{
	const edict_t* pOldEnemy = m_pEnemy;
	// If bot is shooting a structure in NS
	// keep looking for more important structures to shoot
	// OR more importantly other players
	if (m_pEnemy && m_fNextGetEnemyTime < gpGlobals->time)
	{
		if (gBotGlobals.IsNS())
		{
			if (EntityIsAlienStruct(m_pEnemy) || EntityIsMarineStruct(m_pEnemy))
			{
				m_pEnemy = nullptr;

				m_fNextGetEnemyTime = gpGlobals->time + RANDOM_FLOAT(0.75f, 1.25f);
			}
		}
		else if (gBotGlobals.IsMod(MOD_TS))
		{
			m_pEnemy = nullptr;

			m_fNextGetEnemyTime = gpGlobals->time + RANDOM_FLOAT(0.75f, 1.25f);
		}
	}

	if (m_pEnemy == nullptr)
	{
		// Set up priorities for enemies
		// i.e. which enemies to choose first
		int iBestPriority = 0;

		float fBestFitness = 0;

		//dataStack<edict_t*> tempStack;

		edict_t* pEntity;

		// search list of visibles
		//tempStack = m_stBotVisibles;

		m_pVisibles->resetIter();
		//return NULL;

		while ((pEntity = m_pVisibles->nextVisible()) != nullptr)//!tempStack.IsEmpty() )
		{
			//pEntity = tempStack.ChooseFromStack();

			if (pEntity == pOldEnemy)
				continue;

			if (IsEnemy(pEntity))
			{
				const float fDistance = DistanceFromEdict(pEntity);
				////
				// try to go behind enemy if spy for knife attack
				/*if (gBotGlobals.IsMod(MOD_TFC))
				{
					if (pev->playerclass == TFC_CLASS_SPY)
					{
						if (m_bIsDisguised)
						{
							if (pEntity->v.flags & FL_MONSTER)
							{
								if (fDistance > 400.0f)
									continue;
							}
							else if (fDistance > 100.0f)
								continue;
							else if (BotFunc_FInViewCone(&pev->origin, pEntity))
								continue;
						}
					}
				}*/

				// default enemy priority
				int iPriority = 10;

				const entvars_t* pEnemypev = &pEntity->v;

				CBotReputation* pRep = nullptr;

				if (pEnemypev->flags & FL_CLIENT)
				{
					if (const CClient* pEnemyClient = gBotGlobals.m_Clients.GetClientByEdict(pEntity))
					{
						pRep = this->m_Profile.m_Rep.GetRep(pEnemyClient->GetPlayerRepId());

						if (pRep)
						{
							const int iRep = pRep->CurrentRep();

							// add higher priority depending on bad reputation
							iPriority = BOT_MAX_REP - iRep;
						}
					}
				}

				const float fFitness = fDistance + pEnemypev->velocity.Length();

				const char* szClassname = const_cast<char*>(STRING(pEnemypev->classname));

				if (std::strcmp("func_breakable", szClassname) == 0)
				{
					// breakables are less priority than enemy monsters/players etc.
					iPriority = 5;
				}

				switch (gBotGlobals.m_iCurrentMod)
				{
				case MOD_NS:
					// lower priorities for structures.
					if (EntityIsAlienStruct(pEntity))
					{
						// always shoot hive regardless of other players
						// (hive has higher priority than players : 10)
						if (pEntity->v.iuser3 == AVH_USER3_HIVE)
							iPriority = 11;
						else
							iPriority = 8;
					}
					else if (EntityIsMarineStruct(pEntity))
						iPriority = 8;
					break;
					/*case MOD_GEARBOX: //TODO: Allow bots to focus attacking capper [APG]RoboCop[CL]
					if (pEntity->v.flags & FL_CLIENT)
					{
						// flag carrier
						if (m_bHasFlag(pEntity))
							iPriority = 12;
					}
					break;*/
					/*case MOD_TFC:
						// Teleporter/disp/sentry gun (quick check)
						if (pEntity->v.flags & FL_MONSTER)
							iPriority = 12;
						else if (pEntity->v.flags & FL_CLIENT)
						{
							// flag carrier
							if (UTIL_TFC_PlayerHasFlag(pEntity))
								iPriority = 13;
							else if (pev->playerclass == pEntity->v.playerclass)
								iPriority = 11;
						}
						break;*/
				default:
					break;
				}

				if (iPriority >= iBestPriority && (!m_pEnemy || fFitness < fBestFitness))
				{
					m_pEnemy = pEntity;
					fBestFitness = fFitness;
					m_pEnemyRep = pRep;

					// update best priority
					iBestPriority = iPriority;
				}
			}
		}

		if (m_pEnemy)
		{
			// TS re-picks its enemy about once a second. Don't let that push an attack task in front
			// of a cover schedule (reloading a dry gun or clearing a grenade) - [APG]RoboCop[CL]
			if (!gBotGlobals.IsMod(MOD_TS) || !TSKeepingCover())
			{
				m_Tasks.RemoveSimilarTask(BOT_TASK_NORMAL_ATTACK);
				AddPriorityTask(CBotTask(BOT_TASK_NORMAL_ATTACK, m_Tasks.GetNewScheduleId(), m_pEnemy));
			}

			EnemyFound(m_pEnemy);
		}
	}

	/*if (m_pEnemy)
	{
		if (gBotGlobals.IsMod(MOD_TFC) && pev->playerclass == TFC_CLASS_DEMOMAN && m_bPlacedPipes)
		{
			if ((EntityOrigin(m_pEnemy) - m_vPipeLocation).Length() < 200)
			{
				SecondaryAttack();
				m_bPlacedPipes = false;
			}
		}
	}

		// if something mucked up
		if ( gBotGlobals.IsNS() )
		{
			if ( m_pEnemy )
			{
				m_CurrentTask = m_Tasks.CurrentTask();

				if ( !m_CurrentTask )
					AddPriorityTask(CBotTask(BOT_TASK_NORMAL_ATTACK,m_Tasks.GetNewScheduleId(),m_pEnemy));
			}
		}
	*/
	return m_pEnemy;
}

bool EntityIsMarine(edict_t* pEdict)
{
	switch (pEdict->v.iuser3)
	{
	case AVH_USER3_MARINE_PLAYER:
		return true;
	default:
		break;
	}

	return EntityIsMarineStruct(pEdict);
}

bool EntityIsMarineStruct(const edict_t* pEdict)
{
	switch (pEdict->v.iuser3)
	{
	case AVH_USER3_COMMANDER_STATION:
	case AVH_USER3_TURRET_FACTORY:
	case AVH_USER3_ARMORY:
	case AVH_USER3_ADVANCED_ARMORY:
	case AVH_USER3_ARMSLAB:
	case AVH_USER3_PROTOTYPE_LAB:
	case AVH_USER3_OBSERVATORY:
	case AVH_USER3_CHEMLAB:
	case AVH_USER3_MEDLAB:
	case AVH_USER3_NUKEPLANT:
	case AVH_USER3_TURRET:
	case AVH_USER3_SIEGETURRET:
	case AVH_USER3_RESTOWER:
	case AVH_USER3_PLACEHOLDER:
	case AVH_USER3_INFANTRYPORTAL:
	case AVH_USER3_NUKE:
	case AVH_USER3_PHASEGATE:
	case AVH_USER3_ADVANCED_TURRET_FACTORY:
		return true;
	default:
		break;
	}

	return false;
}

bool EntityIsAlien(edict_t* pEdict)
{
	switch (pEdict->v.iuser3)
	{
	case AVH_USER3_ALIEN_PLAYER1:
	case AVH_USER3_ALIEN_PLAYER2:
	case AVH_USER3_ALIEN_PLAYER3:
	case AVH_USER3_ALIEN_PLAYER4:
	case AVH_USER3_ALIEN_PLAYER5:
	case AVH_USER3_ALIEN_EMBRYO:
		return true;
	default:
		break;
	}
	return EntityIsAlienStruct(pEdict);
}

bool EntityIsAlienStruct(const edict_t* pEdict)
{
	switch (pEdict->v.iuser3)
	{
	case AVH_USER3_HIVE:
	case AVH_USER3_DEFENSE_CHAMBER:
	case AVH_USER3_MOVEMENT_CHAMBER:
	case AVH_USER3_OFFENSE_CHAMBER:
	case AVH_USER3_SENSORY_CHAMBER:
	case AVH_USER3_ALIENRESTOWER:
	{
		return true;
	}
	default:
		break;
	}
	return false;
}

//
// IS ENEMY
//
// return true if pEntity is an enemy and can be damaged
// return false if not.
bool CBot::IsEnemy(edict_t* pEntity)
{
	//	int iUser3 = pEntity->v.iuser3;

	if (pEntity == nullptr || pEntity == m_pEdict)
		return false; // can't shoot self...!

	if (pEntity->v.takedamage == DAMAGE_NO)
	{
		// A Science and Industry scientist is knocked out with the briefcase, not damaged, so it
		// can be DAMAGE_NO. Let it through to the MOD_SI case below - [APG]RoboCop[CL]
		if (!gBotGlobals.IsMod(MOD_SI) || !FStrEq(STRING(pEntity->v.classname), "monster_scientist"))
			return false; // can't shoot it...
	}

	if (pEntity->v.effects & EF_NODRAW)
		return false; // can't see it

	switch (gBotGlobals.m_iCurrentMod)
	{
	case MOD_HL_RALLY:
		return false;
	case MOD_NS:
	{
		const int iBestWeaponId = m_Weapons.GetBestWeaponId(this, pEntity);

		if (iBestWeaponId <= 0)
			return false;

		if (pEntity->v.iuser3 == AVH_USER3_BREAKABLE)
		{
			const CBotWeapon* pBestWeapon = m_Weapons.GetWeapon(iBestWeaponId);

			if (pBestWeapon)
			{
				if (pBestWeapon->IsMelee())
				{
					if (EntityOrigin(pEntity).z > pev->origin.z + MAX_JUMP_HEIGHT)
						return false;
				}
			}

			return BotFunc_BreakableIsEnemy(pEntity, m_pEdict);
		}

		if (!EntityIsAlive(pEntity))
			return false;

		///////////////////////////
		//
		// For marine VS marines / aliens VS aliens
		if (gBotGlobals.IsConfigSettingOn(BOT_CONFIG_ABNORMAL_GAME))
		{
			return (EntityIsMarine(pEntity) || EntityIsAlien(pEntity)) && (pEntity->v.team && pEntity->v.team != pev->team);
		}
		//
		///////////////////////////

		if (IsAlien())
		{
			return EntityIsMarine(pEntity);
		}
		else if (IsMarine())
		{
			if (EntityIsAlien(pEntity))
			{
				if (!(pEntity->v.iuser4 & MASK_VIS_SIGHTED))
					return false;
				if (pEntity->v.iuser4 & MASK_VIS_DETECTED)
				{
					// detected but not seen
					//
				}
				return true;
			}
		}
	}

	break;
	case MOD_DMC:
	{
		if (!EntityIsAlive(pEntity))
			return false;

		if (!gBotGlobals.m_bTeamPlay)
			return pEntity->v.flags & FL_CLIENT;
		if (pEntity->v.flags & FL_CLIENT)  // different model for team play
		{
			char* infobuffer1 = (*g_engfuncs.pfnGetInfoKeyBuffer)(m_pEdict);
			char* infobuffer2 = (*g_engfuncs.pfnGetInfoKeyBuffer)(pEntity);

			const char* model1 = g_engfuncs.pfnInfoKeyValue(infobuffer1, "model");
			const char* model2 = g_engfuncs.pfnInfoKeyValue(infobuffer2, "model");

			return !FStrEq(model1, model2);
		}
	}
	break;
	case MOD_BUMPERCARS:
		if (!EntityIsAlive(pEntity))
			return false;

		if (pEntity->v.flags & FL_MONSTER && !std::strcmp("monster_human_grunt", STRING(pEntity->v.classname)))
			return true;

		return pEntity->v.flags & FL_CLIENT;
	case MOD_TS:
		if (!EntityIsAlive(pEntity))
			return false;

		if (pEntity->v.flags & FL_CLIENT)
		{
			if (gBotGlobals.isMapType(NON_TS_TEAMPLAY) || gBotGlobals.m_bTeamPlay)
			{
				char* infobuffer1 = (*g_engfuncs.pfnGetInfoKeyBuffer)(m_pEdict);
				char* infobuffer2 = (*g_engfuncs.pfnGetInfoKeyBuffer)(pEntity);

				const char* model1 = g_engfuncs.pfnInfoKeyValue(infobuffer1, "model");
				const char* model2 = g_engfuncs.pfnInfoKeyValue(infobuffer2, "model");

				return std::strcmp(model1, model2) != 0;
			}

			return true;
		}
		else
		{
			const char* szClassname = const_cast<char*>(STRING(pEntity->v.classname));

			if (std::strcmp(szClassname, "func_breakable") == 0)
			{
				edict_t* pPlayer = nullptr;
				const Vector origin = EntityOrigin(pEntity);

				while ((pPlayer = UTIL_FindEntityInSphere(pPlayer, origin, 200)) != nullptr)
				{
					if (pPlayer->v.flags & FL_CLIENT)
					{
						if (pPlayer == m_pEdict)
						{
							if (DistanceFrom(origin) < 80)
								break;
						}
						else
							break;
					}
				}

				return (m_iTS_State != TS_State_Stunt && pPlayer == m_pEdict || pPlayer != m_pEdict && pPlayer != nullptr &&
					IsInVisibleList(pPlayer) && IsEnemy(pPlayer)) && BotFunc_BreakableIsEnemy(pEntity, m_pEdict);
			}
		}

		break;
	case MOD_RC:
	case MOD_RC2:
		if (!EntityIsAlive(pEntity))
			return false;

		if (pEntity->v.flags & FL_CLIENT)
			return true;

		if (pEntity->v.flags & FL_MONSTER)
		{
			const char* szClassname = const_cast<char*>(STRING(pEntity->v.classname));

			if (FStrEq(szClassname, "monster_barney"))
				return false;
			if (FStrEq(szClassname, "monster_scientist"))
				return false;
			if (FStrEq(szClassname, "monster_gman"))
				return false;
			if (FStrEq(szClassname, "monster_furniture"))
				return false;
			if (FStrEq(szClassname, "monster_tentacle"))
				return false;

			return true;
		}
		break;
		/*case MOD_TFC:
		{
			if (!EntityIsAlive(pEntity))
				return false;

			if (pEntity->v.playerclass == TFC_CLASS_SPY)
			{
				if (ThinkSpyOnTeam(pEntity))
					return false;
				else
					return true;
			}

			int pentTeam = pEntity->v.team;

			if (!pentTeam)
			{
				if (pEntity->v.flags & FL_MONSTER) // could be a sentry/teleport/dispenser
				{
					char* szClassname = const_cast<char*>(STRING(pEntity->v.classname));

					if (FStrEq(szClassname, "building_sentrygun") ||
						FStrEq(szClassname,"building_dispenser") ||
						FStrEq(szClassname, "building_teleporter")
						)
					{
						pentTeam = gBotGlobals.TFC_getTeamViaColorMap(pEntity);
					}
					else if (FStrEq(szClassname, "building_dispenser"))
						return false;
				}
			}

			if (pentTeam)
			{
				if (gBotGlobals.TFC_teamsAreAllies(m_iTeam, pentTeam))
					return false;

				if (m_bHasFlag)
				{
					if (m_vGoalOrigin.IsVectorSet())
					{
						return pev->team != pentTeam && (pEntity->v.flags & FL_MONSTER || (m_vGoalOrigin.GetVector() - pEntity->v.origin).Length() < DistanceFrom(m_vGoalOrigin.GetVector()));
					}
				}

				return pev->team != pentTeam;
			}
		}
		break;*/
	case MOD_GEARBOX:
	{
		const char* szClassname = const_cast<char*>(STRING(pEntity->v.classname));

		// bot cant see next waypoint, breakable could be blocking it
		if (!HasCondition(BOT_CONDITION_SEE_NEXT_WAYPOINT))
		{
			if (std::strcmp(szClassname, "func_breakable") == 0)
			{
				return BotFunc_BreakableIsEnemy(pEntity, m_pEdict);
			}
		}

		if (!EntityIsAlive(pEntity))
			return false;
		if (!gBotGlobals.m_bTeamPlay)
			return pEntity->v.flags & FL_CLIENT;
		if (pEntity->v.flags & FL_CLIENT &&
			(std::strncmp("op4ctf_", STRING(gpGlobals->mapname), 7) == 0 ||
				std::strncmp("op4cp_", STRING(gpGlobals->mapname), 6) == 0))
		{
			// code from Sandbot by tschumann
			//char* infobuffer = GET_INFOKEYBUFFER(pEntity);
			//std::strcpy(szClassname, INFOKEY_VALUE(infobuffer, "model"));

			if (!std::strcmp(szClassname, "ctf_barney") || !std::strcmp(szClassname, "cl_suit") || !std::strcmp(szClassname, "ctf_gina") ||
				!std::strcmp(szClassname, "ctf_gordon") || !std::strcmp(szClassname, "otis") || !std::strcmp(szClassname, "ctf_scientist"))
			{
				return TEAM_BLACK_MESA;
			}
			if (!std::strcmp(szClassname, "beret") || !std::strcmp(szClassname, "drill") || !std::strcmp(szClassname, "grunt") ||
				!std::strcmp(szClassname, "recruit") || !std::strcmp(szClassname, "shephard") || !std::strcmp(szClassname, "tower"))
			{
				return TEAM_OPPOSING_FORCE;
			}
			// different teams are enemies
			return pEntity->v.flags & FL_CLIENT && GetTeam() != UTIL_GetTeam(pEntity);
		}
		if (pEntity->v.flags & FL_CLIENT)  // different model for team play
		{
			char* infobuffer1 = (*g_engfuncs.pfnGetInfoKeyBuffer)(m_pEdict);
			char* infobuffer2 = (*g_engfuncs.pfnGetInfoKeyBuffer)(pEntity);

			const char* model1 = g_engfuncs.pfnInfoKeyValue(infobuffer1, "model");
			const char* model2 = g_engfuncs.pfnInfoKeyValue(infobuffer2, "model");

			return !FStrEq(model1, model2);
		}
	}
	break;
	case MOD_HL_DM:
	{
		const char* szClassname = const_cast<char*>(STRING(pEntity->v.classname));

		// bot cant see next waypoint, breakable could be blocking it
		if (!HasCondition(BOT_CONDITION_SEE_NEXT_WAYPOINT))
		{
			if (std::strcmp(szClassname, "func_breakable") == 0)
			{
				return BotFunc_BreakableIsEnemy(pEntity, m_pEdict);
			}
		}

		if (!EntityIsAlive(pEntity))
			return false;
		if (!gBotGlobals.m_bTeamPlay)
			return pEntity->v.flags & FL_CLIENT;
		if (pEntity->v.flags & FL_CLIENT)  // different model for team play
		{
			char* infobuffer1 = (*g_engfuncs.pfnGetInfoKeyBuffer)(m_pEdict);
			char* infobuffer2 = (*g_engfuncs.pfnGetInfoKeyBuffer)(pEntity);

			const char* model1 = g_engfuncs.pfnInfoKeyValue(infobuffer1, "model");
			const char* model2 = g_engfuncs.pfnInfoKeyValue(infobuffer2, "model");

			return !FStrEq(model1, model2);
		}
	}
	break;
	case MOD_BG:
	{
		const char* szClassname = const_cast<char*>(STRING(pEntity->v.classname));

		// bot cant see next waypoint, breakable could be blocking it
		if (!HasCondition(BOT_CONDITION_SEE_NEXT_WAYPOINT))
		{
			if (std::strcmp(szClassname, "func_breakable") == 0)
			{
				return BotFunc_BreakableIsEnemy(pEntity, m_pEdict);
			}
		}
		// different teams are enemies
		return pEntity->v.flags & FL_CLIENT && GetTeam() != UTIL_GetTeam(pEntity);
	}
	case MOD_WW:
	{
		if (!EntityIsAlive(pEntity))
			return false;

		if (pEntity->v.flags & FL_CLIENT)
		{
			// In DM (single team or no teams), everyone is an enemy
			if (!gBotGlobals.m_bTeamPlay)
				return true;

			const int player_team = UTIL_GetTeam(pEntity);
			const int bot_team = GetTeam();

			// Don't target teammates
			if (bot_team == player_team)
				return false;

			// Ice wizard invisibility check: nearly invisible ice wizards can't be seen
			if (pEntity->v.playerclass == WWCLASS_ICE)
			{
				if (pEntity->v.rendermode == kRenderTransColor && pEntity->v.renderamt >= 240.0f)
					return false;

				// Disguised ice wizard on same skin
				if (pEntity->v.skin == pev->skin)
					return false;
			}

			return true;
		}

		// Wizard Wars monsters/clones can also be enemies
		if (pEntity->v.flags & FL_MONSTER)
		{
			if (gBotGlobals.m_bTeamPlay)
			{
				const int monster_team = UTIL_GetTeam(pEntity);
				const int bot_team = GetTeam();

				if (bot_team == monster_team)
					return false;
			}
			return true;
		}
	}
	break;
	case MOD_SI:
	{
		if (!EntityIsAlive(pEntity))
			return false;

		const char* szClassname = const_cast<char*>(STRING(pEntity->v.classname));

		// Enemy players on a different team
		if (pEntity->v.flags & FL_CLIENT)
		{
			const int bot_team = GetTeam();
			const int player_team = UTIL_GetTeam(pEntity);

			// Different teams are enemies
			return bot_team != player_team && bot_team >= 0 && player_team >= 0;
		}

		// Scientists: attack enemy scientists to steal them (whack with briefcase)
		// Don't attack our own team's scientists
		if (FStrEq(szClassname, "monster_scientist"))
		{
			// Already carrying something — don't target more scientists
			if (m_iSICarryType != SI_CARRY_NONE)
				return false;

			const int bot_team = GetTeam();
			const int sci_team = pEntity->v.team; // 0-based, see UTIL_GetTeam()

			// Enemy scientists are targets (bot will use briefcase via weapon selection)
			return sci_team >= 0 && sci_team != bot_team;
		}

		// Breakables can be enemies (tech breakables, etc.)
		if (std::strcmp(szClassname, "func_breakable") == 0)
		{
			// Only attack breakables belonging to the enemy team
			const int bot_team = GetTeam();
			const int ent_team = pEntity->v.team; // 0-based, see UTIL_GetTeam()

			if (ent_team >= 0 && ent_team != bot_team)
				return BotFunc_BreakableIsEnemy(pEntity, m_pEdict);

			return false;
		}
	}
	break;
	/*case MOD_SVENCOOP:
	{
		char* szClassname = const_cast<char*>(STRING(pEntity->v.classname));
		int iBestWeapon;
		CBotWeapon* pWeapon;
		entvars_t* pEnemypev = &pEntity->v;

		if (pEnemypev->flags & FL_CLIENT)
			return false;

		if (!EntityIsAlive(pEntity))
			return false;

		if ((iBestWeapon = m_Weapons.GetBestWeaponId(this, pEntity)) <= 0)
			return false;

		pWeapon = m_Weapons.GetWeapon(iBestWeapon);

		if (pEnemypev->flags & FL_MONSTER)
		{
			CBaseEntity* pEnt = static_cast<CBaseEntity*>(GET_PRIVATE(pEntity));

			int iClass = pEnt->Classify();

			switch (iClass)
			{
			case CLASS_NONE:
			case CLASS_PLAYER:
			case CLASS_HUMAN_PASSIVE:
			case CLASS_INSECT:
			case CLASS_PLAYER_ALLY:
				//if ( UTIL_FriendlyHatesPlayer(pEntity,m_pEdict) )
				//	return true;
			case CLASS_PLAYER_BIOWEAPON: // hornets and snarks.launched by players
			case CLASS_ALIEN_BIOWEAPON:
			{
				return false;
			}
			case CLASS_MACHINE:
			{
				if (FStrEq("monster_turret", szClassname))
				{
					if (!pEnemypev->sequence)
						return false;
				}
				return true;
			}
			case CLASS_ALIEN_PASSIVE:
			case CLASS_BARNACLE:
			case CLASS_ALIEN_MILITARY:
			case CLASS_ALIEN_MONSTER:
			case CLASS_ALIEN_PREY:
			case CLASS_ALIEN_PREDATOR:
			case CLASS_HUMAN_MILITARY:
				return true;
			default:
				break;
			}

			if (FStrEq(szClassname, "monster_generic"))
				return false;
			else if (FStrEq(szClassname, "monster_tentacle")) // tentacle things dont die
				return false;

			return true;
		}
		else if (std::strcmp(szClassname, "func_breakable") == 0)
		{
			return BotFunc_BreakableIsEnemy(pEntity, m_pEdict);

			// i. explosives required to blow breakable
			// ii. OR is not a world brush (non breakable) and can be broken by shooting
			if ( !(pEnemypev->flags & FL_WORLDBRUSH) && !(pEntity->v.spawnflags & SF_BREAK_TRIGGER_ONLY) )
			{
				Vector vSize = pEnemypev->size;

				if ( (*STRING(pEnemypev->target)) ||
					 (vSize.x > 24) ||
					 (vSize.y > 24) ||
					 (vSize.z > 36) )
				{
					// Only shoot breakables that are bigger than me (crouch size)
					// or that target something...
					return true;
				}
			}
		}
		else if (std::strcmp(szClassname, "func_button") == 0)
		{
			if (m_fNextShootButton < gpGlobals->time)
			{
				if (!pEntity->v.frame && pEntity->v.health > 0)
				{
					//m_fNextShootButton = gpGlobals->time + RANDOM_FLOAT(1.0f,2.0f);

					return true;
				}
			}
		}
	}
	break;*/
	}

	return false;
}

//////////////////////////////////////////////////////////////////////////////
// NON-CLASS RELATED FUNCTIONS

bool BotFunc_IsLongRangeWeapon(const int iId)
{
	switch (gBotGlobals.m_iCurrentMod)
	{
	case MOD_NS:
		switch (static_cast<int>(iId))
		{
		case static_cast<int>(NSWeapon::CLAWS):
		case static_cast<int>(NSWeapon::SPIT):
		case static_cast<int>(NSWeapon::SPIKE):
		case static_cast<int>(NSWeapon::BITE):
		case static_cast<int>(NSWeapon::BITE2):
		case static_cast<int>(NSWeapon::SWIPE):
			return false;
		case static_cast<int>(NSWeapon::PISTOL):
		case static_cast<int>(NSWeapon::MG):
		case static_cast<int>(NSWeapon::SONIC):
		case static_cast<int>(NSWeapon::HMG):
		case static_cast<int>(NSWeapon::GRENADE_GUN):
		case static_cast<int>(NSWeapon::SPORES):
		case static_cast<int>(NSWeapon::METABOLIZE):
		case static_cast<int>(NSWeapon::PARASITE):
		case static_cast<int>(NSWeapon::DIVINEWIND):
		case static_cast<int>(NSWeapon::LEAP):
		case static_cast<int>(NSWeapon::UMBRA):
		case static_cast<int>(NSWeapon::PRIMALSCREAM):
		case static_cast<int>(NSWeapon::BILEBOMB):
		case static_cast<int>(NSWeapon::ACIDROCKET):
		case static_cast<int>(NSWeapon::HEALINGSPRAY):
		case static_cast<int>(NSWeapon::GRENADE):
		case static_cast<int>(NSWeapon::STOMP):
		case static_cast<int>(NSWeapon::DEVOUR):
			return true;
		default:
			return false;
		}
	case MOD_SI:
		switch (static_cast<int>(iId))
		{
		case static_cast<int>(SIWeapon::BRIEFCASE):
		case static_cast<int>(SIWeapon::VOMIT):
			return false; // melee / short range
		case static_cast<int>(SIWeapon::COLT):
		case static_cast<int>(SIWeapon::SHOTGUN):
		case static_cast<int>(SIWeapon::TOMMYGUN):
		case static_cast<int>(SIWeapon::SNUZI):
		case static_cast<int>(SIWeapon::CROSSBOW):
		case static_cast<int>(SIWeapon::GAUSS):
		case static_cast<int>(SIWeapon::EMPCANNON):
		case static_cast<int>(SIWeapon::ROCKETPISTOL):
			return true;
		default:
			return false;
		}
	default:
		return false;
	}

	//return false; //unreachable? [APG]RoboCop[CL]
}

// TODO: crap function, doesn't work argh!
// USE STRDUP() INSTEAD!!!
/*
void BotFunc_StringCopy(char *szCopyTo, const char *szCopyFrom)
// Copy a string to an uninitialised string pointer
// First initialise pointer, then copy.
{
	szCopyTo = (char*)std::malloc((sizeof(char)*std::strlen(szCopyFrom))+1);
	std::strcpy(szCopyTo,szCopyFrom);
}
*/

bool EntityIsBuildable(const edict_t* pEdict)
{
	if (pEdict->v.iuser3 == AVH_USER3_HIVE)
		return false;

	return pEdict->v.iuser4 & MASK_BUILDABLE;
}

bool CBot::CanBuild(const edict_t* pEdict, int* metal)
{
	if (gBotGlobals.IsNS())
	{
		return EntityIsBuildable(pEdict);
	}
	/*else if (gBotGlobals.IsMod(MOD_TFC))
	{
		if (pEdict->v.flags & FL_MONSTER)
		{
			if (FStrEq(STRING(pEdict->v.classname), "building_sentrygun"))
			{
				if (gBotGlobals.TFC_getTeamViaColorMap(pEdict) == pev->team && UTIL_SentryLevel(pEdict) < 3)
				{
					if (metal)
						*metal = 130;

					return true;
				}
			}
		}

		if (metal)
			*metal = 10;

		return (int)pev->health < pev->max_health&& pEdict->v.flags& FL_MONSTER&& pev->team == gBotGlobals.
			TFC_getTeamViaColorMap(pEdict);
	}*/

	return true;
}

bool EntityIsAlive(const edict_t* pEdict)
{
	switch (gBotGlobals.m_iCurrentMod)
	{
	case MOD_NS:
		if (pEdict->v.iuser3 == AVH_USER3_HIVE)
			return !UTIL_CanBuildHive(&pEdict->v);
		break;
	default:
		break;
	}

	return pEdict->v.deadflag == DEAD_NO &&
		pEdict->v.health > 0;
}

void BugMessage(edict_t* pEntity, const char* fmt, ...)
{
	va_list argptr;
	static char string[1024];

	va_start(argptr, fmt);
	vsnprintf(string, sizeof(string), fmt, argptr);
	va_end(argptr);

	BotMessage(pEntity, 0, "%s%s%s%s", "BUG: ", string, " Report bugs to : ", BOT_AUTHOR);

	UTIL_LogPrintf("%s%s%s%s", "BUG: ", string, " Report bugs to : ", BOT_AUTHOR);
}

void AssertMessage(const bool bAssert, char* fmt, ...)
{
	if (!bAssert)
	{
		va_list argptr;
		static char string[1024];

		va_start(argptr, fmt);
		vsnprintf(string, sizeof(string), fmt, argptr);
		va_end(argptr);

		BugMessage(nullptr, "Assertion Failed : %s", string);
	}
}

void DebugMessage(const int iDebugLevel, edict_t* pEntity, const int errorlevel, const char* fmt, ...)
{
	va_list argptr;
	static char string[1024];
	char szDebugMsg[32];

	va_start(argptr, fmt);
	vsnprintf(string, sizeof(string), fmt, argptr);
	va_end(argptr);

	switch (iDebugLevel)
	{
	case BOT_DEBUG_TOUCH_LEVEL:
		// Bot touched object
		snprintf(szDebugMsg, sizeof(szDebugMsg), "%s:TOUCH]=>", BOT_DEBUG_TAG);
		break;
	case BOT_DEBUG_THINK_LEVEL:
		// Bot thinks
		snprintf(szDebugMsg, sizeof(szDebugMsg), "%s:THINK]=>", BOT_DEBUG_TAG);
		break;
	case BOT_DEBUG_HEAR_LEVEL:
		// Bot hears a sound
		snprintf(szDebugMsg, sizeof(szDebugMsg), "%s:HEAR]=>", BOT_DEBUG_TAG);
		break;
	case BOT_DEBUG_MESSAGE_LEVEL:
		// Bot recieves net message
		snprintf(szDebugMsg, sizeof(szDebugMsg), "%s:MESSAGE]=>", BOT_DEBUG_TAG);
		break;
	case BOT_DEBUG_BLOCK_LEVEL:
		// Bot blocks object
		snprintf(szDebugMsg, sizeof(szDebugMsg), "%s:BLOCK]=>", BOT_DEBUG_TAG);
		break;
	case BOT_DEBUG_MOVE_LEVEL:
		// Bot moves somewhere
		snprintf(szDebugMsg, sizeof(szDebugMsg), "%s:MOVE]=>", BOT_DEBUG_TAG);
		break;
	case BOT_DEBUG_AIM_LEVEL:
		// Bot aims at something
		snprintf(szDebugMsg, sizeof(szDebugMsg), "%s:AIM]=>", BOT_DEBUG_TAG);
		break;
	case BOT_DEBUG_NAV_LEVEL:
		// Bot touches/finds waypoints
		snprintf(szDebugMsg, sizeof(szDebugMsg), "%s:NAV]=>", BOT_DEBUG_TAG);
		break;
	case BOT_DEBUG_SEE_LEVEL:
		// Bot touches/finds waypoints
		snprintf(szDebugMsg, sizeof(szDebugMsg), "%s:SEE]=>", BOT_DEBUG_TAG);
		break;
	}

	BotMessage(pEntity, errorlevel, "%s%s", szDebugMsg, string);
}

void BotPrintTalkMessage(const char* fmt, ...)
{
	va_list argptr;
	static char string[1024];

	va_start(argptr, fmt);
	vsnprintf(string, sizeof(string), fmt, argptr);
	va_end(argptr);

	edict_t* pPlayer;

	for (int i = 0; i < MAX_PLAYERS; i++)
	{
		const CClient* pClient = gBotGlobals.m_Clients.GetClientByIndex(i);

		if (!pClient->IsUsed())
			continue;

		if ((pPlayer = pClient->GetPlayer()) == nullptr)
			continue;

		BotPrintTalkMessageOne(pPlayer, string);
	}
}

void BotPrintTalkMessageOne(edict_t* pClient, const char* fmt, ...)
{
	va_list argptr;
	static char string[1024];

	va_start(argptr, fmt);
	vsnprintf(string, sizeof(string), fmt, argptr);
	va_end(argptr);

	if (pClient == nullptr)
		return;

	if (pClient->v.flags & FL_FAKECLIENT)
		return;

	ClientPrint(pClient, HUD_PRINTTALK, string);
}

void BotFile_Write(const char* string)
{
	// Use std::unique_ptr with a custom deleter for FILE*
	auto fileDeleter = [](std::FILE* file) {
		if (file) {
			std::fclose(file);
		}
	};

	const std::unique_ptr<std::FILE, decltype(fileDeleter)> fp(std::fopen(BOT_CRASHLOG_FILE, "a"), fileDeleter);

	if (fp)
	{
		char time_str[512];
		const time_t ltime = std::time(nullptr);
		const tm* today = std::localtime(&ltime);

		std::strftime(time_str, sizeof(time_str), "%m/%d/%Y %H:%M:%S", today);
		std::fprintf(fp.get(), "%s => ", time_str);
		std::fprintf(fp.get(), "%s\n", string);
		// No need to explicitly call std::fclose; std::unique_ptr will handle it
	}
}

void BotMessage(edict_t* pEntity, const int errorlevel, const char* fmt, ...)
{
	va_list argptr;
	static char string[1024];

	va_start(argptr, fmt);
	vsnprintf(string, sizeof(string), fmt, argptr);
	va_end(argptr);

	if (pEntity != nullptr)
	{
		if (IS_DEDICATED_SERVER())
		{
			std::printf("%s%s Message : %s\n", BOT_DBG_MSG_TAG, STRING(pEntity->v.netname), string);
		}

		if (!gBotGlobals.m_bNetMessageStarted)
			// cant do a message at the moment
		{
			ClientPrint(pEntity, HUD_PRINTCONSOLE, BOT_DBG_MSG_TAG);
			ClientPrint(pEntity, HUD_PRINTCONSOLE, string);
			ClientPrint(pEntity, HUD_PRINTCONSOLE, "\n");
		}
		else
			ALERT(at_console, string);
	}
	else
	{
		if (errorlevel)
		{
			switch (errorlevel)
			{
			case 1:
			{
				UTIL_LogPrintf("!!!!ERROR : %s%s\n", BOT_DBG_MSG_TAG, string);

				ALERT(at_console, BOT_DBG_MSG_TAG);

				BotFile_Write(string);
				ALERT(at_error, string);

#ifndef __linux__
				MessageBox(nullptr, string, "RCBot Error", MB_OK);
#endif
				std::exit(0);
			}
			//break;
			case 2:
				UTIL_LogPrintf("!!!!ERROR : %s%s\n", BOT_DBG_MSG_TAG, string);

				ALERT(at_console, BOT_DBG_MSG_TAG);

				BotFile_Write(string);
				ALERT(at_error, string);

#ifndef __linux__
				MessageBox(nullptr, string, "RCBot Error", MB_OK);
#endif
				std::exit(0);

				//break;
			default:
				ALERT(at_console, "BotMessage() : errorlevel invalid\n");
			}
		}
		else
		{
			g_engfuncs.pfnServerPrint(BOT_DBG_MSG_TAG);
			g_engfuncs.pfnServerPrint(string);
			g_engfuncs.pfnServerPrint("\n");
			/*
			if ( IS_DEDICATED_SERVER() )
			{
			//	g_engfuncs.pfnServerPrint( string );
			std::printf("%s",BOT_DBG_MSG_TAG);
				std::printf("%s",string);
			}
			else
			{
				ALERT(at_console,BOT_DBG_MSG_TAG);
				ALERT(at_console,string);
			}				*/
		}

		/*if ( IS_DEDICATED_SERVER() )
			std::printf("\n");
		else
			ALERT(at_console,"\n");*/
	}
}

///////////////////////////////////////////////////////////////////////////
// BOT TASK EQUAL OPERATOR...
bool CBotTask::operator == (const CBotTask& Task) const
{
	return m_Task == Task.Task() &&
		m_iInfo == Task.TaskInt() &&
		m_fInfo == Task.TaskFloat() &&
		m_vInfo == Task.TaskVector() &&
		TaskEdict() == Task.TaskEdict();
}

bool EntityIsSelectable(const edict_t* pEdict)
// useful for bot commanders, if ever, they will know what they can select
{
	return pEdict->v.iuser4 & MASK_SELECTABLE;
}

bool EntityIsCommander(const edict_t* pEdict)
{
	return pEdict == gBotGlobals.GetCommander();
}

bool EntityIsWeldable(edict_t* pEntity)
// returns true if an entity can be welded using the welder in NS
{
	if (EntityIsBuildable(pEntity))
		return false; // gotta build it first
	if (EntityIsAlien(pEntity))
		return false;
	if (pEntity->v.iuser3 == AVH_USER3_WELD)
	{
		if (pEntity->v.fuser1 != -1000.0f && pEntity->v.fuser2 != 1000.0f)
			return true;
	}
	if (!EntityIsSelectable(pEntity))
		return false;
	if (EntityIsMarineStruct(pEntity) && pEntity->v.fuser2 < 1000.0f)
		return true;
	if (pEntity->v.iuser3 == AVH_USER3_MARINE_PLAYER)
	{
		if (EntityIsCommander(pEntity))
			return false;

		return pEntity->v.velocity.Length() < 1 && EntityIsAlive(pEntity) && pEntity->v.armorvalue < UTIL_NS_GetMaxArmour(pEntity);
	}

	if (std::strcmp("team_webstrand", STRING(pEntity->v.classname)) == 0)
		return true;

	return false;
}

void CBot::HearSound(const eSoundType iSound, const Vector& vOrigin, edict_t* pEdict)
// bot hears a type of sound
{
	CBotTask TaskToAdd = CBotTask(BOT_TASK_NONE);

	switch (iSound)
	{
	case SOUND_UNKNOWN:
		break;
	case SOUND_PLAYER_PAIN:
	{
		const CBotTask* currentTask = m_Tasks.CurrentTask();

		if (currentTask && currentTask->TaskEdict())
		{
			if (currentTask->TaskEdict() == pEdict)
				UpdateCondition(BOT_CONDITION_TASK_EDICT_PAIN);
		}
	}
	break;
	case SOUND_PLAYER:
		if (IsEnemy(pEdict) && !m_pEnemy)
		{
			// Dont hear stuff when trying to concentrate on the human tower :p
			if (!m_CurrentTask || m_CurrentTask->Task() != BOT_TASK_HUMAN_TOWER)
				TaskToAdd = CBotTask(BOT_TASK_LISTEN_TO_SOUND, m_Tasks.GetNewScheduleId(), nullptr, 0, 0, EntityOrigin(pEdict));
		}
		break;
	case SOUND_DOOR:
		// if ever, you can make the bot react to doors moving.
		break;
	case SOUND_WEAPON:
		break;
	case SOUND_FOLLOW:
	case SOUND_NEEDBACKUP:
		if (!m_stSquad && !IsEnemy(pEdict))
		{
			m_stSquad = gBotGlobals.m_Squads.AddSquadMember(pEdict, m_pEdict);
			if (m_stSquad)
				TaskToAdd = CBotTask(BOT_TASK_FOLLOW_LEADER, m_Tasks.GetNewScheduleId(), pEdict);
		}
		break;
	case SOUND_NEEDHEALTH:
	{
		if (pEdict && pEdict != m_pEdict && IsInVisibleList(pEdict))
		{
			if (!m_pEnemy && !m_Tasks.HasTask(CBotTask(BOT_TASK_HEAL_PLAYER, 0, pEdict)))
			{
				bool bCanHeal = false;

				if (gBotGlobals.IsNS())
				{
					bCanHeal = IsGorge() && HasWeapon(static_cast<int>(NSWeapon::HEALINGSPRAY));
				}
				/*else if (gBotGlobals.IsMod(MOD_SVENCOOP))
				{
					bCanHeal = HasWeapon(SVEN_WEAPON_MEDKIT);
				}
				else if (gBotGlobals.IsMod(MOD_TFC))
				{
					if (pev->playerclass == TFC_CLASS_MEDIC && HasWeapon(TF_WEAPON_MEDIKIT))
						bCanHeal = true;
					else if (pev->playerclass == TFC_CLASS_ENGINEER && HasWeapon(TF_WEAPON_SPANNER))
						bCanHeal = true;
				}*/

				if (bCanHeal)
				{
					const int iNewScheduleId = m_Tasks.GetNewScheduleId();

					AddPriorityTask(CBotTask(BOT_TASK_HEAL_PLAYER, iNewScheduleId, pEdict));
					AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pEdict));

					break;
				}
			}
		}
	}
	break;
	case SOUND_TAKE_COVER:
	{//moomoo2
		if (pEdict && pEdict != m_pEdict && IsInVisibleList(pEdict))
		{
			if (!m_Tasks.HasSchedule(BOT_SCHED_RUN_FOR_COVER))
			{
				RunForCover(vOrigin);
				break;
			}
		}
	}
	break;
	case SOUND_NEEDAMMO:
		break;
	case SOUND_COVERING:
		break;
	case SOUND_TAUNT:
		break;
	case SOUND_INPOSITION:
		break;
	case SOUND_INCOMING:
		if (!IsEnemy(pEdict))
		{
			if (gBotGlobals.m_iCurrentMod != MOD_NS || !IsGorge())
				TaskToAdd = CBotTask(BOT_TASK_FIND_PATH, m_Tasks.GetNewScheduleId(), pEdict);
		}
		//else
		//	TaskToAdd = CBotTask(BOT_TASK_LISTEN_TO_SOUND,pEdict,iSound,0,vOrigin);
		break;
	case SOUND_MOVEOUT:
		// NS player radio
		break;
	case SOUND_ALLCLEAR:
		// NS player radio
		break;
	case SOUND_HUD:
		break;
	case SOUND_BUTTON:
		// someone (or something!) pressed a button
		break;
	case SOUND_TURRETS:
		// turrets firing in NS
		break;
	case SOUND_MISC:
		break;
	case SOUND_ATTACK:
		// NS alien 'radio' message
		break;
	case SOUND_BUILDINGHERE:
		// NS alien 'radio' message
		break;
	}

	if (TaskToAdd.Task() != BOT_TASK_NONE)
		AddPriorityTask(TaskToAdd);
}

edict_t* BotFunc_FindNearestButton(const Vector& vOrigin, const entvars_t* pDoor, Vector* vFoundOrigin)
//
// finds the nearest button to the door pDoor
{
	float fNearest = 0.0f;
	//float fDist = 0.0f; // Not used? [APG]RoboCop[CL]

	edict_t* pBestTarget = nullptr;

	const char* szTargetname = const_cast<char*>(STRING(pDoor->targetname));

	TraceResult tr;

	// check the masters list first
	edict_t* pTarget = gBotGlobals.m_Masters.GetButtonForEntity(ENT(pDoor), vOrigin);

	if (pTarget)
		return pTarget;

	while ((pTarget = UTIL_FindEntityByString(pTarget, "target", szTargetname)) != nullptr)
	{
		Vector vEntityOrigin = EntityOrigin(pTarget);

		const float fDist = (vEntityOrigin - vOrigin).Length();

		if (pBestTarget == nullptr || fDist < fNearest)
		{
			// if it's svencoop, a lot of doors are opened by buttons through obstacles
			// so don't check if it is visible or not.
			if (pTarget->v.solid != SOLID_TRIGGER)
			{
				UTIL_TraceLine(vOrigin, vEntityOrigin, ignore_monsters, nullptr, &tr);

				if (tr.pHit == pTarget || tr.flFraction >= 1.0f)
				{
					pBestTarget = pTarget;
					fNearest = fDist; // Not used? [APG]RoboCop[CL]

					if (vFoundOrigin)
						*vFoundOrigin = vEntityOrigin;

					break;
				}

				// try absmin/absmax for those tedious maps
				UTIL_TraceLine(vOrigin, vEntityOrigin + pTarget->v.size, ignore_monsters, nullptr, &tr);

				if (tr.pHit == pTarget || tr.flFraction >= 1.0f)
				{
					pBestTarget = pTarget;
					fNearest = fDist; // Not used? [APG]RoboCop[CL]

					if (vFoundOrigin)
						*vFoundOrigin = vEntityOrigin + pTarget->v.size;

					break;
				}

				UTIL_TraceLine(vOrigin, vEntityOrigin - pTarget->v.size, ignore_monsters, nullptr, &tr);

				if (tr.pHit == pTarget || tr.flFraction >= 1.0f)
				{
					pBestTarget = pTarget;
					fNearest = fDist; // Not used? [APG]RoboCop[CL]

					if (vFoundOrigin)
						*vFoundOrigin = vEntityOrigin - pTarget->v.size;

					break;
				}
			}
			else
			{
				pBestTarget = pTarget;
				fNearest = fDist;
			}
		}
	}

	if (pBestTarget)
	{
		// sometimes we might get things that are not buttons, like triggers
		if (!UTIL_IsButton(pBestTarget))
			return nullptr;
	}

	return pBestTarget;
}

bool CBot::SentryNeedsRepaired() const
{
	if (const CClient* pClient = gBotGlobals.m_Clients.GetClientByEdict(m_pEdict))
	{
		const edict_t* pSentry = pClient->getTFCSentry();

		if (pSentry == nullptr)
		{
			return false;
		}

		return pSentry->v.health < pSentry->v.max_health * 0.75f;
	}
	return false;
}

bool CBot::HasUpgraded(const int iUpgrade) const
{
	// returns true if this alien bot in NS has upgraded to a specific trait yet
	switch (iUpgrade)
	{
	case BOT_UPGRADE_DEF:
		return pev->iuser4 & MASK_UPGRADE_1 ||
			pev->iuser4 & MASK_UPGRADE_2 || // Needs a def upgrade?
			pev->iuser4 & MASK_UPGRADE_3;
	case BOT_UPGRADE_SEN:
		return pev->iuser4 & MASK_UPGRADE_4 || // Needs movement upgrade?
			pev->iuser4 & MASK_UPGRADE_5 ||
			pev->iuser4 & MASK_UPGRADE_6;
	case BOT_UPGRADE_MOV:
		return pev->iuser4 & MASK_UPGRADE_7 ||
			pev->iuser4 & MASK_UPGRADE_8 ||
			pev->iuser4 & MASK_UPGRADE_9;
	default:
		break;
	}

	return false;
}

void CBot::DuckAndJump()
// Makes bot duck first and then jump
// if the bot has a long jump module
// then it will do a long jump.
{
	m_fStartJumpTime = gpGlobals->time + 0.1f;
	m_fEndJumpTime = gpGlobals->time + 0.2f;

	m_fStartDuckTime = gpGlobals->time;
	m_fEndDuckTime = gpGlobals->time + 0.2f;
}

void CBot::JumpAndDuck()
// makes bot jump and crouch to jump a bit
// higher
{
	if (m_fEndJumpTime < gpGlobals->time)
	{
		/*if (gBotGlobals.IsMod(MOD_SVENCOOP))
		{
			if (m_pCurrentWeapon && m_pCurrentWeapon->GetID() == SVEN_WEAPON_MINIGUN)
				FakeClientCommand(m_pEdict, "drop");
		}*/

		m_fStartJumpTime = gpGlobals->time;
		m_fEndJumpTime = gpGlobals->time + 0.1f;
	}
	if (m_fEndDuckTime < gpGlobals->time)
	{
		m_fStartDuckTime = gpGlobals->time + 0.1f;
		m_fEndDuckTime = gpGlobals->time + 0.7f;
	}
}

// NATURAL SELECTION
//------------------------
// HasVisitedResourceTower
// AddVisitedResourceTower.
bool CBot::HasVisitedResourceTower(const edict_t* pEdict) const
{
	const int iMax = m_iVisitedFuncResources;

	for (int i = 0; i < iMax; i++)
	{
		if (m_pVisitedFuncResources[i] == pEdict)
			return true;
	}

	return false;
}

// Make gorges hold an array of resource fountains/towers theyve already visited
// so they know not to visit them again for a while.
void CBot::AddVisitedResourceTower(edict_t* pEdict)
{
	// Check if the resource tower is already visited
	for (int i = 0; i < m_iVisitedFuncResources; i++)
	{
		if (m_pVisitedFuncResources[i] == pEdict)
		{
			return; // Already visited
		}
	}

	// Ensure we don't exceed the maximum allowed positions
	if (m_iVisitedFuncResources < MAX_REMEMBER_POSITIONS)
	{
		m_pVisitedFuncResources[m_iVisitedFuncResources++] = pEdict;
	}
	else
	{
		// Handle the case where the array is full (optional logic)
		// Example: Replace a random entry (if needed)
		const int randomIndex = RANDOM_LONG(0, MAX_REMEMBER_POSITIONS - 1);
		m_pVisitedFuncResources[randomIndex] = pEdict;
	}
}

// Remember Position of enemy or something else important
void CBot::RememberPosition(const Vector& vOrigin, edict_t* pEntity, const int flags)
{
	m_vRememberedPositions.addPosition(vOrigin, pEntity, flags, pev->origin);
}

void CBot::AddTask(const CBotTask& Task)
{
	m_Tasks.AddTaskToEnd(Task);
}

void CBot::AddPriorityTask(const CBotTask& Task)
{
	m_Tasks.RemovePaths();
	m_Tasks.AddTaskToFront(Task);
}

void CBot::StopMoving()
{
	m_bMoveToIsValid = false;
}

void CBot::SetMoveVector(const Vector& vOrigin)
{
	m_vMoveToVector = vOrigin;
	m_bMoveToIsValid = true;
}

// Get proper Id value for weapon, DMC mucks things up
int BotFunc_GetBitSetOf(const int iId)
{
	int weapon_index = 0;
	int value = iId;

	while (value)
	{
		weapon_index++;
		value = value >> 1;
	}

	return weapon_index;
}

bool CBot::HasWeapon(const int iWeapon) const
{
	//	if ( gBotGlobals.IsMod(MOD_DMC) )
	//		return ((m_iBotWeapons) & (1<<(iWeapon-1))) != 0;

	// For TS mod, use CBotWeapon's internal tracking since weapon IDs can exceed 31 - [APG]RoboCop[CL]
	if (gBotGlobals.IsMod(MOD_TS))
	{
		const CBotWeapon* pWeapon = m_Weapons.GetWeapon(iWeapon);
		return pWeapon && pWeapon->HasWeapon(m_pEdict);
	}

	// For other mods with weapon IDs < 32, use the bitfield
	if (iWeapon >= 0 && iWeapon < 32)
	{
		return (m_iBotWeapons & (1 << iWeapon)) != 0;
	}

	return false;
}

// Change a leader of a squad, this can cause lots of effects
void CBotSquads::ChangeLeader(CBotSquad* theSquad)
{
	// first change leader to next squad member
	theSquad->ChangeLeader();

	// if no leader anymore/no members in group
	if (theSquad->IsLeader(nullptr))
	{
		// make sure any bots who has this squad set
		// has their squad removed/cleared.
		for (CBot& m_Bot : gBotGlobals.m_Bots)
		{
			CBot* pBot = &m_Bot;

			if (pBot->InSquad(theSquad))
			{
				pBot->ClearSquad();
			}
		}

		// must also remove from stack of available squads.
		m_theSquads.Remove(theSquad);
	}
}

Vector CBotSquad::GetFormationVector(edict_t* pEdict) const
{
	Vector vBase = Vector(0, 0, 0);
	// vBase = first : offset from leader origin without taking into consideration spread and position

	edict_t* pLeader = GetLeader();

	const int iPosition = GetFormationPosition(pEdict);
	const Vector vLeaderOrigin = EntityOrigin(pLeader);

	const int iMod = iPosition % 2;

	UTIL_MakeVectors(m_vLeaderAngle); // leader body angles as base

	// going to have members on either side.
	switch (m_theDesiredFormation)
	{
	case SQUAD_FORM_NONE://TODO: Checked if it functions [APG]RoboCop[CL]
	{
		break;
	}
	case SQUAD_FORM_VEE:
	{
		if (iMod)
			vBase = gpGlobals->v_forward - gpGlobals->v_right;
		else
			vBase = gpGlobals->v_forward + gpGlobals->v_right;
	}
	break;
	case SQUAD_FORM_WEDGE:
	{
		if (iMod)
			vBase = -(gpGlobals->v_forward - gpGlobals->v_right);
		else
			vBase = -(gpGlobals->v_forward + gpGlobals->v_right);
	}
	break;
	case SQUAD_FORM_LINE:
	{
		// have members on either side of leader

		if (iMod)
			vBase = gpGlobals->v_right;
		else
			vBase = -gpGlobals->v_right;
	}
	break;
	case SQUAD_FORM_COLUMN:
	{
		vBase = -gpGlobals->v_forward;
	}
	break;
	case SQUAD_FORM_ECH_LEFT:
	{
		vBase = -gpGlobals->v_forward - gpGlobals->v_right;
	}
	break;
	case SQUAD_FORM_ECH_RIGHT:
	{
		vBase = -gpGlobals->v_forward + gpGlobals->v_right;
	}
	break;
	}

	vBase = vBase * m_fDesiredSpread * static_cast<float>(iPosition);

	TraceResult tr;

	UTIL_TraceLine(vLeaderOrigin, vLeaderOrigin + vBase, ignore_monsters, dont_ignore_glass, pLeader, &tr);

	vBase = tr.vecEndPos;

	if (tr.flFraction < 1.0f)
	{
		const float fDist = vBase.Length();
		vBase = vBase.Normalize();

		vBase = vBase * (fDist - 32);
	}

	return vBase;
}

// AddSquadMember can have many effects
// 1. scenario: squad leader exists as squad leader
//              assign bot to squad
// 2. scenario: 'squad leader' exists as squad member in another squad
//              assign bot to 'squad leaders' squad
// 3. scenario: no squad has 'squad leader'
//              make a new squad
CBotSquad* CBotSquads::AddSquadMember(edict_t* pLeader, edict_t* pMember)
{
	dataStack<CBotSquad*> tempStack = m_theSquads;
	CBotSquad* theSquad;
	CBot* pBot;

	char msg[120];

	if (!pLeader)
		return nullptr;

	if (UTIL_GetTeam(pLeader) != UTIL_GetTeam(pMember))
		return nullptr;

	if (CClient* pClient = gBotGlobals.m_Clients.GetClientByEdict(pLeader))
	{
		pClient->AddNewToolTip(BOT_TOOL_TIP_SQUAD_HELP);
	}

	snprintf(msg, sizeof(msg), "%s %s has joined your squad", BOT_DBG_MSG_TAG, STRING(pMember->v.netname));
	ClientPrint(pLeader, HUD_PRINTTALK, msg);

	while (!tempStack.IsEmpty())
	{
		theSquad = tempStack.ChooseFromStack();

		// if leader or member...
		if (theSquad->IsLeader(pLeader) || theSquad->IsMember(pLeader)) {
			theSquad->AddMember(pMember);
			tempStack.Init();
			return theSquad;
		}
	}

	// no squad with leader, make one

	theSquad = new CBotSquad(pLeader, pMember);

	m_theSquads.Push(theSquad);

	if ((pBot = UTIL_GetBotPointer(pLeader)) != nullptr)
	{
		pBot->SetSquad(theSquad);
	}

	return theSquad;
}

void CBot::AddToSquad(edict_t* pLeader)
{
	m_stSquad = gBotGlobals.m_Squads.AddSquadMember(pLeader, m_pEdict);
	if (m_stSquad)
		AddPriorityTask(CBotTask(BOT_TASK_FOLLOW_LEADER, m_Tasks.GetNewScheduleId(), pLeader));
}

bool CBot::CanAddToSquad(edict_t* pLeader)
{
	return !m_stSquad && !IsEnemy(pLeader) && GetTeam() == UTIL_GetTeam(pLeader);
}

void CBotSquads::RemoveSquad(CBotSquad* pSquad)
{
	for (CBot& m_Bot : gBotGlobals.m_Bots)
	{
		CBot* pBot = &m_Bot;

		if (pBot->InSquad(pSquad))
			pBot->ClearSquad();
	}

	m_theSquads.Remove(pSquad);

	//	if (pSquad != NULL)
	delete pSquad;
}

bool CBot::RemoveMySquad()
// return true if a squad was removed
{
	if (!m_stSquad)
		return false;

	if (m_stSquad->IsLeader(m_pEdict))
	{
		gBotGlobals.m_Squads.RemoveSquad(m_stSquad);
		m_stSquad = nullptr;
		return true;
	}

	return false;
}

//TODO: Maybe need to be revised [APG]RoboCop[CL]
void CBot::FaceLadderWall() const
{
	TraceResult tr;
	const Vector v_src = pev->origin + pev->view_ofs;

	float f_min_dist = -1.0f;
	constexpr float EPSILON = 1e-6f; // Small tolerance value

	Vector v_best_plane_normal;

	for (int i = 0; i < 4; ++i)
	{
		constexpr float TRACE_DISTANCE = 32.0f;
		Vector v_dir;

		switch (i)
		{
		case 0: v_dir = gpGlobals->v_forward; break; // Forward
		case 1: v_dir = -gpGlobals->v_forward; break; // Backward
		case 2: v_dir = gpGlobals->v_right; break; // Right
		case 3: v_dir = -gpGlobals->v_right; break; // Left
		}
		Vector v_dest = v_src + v_dir * TRACE_DISTANCE;
		UTIL_TraceLine(v_src, v_dest, dont_ignore_monsters, pev->pContainingEntity, &tr);

		if (tr.flFraction < 1.0f && tr.pHit && std::strcmp("func_wall", STRING(tr.pHit->v.classname)) == 0)
		{
			const float f_dist = (tr.vecEndPos - v_src).Length();
			if (std::fabs(f_min_dist - (-1.0f)) < EPSILON || f_dist < f_min_dist)
			{
				f_min_dist = f_dist;
				v_best_plane_normal = tr.vecPlaneNormal;
			}
		}
	}

	if (std::fabs(f_min_dist - (-1.0f)) > EPSILON) // Use std::fabs for absolute difference
	{
		constexpr float FLIP_ANGLE = 180.0f;

		Vector view_angles = UTIL_VecToAngles(v_best_plane_normal);
		view_angles.y += FLIP_ANGLE; // Flip to face the wall
		pev->ideal_yaw = view_angles.y;
		UTIL_FixFloatAngle(&pev->ideal_yaw);
	}
	else
	{
		// If no wall is found, maintain the current yaw to prevent spinning.
		pev->ideal_yaw = pev->v_angle.y;
		UTIL_FixFloatAngle(&pev->ideal_yaw);
	}
}

void CBot::BotOnLadder()
{
	// check if the bot has JUST touched this ladder...
	if (m_siLadderDir == LADDER_UNKNOWN)
	{
		// Square up to the nearest wall.
		FaceLadderWall();
	}

	// moves the bot up or down a ladder.  if the bot can't move
	// (i.e. get's stuck with someone else on ladder), the bot will
	// change directions and go the other way on the ladder.

	if (m_siLadderDir == LADDER_UP)  // is the bot currently going up?
	{
		pev->v_angle.x = -80.0f;  // look upwards

		//TODO: to replace 'moved_distance' and 'prev_speed' [APG]RoboCop[CL]
		// check if the bot hasn't moved much since the last location...
		//if (moved_distance <= 1 && prev_speed >= 1.0f)
		//{
			//// the bot must be stuck, change directions...
			//
			//pev->v_angle.x = 80.0f;  // look downwards
			//m_siLadderDir = LADDER_DOWN;
		//}
	}
	else if (m_siLadderDir == LADDER_DOWN)  // is the bot currently going down?
	{
		pev->v_angle.x = 80.0f;  // look downwards

		// check if the bot hasn't moved much since the last location...
		//if (moved_distance <= 1 && prev_speed >= 1.0f)
		//{
			//// the bot must be stuck, change directions...
			//
			//pev->v_angle.x = -80;  // look upwards
			//m_siLadderDir = LADDER_UP;
		//}
	}
	else  // the bot hasn't picked a direction yet, try going up...
	{
		pev->v_angle.x = -80.0f;  // look upwards
		m_siLadderDir = LADDER_UP;
	}

	// move forward (i.e. in the direction the bot is looking, up or down)
	pev->button |= IN_FORWARD;
}

eMasterType CMasterEntity::CanFire(edict_t* pActivator) const
{
	if (edict_t* pMaster = FIND_ENTITY_BY_TARGETNAME(nullptr, m_szMasterName))
	{
		if (CBaseEntity* pentMaster = static_cast<CBaseEntity*>(GET_PRIVATE(pMaster)))
		{
			if (CBaseEntity* pentActivator = static_cast<CBaseEntity*>(GET_PRIVATE(pActivator)))
			{
				if (!pentMaster->IsTriggered(pentActivator))
					return MASTER_NOT_TRIGGERED;

				return MASTER_TRIGGERED;
			}
		}
	}

	return MASTER_FAULT;
}

bool CBot::WantToFollowEnemy(const edict_t* pEnemy) const
// return true if bot wants to follow an enemy once out of sight
// might want to add a few more things to it though
{
	std::vector<ga_value> weights;

	/*if (gBotGlobals.IsMod(MOD_TFC))
	{
		if (m_pFlag != NULL)
			return false;
		else if (gBotGlobals.TFC_playerHasFlag(pEnemy))
			return true;
		else if (m_vGoalOrigin.IsVectorSet())
		{
			return (m_vGoalOrigin.GetVector() - EntityOrigin(pEnemy)).Length() < DistanceFrom(m_vGoalOrigin.GetVector());
		}
		else if (pev->playerclass == TFC_CLASS_SCOUT)
			return false;
	}*/

	weights.emplace_back(m_GASurvival->get(12));
	weights.emplace_back(m_GASurvival->get(13));
	weights.emplace_back(m_GASurvival->get(14));
	weights.emplace_back(m_GASurvival->get(15));

	std::vector<ga_value> inputs;

	dec_followEnemy->setWeights(weights);

	if (pEnemy == nullptr)
		return false;

	inputs.emplace_back(pev->health / pev->max_health);
	inputs.emplace_back(DistanceFromEdict(pEnemy) * 0.001f);
	inputs.emplace_back(pev->size.Length() / pEnemy->v.size.Length());

	dec_followEnemy->input(inputs);
	dec_followEnemy->execute();

	weights.clear();
	inputs.clear();

	//return dec_followEnemy->fired(); //Not required? [APG]RoboCop[CL]

	switch (gBotGlobals.m_iCurrentMod)
	{
	case MOD_NS:
		// always follow enemy in NS except gorge
		if (IsGorge())
			return false;

		return true;
		//break;
		/*case MOD_TFC:
		// focus on capturing the flag only
		if ( m_bHasFlag )
			return false;
			break;*/
	case MOD_DMC:
		if (DMC_HasInvisibility() || DMC_HasInvulnerability())
			return true;
		break;
		/*case MOD_SVENCOOP:
		{
			float fEnemySize;

			// Got 'lots' of health then Yes
			if ( pev->health > (pev->max_health * 0.3) )
				return true;

			fEnemySize = pEnemy->v.size.Length();

			// Enemy a lot smaller than me? !!
			if ( fEnemySize <= (pev->size.Length()*0.75) )
				return true; // yeah why not try to finish it off

			return false;
			}*/
	}

	return pev->health > pev->max_health * 0.3f;
}

edict_t* CMasterEntity::FindButton(const Vector& vOrigin) const
{
	edict_t* pButton = nullptr;
	const edict_t* pStart = nullptr;

	//edict_t *pBestButton = NULL;

	edict_t* pNearestVis = nullptr;
	edict_t* pNearest = nullptr;

	float fNearestVisDist = 0.0f;
	float fNearestDist = 0.0f;

	TraceResult tr;

	while ((pButton = FIND_ENTITY_BY_TARGET(pButton, m_szMasterName)) != nullptr)
	{
		if (pStart == nullptr)
			pStart = pButton;
		else if (pButton == pStart)
			break; // finished

		Vector vButtonOrigin = EntityOrigin(pButton);

		float fDist = (vOrigin - vButtonOrigin).Length();

		if (UTIL_IsButton(pButton))
		{
			UTIL_TraceLine(vOrigin, vButtonOrigin, ignore_monsters, dont_ignore_glass, nullptr, &tr);

			if (tr.flFraction >= 1.0f)
			{
				if (!pNearestVis || fDist < fNearestVisDist)
				{
					fNearestVisDist = fDist;
					pNearestVis = pButton;
				}
			}
			else
			{
				if (!pNearest || fDist < fNearestDist)
				{
					fNearestDist = fDist;
					pNearest = pButton;
				}
			}
		}
		else
		{
			const char* szRelayName = const_cast<char*>(STRING(pButton->v.targetname));

			edict_t* pButton2;
			const edict_t* pStart2 = nullptr;

			while ((pButton2 = FIND_ENTITY_BY_TARGET(pButton, szRelayName)) != nullptr)
			{
				if (pStart2 == nullptr)
					pStart2 = pButton2;
				else if (pButton2 == pStart2)
					break;// finished

				vButtonOrigin = EntityOrigin(pButton2);

				fDist = (vOrigin - vButtonOrigin).Length();

				if (UTIL_IsButton(pButton2))
				{
					UTIL_TraceLine(vOrigin, vButtonOrigin, ignore_monsters, dont_ignore_glass, nullptr, &tr);

					if (tr.flFraction >= 1.0f)
					{
						if (!pNearestVis || fDist < fNearestVisDist)
						{
							fNearestVisDist = fDist;
							pNearestVis = pButton2;
						}
					}
					else
					{
						if (!pNearest || fDist < fNearestDist)
						{
							fNearestDist = fDist;
							pNearest = pButton2;
						}
					}
				}
			}
		}
	}

	if (pNearestVis)
		return pNearestVis;

	return pNearest;
}

edict_t* CBot::PlayerStandingOnMe() const
{
	for (int i = 1; i <= gpGlobals->maxClients; i++)
	{
		edict_t* pPlayer = INDEXENT(i);

		if (pPlayer == nullptr)
			continue;

		if (!*STRING(pPlayer->v.netname))
			continue;

		if (pPlayer->v.groundentity == m_pEdict)
			return pPlayer;
	}

	return nullptr;
}

edict_t* CBot::StandingOnPlayer() const
{
	if (edict_t* pStandingOn = pev->groundentity)
	{
		if (pStandingOn->v.flags & FL_CLIENT)
			return pStandingOn;
	}

	return nullptr;
}

void BotFunc_MakeSquad(CClient* pClient)
// Make a squad onto client
{
	edict_t* pEntity = pClient ? pClient->GetPlayer() : nullptr;

	if (pEntity == nullptr)
		return;

	for (CBot& m_Bot : gBotGlobals.m_Bots)
	{
		CBot* pBot = &m_Bot;

		if (!pBot->IsUsed())
			continue;
		if (pBot->DistanceFromEdict(pEntity) > 512)
			continue;

		if (pBot->CanAddToSquad(pEntity))
		{
			pBot->AddToSquad(pEntity);
		}
	}
}

void CBotSquad::ReturnAllToFormation()
{
	dataStack<MyEHandle> tempStack = this->m_theSquad;

	while (!tempStack.IsEmpty())
	{
		const edict_t* pMember = tempStack.ChooseFromStack().Get();

		if (pMember && pMember->v.flags & FL_FAKECLIENT)
		{
			if (CBot* pBot = UTIL_GetBotPointer(pMember))
			{
				pBot->m_Tasks.FlushTasks();
				pBot->AddPriorityTask(CBotTask(BOT_TASK_FOLLOW_LEADER, pBot->m_Tasks.GetNewScheduleId()));
				pBot->SetSquad(this);
			}
		}
	}
}

bool BotFunc_BreakableIsEnemy(const edict_t* pBreakable, const edict_t* pEdict)
{
	const entvars_t* pEnemypev = &pBreakable->v;
	// i. explosives required to blow breakable
	// ii. OR is not a world brush (non breakable) and can be broken by shooting
	if (!(pEnemypev->flags & FL_WORLDBRUSH) && !(pEnemypev->spawnflags & SF_BREAK_TRIGGER_ONLY))
	{
		const Vector* vSize = &pEnemypev->size;
		const Vector* vMySize = &pEdict->v.size;

		if (*STRING(pEnemypev->target) ||
			vSize->x >= vMySize->x ||
			vSize->y >= vMySize->y ||
			vSize->z >= vMySize->z / 2)
		{
			// Only shoot breakables that are bigger than me (crouch size)
			// or that target something...
			return pEnemypev->health < 1000 && !(pEnemypev->effects & EF_NODRAW); // breakable still visible (not broken yet)
		}
	}

	return false;
}

edict_t* BotFunc_FindRandomEntity(const char* szClassname)
// find a random entity with classname
{
	dataUnconstArray<edict_t*> theEntities;

	edict_t* pEntity = nullptr;

	while ((pEntity = UTIL_FindEntityByClassname(pEntity, szClassname)) != nullptr)
	{
		theEntities.Add(pEntity);
	}

	if (theEntities.IsEmpty())
		return nullptr;

	pEntity = theEntities.Random();

	theEntities.Clear();

	return pEntity;
}

bool BotFunc_GetStructuresToBuildForEntity(const AvHUser3 iBuildingType, int* iDefs, int* iOffs, int* iSens, int* iMovs)
{
	const CThingToBuild* theThingsToBuild = nullptr;

	switch (iBuildingType)
	{
	case AVH_USER3_HIVE:
		// lets say put a couple of offenses
		// def chambers first etc.
		theThingsToBuild = &gBotGlobals.m_ThingsToBuild->m_forHive;
		break;
	case AVH_USER3_ALIENRESTOWER:
		theThingsToBuild = &gBotGlobals.m_ThingsToBuild->m_forResTower;
		break;
	case AVH_USER3_OFFENSE_CHAMBER:
		theThingsToBuild = &gBotGlobals.m_ThingsToBuild->m_forOffenseChamber;
		break;
	case AVH_USER3_DEFENSE_CHAMBER:
		theThingsToBuild = &gBotGlobals.m_ThingsToBuild->m_forDefenseChamber;
		break;
	case AVH_USER3_MOVEMENT_CHAMBER:
		theThingsToBuild = &gBotGlobals.m_ThingsToBuild->m_forMovementChamber;
		break;
	case AVH_USER3_SENSORY_CHAMBER:
		theThingsToBuild = &gBotGlobals.m_ThingsToBuild->m_forSensoryChamber;
		break;
	default:
		break;
	}

	if (theThingsToBuild)
		theThingsToBuild->GetThingsToBuild(iOffs, iDefs, iMovs, iSens);

	return *iOffs || *iDefs || *iSens || *iMovs;
}

void CBot::FlapWings()
{
	Jump();

	if (m_fEndJumpTime + m_pFlyGAVals->get(0) < gpGlobals->time)
	{
		m_fStartJumpTime = 0.0f;
		m_fEndJumpTime = gpGlobals->time + m_pFlyGAVals->get(1);
	}
}

int BotFunc_GetStructureForGorgeBuild(const entvars_t* pGorge, entvars_t* pEntitypev)
// look for things that a gorge might want to build nearby the pEntitypev Entity.
{
	int iDefs = 0;
	int iOffs = 0;
	int iMovs = 0;
	int iSens = 0;

	const AvHUser3 iBuildingType = static_cast<AvHUser3>(pEntitypev->iuser3);

	const Vector vOrigin = pEntitypev->origin;

	// 2d distance
	const float fRange = (vOrigin - pGorge->origin).Length2D();

	// dont build out too far
	if (fRange > MAX_BUILD_RANGE)
		return 0;

	const bool bCanBuildNearby = BotFunc_GetStructuresToBuildForEntity(iBuildingType, &iDefs, &iOffs, &iSens, &iMovs);

	if (bCanBuildNearby)
	{
		if (pEntitypev->iuser3 == AVH_USER3_HIVE && UTIL_CanBuildHive(pEntitypev))
		{
			// unbuilt hive
			// build half of the stuff only so we can build the hive quicker
			iDefs = iDefs / 2;
			iOffs = iOffs / 2;
			iMovs = iMovs / 2;
			iSens = iSens / 2;
		}
		// get the buildings we still need to build
		UTIL_CountBuildingsInRange(pGorge->origin, fRange, &iDefs, &iOffs, &iSens, &iMovs);

		dataUnconstArray<int> iThingsToBuild;

		// got to build offense chambers?
		if (iOffs > 0)// can always build offense chambers
		{
			while (iOffs > 0)
			{
				iThingsToBuild.Add(ALIEN_BUILD_OFFENSE_CHAMBER);
				iOffs--;
			}
		}
		if (gBotGlobals.m_bHasDefTech && iDefs > 0)
		{
			while (iDefs > 0)
			{
				iThingsToBuild.Add(ALIEN_BUILD_DEFENSE_CHAMBER);
				iDefs--;
			}
		}
		if (gBotGlobals.m_bHasMovTech && iMovs > 0)
		{
			while (iMovs > 0)
			{
				iThingsToBuild.Add(ALIEN_BUILD_MOVEMENT_CHAMBER);
				iMovs--;
			}
		}
		if (gBotGlobals.m_bHasSensTech && iSens > 0)
		{
			while (iSens > 0)
			{
				iThingsToBuild.Add(ALIEN_BUILD_SENSORY_CHAMBER);
				iSens--;
			}
		}

		if (!iThingsToBuild.IsEmpty())
		{
			const int iToBuild = iThingsToBuild.Random();

			iThingsToBuild.Clear();

			return iToBuild;
		}
	}

	return 0;
}

void CBot::SayInPosition()
{
	if (!m_bSaidInPosition && m_fNextUseSayMessage < gpGlobals->time)
	{
		switch (gBotGlobals.m_iCurrentMod)
		{
		case MOD_NS:
			Impulse(SAYING_6);
			break;
		case MOD_AHL:
			// AHL's Host_Say crashes on fake clients [APG]RoboCop[CL]
			break;
		default:
			FakeClientCommand(m_pEdict, "say_team \"In Position!\"");
			break;
		}

		m_bSaidInPosition = true;
		m_fNextUseSayMessage = gpGlobals->time + 5.0f;
	}
}

/*bool CBot::IsHoldingMiniGun()
{
	return gBotGlobals.IsMod(MOD_SVENCOOP) && m_pCurrentWeapon && m_pCurrentWeapon->GetID() == SVEN_WEAPON_MINIGUN;
}*/

void CBot::RunForCover(const Vector& vOrigin, const bool bDoItNow, int iScheduleId)
{
	const bool bCovering = m_Tasks.HasSchedule(BOT_SCHED_RUN_FOR_COVER);

	if (bDoItNow || !bCovering)
	{
		// already got a cover chedule but want to override the old one
		if (bCovering) // remove it
			m_Tasks.FinishSchedule(BOT_SCHED_RUN_FOR_COVER);

		if (!iScheduleId)
			iScheduleId = m_Tasks.GetNewScheduleId();

		int iCoverWpt = WaypointLocations.GetCoverWaypoint(pev->origin, vOrigin, &m_FailedGoals);

		bool bReloading = false;

		// always try to crouch

		// ----------------------.....task......,.....ID....,..edict..,.int.,.........float .......
		AddPriorityTask(CBotTask(BOT_TASK_CROUCH, iScheduleId, nullptr, 0, RANDOM_FLOAT(1.0f, 2.0f)));

		if (iCoverWpt == -1)
		{
			// no cover point

			// use lowest cost techniques
			iCoverWpt = WaypointLocations.NearestWaypoint(m_vLowestEnemyCostVec, 320.0f, -1);

			// not found
			if (iCoverWpt == -1)
				return;
		}

		// Reload at the cover point in battlegrounds (slows you down)
		if (gBotGlobals.IsMod(MOD_BG))
		{
			//                                                        int = 1, "Don't wait for reload to complete"
			AddPriorityTask(CBotTask(BOT_TASK_RELOAD, iScheduleId, nullptr, 1));
			bReloading = true;
		}
		// TS: press reload again on reaching cover in case the first press was swallowed while
		// the gun was cycling. Tasks run front-first, so this sits between the path and the crouch - [APG]RoboCop[CL]
		else if (gBotGlobals.IsMod(MOD_TS) && m_pCurrentWeapon && m_pCurrentWeapon->NeedToReload())
		{
			AddPriorityTask(CBotTask(BOT_TASK_RELOAD, iScheduleId));
		}

		// cover waypoint valid and not already heading to this waypoint...?
		if (m_iWaypointGoalIndex != iCoverWpt)
		{
			if (gBotGlobals.IsDebugLevelOn(BOT_DEBUG_NAV_LEVEL) && gBotGlobals.m_pListenServerEdict)
				WaypointDrawBeam(gBotGlobals.m_pListenServerEdict, pev->origin, WaypointOrigin(iCoverWpt), 16, 5, 255, 0, 0, 127, 10);

			AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iScheduleId, nullptr, iCoverWpt, -2));
		}

		// reload NOW (if not battlegrounds)
		if (!bReloading)
		{
			if (m_pCurrentWeapon && m_pCurrentWeapon->NeedToReload())
			{
				//                                                        int = 1, "Don't wait for reload to complete"
				AddPriorityTask(CBotTask(BOT_TASK_RELOAD, iScheduleId, nullptr, 1));
			}
		}

		m_Tasks.GiveSchedIdDescription(iScheduleId, BOT_SCHED_RUN_FOR_COVER);
		// 7.5 seconds avg to run for cover
		m_Tasks.SetTimeToCompleteSchedule(iScheduleId, RANDOM_FLOAT(5.0f, 10.0f));
	}
}

///-------- NS Stuff -----------
bool CBot::IsInReadyRoom() const { return gBotGlobals.IsNS() && GetTeam() == TEAM_NONE; }
bool CBot::IsCommander() const { return gBotGlobals.IsNS() && EntityIsCommander(m_pEdict); }
bool CBot::IsMarine() const { return gBotGlobals.IsNS() && pev->iuser3 == AVH_USER3_MARINE_PLAYER; }
bool CBot::IsGestating() const { return gBotGlobals.IsNS() && pev->iuser3 == AVH_USER3_ALIEN_EMBRYO; }
bool CBot::IsAlien() const { return gBotGlobals.IsNS() && GetTeam() == TEAM_ALIEN; }
bool CBot::IsSkulk() const { return gBotGlobals.IsNS() && pev->iuser3 == AVH_USER3_ALIEN_PLAYER1; }
bool CBot::IsGorge() const { return gBotGlobals.IsNS() && pev->iuser3 == AVH_USER3_ALIEN_PLAYER2; }
bool CBot::IsLerk() const { return gBotGlobals.IsNS() && pev->iuser3 == AVH_USER3_ALIEN_PLAYER3; }
bool CBot::IsFade() const { return gBotGlobals.IsNS() && pev->iuser3 == AVH_USER3_ALIEN_PLAYER4; }
bool CBot::IsOnos() const { return gBotGlobals.IsNS() && pev->iuser3 == AVH_USER3_ALIEN_PLAYER5; }

/*void CBot::NeedMetal(const bool flush, const bool priority, const int iSched)
{
	if (flush)
		m_Tasks.FlushTasks();

	UpdateCondition(BOT_CONDITION_TASKS_CORRUPTED);

	m_fNextBuildTime = gpGlobals->time + 2.0f;

	edict_t* pAmmo = gBotGlobals.findBackpack(pev->origin, pev->team, 0, 50, 0, 0);

	int sched = iSched;

	if (iSched == 0)
		sched = m_Tasks.GetNewScheduleId();

	if (priority)
	{
		AddPriorityTask(CBotTask(BOT_TASK_PICKUP_ITEM, sched, pAmmo));
		AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, sched, pAmmo));
	}
	else
	{
		AddTask(CBotTask(BOT_TASK_FIND_PATH, sched, pAmmo));
		AddTask(CBotTask(BOT_TASK_PICKUP_ITEM, sched, pAmmo));
	}

	//Find ammo
}

void CBot::FindBackPack(const int health, const int cells, const int armour, const int ammo, const bool flush,
	const bool priority, const int iSched)
{
	if (flush)
		m_Tasks.FlushTasks();

	UpdateCondition(BOT_CONDITION_TASKS_CORRUPTED);

	m_fNextBuildTime = gpGlobals->time + 2.0f;

	edict_t* pAmmo = gBotGlobals.findBackpack(pev->origin, pev->team, health, cells, armour, ammo);

	int sched = iSched;

	if (iSched == 0)
		sched = m_Tasks.GetNewScheduleId();

	if (priority)
	{
		AddPriorityTask(CBotTask(BOT_TASK_PICKUP_ITEM, sched, pAmmo));
		AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, sched, pAmmo));
	}
	else
	{
		AddTask(CBotTask(BOT_TASK_FIND_PATH, sched, pAmmo));
		AddTask(CBotTask(BOT_TASK_PICKUP_ITEM, sched, pAmmo));
	}

	//Find ammo
}

///
// Repair bots sentry, given a schedule id for tasks
void CBot::RepairSentry(int iNewScheduleId)
{
	// get number of cells
	CBotWeapon* pSpanner = m_Weapons.GetWeapon(TF_WEAPON_SPANNER);
	int cells;

	if (pSpanner && (cells = pSpanner->PrimaryAmmo()) < 130)
	{
		//Vector location, int team, int min_health, int min_cells, int min_armor, int min_ammo )

		edict_t* pAmmopack = gBotGlobals.findBackpack(pev->origin, pev->team, 0, 50, 0, 0);

		if (pAmmopack)
		{
			AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pAmmopack));
			AddTask(CBotTask(BOT_TASK_PICKUP_ITEM, iNewScheduleId, pAmmopack));
		}
	}
	else
	{
		edict_t* sentry = getSentry();

		if ( sentry == NULL )
		{
			char *classname[1] = {"building_sentrygun"};

			// get nearest sentry
			sentry = UTIL_FindNearestEntity(classname,1,m_vSentry,200.0f,false);
		}

		if (sentry)
		{
			AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, sentry));
			AddTask(CBotTask(BOT_TASK_TFC_REPAIR_BUILDABLE, iNewScheduleId, sentry));
		}
	}
}*/

edict_t* CBot::getSentry() const
{
	if (const CClient* pClient = gBotGlobals.m_Clients.GetClientByEdict(m_pEdict))
		return pClient->getTFCSentry();

	return nullptr;
}

/*bool CBot::ThinkSpyOnTeam(edict_t* pSpy)
{
	if (pSpy->v.team == pev->team)
		return true;

	if (pSpy == m_pSpySpotted)
	{
		// been away too long
		if (m_fSeeSpyTime < gpGlobals->time)
		{
			m_pSpySpotted = nullptr;
		}
		else
			return false;
	}

	// BOTMAN...
	// check if spy is disguised as my team...
	char* infobuffer;
	char color[32];
	int color_bot, color_player;

	infobuffer = (*g_engfuncs.pfnGetInfoKeyBuffer)(m_pEdict);
	std::strcpy(color, g_engfuncs.pfnInfoKeyValue(infobuffer, "topcolor"));
	std::sscanf(color, "%d", &color_bot);

	infobuffer = (*g_engfuncs.pfnGetInfoKeyBuffer)(pSpy);
	std::strcpy(color, g_engfuncs.pfnInfoKeyValue(infobuffer, "topcolor"));
	std::sscanf(color, "%d", &color_player);

	if ((color_bot == 140 || color_bot == 148 || color_bot == 150 || color_bot == 153) &&
		(color_player == 140 || color_player == 148 || color_player == 150 || color_player == 153))
		return true;

	if ((color_bot == 5 || color_bot == 250 || color_bot == 255) &&
		(color_player == 5 || color_player == 250 || color_player == 255))
		return true;

	if (color_bot == 45 && color_player == 45)
		return true;

	if ((color_bot == 80 || color_bot == 100) &&
		(color_player == 80 || color_player == 100))
		return true;

	return false;
}*/

void CBot::DoTasks()
{
	m_CurrentTask = m_Tasks.CurrentTask();

	// Check if the current task is timed out
	if (m_CurrentTask != nullptr)
	{
		if (m_CurrentTask->TimedOut())
		{
			// fail it
			m_Tasks.FinishSchedule(m_CurrentTask->GetScheduleId());
			m_CurrentTask = m_Tasks.CurrentTask();
		}
		else // fail other schedules we havent done yet that we wanted to do a while back !
		{
			m_Tasks.RemoveTimedOutSchedules();
			m_CurrentTask = m_Tasks.CurrentTask();
		}
	}

	if (m_CurrentTask != nullptr)
	{
		bool bDone = false;

		// PathFound will be true when a BOT_FIND_PATH is done sucessfully.
		// this allows other tasks to know a path has been worked out to go to
		// a task, so we don't keep looking for one.

		bool bPathFound = false;
		bool bTaskFailed = false;

		//		bool bGotPath = m_CurrentTask->HasPath();

		// May need to create a new task in some cases
		// a bit crap, should just add them on the fly (do this sometimes)
		CBotTask TaskToAdd = CBotTask(BOT_TASK_NONE);
		eBotTask iTask = m_CurrentTask->Task();

		m_bLookForNewTasks = false;
		m_bHasAskedForOrder = false;

		RemoveCondition(BOT_CONDITION_TASKS_CORRUPTED);

		// TASK_CODE
		switch (iTask)
		{
			/////////////////////////////////
			//
			//	TFC TASKS
			//
			/////////////////////////////////
		/*case BOT_TASK_TFC_BUILD_SENTRY:

			if (HasCondition(BOT_CONDITION_STOPPED_BUILDING))
			{
				RemoveCondition(BOT_CONDITION_STOPPED_BUILDING);
				bTaskFailed = true;
				break;
			}

			StopMoving();

			if (m_fNextBuildTime > gpGlobals->time) // fail
			{
				bTaskFailed = true;
				break;
			}

			if (m_CurrentTask->TaskInt() == 0)
			{
				UTIL_MakeVectors(pev->v_angle);

				m_CurrentTask->SetVector(pev->origin + gpGlobals->v_forward * 100);
				m_CurrentLookTask = BOT_LOOK_TASK_NEXT_WAYPOINT;

				FakeClientCommand(m_pEdict, "build 2");

				if (HasCondition(BOT_CONDITION_TASKS_CORRUPTED))
				{
					//RemoveCondition(BOT_CONDITION_TASKS_CORRUPTED);
					break;
				}

				//FakeClientCommand(m_pEdict,"menuselect 2");

				m_CurrentTask->SetInt(1);
				m_CurrentTask->SetTimeToComplete(RANDOM_FLOAT(8.0f, 10.0f));

				// look for current sentries around player and ignore it for finding my sentry
				//char *classname[1] = {"building_sentrygun"};

				//m_CurrentTask->SetEdict(UTIL_FindNearestEntity(classname,1,pev->origin,200.0f,true));
			}
			else
			{
				if (getSentry() != NULL)
				{
					m_Tasks.FinishedCurrentTask();
					//		}

						//	if ( HasBuiltSentry() )
							//{
					int iSched = m_CurrentTask->GetScheduleId();

					//m_vSentry = pev->origin;

					//char *classname[1] = {"building_sentrygun"};

					//m_pSentry.Set(UTIL_FindNearestEntity(classname,1,m_CurrentTask->TaskVector(),100.0f,true,m_CurrentTask->TaskEdict()));

					//m_Tasks.FinishedCurrentTask();
					AddPriorityTask(CBotTask(BOT_TASK_TFC_REPAIR_BUILDABLE, iSched, getSentry()));
					AddPriorityTask(CBotTask(BOT_TASK_TFC_ROTATE_SENTRY, iSched));
				}
			}
			break;

			// take edict of sentry
		case BOT_TASK_TFC_ROTATE_SENTRY:
		{
			Vector ideal = UTIL_FurthestVectorAroundYaw(this);//m_CurrentTask->TaskVector();

			char* classname[1] = { "building_sentrygun_base" };

			edict_t* sentry = UTIL_FindNearestEntity(classname, 1, pev->origin, 120.0f, true);

			if (sentry)
			{
				float fAngle = UTIL_YawAngleBetweenOrigin(&sentry->v, ideal);

				fAngle += 180.0f;

				if (fAngle >= 23 && fAngle < 70)
					FakeClientCommand(m_pEdict, "rotatesentry"); // 45 degree
				else if (fAngle >= 70 && fAngle < 113)
				{
					FakeClientCommand(m_pEdict, "rotatesentry"); // 45 degree
					FakeClientCommand(m_pEdict, "rotatesentry"); // 45 degree
				}
				else if (fAngle >= 113 && fAngle < 158)
				{
					FakeClientCommand(m_pEdict, "rotatesentry"); // 45 degree
					FakeClientCommand(m_pEdict, "rotatesentry"); // 45 degree
					FakeClientCommand(m_pEdict, "rotatesentry"); // 45 degree
				}
				else if (fAngle >= 158)
				{
					FakeClientCommand(m_pEdict, "rotatesentry180");

					if (fAngle >= 203)
					{
						FakeClientCommand(m_pEdict, "rotatesentry"); // 45 degree

						if (fAngle >= 248)
						{
							FakeClientCommand(m_pEdict, "rotatesentry"); // 45 degree

							if (fAngle >= 296)
								FakeClientCommand(m_pEdict, "rotatesentry"); // 45 degree
						}
					}
				}
			}

			bDone = true;
		}
		break;
		case BOT_TASK_TFC_REPAIR_BUILDABLE:
		{
			edict_t* pSentry = m_CurrentTask->TaskEdict();

			if (!HasCondition(BOT_CONDITION_SEE_TASK_EDICT))
			{
				bTaskFailed = true;
				break;
			}

			if (pSentry == NULL)
				// ERROR!!
			{
				bTaskFailed = true;
				break;
			}

			m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_EDICT;

			if (!IsCurrentWeapon(TF_WEAPON_SPANNER))
			{
				TaskToAdd = CBotTask(BOT_TASK_CHANGE_WEAPON, m_CurrentTask->GetScheduleId(), NULL, TF_WEAPON_SPANNER);
				// forget the task for changing weaps for now
				if ( !SwitchWeapon(TF_WEAPON_SPANNER) )
				{
					// fault
					bTaskFailed = true;
					break;
				}
				break;
			}

			if (DistanceFromEdict(pSentry) < 64 || pev->groundentity == pSentry)
			{
				if (m_CurrentTask->TaskInt() == 0)
				{
					m_CurrentTask->SetInt(1);
					m_CurrentTask->SetFloat(gpGlobals->time + RANDOM_FLOAT(2.0f, 3.0f));
				}

				if (RANDOM_LONG(1, 10) <= 1)
					PrimaryAttack();

				Duck();

				if (m_CurrentTask->TaskFloat() < gpGlobals->time)
				{
					bDone = true;
					break;
				}

				StopMoving();
			}
			else
				SetMoveVector(EntityOrigin(pSentry));
		}
		break;
		case BOT_TASK_TFC_BUILD_TELEPORT_ENTRANCE:

			if (HasCondition(BOT_CONDITION_STOPPED_BUILDING))
			{
				RemoveCondition(BOT_CONDITION_STOPPED_BUILDING);
				bTaskFailed = true;
				break;
			}

			if (m_fNextBuildTime > gpGlobals->time) // fail
			{
				bTaskFailed = true;
				break;
			}

			if (m_CurrentTask->TaskInt() == 0)
			{
				m_CurrentTask->SetInt(1);
				FakeClientCommand(m_pEdict, "build 4");

				if (HasCondition(BOT_CONDITION_TASKS_CORRUPTED))
				{
					//RemoveCondition(BOT_CONDITION_TASKS_CORRUPTED);
					break;
				}
			}

			bDone = builtTeleporterEntrance();

			break;
		case BOT_TASK_TFC_BUILD_TELEPORT_EXIT:

			if (HasCondition(BOT_CONDITION_STOPPED_BUILDING))
			{
				RemoveCondition(BOT_CONDITION_STOPPED_BUILDING);
				bTaskFailed = true;
				break;
			}

			if (m_fNextBuildTime > gpGlobals->time) // fail
			{
				bTaskFailed = true;
				break;
			}

			if (m_CurrentTask->TaskInt() == 0)
			{
				m_CurrentTask->SetInt(1);
				FakeClientCommand(m_pEdict, "build 5");

				if (HasCondition(BOT_CONDITION_TASKS_CORRUPTED))
				{
					//RemoveCondition(BOT_CONDITION_TASKS_CORRUPTED);
					break;
				}
			}

			bDone = builtTeleporterExit();

			break;
		case BOT_TASK_TFC_BUILD_DISPENSER:
		{
			if (HasCondition(BOT_CONDITION_STOPPED_BUILDING))
			{
				RemoveCondition(BOT_CONDITION_STOPPED_BUILDING);
				bTaskFailed = true;
				break;
			}

			if (m_fNextBuildTime > gpGlobals->time) // fail
			{
				bTaskFailed = true;
				break;
			}

			if (m_CurrentTask->TaskInt() == 0)
			{
				m_CurrentTask->SetInt(1);
				FakeClientCommand(m_pEdict, "build 1");

				if (HasCondition(BOT_CONDITION_TASKS_CORRUPTED))
				{
					//RemoveCondition(BOT_CONDITION_TASKS_CORRUPTED);
					break;
				}
			}
			//FakeClientCommand(m_pEdict,"menuselect 1");

			if (m_bBuiltDispenser)
				bDone = true;
		}
		break;
		case BOT_TASK_TFC_DETONATE_DISPENSER:
		{
			if ( m_fBuildTime > gpGlobals->time ) // fail
			{
				bTaskFailed = true;
				break;
			}

			FakeClientCommand(m_pEdict, "detdispenser");
			//FakeClientCommand(m_pEdict,"build");
			//FakeClientCommand(m_pEdict,"menuselect 7");

			bDone = true;
		}
		break;
		case BOT_TASK_IMPULSE:
			Impulse(m_CurrentTask->TaskInt());
			bDone = true;
			break;
		case BOT_TASK_WAIT_FOR_RESOURCE_TOWER_BUILD:
			if (!gBotGlobals.IsConfigSettingOn(BOT_CONFIG_WAIT_AT_RESOURCES) || EntityIsCommander(NULL))
			{
				bTaskFailed = true;
				break;
			}

			if (m_CurrentTask->TaskEdict() == NULL)
			{
				bTaskFailed = true;
				break;
			}

			if (UTIL_FuncResourceIsOccupied(m_CurrentTask->TaskEdict()))
			{
				bDone = true;
				break;
			}
			else if (!m_CurrentTask->TaskInt())
			{
				Impulse((int)ORDER_REQUEST);
				m_CurrentTask->SetInt(1);
			}

			m_CurrentLookTask = BOT_LOOK_TASK_SEARCH_FOR_ENEMY;
			StopMoving();

			break;
		case BOT_TASK_TFC_DETONATE_ENTRY_TELEPORT:
			FakeClientCommand(m_pEdict, "detentryteleporter");
			bDone = true;
			break;
		case BOT_TASK_TFC_DETONATE_EXIT_TELEPORT:
			FakeClientCommand(m_pEdict, "detexitteleporter");
			bDone = true;
			break;
			// Feign, taskint = 0 for silent feign,
			// 1 for non silent feign
		case BOT_TASK_TFC_FEIGN_DEATH:
		{
			if (m_CurrentTask->TaskInt() == 0)
				FakeClientCommand(m_pEdict, "feign");
			else
				FakeClientCommand(m_pEdict, "sfeign");

			m_CurrentLookTask = BOT_LOOK_TASK_NONE;

			bDone = true;
		}
		break;
		case BOT_TASK_TFC_DISGUISE:
		{
			StopMoving();

			if (m_CurrentTask->TaskInt() == 0)
			{
				m_CurrentTask->SetFloat(gpGlobals->time + RANDOM_FLOAT(12.0f, 15.0f));

				m_CurrentTask->SetInt(1);

				FakeClientCommand(m_pEdict, "disguise_enemy %d", RANDOM_LONG(1, 9));
			}
			else
			{
				if (m_bIsDisguised)
				{
					bDone = true;
				}
				else if (m_CurrentTask->TaskFloat() < gpGlobals->time)
					bTaskFailed = true;
			}
		}
		break;
		case BOT_TASK_TFC_SNIPE:
		{
			StopMoving();

			m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_VECTOR;

			if (m_CurrentTask->TaskInt() == 0)
			{
				m_CurrentTask->SetVector(UTIL_FurthestVectorAroundYaw(this));

				if (m_CurrentTask->TaskFloat() == 0)
					m_CurrentTask->SetFloat(gpGlobals->time + RANDOM_FLOAT(30.0f, 60.0f));

				if (m_iCurrentWaypointIndex == -1)
					m_iCurrentWaypointIndex = WaypointLocations.NearestWaypoint(pev->origin, 100, -1);

				m_CurrentTask->SetInt(m_iCurrentWaypointIndex + 1);
			}
			else
			{
				if (DistanceFrom(WaypointOrigin(m_CurrentTask->TaskInt()), true) > 48)
					SetMoveVector(WaypointOrigin(m_CurrentTask->TaskInt()));
			}

			if (!IsCurrentWeapon(TF_WEAPON_SNIPERRIFLE))
			{
				CBotWeapon* pRifle = m_Weapons.GetWeapon(TF_WEAPON_SNIPERRIFLE);

				if (pRifle && pRifle->PrimaryAmmo() > 2)
				{
					SwitchWeapon(TF_WEAPON_SNIPERRIFLE);
				}
				else
				{
					// automatically flushes tasks
					FindBackPack(0, 0, 0, 20, true, true, 0);
					//NeedMetal(true,true,0);
					//bTaskFailed = true;
				}
			}
			else if (m_CurrentTask->TaskFloat() < gpGlobals->time)
			{
				bDone = true;
			}
			else
			{
				PrimaryAttack();
			}
		}
		break;
		case BOT_TASK_TFC_PLACE_DETPACK:
		{
			if (!m_CurrentTask->HasPath())
			{
				bTaskFailed = true;
				break;
			}

			if (m_CurrentTask->TaskInt() == 0)
			{
				m_CurrentTask->SetFloat(gpGlobals->time + RANDOM_FLOAT(4.0f, 5.0f));
				m_CurrentTask->SetInt(1);
			}

			FakeClientCommand(m_pEdict, "+det5");

			if (m_CurrentTask->TaskFloat() < gpGlobals->time)
			{
				//bDone = true;

				FakeClientCommand(m_pEdict, "-det5");

				m_fLastPlaceDetpack = gpGlobals->time;

				m_Tasks.FinishedCurrentTask();
				RunForCover(GetGunPosition(), true, 0);
			}
		}
		break;
		case BOT_TASK_TFC_CONC_JUMP:
		case BOT_TASK_TFC_ROCKET_JUMP:
			break;
		case BOT_TASK_TFC_PLACE_PIPES:
		{
			m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_VECTOR;

			StopMoving();
			Duck();

			if (!IsCurrentWeapon(TF_WEAPON_PL))
			{
				if (!SwitchWeapon(TF_WEAPON_PL))
				{
					bTaskFailed = true;
					break;
				}
			}

			CBotWeapon* pWeapon = m_Weapons.GetWeapon(TF_WEAPON_PL);

			if (pWeapon == NULL)
			{
				bTaskFailed = true;
				break;
			}
			else
			{
				if (m_CurrentTask->TaskInt() == 0)
				{
					if (pWeapon->NeedToReload())
					{
						if (m_iLastFailedTask == BOT_TASK_RELOAD)
						{
							bTaskFailed = true;
							break;
						}
						else
							TaskToAdd = CBotTask(BOT_TASK_RELOAD, m_CurrentTask->GetScheduleId());
					}
					else
					{
						m_CurrentTask->SetInt(1);
						m_CurrentTask->SetFloat(gpGlobals->time + RANDOM_FLOAT(7.0f, 9.0f));

						m_bPlacedPipes = true;
						m_vPipeLocation = m_CurrentTask->TaskVector();
					}
				}
				else
				{
					if (RANDOM_LONG(1, 10) <= 1)
						PrimaryAttack();
				}
			}

			// keep firing until fired all
			bDone = m_CurrentTask->TaskFloat() < gpGlobals->time;
		}
		break;
		case BOT_TASK_TFC_DETONATE_PIPES:
		{
			SecondaryAttack();

			bDone = true;
		}
		break;*/
		/////////////////////////////////
		//
		//	END TFC TASKS
		//
		/////////////////////////////////
		case BOT_TASK_PUSH_PUSHABLE:
		{
			// get State first
			int iState = m_CurrentTask->TaskInt();
			// pushable object
			edict_t* pPushable = m_CurrentTask->TaskEdict();

			if (!pPushable || FNullEnt(pPushable))
			{
				// something wrong
				bTaskFailed = true;
				break;
			}

			// origin of where we want to put the pushable
			Vector vOrigin = m_CurrentTask->TaskVector();
			entvars_t* pPushablepev = &pPushable->v;
			float fSize = UTIL_GetBestPushableDistance(pPushable);//pev->size.x+pPushablepev->size.y)/3;

			if (UTIL_AcceptablePushableVector(pPushable, vOrigin))
			{
				// close enough
				bDone = true;
				break;
			}

			if (iState == 0)
			{
				m_CurrentTask->SetFloat(gpGlobals->time + RANDOM_FLOAT(6.0f, 8.0f));
				m_CurrentTask->SetInt(1);
			}
			else if (iState == 1)
			{
				Vector vDesiredPushOrigin;

				vDesiredPushOrigin = UTIL_GetDesiredPushableVector(vOrigin, pPushable);

				if (DistanceFrom(vDesiredPushOrigin) > fSize / 2)
				{
					SetMoveVector(vDesiredPushOrigin);
				}
				else
					m_CurrentTask->SetInt(2);
			}
			else if (iState == 2)
			{
				// line up
				if (!UTIL_IsFacingEntity(pev, pPushablepev))
				{
					m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_EDICT;
				}
				else
					m_CurrentTask->SetInt(3); // next state

				m_CurrentTask->SetFloat(gpGlobals->time + RANDOM_FLOAT(6.0f, 8.0f));
			}
			else
			{
				if (RANDOM_LONG(0, 100))
					Use();

				SetMoveVector(vOrigin);
			}

			if (m_CurrentTask->TaskFloat() < gpGlobals->time)
			{
				// time out
				bTaskFailed = true;
				break;
			}
		}
		break;
		case BOT_TASK_WAIT_FOR_FLAG:
			if (m_bHasFlag)
				bDone = true;
			if (DistanceFrom(m_CurrentTask->TaskVector()) > 128)
			{
				bTaskFailed = true;
				break;
			}

			StopMoving();
			m_CurrentLookTask = BOT_LOOK_TASK_LOOK_AROUND;

			Duck();
			break;
		case BOT_TASK_WAIT_FOR_LIFT:
			// Bot waiting for an entity nearby that could be a lift to stop.
		{
			edict_t* pLift = nullptr;

			m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_VECTOR;
			StopMoving();

			while ((pLift = UTIL_FindEntityInSphere(pLift, m_CurrentTask->TaskVector(), 72)) != nullptr)
			{
				// Look for potential lifts or doors that are moving nearby and set it to the lift
				if (pLift->v.effects & EF_NODRAW)
					continue;
				if (pLift == m_pEdict)
					continue;
				if (std::strncmp("func_door", STRING(pLift->v.classname), 9) == 0)
				{
					bDone = true;
					break;
				}
				if (std::strncmp("func_plat", STRING(pLift->v.classname), 9) == 0)
				{
					bDone = true;
					break;
				}
				if (std::strncmp("func_train", STRING(pLift->v.classname), 10) == 0)
				{
					bDone = true;
					break;
				}
			}

			if (bDone == false)
			{
				if (m_CurrentTask->TaskInt() == 0)
				{
					// Wait ten seconds max
					m_CurrentTask->SetFloat(gpGlobals->time + 10.0f);
					m_CurrentTask->SetInt(1);
				}
				else if (m_CurrentTask->TaskFloat() < gpGlobals->time)
				{
					bDone = true;
				}
			}
		}
		break;
		case BOT_TASK_RELOAD:
			UpdateCondition(BOT_CONDITION_CANT_SHOOT);

			if (m_pCurrentWeapon == nullptr)
			{
				bTaskFailed = true;
			}
			else
			{
				if (m_pCurrentWeapon->HasWeapon(m_pEdict) == false)
				{
					bTaskFailed = true;
					m_pCurrentWeapon = nullptr;
					break;
				}

				if (m_pLastEnemy)
				{
					m_CurrentLookTask = BOT_LOOK_TASK_SEARCH_FOR_LAST_ENEMY;
					m_fSearchEnemyTime = gpGlobals->time + 0.5f;
				}

				// TS: nothing to reload with (or a blade in hand), so move on - [APG]RoboCop[CL]
				if (gBotGlobals.IsMod(MOD_TS) && !m_pCurrentWeapon->CanReload())
				{
					bDone = true;
					break;
				}

				if (RANDOM_LONG(0, 100) > 0)
				{
					if (gBotGlobals.IsMod(MOD_TS))
						TSPressReload();
					else
						Reload();
				}

				if (m_CurrentTask->TaskInt() == 0)
				{
					bool bSetTime = false;

					/*if (gBotGlobals.IsMod(MOD_SVENCOOP))
					{
						if (m_pCurrentWeapon->GetID() == VALVE_WEAPON_SHOTGUN)
						{
							m_CurrentTask->SetFloat(gpGlobals->time + RANDOM_FLOAT(2.0f, 3.0f));
							bSetTime = true;
						}
					}
					else */if (gBotGlobals.IsMod(MOD_BG))
					{
						bSetTime = true;
						m_CurrentTask->SetFloat(gpGlobals->time + RANDOM_FLOAT(2.0f, 3.0f));
					}

					if (!bSetTime)
						m_CurrentTask->SetFloat(gpGlobals->time + RANDOM_FLOAT(0.5f, 1.5f));

					m_CurrentTask->SetInt(1);
				}
				else
				{
					if (m_CurrentTask->TaskFloat() < gpGlobals->time)
						bDone = true;
				}

				if (gBotGlobals.IsMod(MOD_BG))
				{
					// dont crouch as it will make ou move real slow
					pev->button &= ~IN_DUCK;
				}
			}

			break;
		case BOT_TASK_LISTEN_TO_SOUND:
			// Make bot pause for a bit (if no waypoint (done auto))
			// and face sound or if its sound entity is a player on team
			// and shooting then face to what they are shooting if they can
			// see what they're shooting at.
		{
			float fSoundTime = m_CurrentTask->TaskFloat();
			int iState = m_CurrentTask->TaskInt();
			edict_t* pSound = m_CurrentTask->TaskEdict();
			Vector vOrigin;

			if ((m_pEnemy && HasCondition(BOT_CONDITION_SEE_ENEMY)) || IsOnLadder())
			{
				bTaskFailed = true;
				break;
			}
			if (m_iOrderType)
			{
				bTaskFailed = true;
				break;
			}

			if (pSound == nullptr)
			{
				bTaskFailed = true;
				break;
			}

			if (iState == 0)
			{
				fSoundTime = gpGlobals->time + m_CurrentTask->TaskFloat();
				m_CurrentTask->SetFloat(fSoundTime);
				iState = 1;

				vOrigin = pSound->v.origin;
				m_CurrentTask->SetVector(vOrigin);
			}
			else if (iState == 1)
			{
				bool bIsGorge = gBotGlobals.IsNS() && IsGorge();
				vOrigin = pSound->v.origin;

				if (pSound->v.button & IN_ATTACK)
				{
					if (IsInVisibleList(pSound))
					{
						//Vector vSrc;
						//TraceResult tr;

						if (!IsEnemy(pSound))
						{
							// state 2, looking where the player making the sound is looking
							iState = 2;
						}
					}
					else if (!bIsGorge && !m_bHasFlag && m_fInvestigateSoundTime < gpGlobals->time)
					{
						int iGotoWpt = -1;

						m_fInvestigateSoundTime = gpGlobals->time + RANDOM_FLOAT(8.0f, 16.0f);

						// investigate!

						/*switch (gBotGlobals.m_iCurrentMod)
						{
						case MOD_TFC:
							break;
						case MOD_SVENCOOP:
						{
							// dont investigate if heading to an objective waypoint
							TraceResult tr;

							Vector pos;

							UTIL_TraceLine(GetGunPosition(), EntityOrigin(pSound), ignore_monsters, ignore_glass, m_pEdict, &tr);

							if (tr.flFraction < 1.0f)
							{
								pos = tr.vecEndPos;
							}
							else
								pos = EntityOrigin(pSound);

							if (m_iWaypointGoalIndex == -1 || !(WaypointFlags(m_iWaypointGoalIndex) & W_FL_ENDLEVEL))
							{
								iGotoWpt = WaypointLocations.NearestWaypoint(pos, REACHABLE_RANGE, -1, false, false);
							}
						}
						break;
						default:
							break;
						}*/

						//if (iGotoWpt != -1)
							TaskToAdd = CBotTask(BOT_TASK_FIND_PATH, m_CurrentTask->GetScheduleId(), pSound, iGotoWpt, -2);
					}
				}

				m_CurrentTask->SetVector(vOrigin);
			}
			else if (iState == 2)
			{
				UTIL_MakeVectors(pSound->v.v_angle);
				vOrigin = pSound->v.origin + pSound->v.view_ofs + gpGlobals->v_forward * 8192;
				m_CurrentTask->SetVector(vOrigin);
				iState = 3; // look dead ahead
			}

			/*if (gBotGlobals.IsMod(MOD_TFC) && pev->playerclass == TFC_CLASS_SNIPER)
			{
				if (m_Tasks.HasTask(BOT_TASK_TFC_SNIPE))
				{
					PrimaryAttack();
					StopMoving();
				}
			}*/

			m_CurrentTask->SetInt(iState);
			m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_VECTOR;

			if (fSoundTime <= gpGlobals->time)
			{
				bDone = true;

				// more frantic in TS!!!
				if (gBotGlobals.IsMod(MOD_TS))
				{
					if (!m_Tasks.HasTask(BOT_TASK_USE))
						m_fListenToSoundTime = gpGlobals->time + m_fReactionTime * 4.0f;
					else
						m_fListenToSoundTime = gpGlobals->time + RANDOM_FLOAT(4.5f, 10.0f);
				}
				else
				{
					// wait another while before listening to another sound
					m_fListenToSoundTime = gpGlobals->time + RANDOM_FLOAT(3.0f, 5.0f);
				}

				break;
			}
		}
		break;
		/*case BOT_TASK_TFC_DISCARD:
		{
			m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_VECTOR;

			if (m_CurrentTask->TaskFloat() == 0)
				m_CurrentTask->SetFloat(gpGlobals->time + RANDOM_FLOAT(0.5f, 1.1f));
			else
			{
				if (m_CurrentTask->TaskFloat() < gpGlobals->time)
				{
					bDone = true;
					FakeClientCommand(m_pEdict, "discard");
				}
			}
		}
		break;*/
		case BOT_TASK_USE_TELEPORTER:
			// set float:- size of teleporter 2d
			// set entity:- destination teleporter
			// set vector:- source teleporter origin
		{
			edict_t* pDestinationTeleporter = m_CurrentTask->TaskEdict();
			edict_t* pSourceTeleporter = reinterpret_cast<edict_t*>(m_CurrentTask->TaskInt());

			Vector vSourceTeleporter = m_CurrentTask->TaskVector();

			/*if (gBotGlobals.IsMod(MOD_TFC) && m_bHasFlag)
			{
				bTaskFailed = true;
				break;
			}*/

			if (pDestinationTeleporter == nullptr || FNullEnt(pDestinationTeleporter) || pDestinationTeleporter->v.effects & EF_NODRAW)
			{
				bTaskFailed = true;
				break;
			}

			if (pSourceTeleporter == nullptr || FNullEnt(pSourceTeleporter) || pSourceTeleporter->v.effects & EF_NODRAW || pSourceTeleporter->v.origin != vSourceTeleporter)
			{
				bTaskFailed = true;
				break;
			}

			if (!FVisible(pSourceTeleporter))
			{
				bTaskFailed = true;
				break;
			}

			if (!RANDOM_LONG(0, 100) && UTIL_PlayerStandingOnEntity(pSourceTeleporter, m_iTeam, m_pEdict))
			{
				bTaskFailed = true;
				break;
			}

			float fDistTeleporterSrc = DistanceFrom(vSourceTeleporter, true);
			float fDistTeleporterDest = DistanceFrom(pDestinationTeleporter->v.origin);

			if (fDistTeleporterSrc > 50 || pev->groundentity != pSourceTeleporter)
			{
				if (fDistTeleporterDest < fDistTeleporterSrc)
					//{
						//if (gBotGlobals.IsMod(MOD_TFC))
						//	usedTeleporter(pSourceTeleporter);

						//bDone = true;
						//break;
					//}
					//else
				{
					if (gBotGlobals.IsNS())
					{
						if (pev->groundentity->v.iuser3 == AVH_USER3_PHASEGATE && pev->groundentity != pDestinationTeleporter)
							TaskToAdd = CBotTask(BOT_TASK_USE, m_CurrentTask->GetScheduleId(), pev->groundentity);
					}

					SetMoveVector(vSourceTeleporter);

					if (fDistTeleporterSrc < 100)
						m_fIdealMoveSpeed = m_fMaxSpeed / 2;
				}
			}
			else
			{
				if (gBotGlobals.IsNS())
				{
					if (pev->groundentity->v.iuser3 == AVH_USER3_PHASEGATE)
						TaskToAdd = CBotTask(BOT_TASK_USE, m_CurrentTask->GetScheduleId(), pev->groundentity);
					else
						bTaskFailed = true;
				}
				/*else if (gBotGlobals.IsMod(MOD_TFC))
				{
					StopMoving();
					m_CurrentTask->SetFloat(1);
				}*/
			}

			break;
		}
		case BOT_TASK_WAIT_AND_FACE_VECTOR:

			if (m_pEnemy || HasCondition(BOT_CONDITION_SEE_ENEMY))
			{
				bTaskFailed = true;
				break;
			}

			m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_VECTOR;

			StopMoving();

			if (m_CurrentTask->TaskInt() == 1)
			{
				if (m_CurrentTask->TaskFloat() < gpGlobals->time)
					bDone = true;
			}
			else
			{
				m_CurrentTask->SetFloat(gpGlobals->time + m_CurrentTask->TaskFloat());
				m_CurrentTask->SetInt(1);
			}

			break;
		case BOT_TASK_FACE_VECTOR:

			m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_VECTOR;

			if (m_CurrentTask->TaskInt() == 1)
			{
				if (m_CurrentTask->TaskFloat() < gpGlobals->time)
					bDone = true;
			}
			else
			{
				m_CurrentTask->SetFloat(gpGlobals->time + m_CurrentTask->TaskFloat());
				m_CurrentTask->SetInt(1);
			}

			break;
		case BOT_TASK_FACE_EDICT:
		{
			if (!m_CurrentTask->TaskEdict())
			{
				bTaskFailed = true;
				break;
			}

			m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_EDICT;

			if (m_CurrentTask->TaskInt() == 1) // is "state 1"
			{
				if (m_CurrentTask->TaskFloat() < gpGlobals->time)
					bDone = true;
			}
			else
			{
				// look at entity for ... taskfloat() seconds
				m_CurrentTask->SetFloat(gpGlobals->time + m_CurrentTask->TaskFloat());
				m_CurrentTask->SetInt(1); // set "state 1"
			}

			break;
			/*		m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_EDICT;
							bDone = UTIL_IsFacingEnt(pTaskEdict);*/
		}
		case BOT_TASK_GOTO_OBJECT:/*
			// Bit of a crap task I never use, many tasks in one... remove it soon
			{
				edict_t *pGotoObject = m_CurrentTask->TaskEdict();

				if ( pGotoObject == NULL )
					bDone = true;
				else if ( FNullEnt(pGotoObject) )
					bDone = true;
				else
				{
					float fUpdatePathTime = m_CurrentTask->TaskVector().x; // need to improvise here.. use X vector to get time
					float fDistanceToReach = m_CurrentTask->TaskFloat();

					bool bRunToEdict = false;
					bool bTryNewPath = false;

					if ( DistanceFrom(EntityOrigin(pGotoObject)) <= fDistanceToReach )
					{
						bDone = true;
						break;
					}
					else if ( m_iLastFailedTask == BOT_TASK_FIND_PATH )
					{
						bDone = true;
						break;
					}
					else if ( (pGotoObject->v.velocity.Length() > 0) )
					{
						bTryNewPath = true;
					}
					//else if ( (m_iWaypointGoalIndex == -1) && (m_iPrevWaypointGoalIndex != -1) )
					//{
					//	bTryNewPath = true;
					//}
					else if ( bGotPath == false )
					{
						if ( HasCondition(BOT_CONDITION_SEE_TASK_EDICT) )
						{
							bRunToEdict = true;
						}
						else
						{
							TaskToAdd = CBotTask(BOT_TASK_FIND_PATH,m_CurrentTask->GetScheduleId(),pGotoObject);
						}
					}

					if ( bTryNewPath )
					{
						if ( fUpdatePathTime < gpGlobals->time )
							m_CurrentTask->SetVector(Vector(gpGlobals->time + 1.0f,0,0)); // set the X component of vector to new time

						TaskToAdd = CBotTask(BOT_TASK_FIND_PATH,m_CurrentTask->GetScheduleId(),pGotoObject,m_iWaypointGoalIndex);
					}
					else if ( bRunToEdict )
					{
						SetMoveVector(EntityOrigin(pGotoObject));

						m_fUpdateWaypointTime = gpGlobals->time + 1.0f;
					}

					m_bMoveToIsValid = true;
				}
			}*/
			break;
		case BOT_TASK_FIND_ENEMY_PATH:

			m_fIdealMoveSpeed = m_fMaxSpeed / 2;

			UpdateCondition(BOT_CONDITION_CANT_SHOOT);

			break;
		case BOT_TASK_ALIEN_EVOLVE:
			// Evolve to another alien species in NS
			// TaskInt holds the species type.
			if (m_CurrentTask->TaskInt() == 0)
			{
				bTaskFailed = true;
				break;
			}

			Impulse(m_CurrentTask->TaskInt());

			bDone = true;
			break;
		case BOT_TASK_FOLLOW_ENEMY:
			break;
		case BOT_TASK_AVOID_OBJECT:
			// A task that sets the "avoid entity" to task edict.
			// avoid entity is handled in movement code.
		{
			int iState = m_CurrentTask->TaskInt();
			m_pAvoidEntity = m_CurrentTask->TaskEdict();

			if (m_pAvoidEntity == nullptr)
			{
				bTaskFailed = true;
				break;
			}

			if (iState == 0)
			{
				m_CurrentTask->SetFloat(gpGlobals->time + m_CurrentTask->TaskFloat());
				m_CurrentTask->SetInt(1);
			}
			else if (m_CurrentTask->TaskFloat() <= gpGlobals->time)
			{
				bDone = true;
				break;
			}
		}
		break;
		case BOT_TASK_BUILD_ALIEN_STRUCTURE:
			// in NS, make gorge build a structure held in taskInt (iuser3)
		{
			int iToBuild = m_CurrentTask->TaskInt();
			bool bBuild = true;

			if (!iToBuild)
			{
				bTaskFailed = true;
				break;
			}

			if (iToBuild == ALIEN_BUILD_HIVE)
			{
				edict_t* pHive = m_CurrentTask->TaskEdict();

				if (pHive == nullptr)
				{
					bTaskFailed = true;
					break;
				}

				if (!UTIL_CanBuildHive(&pHive->v))//pHive->v.iuser4 & MASK_BUILDABLE)
				{
					bDone = true;
					break;
				}

				m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_EDICT;

				Vector vOrigin = EntityOrigin(pHive);

				if ((vOrigin - pev->origin).Length2D() > 320)
				{
					SetMoveVector(vOrigin);
					bBuild = false;
				}
				else
				{
					StopMoving();

					FakeClientCommand(m_pEdict, "say_team \"Building Hive\"");
				}
			}
			else if (iToBuild == ALIEN_BUILD_RESOURCES)
			{
				edict_t* pFuncResource = m_CurrentTask->TaskEdict();

				if (pFuncResource == nullptr)
				{
					bTaskFailed = true;
					break;
				}

				if (UTIL_FuncResourceIsOccupied(pFuncResource))
				{
					// Already a resource tower here
					bTaskFailed = true;
					break;
				}

				// Need to face the right direction
				m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_EDICT;

				if (!UTIL_IsFacingEntity(pev, &pFuncResource->v))
				{
					bBuild = false;
				}
				else
				{
					Vector vOrigin = EntityOrigin(pFuncResource);
					TraceResult tr;

					UTIL_TraceLine(GetGunPosition(), vOrigin, dont_ignore_monsters, ignore_glass, m_pEdict, &tr);

					if (tr.pHit)
					{
						if (tr.pHit->v.iuser3 == AVH_USER3_RESTOWER ||
							tr.pHit->v.iuser3 == AVH_USER3_ALIENRESTOWER)
						{
							bBuild = false;
						}
					}

					if (bBuild)
					{
						AddVisitedResourceTower(pFuncResource);
						FakeClientCommand(m_pEdict, "say_team \"Building Resource Tower\"");
					}
				}
			}

			if (bBuild)
			{
				// set next build time so we dont keep trying to build...
				m_fNextBuildTime = gpGlobals->time + 1.0f;
				Impulse(iToBuild);
				m_Tasks.FinishedCurrentTask();

				if (iToBuild != ALIEN_BUILD_HIVE)
				{
					UTIL_MakeVectors(pev->v_angle);
					AddPriorityTask(CBotTask(BOT_TASK_FACE_VECTOR, 0, nullptr, 0, 0.75, pev->origin + gpGlobals->v_forward * 64));
				}
			}
		}
		break;
		case BOT_TASK_WAIT_FOR_BOT_AT_WPT:
		{
			int iWpt = m_CurrentTask->TaskInt();
			edict_t* pBotEdict = m_CurrentTask->TaskEdict();

			if (iWpt == -1 || !pBotEdict)
			{
				bTaskFailed = true;
				break;
			}

			if (m_CurrentTask->TaskFloat() == 0.0f)
			{
				m_CurrentTask->SetFloat(gpGlobals->time + RANDOM_FLOAT(4.0f, 6.0f));//Use RANDOM_FLOAT instead? [APG]RoboCop[CL]
			}

			CBot* pBot = UTIL_GetBotPointer(pBotEdict);

			if (!pBot)
			{
				bTaskFailed = true;
				break;
			}

			Vector vWptOrigin = WaypointOrigin(iWpt);

			StopMoving();

			bDone = m_CurrentTask->TaskFloat() < gpGlobals->time || DistanceFrom(vWptOrigin) <= pBot->DistanceFrom(vWptOrigin);
		}
		break;
		case BOT_TASK_DROP_WEAPON:
			if (gBotGlobals.IsMod(MOD_TS))
			{
				// TS drops whatever is in hand: get the empty gun out, give the mod a moment, then drop it.
				// Never mid-fight - [APG]RoboCop[CL]
				const int iDropId = m_CurrentTask->TaskInt() ? m_CurrentTask->TaskInt() : (m_pCurrentWeapon ? m_pCurrentWeapon->GetID() : 0);
				const CBotWeapon* pDrop = m_Weapons.GetWeapon(iDropId);

				if (m_pEnemy || HasCondition(BOT_CONDITION_SEE_ENEMY))
				{
					bTaskFailed = true;
					break;
				}

				if (pDrop == nullptr || !pDrop->HasWeapon(m_pEdict) || pDrop->IsMelee())
				{
					bDone = true;
					break;
				}

				if (!IsCurrentWeapon(iDropId))
				{
					if (!SwitchWeapon(static_cast<byte>(iDropId)))
						bTaskFailed = true;
					else
						m_CurrentTask->SetFloat(gpGlobals->time + 0.6f);

					break;
				}

				if (m_CurrentTask->TaskFloat() > gpGlobals->time)
					break;

				FakeClientCommand(m_pEdict, "drop");
				m_Weapons.RemoveWeapon(iDropId);
				m_pCurrentWeapon = m_Weapons.GetWeapon(static_cast<int>(TSWeapon::KungFu));
				m_fTSNextIdleWeaponCheck = 0.0f; // get the next gun out straight away
				bDone = true;
				break;
			}

			FakeClientCommand(m_pEdict, "drop");
			bDone = true;
			break;
		//case BOT_TASK_SECONDARY_ATTACK: //Unused? [APG]RoboCop[CL]
		//	SecondaryAttack();
		//	bDone = true;
		//	break;
		case BOT_TASK_ALIEN_UPGRADE:
		{
			int iDesiredUpgrade = m_CurrentTask->TaskInt();

			switch (iDesiredUpgrade)
			{
			case BOT_UPGRADE_DEF:
				// TODO: allow bots to choose upgrades depending on how well they did with them.
				Impulse(RANDOM_LONG(static_cast<int>(ALIEN_EVOLUTION_ONE), static_cast<int>(ALIEN_EVOLUTION_THREE)));
				break;
			case BOT_UPGRADE_MOV:
				Impulse(RANDOM_LONG(static_cast<int>(ALIEN_EVOLUTION_TEN), static_cast<int>(ALIEN_EVOLUTION_TWELVE)));
				break;
			case BOT_UPGRADE_SEN:
				Impulse(RANDOM_LONG(static_cast<int>(ALIEN_EVOLUTION_SEVEN), static_cast<int>(ALIEN_EVOLUTION_NINE)));
				break;
			}

			bDone = true;
		}
		break;
		case BOT_TASK_FOLLOW_LEADER:
		{
			Vector vLeaderOrigin;

			if (m_pSquadLeader == nullptr || m_stSquad == nullptr)
			{
				bTaskFailed = true;
				break;
			}

			m_CurrentLookTask = BOT_LOOK_TASK_LOOK_AROUND;

			if (gBotGlobals.IsNS())
			{
				if (IsLerk())
				{
					if (!onGround()) // flying
					{
						m_CurrentLookTask = BOT_LOOK_TASK_NEXT_WAYPOINT;
					}
				}
				// can become gorge on squad if gestating to gorge in a squad
				else if (IsGorge())
				{
					gBotGlobals.m_Squads.removeSquadMember(m_stSquad, m_pEdict);
					m_pSquadLeader = nullptr;
					bTaskFailed = true;
					break;
				}
			}

			vLeaderOrigin = EntityOrigin(m_pSquadLeader);

			if (HasCondition(BOT_CONDITION_SQUAD_LEADER_DEAD))
			{
				// Pick a new leader or become new leader or stop following
				if (m_stSquad)
				{
					gBotGlobals.m_Squads.ChangeLeader(m_stSquad);
					m_CurrentTask->SetEdict(m_pSquadLeader);
				}
				else
				{
					// stop following
					bTaskFailed = true;
					break;
				}
			}
			else
			{
				bool bFindPath = false;
				Vector vMoveTo = m_stSquad->GetFormationVector(m_pEdict);

				if (gBotGlobals.m_pListenServerEdict && !IS_DEDICATED_SERVER() && gBotGlobals.IsDebugLevelOn(BOT_DEBUG_NAV_LEVEL))
				{
					WaypointDrawBeam(gBotGlobals.m_pListenServerEdict, m_pSquadLeader->v.origin, vMoveTo, 16, 0, 255, 255, 255, 255, 10);
				}

				if (DistanceFrom(vMoveTo, true) > m_stSquad->GetSpread()) // 2d distance (true for twoD)
					bFindPath = true;
				else
				{
					SayInPosition();

					StopMoving();
				}

				if (!bFindPath || HasCondition(BOT_CONDITION_SEE_SQUAD_LEADER))
					// set up bot formation position
				{
					if (bFindPath)
						SetMoveVector(vMoveTo);

					if (m_pSquadLeader->v.flags & FL_DUCKING)
						Duck();

					m_CurrentTask->SetPathInfo(false);

					m_iCurrentWaypointIndex = -1;
					m_iWaypointGoalIndex = -1;
					m_iPrevWaypointIndex = -1;
				}
				else if (bFindPath)
				{
					// look for squad leader
					if (!m_CurrentTask->HasPath())
					{
						AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, m_CurrentTask->GetScheduleId(), m_pSquadLeader, -1));
						m_CurrentTask->SetPathInfo(true);
					}
					else
						bTaskFailed = true;
				}
			}
		}
		break;
		case BOT_TASK_TYPE_MESSAGE:
			// Stop and simulate typing for some time and 'plop out' message
		{
			m_CurrentLookTask = BOT_LOOK_TASK_NONE;

			StopMoving();

			if (m_CurrentTask->TaskFloat() != 0.0f)
			{
				if (m_CurrentTask->TaskFloat() <= gpGlobals->time)
				{
					HumanizeString(m_szChatString);

					// AHL's Host_Say segfaults on fake clients (engine/mod bug, not RCBot) [APG]RoboCop[CL]
					// Skip the FakeClientCommand entirely so the task still completes and the bot moves on.
					if (!gBotGlobals.IsMod(MOD_AHL))
					{
						if (m_CurrentTask->TaskInt() == 1) // team only
							FakeClientCommand(m_pEdict, "say_team \"%s\"", m_szChatString);
						else
							FakeClientCommand(m_pEdict, "say \"%s\"", m_szChatString);
					}

					m_szChatString[0] = '\0';

					bDone = true;
				}
			}
			else
			{
				if (m_szChatString[0])
				{
					float fTimeToComplete = static_cast<float>(std::strlen(m_szChatString)) / BOT_CHAT_TYPE_SPEED_SEC;

					m_CurrentTask->SetFloat(gpGlobals->time + fTimeToComplete);
				}
				else
				{
					bTaskFailed = true;
				}
			}
		}
		break;
		case BOT_TASK_FIND_WEAPON:
			// crap task :p
			break;
		case BOT_TASK_THROW_GRENADE:
			switch (gBotGlobals.m_iCurrentMod)
			{
				/*case MOD_TFC:
					FakeClientCommand(m_pEdict, "+gren1");
					FakeClientCommand(m_pEdict, "-gren1");
					bDone = true;
					break;
				case MOD_SVENCOOP:
					break;*/
			case MOD_GEARBOX:

				if (HasWeapon(VALVE_WEAPON_HANDGRENADE))
				{
					if (IsCurrentWeapon(VALVE_WEAPON_HANDGRENADE))
					{
						if (m_CurrentTask->TaskInt() == 0)
						{
							Vector vOrigin, vAngle;

							vOrigin = m_CurrentTask->TaskVector();
							vAngle = UTIL_VecToAngles(vOrigin - GetGunPosition());
							vAngle.x -= RANDOM_FLOAT(20.0f, 30.0f); // add extra height
							vAngle.x = std::max(vAngle.x, -89.0f);

							UTIL_FixAngles(&vAngle);

							UTIL_MakeVectors(vAngle);

							m_CurrentTask->SetInt(1);
							m_CurrentTask->SetVector(GetGunPosition() + gpGlobals->v_forward * 320);
							m_CurrentTask->SetFloat(gpGlobals->time + RANDOM_FLOAT(0.5f, 1.0f));
						}
						else
						{
							UpdateCondition(BOT_CONDITION_CANT_SHOOT);

							if (m_CurrentTask->TaskFloat() < gpGlobals->time)
							{
								bDone = true;
								TaskToAdd = CBotTask(BOT_TASK_WAIT, m_CurrentTask->GetScheduleId(), nullptr, 0, RANDOM_FLOAT(2.1f, 3.5f));
							}
							else
							{
								// prime grenade
								PrimaryAttack();
							}
						}

						StopMoving();
					}
					else
						TaskToAdd = CBotTask(BOT_TASK_CHANGE_WEAPON, m_CurrentTask->GetScheduleId(), nullptr,
							VALVE_WEAPON_HANDGRENADE, 0.0f, Vector(0, 0, 0),
							m_CurrentTask->TimeToComplete());

					m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_VECTOR;
				}
				else
					bTaskFailed = true;

				break;
			default:
				bTaskFailed = true;
			}
			break;
		case BOT_TASK_RUN_PATH:
			// was going to use, never did
			break;
		case BOT_TASK_FIND_PATH:
		{
			edict_t* pTaskEdict = m_CurrentTask->TaskEdict();

			m_fIdealMoveSpeed = m_fMaxSpeed;

			/*if (gBotGlobals.IsMod(MOD_TFC) && pev->playerclass == TFC_CLASS_SPY && m_bIsDisguised && !m_bHasFlag && pev->iuser3 == 1)
			{
				TaskToAdd = CBotTask(BOT_TASK_TFC_FEIGN_DEATH, 0);
				bTaskFailed = true;
				break;
			}*/

			if (m_CurrentTask->HasPath() == false) // if we haven't found a path yet
			{
				int iPathResult;
				// if current paths to go to are still valid
				// keep walking through them else stop moving
				if (m_stBotPaths.IsEmpty())
				{
					if (!m_bNotFollowingWaypoint)
					{
						StopMoving();
					}
				}

				// dont muck up the tasks
				//UpdateCondition(BOT_CONDITION_CANT_SHOOT);

				if (m_CurrentTask->TaskFloat() == -3) // Pending path...
				{
					// WTF???
					if (m_iCurrentWaypointIndex == -1)
						m_iCurrentWaypointIndex = WaypointLocations.NearestWaypoint(pev->origin, REACHABLE_RANGE, m_iLastFailedWaypoint, true, false, true);

					if ((iPathResult = BotNavigate_AStarAlgo(this, m_iCurrentWaypointIndex, m_iWaypointGoalIndex, true)) < 0)
					{
						if (iPathResult == -1) // No path found
						{
							bTaskFailed = true;
						}
						else if (iPathResult == -2) // Still pending path
							break;

						break;
					}

					if (m_stBotPaths.IsEmpty() || *m_stBotPaths.GetHeadInfoPointer() != m_iCurrentWaypointIndex)
						m_stBotPaths.Push(m_iCurrentWaypointIndex);

					m_bMoveToIsValid = true;

					bPathFound = true;

					m_CurrentTask->SetPathInfo(true);
					m_FailedGoals.Destroy();

					if (m_CurrentTask->TaskFloat() == -2)
					{
						// Just find the path and bail out
						bDone = true;
					}

					m_CurrentTask->SetFloat(1.0f);
				}
				else if (m_CurrentTask->TaskFloat() == -2 || m_fFindPathTime < gpGlobals->time)
				{
					// Update waypoint goal index
					// "BotNavigate_NextWaypoint" will know it
					// has changed by looking at PrevWaypointGoalIndex
					// and work out a new path.

					bool bFindPath = true;

					// Don't want to keep doing this each frame
					m_fFindPathTime = gpGlobals->time + 0.5f;

					if (m_CurrentTask->TaskFloat() == -1 && m_CurrentTask->TaskInt() == -1)
					{
						m_CurrentTask->SetInt(WaypointFindRandomGoal(m_pEdict, m_iTeam, &m_FailedGoals));
						//m_CurrentTask->SetInt(WaypointFindRandomGoal(pev->origin,this->m_pEdict,REACHABLE_RANGE,this->m_iTeam,m_iLastFailedWaypointGoal));

						m_iWaypointGoalIndex = m_CurrentTask->TaskInt();

						if (m_iWaypointGoalIndex != -1)
							m_CurrentTask->SetVector(WaypointOrigin(m_iWaypointGoalIndex));
						else
						{
							bTaskFailed = true;
							break;
						}
					}
					else
					{
						Vector vOrigin;
						if (pTaskEdict)
						{
							vOrigin = EntityOrigin(pTaskEdict);
							m_CurrentTask->SetVector(vOrigin);

							m_iWaypointGoalIndex = NearestWaypointToOrigin(vOrigin, m_iLastFailedWaypoint, &m_FailedGoals);
						}
						else if (m_CurrentTask->TaskFloat() == 0.0f)
						{
							m_CurrentTask->SetFloat(1.0f);

							vOrigin = m_CurrentTask->TaskVector();

							m_iWaypointGoalIndex = NearestWaypointToOrigin(vOrigin, m_iLastFailedWaypoint, &m_FailedGoals);
						}
						else
						{
							m_iWaypointGoalIndex = m_CurrentTask->TaskInt();
							//m_CurrentTask->SetVector(WaypointOrigin(m_iWaypointGoalIndex));
						}
					}

					// No waypoint at goal?? can't find path
					if (m_iWaypointGoalIndex == -1)
					{
						bTaskFailed = true;
						break;
					}

					//if ( m_iCurrentWaypointIndex == -1 )
					//{
					m_iCurrentWaypointIndex = WaypointLocations.NearestWaypoint(pev->origin, REACHABLE_RANGE, m_iLastFailedWaypoint);

					m_CurrentTask->SetInt(m_iWaypointGoalIndex);

					if (m_iCurrentWaypointIndex == -1)
					{
						bTaskFailed = true;
						break;
					}

					// commented code below
					// checks the bots current stored paths
					// to see if it could re-use it..

					// was never useful and messed up the bots path
					// but might be useful If it woks properly

					/*if ( !m_stBotPaths.IsEmpty() )
					{
						dataStack<int> tempStack;
						dataQueue<int> newPaths;

						int iWpt;

						bool bPathFound = false;

						bool bFoundCurrent = false;
						bool bFoundGoal = false;

						tempStack = m_stBotPaths;

						while ( !tempStack.IsEmpty() )
						{
							iWpt = tempStack.ChooseFromStack();

							if ( bFoundCurrent )
							{
								newPaths.Add(iWpt);

								if ( iWpt == m_iWaypointGoalIndex )
								{
									bPathFound = true;
									break;
								}
							}
							else if ( bFoundGoal )
							{
								newPaths.AddFront(iWpt);

								if ( iWpt == m_iCurrentWaypointIndex )
								{
									bPathFound = true;
									break;
								}
							}
							else
							{
								bFoundCurrent = (iWpt == m_iCurrentWaypointIndex);
								bFoundGoal = (iWpt == m_iWaypointGoalIndex);
							}
						}

						if ( bPathFound )
						{
							dataQueue<int> tempQueue;
							tempStack.Init();

							m_stBotPaths.Destroy();

							tempQueue = newPaths;

							while ( !tempQueue.IsEmpty() )
							{
								m_stBotPaths.Push(tempQueue.ChooseFrom());
							}

							if ( m_stBotPaths.IsEmpty() || (*m_stBotPaths.GetHeadInfoPointer() != m_iCurrentWaypointIndex))
								m_stBotPaths.Push(m_iCurrentWaypointIndex);

							bFindPath = false;
						}
					}*/

					if (bFindPath)
					{
						if (m_CurrentTask->TaskVector() == Vector(0, 0, 0))
							m_CurrentTask->SetVector(WaypointOrigin(m_iWaypointGoalIndex));

						m_vGoalOrigin.SetVector(m_CurrentTask->TaskVector());

						if (m_iWaypointGoalIndex == m_iCurrentWaypointIndex)
						{
							m_stBotPaths.Push(m_iCurrentWaypointIndex);

							m_bMoveToIsValid = true;

							bPathFound = true;

							//m_fFindPathTime = gpGlobals->time + 1.0f;

							break;
						}

						if ((iPathResult = BotNavigate_AStarAlgo(this, m_iCurrentWaypointIndex, m_iWaypointGoalIndex, false)) < 0)
						{
							if (iPathResult == -1) // No path found
								bTaskFailed = true;
							else if (iPathResult == -2) // Still pending path
							{
								m_CurrentTask->SetFloat(-3);
								break;
							}

							break;
						}
					}
					else
					{
						m_CurrentTask->SetPathInfo(true);
						m_FailedGoals.Destroy();
					}

					if (m_stBotPaths.IsEmpty() || *m_stBotPaths.GetHeadInfoPointer() != m_iCurrentWaypointIndex)
						m_stBotPaths.Push(m_iCurrentWaypointIndex);

					m_bMoveToIsValid = true;

					bPathFound = true;

					if (m_CurrentTask->TaskFloat() == -2)
					{
						// Just find the path and bail out
						bDone = true;
					}
				}
			}
			else
			{
				if (m_bNearestRememberPointVisible && !m_pEnemy && m_bLookingForEnemy)
				{
					m_CurrentLookTask = BOT_LOOK_TASK_FACE_NEAREST_REMEMBER_POS;
				}
				else if (m_pLastEnemy && EntityIsAlive(m_pLastEnemy) && m_fLastSeeEnemyTime + 6.0f > gpGlobals->time)
				{
					m_CurrentLookTask = BOT_LOOK_TASK_SEARCH_FOR_LAST_ENEMY;
					m_fSearchEnemyTime = gpGlobals->time + 0.5f;
				}
				else
					m_CurrentLookTask = BOT_LOOK_TASK_NEXT_WAYPOINT;

				if (m_iCurrentWaypointIndex == -1)
				{
					m_CurrentTask->SetPathInfo(false);

					break;
				}

				if (m_iWaypointGoalIndex != m_CurrentTask->TaskInt())
				{
					m_CurrentTask->SetPathInfo(false);
					break;
				}

				m_iWaypointGoalIndex = m_CurrentTask->TaskInt();

				if (m_iWaypointGoalIndex == -1)
				{
					m_CurrentTask->SetPathInfo(false);
					break;
				}

				if (pTaskEdict && m_iWaypointGoalIndex == m_iCurrentWaypointIndex)
				{
					float fDist = DistanceFrom(EntityOrigin(pTaskEdict));

					if (fDist < WaypointDistance(GetGunPosition(), m_iWaypointGoalIndex))
						/*(fDist < WaypointDistance(GetGunPosition(),m_iCurrentWaypointIndex)) )*/
					{
						bDone = true;
					}
				}

				m_bMoveToIsValid = true;
			}
		}
		break;
		case BOT_TASK_HUMAN_TOWER:

			// Look over this again, seems to be a bit buggy...
		{
			Vector vTowerOrigin = m_CurrentTask->TaskVector();

			edict_t* pNearbyPlayer = nullptr;

			float fDist2d = DistanceFrom(vTowerOrigin, true);

			pNearbyPlayer = PlayerNearVector(vTowerOrigin, 36.0f);

			if (m_CurrentTask->TaskFloat() == 0.0f)
				m_CurrentTask->SetFloat(gpGlobals->time + RANDOM_FLOAT(8.0f, 10.0f));
			else
			{
				if (m_CurrentTask->TaskFloat() < gpGlobals->time)
				{
					bDone = true;
					break;
				}
			}

			if (fDist2d > 36.0f)
			{
				SetMoveVector(vTowerOrigin);

				if (fDist2d < 48.0f)
				{
					if (pNearbyPlayer != nullptr && pNearbyPlayer != m_pEdict)
					{
						if (m_fEndJumpTime < gpGlobals->time)
							JumpAndDuck();
					}
				}
			}
			else
			{
				edict_t* pStandingOnPlayer = nullptr;
				StopMoving();

				pStandingOnPlayer = StandingOnPlayer();

				if (pStandingOnPlayer)
				{
					// Within jump distance on next waypoint
					if (m_vMoveToVector.z - pev->origin.z < MAX_JUMP_HEIGHT)
						bDone = true;
					else
						JumpAndDuck();
				}
				else
				{
					edict_t* pPlayerStandingOn = nullptr;
					int iState = m_CurrentTask->TaskInt();

					pPlayerStandingOn = PlayerStandingOnMe();

					if (pPlayerStandingOn)
					{
						// stop ducking
						pev->button &= ~IN_DUCK;

						// state 1, stand and jump
						m_CurrentTask->SetInt(1);
					}
					else if (iState == 1)
					{							// jump
						// stop ducking
						pev->button &= ~IN_DUCK;

						if (m_fEndJumpTime + 0.5f < gpGlobals->time)
							Jump();
						else
							m_CurrentTask->SetInt(0); // assume I jumped, back to ducking
					}
					else
						Duck();
				}
			}
			// old code....->
			/*
			Vector vTowerOrigin = m_CurrentTask->TaskVector();
			int iState = m_CurrentTask->TaskInt();
			// If we haven't initialized
			if ( iState == 0 )
			{
				// See if a player is already there that is crouching
				edict_t *pPlayer = PlayerNearVector(vTowerOrigin,36.0);

				//
				//while ( (pPlayer = UTIL_FindEntityInSphere(pPlayer,m_CurrentTask->TaskVector(),36)) != NULL )
				//{
				//	if ( pPlayer == m_pEdict )
				//		continue;
				//	if ( !*STRING(pPlayer->v.netname) )
				//		continue;
				//	if ( pPlayer->v.flags & FL_CLIENT )
				//	{
				//		if ( pPlayer->v.flags & FL_DUCKING )
				//			break;
				//	}
				//}

				if ( pPlayer && (pPlayer->v.flags & FL_DUCKING) ) // found a player there
				{
					// set int to state 1 telling bot to jump on this player
					m_CurrentTask->SetInt(1);
					m_CurrentTask->SetEdict(pPlayer);
				}
				else
				{
					// set int to state 2 telling bot to crouch & wait.
					m_CurrentTask->SetInt(2);
					m_CurrentTask->SetEdict(NULL);
				}
			}
			else if ( iState == 1 )
			{
				edict_t *pPlayer = m_CurrentTask->TaskEdict();

				if ( pPlayer && pev->groundentity )
				{
						if ( pev->groundentity == pPlayer ) // standing on player
							m_CurrentTask->SetInt(3); // set int to state 3 telling bot to stand & jump up.
						else if ( pev->groundentity->v.flags & FL_CLIENT )
						{
							m_CurrentTask->SetEdict(pev->groundentity);
						}
						else if ( !pev->groundentity || !(pev->groundentity->v.flags & FL_CLIENT))
						{
							SetMoveVector(EntityOrigin(pPlayer)+Vector(0,0,pPlayer->v.size.z + (pev->size.z/2)));
							JumpAndDuck();
						}
						else
							m_CurrentTask->SetInt(0);
						break;
				}
				bTaskFailed = true;
			}
			else if ( iState == 2 )
			{
				edict_t *pPlayer;

				if ( pev->groundentity )
				{
					if ( pev->groundentity->v.flags & FL_CLIENT ) // someone on me, change states
					{
						m_CurrentTask->SetInt(0);
						//m_CurrentTask->SetEdict(pev->groundentity);
						break;
					}
				}

				// Float will determine the time we've been waiting
				if ( m_CurrentTask->TaskFloat() == 0.0 )
					m_CurrentTask->SetFloat(gpGlobals->time + RANDOM_FLOAT(7.0,11.0));

				if ( m_CurrentTask->TaskFloat() > gpGlobals->time )
				{
					Duck();
					StopMoving();

					if ( DistanceFrom(m_CurrentTask->TaskVector()) > 16 )
						SetMoveVector(m_CurrentTask->TaskVector());

					pPlayer = PlayerStandingOnMe();

					if ( pPlayer )
					{
						m_CurrentTask->SetInt(3); // set int to state 3 telling bot to stand and jump
						m_CurrentTask->SetFloat(0); // initialize the time
						break;
					}
				}
				else
					bDone = true; // waited too long
			}
			else if ( iState == 3 )
			{
				// player was standing on me, make sure he's still there!
				if ( m_CurrentTask->TaskEdict() == NULL )
				{
					if ( PlayerStandingOnMe() )
					{
					// is a player standing on me?
					// set state back to state 2

						m_CurrentTask->SetInt(2);
						break;
					}
				}

				// face the player that jumped on me/jumped on
				m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_EDICT;

				// Float will determine the time we've trying to get the player
				// to go.
				if ( m_CurrentTask->TaskFloat() == 0.0 )
					m_CurrentTask->SetFloat(gpGlobals->time + RANDOM_FLOAT(4.0,8.0));

				if ( m_CurrentTask->TaskFloat() > gpGlobals->time )
				{
					// stop ducking
					pev->button &= ~IN_DUCK;

					if ( RANDOM_LONG(0,1) )
					{
						if ( m_CurrentTask->TaskEdict() ) // dont duck as it will muck it up
							Jump();
						else//standing on someone, jump as high as possible
							JumpAndDuck();

						if ( m_CurrentTask->TaskEdict() )
							bDone = true;
					}
				}
				else
					bDone = true;
			}	*/
		}

		break;
		case BOT_TASK_MOVE_TO_VECTOR:
		{
			edict_t* pTaskEdict;
			Vector vOrigin;

			m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_VECTOR;

			if ((pTaskEdict = m_CurrentTask->TaskEdict()) != nullptr)
			{
				float fDist;
				vOrigin = EntityOrigin(pTaskEdict);

				if ((fDist = (vOrigin - pev->origin).Length2D()) <= pTaskEdict->v.size.Length2D())
				{
					bDone = true;
					break;
				}

				if (fDist < DistanceFrom(m_CurrentTask->TaskVector()))
				{
					bDone = true;
					break;
				}
			}
			else
			{
				vOrigin = m_CurrentTask->TaskVector();

				// if within given range
				if (DistanceFrom(vOrigin) < m_CurrentTask->TaskFloat())
				{
					bDone = true;
					break;
				}
			}

			if ((vOrigin - pev->origin).Length2D() <= 100)
			{
				StopMoving();

				bDone = true;
			}
			else if (HasCondition(BOT_CONDITION_SEE_NEXT_WAYPOINT))
			{
				if (vOrigin.z > pev->origin.z + MAX_JUMP_HEIGHT)
				{
					bTaskFailed = true;
				}

				SetMoveVector(vOrigin);
			}
			else
				bTaskFailed = true;
		}

		break;
		case BOT_TASK_USE_AMMO_DISP:
		{
			// Make marine use an ammo dispenser
			// change weapon after filling one weapon up.
			// hold use to use ammo disp

			edict_t* pAmmoDisp = m_CurrentTask->TaskEdict();
			int iWeaponId;

			// Must have a waypoint path to it or we could
			// be walking into a wall trying to get to it...
			if (m_CurrentTask->HasPath() == false)
			{
				bTaskFailed = true;
				break;
			}

			// ammo disp not defined
			if (pAmmoDisp == nullptr)
			{
				bTaskFailed = false;
				break;
			}

			// no weapon to fill ammo
			if (m_pCurrentWeapon == nullptr)
			{
				bTaskFailed = true;
				break;
			}

			// get current weapon were filling ammo with
			// initially 0.
			if ((iWeaponId = m_CurrentTask->TaskInt()) == 0)
			{
				if (m_iPrimaryWeaponId)
					iWeaponId = m_iPrimaryWeaponId;
				else if (m_iSecondaryWeaponId)
					iWeaponId = m_iSecondaryWeaponId;

				if (iWeaponId)
				{
					m_CurrentTask->SetInt(iWeaponId);

					if (!IsCurrentWeapon(iWeaponId))
					{
						TaskToAdd = CBotTask(BOT_TASK_CHANGE_WEAPON, m_CurrentTask->GetScheduleId(), nullptr, iWeaponId);
						break;
					}
				}
				else
					bDone = true;
			}
			else
			{
				CBotWeapon* pWeapon = m_Weapons.GetWeapon(iWeaponId);

				if (pWeapon == nullptr)
				{
					bTaskFailed = true;
					break;
				}

				// No more ammo to fill
				if (!pWeapon->CanGetMorePrimaryAmmo())
				{
					// change weapon, or finish.
					if (iWeaponId == m_iPrimaryWeaponId)
					{
						iWeaponId = m_iSecondaryWeaponId;

						m_CurrentTask->SetInt(iWeaponId);
						TaskToAdd = CBotTask(BOT_TASK_CHANGE_WEAPON, m_CurrentTask->GetScheduleId(), nullptr, iWeaponId, 0.0f, Vector(0, 0, 0), m_CurrentTask->TimeToComplete());
					}
					else
						bDone = true;
				}
			}

			m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_EDICT;

			float fDistance = (EntityOrigin(pAmmoDisp) - pev->origin).Length2D();//m_CurrentTask->TaskDistanceFrom(m_CurrentTask->TaskVector());

			if (fDistance > pAmmoDisp->v.size.Length2D())
			{
				SetMoveVector(m_CurrentTask->TaskVector());
			}
			else
			{
				StopMoving();
				if (RANDOM_LONG(0, 100) > 1)
				{
					Use();
				}
			}

			/*float fDistance = DistanceFrom(m_CurrentTask->TaskVector());

			int iWeaponId;
			CBotWeapon *pWeapon;

			if ( m_CurrentTask->TaskInt() == 0 ) // haven't chosen weapon yet
			{
				iWeaponId = m_Weapons.GetPrimaryWeaponId();

				if ( iWeaponId != -1 )
				{
					pWeapon = m_Weapons.GetWeapon(iWeaponId);

					if ( pWeapon->CanGetMorePrimaryAmmo() )
					{
						if ( !IsCurrentWeapon(iWeaponId) )
						{
							TaskToAdd = CBotTask(BOT_TASK_CHANGE_WEAPON,NULL,iWeaponId);
							m_CurrentTask->SetInt(iWeaponId);
							break;
						}
					}
				}
			}
			else
			{
				pWeapon = m_Weapons.GetWeapon(iWeaponId);

				iWeaponId = m_CurrentTask->TaskInt();

				if ( pWeapon->OutOfAmmo() )
					TaskToAdd =
			}*/
		}
		break;
		case BOT_TASK_COMBAT_UPGRADE:
		{
			/*
				RESEARCH_ARMOR_ONE = 20,
				RESEARCH_ARMOR_TWO = 21,
				RESEARCH_ARMOR_THREE = 22,
				RESEARCH_WEAPONS_ONE = 23,
				RESEARCH_WEAPONS_TWO = 24,
				RESEARCH_WEAPONS_THREE = 25,
				TURRET_FACTORY_UPGRADE = 26,
				// = 27,
				RESEARCH_JETPACKS = 28,
				RESEARCH_HEAVYARMOR = 29,
				RESEARCH_DISTRESSBEACON = 30,
				// = 31,
				MESSAGE_CANCEL = 32,
				RESEARCH_MOTIONTRACK = 33,
				RESEARCH_PHASETECH = 34,
				RESOURCE_UPGRADE = 35,
				RESEARCH_ELECTRICAL = 36,

				// Buildings
				BUILD_HEAVY = 38,
				BUILD_JETPACK = 39,
				BUILD_INFANTRYPORTAL = 40,
				BUILD_RESOURCES = 41,
				BUILD_TURRET_FACTORY = 43,
				BUILD_ARMSLAB = 45,
				BUILD_PROTOTYPE_LAB = 46,
				// = 47,
				BUILD_ARMORY = 48,
				ARMORY_UPGRADE = 49,
				BUILD_NUKE_PLANT = 50,
				BUILD_OBSERVATORY = 51,
				RESEARCH_HEALTH = 52,

				BUILD_SCAN = 53,
				// = 54
				BUILD_PHASEGATE = 55,
				BUILD_TURRET = 56,
				BUILD_SIEGE = 57,
				BUILD_COMMANDSTATION = 58,

				// Weapons and items
				BUILD_HEALTH = 59,
				BUILD_AMMO = 60,
				BUILD_MINES = 61,
				BUILD_WELDER = 62,
				BUILD_MEDKIT = 63,
				BUILD_SHOTGUN = 64,
				BUILD_HMG = 65,
				BUILD_GRENADE_GUN = 66,
				BUILD_NUKE = 67,

				// Misc
				BUILD_RECYCLE = 69,

				ALIEN_EVOLUTION_ONE = 101,
				ALIEN_EVOLUTION_TWO = 102,
				ALIEN_EVOLUTION_THREE = 103,

				ALIEN_EVOLUTION_SEVEN = 107,
				ALIEN_EVOLUTION_EIGHT = 108,
				ALIEN_EVOLUTION_NINE = 109,
				ALIEN_EVOLUTION_TEN = 110,
				ALIEN_EVOLUTION_ELEVEN = 111,
				ALIEN_EVOLUTION_TWELVE = 112,
							*/

			dataUnconstArray<int> m_iPossibleUpgrades;

			if (IsMarine())
			{
				if (BotWantsCombatItem(BOT_COMBAT_WANT_RESUPPLY) /*&& m_pCurrentWeapon && m_pCurrentWeapon->LowOnAmmo()*/)
				{
					m_iPossibleUpgrades.Add(RESEARCH_RESUPPLY);
				}

				// WEAPONS
				if (!HasUser4Mask(MASK_UPGRADE_1))
				{
					m_iPossibleUpgrades.Add(RESEARCH_WEAPONS_ONE);
				}
				else
				{
					// make sure we only get one of these weapons, the one we want
					if (!HasWeapon(static_cast<int>(NSWeapon::SONIC)) && !HasWeapon(static_cast<int>(NSWeapon::GRENADE_GUN)) && !HasWeapon(static_cast<int>(NSWeapon::HMG)))
						m_iPossibleUpgrades.Add(BUILD_SHOTGUN);
					else
					{
						if (BotWantsCombatItem(BOT_COMBAT_WANT_GRENADE_GUN) && !HasWeapon(static_cast<int>(NSWeapon::GRENADE_GUN)))
							m_iPossibleUpgrades.Add(BUILD_GRENADE_GUN);
						if (BotWantsCombatItem(BOT_COMBAT_WANT_HMG) && !HasWeapon(static_cast<int>(NSWeapon::HMG)))
							m_iPossibleUpgrades.Add(BUILD_HMG);
					}

					if (BotWantsCombatItem(BOT_COMBAT_WANT_WELDER) && !HasWeapon(static_cast<int>(NSWeapon::WELDER)))
						m_iPossibleUpgrades.Add(BUILD_WELDER);

					if (BotWantsCombatItem(BOT_COMBAT_WANT_MINES) && !HasWeapon(static_cast<int>(NSWeapon::MINE)))
						m_iPossibleUpgrades.Add(BUILD_MINES);

					if (!HasUser4Mask(MASK_UPGRADE_2))
					{
						m_iPossibleUpgrades.Add(RESEARCH_WEAPONS_TWO);
					}
					else
					{
						if (!HasUser4Mask(MASK_UPGRADE_3))
						{
							m_iPossibleUpgrades.Add(RESEARCH_WEAPONS_THREE);
						}
					}
				}
				// ARMOR

				// first armor
				if (!HasUser4Mask(MASK_UPGRADE_4))
				{
					m_iPossibleUpgrades.Add(RESEARCH_ARMOR_ONE);
				}
				else
				{
					// second
					if (!HasUser4Mask(MASK_UPGRADE_5))
					{
						m_iPossibleUpgrades.Add(RESEARCH_ARMOR_TWO);
					}
					else
					{
						// want a jetpack
						if (BotWantsCombatItem(BOT_COMBAT_WANT_JETPACK) && !HasJetPack())
						{
							m_iPossibleUpgrades.Add(BUILD_JETPACK);
						}
						// want heavy armor
						else if (BotWantsCombatItem(BOT_COMBAT_WANT_ARMOR) && !HasUser4Mask(MASK_UPGRADE_13))
						{
							m_iPossibleUpgrades.Add(BUILD_HEAVY);
						}
						// third armor research
						else if (!HasUser4Mask(MASK_UPGRADE_6))
						{
							m_iPossibleUpgrades.Add(RESEARCH_ARMOR_THREE);
						}
					}
				}
			}
			else if (IsAlien())
			{
				if (IsSkulk())
				{
					// want to go onos
					if (BotWantsCombatItem(BOT_COMBAT_WANT_ONOS))
						m_iPossibleUpgrades.Add(ALIEN_LIFEFORM_FIVE); // onos

					else if (BotWantsCombatItem(BOT_COMBAT_WANT_FADE))
						m_iPossibleUpgrades.Add(ALIEN_LIFEFORM_FOUR); // fade

					else  //( BotWantsCombatItem(BOT_COMBAT_WANT_LERK) )
						m_iPossibleUpgrades.Add(ALIEN_LIFEFORM_THREE); // lerk

					if (UTIL_SpeciesOnTeam(AVH_USER3_ALIEN_PLAYER2) == 0 || UTIL_SpeciesOnTeam(AVH_USER3_ALIEN_PLAYER2) < static_cast<int>(UTIL_PlayersOnTeam(TEAM_ALIEN) *
						gBotGlobals.m_fGorgeAmount / 2))
						m_iPossibleUpgrades.Add(ALIEN_LIFEFORM_TWO); //gorge
				}
				else if (IsFade())
				{
					// want to go onos
					if (BotWantsCombatItem(BOT_COMBAT_WANT_ONOS))
					{
						m_iPossibleUpgrades.Add(ALIEN_LIFEFORM_FIVE); //onos
						m_iPossibleUpgrades.Add(ALIEN_LIFEFORM_FIVE); // more chance!
					}
				}
				else if (IsGorge())
				{
					if (BotWantsCombatItem(BOT_COMBAT_WANT_LERK))
						m_iPossibleUpgrades.Add(ALIEN_LIFEFORM_THREE); //lerk
					else
					{
						m_iPossibleUpgrades.Add(ALIEN_LIFEFORM_FOUR); // fade
						m_iPossibleUpgrades.Add(ALIEN_LIFEFORM_FOUR); // more chance of going fade
					}
				}

				if (!IsSkulk())
				{
					// How do we find out we already have the ability???
					m_iPossibleUpgrades.Add(118); //ability 1

					// leave some room for onos resources
					if (!BotWantsCombatItem(BOT_COMBAT_WANT_ONOS))
						m_iPossibleUpgrades.Add(126); //ability 2
				}

				if (!HasUser4Mask(MASK_UPGRADE_1) && BotWantsCombatItem(BOT_COMBAT_WANT_DEFUP1))
					m_iPossibleUpgrades.Add(ALIEN_EVOLUTION_ONE);// Carapace
				if (!HasUser4Mask(MASK_UPGRADE_2) && BotWantsCombatItem(BOT_COMBAT_WANT_DEFUP2))
					m_iPossibleUpgrades.Add(ALIEN_EVOLUTION_TWO);// Regeneration
				if (!HasUser4Mask(MASK_UPGRADE_3) && BotWantsCombatItem(BOT_COMBAT_WANT_DEFUP3))
					m_iPossibleUpgrades.Add(ALIEN_EVOLUTION_THREE);// Redemption

				if (!HasUser4Mask(MASK_UPGRADE_4) && BotWantsCombatItem(BOT_COMBAT_WANT_MOVUP1))
					m_iPossibleUpgrades.Add(ALIEN_EVOLUTION_SEVEN);// Celerity
				if (!HasUser4Mask(MASK_UPGRADE_5) && BotWantsCombatItem(BOT_COMBAT_WANT_MOVUP2))
					m_iPossibleUpgrades.Add(ALIEN_EVOLUTION_EIGHT);// Adrenaline
				if (!HasUser4Mask(MASK_UPGRADE_6) && BotWantsCombatItem(BOT_COMBAT_WANT_MOVUP3))
					m_iPossibleUpgrades.Add(ALIEN_EVOLUTION_NINE);// Silence

				if (!HasUser4Mask(MASK_UPGRADE_7) && BotWantsCombatItem(BOT_COMBAT_WANT_SENUP1))
					m_iPossibleUpgrades.Add(ALIEN_EVOLUTION_TEN);// Cloaking
				if (!HasUser4Mask(MASK_UPGRADE_8) && BotWantsCombatItem(BOT_COMBAT_WANT_SENUP2))
					m_iPossibleUpgrades.Add(ALIEN_EVOLUTION_ELEVEN);// Pheromones
				if (!HasUser4Mask(MASK_UPGRADE_9) && BotWantsCombatItem(BOT_COMBAT_WANT_SENUP3))
					m_iPossibleUpgrades.Add(ALIEN_EVOLUTION_TWELVE);// Scent of fear
			}

			/*
				MASK_UPGRADE_1 = 8,						// Marine weapons 1, armor, marine basebuildable slot #0
MASK_UPGRADE_2 = 16,					// Marine weapons 2, regen, marine basebuildable slot #1
MASK_UPGRADE_3 = 32,					// Marine weapons 3, redemption, marine basebuildable slot #2
MASK_UPGRADE_4 = 64,					// Marine armor 1, speed, marine basebuildable slot #3
MASK_UPGRADE_5 = 128,					// Marine armor 2, adrenaline, marine basebuildable slot #4
MASK_UPGRADE_6 = 256,					// Marine armor 3, silence, marine basebuildable slot #5
MASK_UPGRADE_7 = 512,					// Marine jetpacks, Cloaking, marine basebuildable slot #6
MASK_UPGRADE_8 = 1024,					// Pheromone, motion-tracking, marine basebuildable slot #7
MASK_UPGRADE_9 = 2048,					// Scent of fear, exoskeleton
*/
/*
if ( !HasUser4Mask(MASK_UPGRADE_1) )
	m_iPossibleUpgrades.Add(ALIEN_EVOLUTION_ONE);
if ( !HasUser4Mask(MASK_UPGRADE_2) )
	m_iPossibleUpgrades.Add(ALIEN_EVOLUTION_TWO);
if ( !HasUser4Mask(MASK_UPGRADE_3) )
	m_iPossibleUpgrades.Add(ALIEN_EVOLUTION_THREE);
if ( !HasUser4Mask(MASK_UPGRADE_4) )
	m_iPossibleUpgrades.Add(ALIEN_EVOLUTION_SEVEN);
if ( !HasUser4Mask(MASK_UPGRADE_5) )
	m_iPossibleUpgrades.Add(ALIEN_EVOLUTION_EIGHT);
if ( !HasUser4Mask(MASK_UPGRADE_6) )
	m_iPossibleUpgrades.Add(ALIEN_EVOLUTION_NINE);
if ( !HasUser4Mask(MASK_UPGRADE_7) )
	m_iPossibleUpgrades.Add(ALIEN_EVOLUTION_TEN);
if ( !HasUser4Mask(MASK_UPGRADE_8) )
	m_iPossibleUpgrades.Add(ALIEN_EVOLUTION_ELEVEN);
if ( !HasUser4Mask(MASK_UPGRADE_9) )
	m_iPossibleUpgrades.Add(ALIEN_EVOLUTION_TWELVE);

*/
			if (!m_iPossibleUpgrades.IsEmpty())
			{
				Impulse(m_iPossibleUpgrades.Random());
				m_iPossibleUpgrades.Clear();
				bDone = true;
			}
			else
				bTaskFailed = true;
		}
		break;
		case BOT_TASK_WELD_OBJECT:
			// NS only... bring out a welder and 'attack' the
			// object with the welder
		{
			edict_t* pWeld = m_CurrentTask->TaskEdict();

			if (pWeld == nullptr)
			{
				bTaskFailed = true;
				break;
			}

			// not weldable anymore (finished)?
			if (!EntityIsWeldable(pWeld))
				bDone = true;

			if (!bDone)
			{
				if (!HasWeapon(static_cast<int>(NSWeapon::WELDER)))
				{
					//TaskToAdd = CBotTask(BOT_TASK_PICKUP_ITEM,..."weapon_welder"); try looking for a welder
					bTaskFailed = true; // no welder / can't weld
				}
				else if (!IsCurrentWeapon(static_cast<int>(NSWeapon::WELDER)))
				{
					TaskToAdd = CBotTask(BOT_TASK_CHANGE_WEAPON, m_CurrentTask->GetScheduleId(), nullptr, static_cast<int>(NSWeapon::WELDER));
				}
				else
				{
					Vector vOrigin = EntityOrigin(pWeld);

					m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_EDICT;

					if (DistanceFrom(vOrigin) < 100)
					{
						//m_vMoveToVector =
						PrimaryAttack();
						StopMoving();
					}
					else
					{
						SetMoveVector(vOrigin);
					}
				}
			}
		}
		break;
		case BOT_TASK_PICKUP_ITEM:
			// walk towards the item to pickup
			// and keep checking to see if its still possible
			// to pick it up.
		{
			if (m_CurrentTask->TaskInt() == 0)
			{
				m_pPickupEntity = m_CurrentTask->TaskEdict();
				m_CurrentTask->SetInt(1);
				m_CurrentTask->SetTimeToComplete(10.0f);
			}

			if (m_pPickupEntity == nullptr)
			{
				bTaskFailed = true;
			}
			else
			{
				if (!CanPickup(m_pPickupEntity))
					bTaskFailed = true;
				else
				{
					/*if ( !FVisible(m_pPickupEntity->v.origin) )
					{
						bTaskFailed = true;
						break;
					}*/

					SetMoveVector(EntityOrigin(m_pPickupEntity));

					if (gBotGlobals.IsMod(MOD_TS))
					{
						if (DistanceFromEdict(m_pPickupEntity) < 64)
							Use();
					}
				}
			}
		}
		break;
		case BOT_TASK_GOTO_FLANK_POSITION:
			break;
		case BOT_TASK_CHANGE_WEAPON:

			// dont let attack enemy task take over this or we are in deadlock
			UpdateCondition(BOT_CONDITION_CANT_SHOOT);

			/*if (gBotGlobals.IsMod(MOD_SVENCOOP))
			{
				if (m_pCurrentWeapon)
				{
					if (IsHoldingMiniGun())//if ( m_pCurrentWeapon->HasWeapon(m_pEdict) && (m_pCurrentWeapon->GetID() == SVEN_WEAPON_MINIGUN) )
					{
						FakeClientCommand(m_pEdict, "drop"); // drop the weapon to change
						break;
					}
				}
			}*/

			if (!SwitchWeapon(m_CurrentTask->TaskInt()))
				bTaskFailed = true;
			else
			{
				// Toggle laser sight when switching to Eagle in Opposing Force
				if (gBotGlobals.IsMod(MOD_GEARBOX))
				{
					if (m_CurrentTask->TaskInt() == static_cast<int>(GearboxWeapon::EAGLE))
					{
						// Check if laser needs to be toggled
						if (!m_bNeedToToggleLaser && m_fToggleLaserTime + 2.0f < gpGlobals->time)
						{
							UseWeaponLaser();
						}
					}
				}
			}

			bDone = true;//done
			break;
		case BOT_TASK_HEAL_PLAYER:
		{
			if (m_pEnemy || HasCondition(BOT_CONDITION_SEE_ENEMY))
			{
				bTaskFailed = true;
				break;
			}

			edict_t* pPlayer = m_CurrentTask->TaskEdict();

			if (pPlayer == nullptr)
			{
				bTaskFailed = true;
				break;
			}
			if (!EntityIsAlive(pPlayer))
				bDone = true;
			else if (pev->waterlevel > 1 || pPlayer->v.waterlevel > 1)
				bTaskFailed = true;
			else
			{
				switch (gBotGlobals.m_iCurrentMod)
				{
				/*case MOD_TFC:
					{
						if (!HasCondition(BOT_CONDITION_SEE_TASK_EDICT) || pPlayer == m_pEdict)
						{
							bTaskFailed = true;
							break;
						}

						m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_EDICT;

						if (pev->playerclass == TFC_CLASS_MEDIC)
						{
							CBotWeapon* pMedKit = m_Weapons.GetWeapon(TF_WEAPON_MEDIKIT);

							if (!pMedKit)
							{
								bDone = true;
								break;
							}

							if (!IsCurrentWeapon(TF_WEAPON_MEDIKIT))
							{
								TaskToAdd = CBotTask(BOT_TASK_CHANGE_WEAPON, m_CurrentTask->GetScheduleId(), NULL, TF_WEAPON_MEDIKIT, 0.0, Vector(0, 0, 0), m_CurrentTask->TimeToComplete());
								break;
							}

							if (pPlayer->v.health >= pPlayer->v.max_health * 1.2)
							{
								bDone = true;
								break;
							}
						}
						else if (pev->playerclass == TFC_CLASS_ENGINEER)
						{
							CBotWeapon* pSpanner = m_Weapons.GetWeapon(TF_WEAPON_SPANNER);

							if (!pSpanner)
							{
								bDone = true;
								break;
							}

							if (pSpanner->OutOfAmmo())
							{
								bDone = true;
								break;
							}

							if (!IsCurrentWeapon(TF_WEAPON_SPANNER))
							{
								TaskToAdd = CBotTask(BOT_TASK_CHANGE_WEAPON, m_CurrentTask->GetScheduleId(), NULL, TF_WEAPON_SPANNER, 0.0, Vector(0, 0, 0), m_CurrentTask->TimeToComplete());
								break;
							}

							if (pPlayer->v.armorvalue >= UTIL_TFC_getMaxArmor(pPlayer))
							{
								bDone = true;
								break;
							}
						}
						else
						{
							bTaskFailed = true;
							break;
						}

						if (DistanceFrom(EntityOrigin(pPlayer)) > 64)
							SetMoveVector(EntityOrigin(pPlayer));
						else
						{
							if (RANDOM_LONG(0, 100) < 50)
								PrimaryAttack();

							StopMoving();

							if (HasCondition(BOT_CONDITION_TASK_EDICT_PAIN))
							{
								// spotted spy
								if (pPlayer->v.team != pev->team && pPlayer->v.playerclass == TFC_CLASS_SPY)
								{
									SawSpy(pPlayer);
								}
							}
						}

						if (pev->groundentity == pPlayer)
							Duck();
					}
					break;
					case MOD_SVENCOOP:
					{
						if (!HasCondition(BOT_CONDITION_SEE_TASK_EDICT) || pPlayer == m_pEdict)
						{
							bTaskFailed = true;
							break;
						}

						m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_EDICT;

						CBotWeapon* pMedKit = m_Weapons.GetWeapon(SVEN_WEAPON_MEDKIT);

						if (!pMedKit || pMedKit->OutOfAmmo())
						{
							bDone = true;
							break;
						}

						if (!IsCurrentWeapon(SVEN_WEAPON_MEDKIT))
						{
							TaskToAdd = CBotTask(BOT_TASK_CHANGE_WEAPON, m_CurrentTask->GetScheduleId(), NULL, SVEN_WEAPON_MEDKIT, 0.0, Vector(0, 0, 0), m_CurrentTask->TimeToComplete());
							break;
						}

						if (pPlayer->v.health >= pPlayer->v.max_health)
						{
							bDone = true;
							break;
						}

						if (DistanceFrom(EntityOrigin(pPlayer)) > 64)
							SetMoveVector(EntityOrigin(pPlayer));
						else
						{
							if (RANDOM_LONG(0, 100) < 50)
								PrimaryAttack();

							StopMoving();
						}

						if (pev->groundentity == pPlayer)
							Duck();
					}
					break;*/
				case MOD_NS:
					if (pPlayer == m_pEdict)
					{
						if (!IsFade())
						{
							bTaskFailed = true;
							break;
						}
						if (!IsCurrentWeapon(static_cast<int>(NSWeapon::METABOLIZE)))
						{
							if (m_iLastFailedTask == BOT_TASK_CHANGE_WEAPON)
								bTaskFailed = true;
							else
								TaskToAdd = CBotTask(BOT_TASK_CHANGE_WEAPON, m_CurrentTask->GetScheduleId(), nullptr, static_cast<int>(NSWeapon::METABOLIZE), 0.0f, Vector(0, 0, 0), m_CurrentTask->TimeToComplete());
						}
						else
						{
							if (pev->health < pev->max_health)
							{
								if (RANDOM_LONG(0, 100) < 50)
									PrimaryAttack();
							}
							else
								bDone = true;
						}
					}
					else
					{
						// if not Gorge or is an enemy...
						if (!IsGorge() || IsEnemy(pPlayer)) {
							bTaskFailed = true;
							break;
						}

						if (!IsCurrentWeapon(static_cast<int>(NSWeapon::HEALINGSPRAY)))
						{
							if (m_iLastFailedTask == BOT_TASK_CHANGE_WEAPON)
								bTaskFailed = true;
							else
								TaskToAdd = CBotTask(BOT_TASK_CHANGE_WEAPON, m_CurrentTask->GetScheduleId(), nullptr, static_cast<int>(NSWeapon::HEALINGSPRAY), 0.0f, Vector(0, 0, 0), m_CurrentTask->TimeToComplete());
						}
						else
						{
							float max_health = pPlayer->v.max_health * 0.95f;

							if (UTIL_EntityIsHive(pPlayer))
								max_health = pPlayer->v.max_health * 0.8f;

							if (pPlayer->v.health < max_health)
							{
								if (NS_AmountOfEnergy() > 45)
								{
									m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_EDICT;

									if (RANDOM_LONG(0, 100) < 50)
										PrimaryAttack();
								}
								else
									m_CurrentLookTask = BOT_LOOK_TASK_LOOK_AROUND;
							}
							else
								bDone = true;
						}
					}
					break;
				}
			}
		}
		break;
		case BOT_TASK_WAIT_FOR_RESOURCES:
			// make bot wait until resources in NS >= taskInt
		{
			int iResources = m_CurrentTask->TaskInt();

			edict_t* pStructure = m_CurrentTask->TaskEdict();

			if (pStructure)
			{
				if (pStructure->v.iuser3 == AVH_USER3_HIVE)
				{
					if (!UTIL_CanBuildHive(&pStructure->v))
						//if ( pStructure->v.iuser4 & MASK_BUILDABLE )
					{
						bDone = true;
						break;
					}
				}
				else if (pStructure->v.iuser3 == AVH_USER3_FUNC_RESOURCE)
				{
					if (UTIL_FuncResourceIsOccupied(pStructure))
					{
						bDone = true;
						break;
					}
				}
			}

			if (iResources > 100)
			{
				bTaskFailed = true;
				break;
			}

			if (iResources <= m_iResources)
				bDone = true;
			else
			{
				// look around for enemies
				m_CurrentLookTask = BOT_LOOK_TASK_LOOK_AROUND;
				// stay still
				StopMoving();
			}
		}
		break;
		case BOT_TASK_SENSE_ENEMY:
		{
			edict_t* pEnt = nullptr;

			if (m_pEnemy)
			{
				bDone = true;
				break;
			}

			if (!m_CurrentTask->TaskFloat())
			{
				m_CurrentTask->SetFloat(gpGlobals->time + 2.0f);
			}

			while ((pEnt = UTIL_FindEntityInSphere(pEnt, pev->origin, 512)) != nullptr)
			{
				if (pEnt == m_pEdict || pEnt->v.owner == m_pEdict || pEnt->free || !pEnt->v.classname || !*STRING(pEnt->v.classname))
					continue;

				if (pEnt->v.velocity.Length() > 100 || pEnt->v.button & IN_ATTACK)
				{
					if (IsEnemy(pEnt))
					{
						break;
					}
				}
			}

			bDone = m_CurrentTask->TaskFloat() < gpGlobals->time;

			if (pEnt)
			{
				m_Tasks.FinishedCurrentTask();
				AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, 0, pEnt));
				bDone = false;
			}
		}
		break;
		case BOT_TASK_RANGE_ATTACK:
			break;
		case BOT_TASK_NORMAL_ATTACK:

			m_pEnemy = m_CurrentTask->TaskEdict();

			/*if (gBotGlobals.IsMod(MOD_TFC))
			{
				if (m_bHasFlag)
				{
					// only shoot if heading to somewhere (keep running)
					if (m_stBotPaths.IsEmpty())
					{
						bTaskFailed = true;
						break;
					}
				}
			}*/

			if (m_pEnemy == nullptr)
			{
				m_pLastEnemy = nullptr;
				bDone = true;
				break;
			}

			if (!IsEnemy(m_CurrentTask->TaskEdict()))
			{
				/*	if ( m_pEnemy )
					{
						if ( m_pEnemy == m_pElectricEnemy )
							dec_attackElectrified->train(1.0f-(m_pElectricEnemy->v.health/m_pElectricEnemy->v.max_health));
					}*/

				//enemy not alive anymore
				m_pLastEnemy = nullptr;
				m_pEnemy = nullptr;

				bDone = true;

				EnemyDown(m_pEnemy);

				//m_Tasks.RemoveSchedule(BOT_SCHED_RUN_FOR_COVER);
				break;
			}

			if (m_CurrentTask->TaskFloat())
			{
				float fShootTime = m_CurrentTask->TaskFloat();

				StopMoving();

				if (fShootTime < gpGlobals->time)
				{
					bDone = true;
					break;
				}
			}

			if (HasCondition(BOT_CONDITION_SEE_ENEMY))
			{
				// Do attacking stuff in HERE!!!
				Vector vEnemyOrigin = EntityOrigin(m_pEnemy);

				m_CurrentLookTask = BOT_LOOK_TASK_FACE_ENEMY;

				float fEnemyDist = (vEnemyOrigin - GetGunPosition()).Length();

				m_pLastEnemy = m_pEnemy;
				m_vLastSeeEnemyPosition.SetVector(vEnemyOrigin);

				if (m_pCurrentWeapon && m_pCurrentWeapon->IsMelee())
				{
					if (pev->movetype == MOVETYPE_FLY)
					{
						if (RANDOM_LONG(0, 1))
							Jump();
					}
				}

				if (IsUsingTank())
				{
					edict_t* pUsingTank = GetUsingTank();

					if (pUsingTank)
					{
						// just shoot if using tank
						if (RANDOM_LONG(0, 100))
							PrimaryAttack();

						// dont change weapon or anything
						break;
					}
				}

				switch (gBotGlobals.m_iCurrentMod)
				{
				case MOD_NS:
				{
					bool bChangeWeapon = false;

					if (m_pCurrentWeapon == nullptr || m_pCurrentWeapon->HasWeapon(m_pEdict) == false)
					{
						//Get weapon
						bChangeWeapon = true;
					}

					if (!bChangeWeapon)
					{
						if (m_CurrentTask->TaskInt() == 0) // not chosen weapon yet?
						{
							int iWeaponId = m_Weapons.GetBestWeaponId(this, m_pEnemy);

							if (iWeaponId != 0)
							{
								m_CurrentTask->SetInt(iWeaponId);
								bChangeWeapon = true;
							}
							else
							{
								m_iLastFailedWaypoint = m_iPrevWaypointIndex;

								if (WantToFollowEnemy(m_pEnemy))
								{
									int iScheduleId = m_CurrentTask->GetScheduleId();
									m_Tasks.FinishSchedule(iScheduleId);
									AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iScheduleId, m_pEnemy));
									break;
								}
								bTaskFailed = true;

								break;
							}
						}
						else if (m_pCurrentWeapon != nullptr && m_CurrentTask->TaskInt() != m_pCurrentWeapon->GetID())
						{
							bChangeWeapon = true;
						}
						else if (m_pCurrentWeapon != nullptr && !m_pCurrentWeapon->IsMelee() && !m_pCurrentWeapon->CanShootPrimary(m_pEdict, fEnemyDist, m_fDistanceFromWall))
						{
							m_CurrentTask->SetInt(m_Weapons.GetBestWeaponId(this, m_pEnemy));
							bChangeWeapon = true;
						}
					}

					if (bChangeWeapon)
					{
						if (!IsCurrentWeapon(m_CurrentTask->TaskInt()))
						{
							TaskToAdd = CBotTask(BOT_TASK_CHANGE_WEAPON, m_CurrentTask->GetScheduleId(), nullptr, m_CurrentTask->TaskInt());

							break;
						}
					}

					if (m_pCurrentWeapon != nullptr && m_pCurrentWeapon->IsMelee())
					{
						if (fEnemyDist > pev->size.Length2D())
						{
							SetMoveVector(vEnemyOrigin);
						}
						else
							StopMoving();

						// Skulk pounce attack: use LEAP at medium range then bite
						if (IsSkulk() && HasWeapon(static_cast<int>(NSWeapon::LEAP)))
						{
							if (fEnemyDist > 200.0f && fEnemyDist < 600.0f
								&& pev->flags & FL_ONGROUND && NS_AmountOfEnergy() > 30)
							{
								// Leap toward the enemy
								Impulse(ALIEN_ABILITY_LEAP);
								Jump();
								PrimaryAttack();
							}
						}

						// Onos devour: use DEVOUR against marine players when close
						if (IsOnos() && HasWeapon(static_cast<int>(NSWeapon::DEVOUR))
							&& m_pEnemy->v.iuser3 == AVH_USER3_MARINE_PLAYER
							&& fEnemyDist < 90.0f && NS_AmountOfEnergy() > 40)
						{
							if (RANDOM_LONG(0, 100) < 60)
							{
								SecondaryAttack();
							}
						}

						decideJumpDuckStrafe(fEnemyDist, vEnemyOrigin);
					}
					else if (m_pCurrentWeapon != nullptr && m_pCurrentWeapon->PrimaryInRange(fEnemyDist) == -1)
					{
						// naive "is melee" check
						if (fEnemyDist > m_pCurrentWeapon->PrimMinRange())
						{
							//float fMinRange = m_pCurrentWeapon->PrimMinRange();

							//						m_GoalTasks.Push(CBotTask(BOT_TASK_MOVE_TO_VECTOR,NULL,0,0,EntityOrigin(m_pEnemy)));

							//TaskToAdd = CBotTask(BOT_TASK_FIND_PATH,m_pEnemy);
							SetMoveVector(vEnemyOrigin);
						}
					}
					else if (IsMarine() && HasJetPack())
					{
						if (m_fEndJumpTime + 0.5f < gpGlobals->time)
						{
							m_fStartJumpTime = 0.0f;
							m_fEndJumpTime = gpGlobals->time + RANDOM_FLOAT(1.5f, 3.0f);
						}
					}
					else if (IsLerk())
					{
						if (HasCondition(BOT_CONDITION_SEE_NEXT_WAYPOINT) && m_vMoveToVector.z + 128.0f > pev->origin.z)
						{
							// make sure I got enough energy to actually shoot my enemy!!
							if (NS_AmountOfEnergy() > 40)
								FlapWings();
						}
					}

					if (IsMarine())
					{
						if (m_pCurrentWeapon != nullptr && !m_pCurrentWeapon->IsMelee())
						{
							if (m_pCurrentWeapon->OutOfAmmo())
							{
								// Ammo all out of current weapon.
								// Find a new weapon to switch to.
								int iChangeWeaponTo;

								if ((iChangeWeaponTo = m_Weapons.GetBestWeaponId(this, m_pEnemy)) != 0)
								{
									TaskToAdd = CBotTask(BOT_TASK_CHANGE_WEAPON, m_CurrentTask->GetScheduleId(), nullptr, iChangeWeaponTo);
								}
							}
							else if (m_pCurrentWeapon->NeedToReload())
							{
								RunForCover(vEnemyOrigin);
							}
							else // not melee weapon...
							{
								if (fEnemyDist < 256.0f)
								{
									SetMoveVector(m_vLowestEnemyCostVec);
									// stay away from enemy
									//m_pAvoidEntity = m_pEnemy;
								}
								// let GA handle this
								/*if ( fEnemyDist < 128.0f )
								{
									// stay away from enemy
									m_pAvoidEntity = m_pEnemy;
									//SetMoveVector(((m_vMoveToVector-pev->origin).Normalize() + (pev->origin-vEnemyOrigin).Normalize())*128.0);
								}*/
							}
						}
					}

					//if ( m_fNextAttackTime < gpGlobals->time )
					//{
					/*weapon_data_t pCurWeapon;

					  #ifdef RCBOT_META_BUILD
					  if ( MDLL_GetWeaponData(m_pEdict,&pCurWeapon) )
					  #else
					  if ( GetWeaponData(m_pEdict,&pCurWeapon) )
					  #endif
					  {
					  m_fNextAttackTime = pCurWeapon.m_flNextPrimaryAttack + (m_fReactionTime * (1 - (m_Profile.m_iSkill / 100)));
					  }
					else*/

					pev->button &= ~IN_ATTACK;
					pev->button &= ~IN_ATTACK2;

					if (RANDOM_LONG(0, 100) < 50)
					{
						//	if ( DotProductFromOrigin(&vEnemyOrigin) > 0.8f )
						//	{
								//m_fNextAttackTime = gpGlobals->time + m_fReactionTime;
						PrimaryAttack();
						//	}
					}

					//}
				}
				break;
				case MOD_BUMPERCARS:
					// bump into em!!!
					if (fEnemyDist < REACHABLE_RANGE)
					{
						SetMoveVector(vEnemyOrigin);

						//rendermode 0
						//renderamt 30
						//rendercolor 255 255 255
												//renderfx 19

												// nearby an enemy?
						if (fEnemyDist < 150.0f)
						{
							// Does bot have a bomb?
							if (pev->rendermode == 0 &&
								pev->renderamt == 30.0f &&
								pev->rendercolor == Vector(255, 255, 255) &&
								pev->renderfx == 19)
							{
								// set it off
								if (RANDOM_LONG(0, 1))
									PrimaryAttack();
							}
						}
					}
					else if (m_CurrentTask->HasPath() == false)
					{
						AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, m_CurrentTask->GetScheduleId(), m_pEnemy, -2, -2));
						m_CurrentTask->SetPathInfo(true);
					}
					else if (m_iWaypointGoalIndex == -1)
					{
						SetMoveVector(vEnemyOrigin);
					}
					else if (m_iCurrentWaypointIndex == m_iWaypointGoalIndex)
					{
						SetMoveVector(vEnemyOrigin);
					}

					break;
				case MOD_TS:
				{
					/*bool bChangeWeapon = false;

					if ( (m_pCurrentWeapon == NULL) || (m_pCurrentWeapon->HasWeapon(m_pEdict)==false)&&(m_pCurrentWeapon->GetID()!=36) )
					{
						//Get weapon
						bChangeWeapon = true;
					}

					// lets say that an int of 0 means not chosen a weapon...
					if ( m_CurrentTask->TaskInt() == 0 ) // not chosen weapon yet?
					{
						bChangeWeapon = true;
					}
					else if ( m_CurrentTask->TaskInt() != m_pCurrentWeapon->GetID() )
					{
						bChangeWeapon = true;
					}

					if ( bChangeWeapon )
					{
						int iWeaponId;

						iWeaponId = m_Weapons.GetBestWeaponId(this,m_pEnemy);

						m_CurrentTask->SetInt(iWeaponId);

						if ( !IsCurrentWeapon(m_CurrentTask->TaskInt()) )
						{
							AddPriorityTask(CBotTask(BOT_TASK_CHANGE_WEAPON,m_CurrentTask->GetScheduleId(),NULL,m_CurrentTask->TaskInt()));

							break;
						}
						else if ( m_pCurrentWeapon && m_pCurrentWeapon->OutOfAmmo() )
						{
							bTaskFailed = true;
							break;
						}
					}
					else if ( !m_pCurrentWeapon || m_pCurrentWeapon->IsMelee() || (m_pCurrentWeapon->GetID() == 36) )
					{*/

					/*
												SetMoveVector(vEnemyOrigin);

												if ( !m_pCurrentWeapon || m_pCurrentWeapon->GetID() == 36 )
												{
													if ( fEnemyDist < 100 )
													{
														if ( RANDOM_LONG(0,100) > 75 )
															Jump();
													}

													if ( fEnemyDist < 72 )
													{
														if ( RANDOM_LONG(0,100) > 90 )
															PrimaryAttack();
														else
														{
															SecondaryAttack();
															pev->button |= IN_USE;
														}
													}
												}

												// low?
												if ( pev->groundentity == m_pEnemy )
													Duck();
												// too high?
												else if ( vEnemyOrigin.z > (pev->origin.z + MAX_JUMP_HEIGHT) )
												{
													bTaskFailed = true;
													break;
												}
												break;
											}*/
											/*else if ( m_pCurrentWeapon->NeedToReload() )
											{
												RunForCover(vEnemyOrigin);

												// battlegrounds, MUST reload, does not do it automatically.
												if ( gBotGlobals.IsMod(MOD_BG) )
													TaskToAdd = CBotTask(BOT_TASK_RELOAD);
											}
											else if ( !m_pCurrentWeapon->CanShootPrimary(m_pEdict,fEnemyDist,m_fDistanceFromWall) )
											{
												int iWeaponId = m_Weapons.GetBestWeaponId(this,m_pEnemy);

												if ( iWeaponId )
												{
													m_CurrentTask->SetInt(m_Weapons.GetBestWeaponId(this,m_pEnemy));
													bChangeWeapon = true;
												}
												else
												{
													m_iLastFailedWaypoint = m_iPrevWaypointIndex;

													if ( WantToFollowEnemy(m_pEnemy) )
													{
														int iScheduleId = m_CurrentTask->GetScheduleId();
														m_Tasks.FinishSchedule(iScheduleId);
														AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH,iScheduleId,m_pEnemy));
														break;
													}
													else
														bTaskFailed = true;

													break;
												}
											}
											// let GA do this
											else if ( fEnemyDist < 256.0f )
											{
												//------------------
												SetMoveVector(m_vLowestEnemyCostVec);
												// stay away from enemy
												//m_pAvoidEntity = m_pEnemy;
											}*/

											/*if ( RANDOM_LONG(0,1) )
												PrimaryAttack();*/

					bool bMelee = false;

					float weap_id = 0.0f;
					int iweapid = 0;

					if (m_pCurrentWeapon)
						iweapid = m_pCurrentWeapon->GetID();

					weap_id = static_cast<float>(iweapid) / static_cast<float>(MAX_WEAPONS);

					// Ammo first: on a dry clip swap to a loaded gun, or if there's none, break off to cover
					// and reload. Never keep pulling the trigger on an empty gun - [APG]RoboCop[CL]
					if (m_pCurrentWeapon && !m_pCurrentWeapon->IsMelee() && m_pCurrentWeapon->ClipIsEmpty())
					{
						// 0 when the mod won't let us change weapon, so the bot
						// goes straight to taking cover and reloading instead.
						const int iSwitch = TSCanSwitchWeapons() ? TSEmergencyWeaponId(fEnemyDist) : 0;

						if (iSwitch && !IsCurrentWeapon(iSwitch) && m_fTSLastWeaponSwitch + TS_WEAPON_SWITCH_COOLDOWN < gpGlobals->time)
						{
							TSDebug("clip of %d empty: emergency switch to %d (enemy %.0f units)", m_pCurrentWeapon->GetID(), iSwitch, fEnemyDist);
							SwitchWeapon(static_cast<byte>(iSwitch));
							m_fTSLastWeaponSwitch = gpGlobals->time;
							break;
						}

						if (m_pCurrentWeapon->CanReload())
						{
							// nothing loaded to fall back on: get out of the line of fire
							if (m_fTSReloadStartTime == 0.0f)
								TSDebug("clip of %d empty, nothing else loaded: cover + reload (reserve %d)", m_pCurrentWeapon->GetID(), m_pCurrentWeapon->getReserve());

							RunForCover(vEnemyOrigin);
							TSPressReload();
							decideJumpDuckStrafe(fEnemyDist, vEnemyOrigin);
							break;
						}

						// Completely dry with nothing else ready: fight on with a blade
						// or fists, and shed the dead weight once it's quiet.
						TSQueueEmptyWeaponDrop(m_pCurrentWeapon->GetID());

						if (TSCanSwitchWeapons() && m_fTSLastWeaponSwitch + TS_WEAPON_SWITCH_COOLDOWN < gpGlobals->time)
						{
							// a range of 0 skips every gun, leaving the best held melee weapon
							const int iMelee = m_Weapons.GetTSReadyWeaponId(this, 0.0f, m_pCurrentWeapon->GetID(), true);

							TSDebug("gun %d dry, no reserve: going melee (%d)", m_pCurrentWeapon->GetID(), iMelee ? iMelee : static_cast<int>(TSWeapon::KungFu));
							SwitchWeapon(static_cast<byte>(iMelee ? iMelee : static_cast<int>(TSWeapon::KungFu)));
							m_fTSLastWeaponSwitch = gpGlobals->time;
						}
						break;
					}

					if (!m_pCurrentWeapon || TS_GetWeaponClass(m_pCurrentWeapon->GetID()) == TSWeaponClass::Melee)
					{
						/*	if ( fEnemyDist < 100 )
							{
								if ( RANDOM_LONG(0,100) > 75 )
									Jump();
						}*/
						if (!WaypointReachable(pev->origin, EntityOrigin(m_pEnemy), false))// fEnemyDist > 512.0f )
						{
							//------------------
							SetMoveVector(m_vLowestEnemyCostVec);
						}
						else
							SetMoveVector(vEnemyOrigin);

						bMelee = true;

						SetMoveVector(vEnemyOrigin);

						if (fEnemyDist < 256.0f)
							decideJumpDuckStrafe(fEnemyDist, vEnemyOrigin);

						if (fEnemyDist < 72.0f)
						{
							if (RANDOM_LONG(0, 100) > 90)
								PrimaryAttack();
							else
							{
								SecondaryAttack();

								if (!gBotGlobals.IsConfigSettingOn(BOT_CONFIG_TS_DONT_STEAL_WEAPONS))
									Use();
							}
						}
					}

					if (!bMelee)
					{
						dec_stunt->setWeights(m_pTSWeaponSelect, 3, 5);

						std::vector<ga_value> inputs;

						inputs.emplace_back(static_cast<float>(m_iTS_State) / 2);
						inputs.emplace_back(pev->velocity.Length() / m_fMaxSpeed);
						inputs.emplace_back(m_pEnemy->v.velocity.Length() / m_pEnemy->v.maxspeed);
						inputs.emplace_back(UTIL_YawAngleBetweenOrigin(pev, vEnemyOrigin) / 180);
						inputs.emplace_back(weap_id);

						dec_stunt->input(inputs);
						dec_stunt->execute();

						// replace with perceptron
						if (dec_stunt->fired())
						{
							//m_vLowestEnemyCostVec.
							//SetMoveVector(m_vLowestEnemyCostVec);
							AltButton();
						}

						//float fire;

						//dec_firepercent->setWeights(m_pTSWeaponSelect,8,MAX_WEAPONS);
						//inputs.clear();

						//for ( int j = 0; j < MAX_WEAPONS; j ++ )
						//	inputs.emplace_back((float)(iweapid==j));

						//dec_firepercent->execute();

						/*fire = m_pTSWeaponSelect->get(8+iweapid);//dec_firepercent->getOutput();

						if ( (fire < 0.001f) || (fire > 0.999f) )
							m_pTSWeaponSelect->set(8+iweapid,0.5f);
						*/

						// Fire only with rounds in the clip (empty is handled above); automatics burst at range - [APG]RoboCop[CL]
						const bool bGrenade = TS_GetWeaponClass(iweapid) == TSWeaponClass::Grenade;
						const float fRecoil = TS_GetWeaponRecoil(iweapid);
						// Bursts depend on how hard the gun kicks, not on it being automatic. Up close a bot still hoses - [APG]RoboCop[CL]
						const bool bBurstRange = TS_IsAutomatic(iweapid) && fEnemyDist > TS_BURST_FIRE_RANGE &&
							fRecoil > 0.0f;
						bool bHoldFire = false;
						bool bBackingOff = false;

						if (bGrenade)
						{
							// Only throw at a sensible range, one at a time. TSWeaponThink() swaps to a gun otherwise
							bHoldFire = fEnemyDist < TS_GRENADE_MIN_RANGE || fEnemyDist > TS_GRENADE_MAX_RANGE ||
								m_fTSGrenadeThrowTime + TS_GRENADE_REARM_TIME > gpGlobals->time;

							// Too close to throw, with nothing else to reach for: back away towards throwing range now.
							// RunForCover() and the fallback below can leave the bot standing still - [APG]RoboCop[CL]
							if (fEnemyDist < TS_GRENADE_MIN_RANGE)
							{
								bBackingOff = true;

								Vector vAway = pev->origin - vEnemyOrigin;
								vAway.z = 0.0f;

								if (vAway.Length() > 1.0f)
									SetMoveVector(pev->origin + vAway.Normalize() * 400.0f);

								if (!m_Tasks.HasSchedule(BOT_SCHED_RUN_FOR_COVER))
									RunForCover(vEnemyOrigin);

								// Stops TS's once-a-second enemy re-pick shoving the retreat aside
								m_fTSEvadeUntil = gpGlobals->time + 1.5f;
							}
						}
						else if (m_pCurrentWeapon && m_pCurrentWeapon->ClipIsEmpty())
							bHoldFire = true;
						else if (bBurstRange)
						{
							if (m_fTSNextBurstTime > gpGlobals->time)
								bHoldFire = true;
							else
							{
								// how many rounds this gun can put out before the
								// accumulated climb pulls it off target
								const int iBurstMax = std::clamp(
									static_cast<int>(TS_BURST_RECOIL_BUDGET / fRecoil), 2, 12);

								if (m_iTSShotsFired - m_iTSBurstStartShots >= iBurstMax)
								{
									// heavier kick needs longer to settle
									m_fTSNextBurstTime = gpGlobals->time + 0.15f + fRecoil * 0.05f;
									m_iTSBurstStartShots = m_iTSShotsFired;
									bHoldFire = true;
								}
							}
						}

						if (!bHoldFire && (m_fHoldAttackTime > gpGlobals->time || RANDOM_LONG(0, 100) < 90))
						{
							if (PrimaryAttack())
							{
								if (bGrenade)
								{
									m_fTSGrenadeThrowTime = gpGlobals->time;
									m_vTSGrenadeTarget = vEnemyOrigin;
									m_bTSGrenadeSeen = false;
									TSDebug("throwing grenade at enemy %.0f units away", fEnemyDist);
								}
								else
									TSNoteFiring();
							}
						}

						// Not while backing away from a grenade we can't throw: it would undo the retreat - [APG]RoboCop[CL]
						if (!bBackingOff && fEnemyDist < 256.0f)
						{
							//------------------
							SetMoveVector(m_vLowestEnemyCostVec);
						}
						// dont know when we'reout of bullets, so it's random for now
						//	else if ( !RANDOM_LONG(0,10) )
						//	Reload();
							/*else if ( m_pCurrentWeapon->SecondaryInRange(fEnemyDist) && m_pCurrentWeapon->CanShootSecondary() && (RANDOM_LONG(0,100) < 50) )
							{
							SecondaryAttack();
							}*/
					}
				}
				break;
				//case MOD_COUNTERSTRIKE:
				case MOD_RC:
				case MOD_RC2:
					//case MOD_TFC:
					//case MOD_SVENCOOP:
				case MOD_HL_DM:
				case MOD_GEARBOX:
				default:
				{
					bool bChangeWeapon = false;

					/*if (gBotGlobals.IsMod(MOD_TFC) && pev->playerclass == TFC_CLASS_SPY && pev->iuser3 == 1)
					{
						//TaskToAdd = CBotTask(BOT_TASK_TFC_FEIGN_DEATH,m_CurrentTask->GetScheduleId());
						bTaskFailed = true;
						break;
					}*/

					// Check if the current weapon is null or not held by the bot
					if (m_pCurrentWeapon == nullptr || !m_pCurrentWeapon->HasWeapon(m_pEdict)) {
						bChangeWeapon = true;
					}

					// Check if a weapon has not been chosen yet or if the current weapon ID is different
					if (m_pCurrentWeapon == nullptr || m_CurrentTask->TaskInt() == 0 || m_CurrentTask->TaskInt() != m_pCurrentWeapon->GetID()) {
						bChangeWeapon = true;
					}

					else if (m_pCurrentWeapon->IsMelee()) {

						// Handle melee weapon logic
						if (m_pCurrentWeapon->PrimaryInRange(fEnemyDist) != 0) {
							SetMoveVector(vEnemyOrigin);
						}

						if (pev->groundentity == m_pEnemy) {
							Duck();
						}

						else if (vEnemyOrigin.z > pev->origin.z + MAX_JUMP_HEIGHT) {
							bTaskFailed = true;
							break;
						}

						decideJumpDuckStrafe(fEnemyDist, vEnemyOrigin);
					}

					else if (m_pCurrentWeapon->NeedToReload()) {

						// Reload if necessary
						RunForCover(vEnemyOrigin);

						if (gBotGlobals.IsMod(MOD_BG) || gBotGlobals.IsMod(MOD_TS)) {
							TaskToAdd = CBotTask(BOT_TASK_RELOAD);
						}
					}

					else if (!m_pCurrentWeapon->CanShootPrimary(m_pEdict, fEnemyDist, m_fDistanceFromWall)) {

						// Choose the best weapon if the current one can't shoot
						if (int iWeaponId = m_Weapons.GetBestWeaponId(this, m_pEnemy)) {
							m_CurrentTask->SetInt(iWeaponId);
							bChangeWeapon = true;
						}
						else {

							m_iLastFailedWaypoint = m_iPrevWaypointIndex;

							if (WantToFollowEnemy(m_pEnemy)) {
								int iScheduleId = m_CurrentTask->GetScheduleId();
								m_Tasks.FinishSchedule(iScheduleId);
								AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iScheduleId, m_pEnemy));
								break;
							}

							bTaskFailed = true;
							break;
						}
					}

					else if (fEnemyDist < 256.0f) {
						// Handle close enemy logic
						SetMoveVector(m_vLowestEnemyCostVec);
					}

					if (bChangeWeapon) {

						int iWeaponId = m_Weapons.GetBestWeaponId(this, m_pEnemy);

						m_CurrentTask->SetInt(iWeaponId);

						if (!IsCurrentWeapon(m_CurrentTask->TaskInt())) {
							AddPriorityTask(CBotTask(BOT_TASK_CHANGE_WEAPON, m_CurrentTask->GetScheduleId(), nullptr, m_CurrentTask->TaskInt()));
							break;
						}

						if (m_pCurrentWeapon && m_pCurrentWeapon->OutOfAmmo()) {
							bTaskFailed = true;
							break;
						}
					}

					/*bool bIsMinigun = gBotGlobals.IsMod(MOD_SVENCOOP) && m_pCurrentWeapon->GetID() == SVEN_WEAPON_MINIGUN;

					if (bIsMinigun)
					{
						// duck to make minigun better aim
						// must be able to see enemy head or i might duck and
						// lose sight of the enemy
						if (HasCondition(BOT_CONDITION_SEE_ENEMY_HEAD))
						{
							m_fStartDuckTime = gpGlobals->time;
							m_fEndDuckTime = gpGlobals->time + 2.0f;
						}

						StopMoving();

						// also keep it held in for a while
						// to stop it spinning up again
						m_fHoldAttackTime = gpGlobals->time + 2.0f;
					}
					if (gBotGlobals.IsMod(MOD_TFC) && IsCurrentWeapon(TF_WEAPON_AC))
					{
						m_fHoldAttackTime = gpGlobals->time + 1.0f;
					}else */

					int iFirePercent = 75;
					bool bAttack = true;

					if (gBotGlobals.IsMod(MOD_DMC))
					{
						if (m_stBotPaths.IsEmpty() && !WantToFollowEnemy(m_pEnemy))
						{
							int iCoverWpt = WaypointLocations.GetCoverWaypoint(pev->origin, vEnemyOrigin, &m_FailedGoals);

							if (iCoverWpt != -1)
								AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, 0, nullptr, iCoverWpt, -2));
						}

						iFirePercent = 90;
					}
					/*else if (gBotGlobals.IsMod(MOD_TFC))
					{
						if (pev->playerclass == TFC_CLASS_SNIPER)
						{
							if (IsCurrentWeapon(TF_WEAPON_SNIPERRIFLE))
							{
								StopMoving();
								iFirePercent = 93;

								if (m_fFirstSeeEnemyTime + 0.7f > gpGlobals->time)
									iFirePercent = 100;
							}
						}
						else if (pev->playerclass == TFC_CLASS_SPY)
						{
							if (m_pEnemy->v.flags & FL_MONSTER) // probably a sentry
							{
								if (!ThrowingGrenade())
									ThrowGrenade(m_pEnemy, 1);

								if (m_bIsDisguised)
								{
									bAttack = m_fFirstSeeEnemyTime + RANDOM_FLOAT(7.0f, 9.0f) < gpGlobals->time;

									StopMoving();
									m_fEndDuckTime = gpGlobals->time + 1.0f;
								}
							}
							else if (m_bIsDisguised)
							{
								bAttack = fEnemyDist < 200;
							}
						}
					}
					else if (gBotGlobals.IsMod(MOD_SVENCOOP))
					{
						if (IsCurrentWeapon(SVEN_WEAPON_SNIPERRIFLE))
						{
							vector<ga_value> inp;

							inp.emplace_back(pev->health / pev->max_health);
							inp.emplace_back(HasCondition(BOT_CONDITION_SEE_ENEMY_HEAD));
							inp.emplace_back(HasCondition(BOT_CONDITION_SEE_ENEMY_BODY));
							inp.emplace_back(fEnemyDist / 4096);
							inp.emplace_back(pev->velocity.Length() / 320);
							inp.emplace_back(m_pEnemy->v.velocity.Length() / 320);
							inp.emplace_back(m_fFirstSeeEnemyTime + m_fReactionTime * 2 > gpGlobals->time);

							dec_attackElectrified->input(&inp);
							dec_attackElectrified->execute();

							if (dec_attackElectrified->fired())
							{
								if (!m_bZoom)
								{
									SecondaryAttack();
									m_bZoom = true;
								}

								StopMoving();

								//if ( HasCondition(BOT_CONDITION_SEE_ENEMY_HEAD) && HasCondition(BOT_CONDITION_SEE_ENEMY_BODY) )
								//	m_fEndDuckTime = gpGlobals->time + 1.0f;
							}
							else if (m_bZoom)
							{
								SecondaryAttack();
								m_bZoom = true;
							}
						}
					}*/

					if (gBotGlobals.IsMod(MOD_BG) && !m_pCurrentWeapon->IsMelee())
					{
						// crouch if possible for best aim
						m_fEndDuckTime = gpGlobals->time + 2.0f;

						if (m_fFirstSeeEnemyTime + 0.5f < gpGlobals->time)
						{
							if (RANDOM_LONG(0, 1))
								PrimaryAttack();
						}
					}
					else
					{
						if (m_fHoldAttackTime > gpGlobals->time || RANDOM_LONG(0, 100) < iFirePercent)
						{
							//	if ( DotProductFromOrigin(&vEnemyOrigin) > 0.8 )
							//	{
							//m_fNextAttackTime = gpGlobals->time + m_fReactionTime;

							if (bAttack)
							{
								PrimaryAttack();

								m_fNextShootButton = gpGlobals->time + RANDOM_FLOAT(1.0f, 2.0f);
							}
							//	}
						}
						else if (m_pCurrentWeapon->SecondaryInRange(fEnemyDist) && m_pCurrentWeapon->CanShootSecondary() && RANDOM_LONG(0, 100) < 50)
						{
							SecondaryAttack();
						}
					}
				}
				break;
				}
			}
			else
			{
				if (HasSeenEnemy(m_pEnemy)) // Bot has seen this enemy
				{
					Vector vLastEnemyPosition;

					vLastEnemyPosition = m_vLastSeeEnemyPosition.GetVector();

					m_pLastEnemy = m_pEnemy;
					m_fSearchEnemyTime = gpGlobals->time + RANDOM_FLOAT(5.0f, 10.0f);//Use RANDOM_FLOAT instead? [APG]RoboCop[CL]

					RememberPosition(vLastEnemyPosition, m_pEnemy, BOT_REMEMBER_LOST_ENEMY);
					// used to check if enemy has just gone out of FOV
					if (FVisible(vLastEnemyPosition))
					{
						UpdateCondition(BOT_CONDITION_SEE_ENEMY);
						m_CurrentLookTask = BOT_LOOK_TASK_FACE_ENEMY;
					}
					else
					{
						if (!WantToFollowEnemy(m_pEnemy))
						{
							bTaskFailed = true;
						}
						else
						{
							if (DistanceFrom(vLastEnemyPosition) > 100)
							{
								m_Tasks.FinishedCurrentTask();

								int iNewScheduleId = this->m_Tasks.GetNewScheduleId();

								if (!m_Tasks.HasTask(BOT_TASK_SEARCH_FOR_ENEMY))
								{
									if (gBotGlobals.IsNS() && IsMarine() && HasWeapon(static_cast<int>(NSWeapon::MINE)))
										AddPriorityTask(CBotTask(BOT_TASK_DEPLOY_MINES, iNewScheduleId, nullptr, 0, 0, Vector(0, 0, 0), 10.0f));
									else if (IsGorge() && hasWeb())
										AddPriorityTask(CBotTask(BOT_TASK_WEB, iNewScheduleId)); // do a little webbing

									AddPriorityTask(CBotTask(BOT_TASK_SEARCH_FOR_ENEMY, iNewScheduleId, nullptr, 0, RANDOM_FLOAT(3.0f, 6.0f)));
									AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, nullptr, 0, 0, vLastEnemyPosition, RANDOM_FLOAT(10.0f, 20.0f)));
								}
							}
							else
							{
								m_CurrentLookTask = BOT_LOOK_TASK_SEARCH_FOR_ENEMY;
								bTaskFailed = true;
								break;
							}
						}

						if (bTaskFailed)
						{
							if (DistanceFrom(vLastEnemyPosition) < 400 && HasWeapon(VALVE_WEAPON_HANDGRENADE))
								TaskToAdd = CBotTask(BOT_TASK_THROW_GRENADE, m_Tasks.GetNewScheduleId(), nullptr, 0, 0, vLastEnemyPosition);
						}
					}
				}
				else
				{
					// what can this bot do now????
					// has been told to attack but has no idea where the enemy is?
					// lets wander off?
					// set bDone to true for now
					//int iNewScheduleId = m_Tasks.GetNewScheduleId();

					/*if ( !m_Tasks.HasTask(BOT_TASK_SEARCH_FOR_ENEMY) )
					{
						AddPriorityTask(CBotTask(BOT_TASK_SEARCH_FOR_ENEMY,iNewScheduleId,NULL,0,RANDOM_FLOAT(3.0f,6.0f)));
						AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH,iNewScheduleId,NULL,0,0,m_vLastSeeEnemyPosition.GetVector(),RANDOM_FLOAT(10.0f,20.0f)));
					}*/

					m_CurrentLookTask = BOT_LOOK_TASK_SEARCH_FOR_LAST_ENEMY;

					m_pEnemy = nullptr;
					m_pLastEnemy = nullptr;

					bDone = true;
				}
			}

			break;
		case BOT_TASK_ACCEPT_HEALTH:
		{
			edict_t* pSupplier = m_CurrentTask->TaskEdict();

			if (m_CurrentTask->TaskInt() == 0) // use as initializer
			{
				m_CurrentTask->SetFloat(gpGlobals->time + RANDOM_FLOAT(1.0f, 2.0f));
				m_CurrentTask->SetInt(pev->health);
			}

			int iPrevHealth = m_CurrentTask->TaskInt();

			if (pev->health > static_cast<float>(iPrevHealth)) // wait a bit longer
			{
				m_CurrentTask->SetFloat(gpGlobals->time + RANDOM_FLOAT(1.0f, 2.0f));
				m_CurrentTask->SetVector(Vector(1.0f, 0, 0));
				m_CurrentTask->SetInt(pev->health);
			}

			if (pev->health >= pev->max_health || m_CurrentTask->TaskFloat() < gpGlobals->time)
			{
				// got more health
				if (m_CurrentTask->TaskVector().x == 1.0f)
					BotChat(BOT_CHAT_THANKS, pSupplier);

				m_bAcceptHealth = false;
				bDone = true;
			}
			else
			{
				StopMoving();
				m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_EDICT;

				/*if (!m_pEnemy && pSupplier)
				{
					if (pSupplier->v.health < pSupplier->v.max_health)
					{
						if (m_pCurrentWeapon && m_pCurrentWeapon->GetID() == SVEN_WEAPON_MEDKIT)
						{
							if (RANDOM_LONG(0, 100) < 10)
								PrimaryAttack();
						}
						else if (HasWeapon(SVEN_WEAPON_MEDKIT) && !m_pCurrentWeapon || m_pCurrentWeapon->GetID() != SVEN_WEAPON_MEDKIT)
						{
							SwitchWeapon(SVEN_WEAPON_MEDKIT);
						}
					}
				}*/
			}
		}
		break;
		case BOT_TASK_WAIT_FOR_ENTITY:
		{
			edict_t* pTaskEdict = m_CurrentTask->TaskEdict();

			if (pTaskEdict != nullptr)
			{
				if (BotFunc_EntityIsMoving(&pTaskEdict->v))
				{
					StopMoving();
					m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_EDICT;
				}
				else
					bDone = true;
			}
			else
				bTaskFailed = true;
		}
		break;
		case BOT_TASK_HIDE:

			Duck();
			StopMoving();

			if (m_CurrentTask->TaskInt() == 0)
			{
				m_CurrentTask->SetFloat(gpGlobals->time + m_CurrentTask->TaskFloat());
				m_CurrentTask->SetInt(1);
			}
			else
			{
				bDone = m_CurrentTask->TaskFloat() < gpGlobals->time;
			}

			break;
		case BOT_TASK_ASSEMBLE_SQUAD:
		{
			m_CurrentLookTask = BOT_LOOK_TASK_LOOK_AROUND;

			if (gBotGlobals.IsNS())
			{
				if (IsGorge())
				{
					bTaskFailed = true;
					break;
				}
			}

			if (m_CurrentTask->TaskInt() == 0)
			{
				m_CurrentTask->SetFloat(gpGlobals->time + RANDOM_FLOAT(4.0f, 6.0f));
				m_CurrentTask->SetInt(1);
			}
			else
			{
				if (m_CurrentTask->TaskFloat() < gpGlobals->time)
				{
					bDone = true;
					break;
				}
			}

			if (m_stSquad == nullptr)
			{
				// not in squad
				int i;
				edict_t* pEntity;

				dataStack<edict_t*> theTeamList;

				for (i = 1; i <= gpGlobals->maxClients; i++)
				{
					pEntity = INDEXENT(i);

					if (pEntity == nullptr)
						continue;
					if (pEntity == m_pEdict)
						continue;
					if (!EntityIsAlive(pEntity))
						continue;
					if (UTIL_GetTeam(pEntity) != GetTeam())
						continue;

					if (IsInVisibleList(pEntity))
					{
						if (!IsEnemy(pEntity))
						{
							// If a combat map
							if (gBotGlobals.IsNS() && gBotGlobals.IsCombatMap())
							{
								// dont group up with gorges if not a gorge (gorges tend to defend..)
								if (!IsGorge() && pEntity->v.iuser3 == AVH_USER3_ALIEN_PLAYER2)
									continue;
							}

							theTeamList.Push(pEntity);
						}
					}
				}

				if (!theTeamList.IsEmpty())
				{
					// pick best to join
					dataStack <edict_t*> tempStack = theTeamList;
					edict_t* pBest = nullptr;
					float fFactor;
					float fBestFactor = 0;

					while (!tempStack.IsEmpty())
					{
						pEntity = tempStack.ChooseFromStack();

						fFactor = DistanceFromEdict(pEntity);

						if (!pBest || fFactor < fBestFactor)
						{
							pBest = pEntity;
							fBestFactor = fFactor;
						}
					}

					if (pBest != nullptr)
						m_stSquad = gBotGlobals.m_Squads.AddSquadMember(pBest, m_pEdict);

					theTeamList.Destroy();
				}
			}
		}
		break;
		case BOT_TASK_CROUCH:
		{
			// Crouch for a while
			// ...
			Duck();

			if (!m_CurrentTask->TaskInt())
			{
				m_CurrentTask->SetFloat(gpGlobals->time + m_CurrentTask->TaskFloat());
				m_CurrentTask->SetInt(1);
			}
			else if (m_CurrentTask->TaskFloat() < gpGlobals->time)
			{
				// fini
				bDone = true;
			}
		}
		break;
		case BOT_TASK_WAIT_FOR_ORDERS:
			// UNUSED - had it in for a while
			// but better to leave bots with no task so they
			// check for buildings to build & weld etc.
			//
			// got an order or no commander anymore, its done
			if (m_bHasOrder || EntityIsCommander(nullptr))
				bDone = true;

			m_CurrentLookTask = BOT_LOOK_TASK_LOOK_AROUND;

			// keep looking for new tasks
			// bLookForNewTasks = true;

			StopMoving();

			break;
		case BOT_TASK_SOLO_RUN:
			break;
		case BOT_TASK_BLINK:
		{
			if (!gBotGlobals.IsConfigSettingOn(BOT_CONFIG_BLINKING))
			{
				bTaskFailed = true;
				break;
			}

			if (IsOnLadder() || !hasBlink())
			{
				bTaskFailed = true;
				break;
			}
			if (m_pCurrentWeapon == nullptr || m_pCurrentWeapon->GetID() != static_cast<int>(NSWeapon::BLINK))
			{
				if (m_iLastFailedTask == BOT_TASK_CHANGE_WEAPON)
				{
					bTaskFailed = true;
					break;
				}

				AddPriorityTask(CBotTask(BOT_TASK_CHANGE_WEAPON, 0, nullptr, static_cast<int>(NSWeapon::BLINK)));

				break;
			}

			m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_VECTOR;
			m_CurrentTask->SetVector(m_vMoveToVector + Vector(0, 0, pev->size.z / 2));

			bDone = DistanceFrom(m_vMoveToVector, true) < std::pow(pev->size.x + pev->size.y, 0.5f) && m_vMoveToVector.z < pev->origin.z;

			//if ( RANDOM_LONG(0,50) )
			PrimaryAttack();

			if (!onGround())
				Duck();
		}
		break;
		case BOT_TASK_BUILD:
			// Might be same as USE, but requires the bot to wait until it is built.
		{
			edict_t* pTaskEdict = m_CurrentTask->TaskEdict();

			//if ( HasCondition(BOT_CONDITION_SEE_TASK_EDICT) )

			if (pTaskEdict == nullptr)
			{
				bTaskFailed = true;
				break;
			}
			//{
			if (EntityIsBuildable(pTaskEdict))
			{
				Vector vPlayer = pev->origin;
				Vector vBuilding = EntityOrigin(pTaskEdict);
				float fDistance = (vBuilding - vPlayer).Length2D();
				float fSize = pTaskEdict->v.size.Length2D();

				m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_EDICT;

				//					float fHealth = m_CurrentTask->TaskFloat();

				if (fDistance < fSize)
				{
					if (RANDOM_LONG(0, 100) > 0)
						Use();

					StopMoving();

					// building not getting built?
					/*if ( fHealth == pTaskEdict->v.health )
					{
						// move closer only if a bit far away
						if ( fDistance > fSize/1.5 )
							SetMoveVector(vBuilding);
					}*/
				}
				else
				{
					SetMoveVector(vBuilding);
				}

				// store previouse building health
				//m_CurrentTask->SetFloat(pTaskEdict->v.health);
			}
			else
				bDone = true;

			//}
		}
		break;
		case BOT_TASK_USE_DOOR_BUTTON:
		{
			edict_t* pDoor = m_CurrentTask->TaskEdict();

			if (pDoor == nullptr)
			{
				bTaskFailed = true;
				break;
			}

			edict_t* pButton = BotFunc_FindNearestButton(pev->origin, &pDoor->v);

			if (pButton != nullptr)
			{
				m_Tasks.FinishedCurrentTask();
				AddPriorityTask(CBotTask(BOT_TASK_USE, m_CurrentTask->GetScheduleId(), pButton));
				AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, m_CurrentTask->GetScheduleId(), pButton));
			}
			else
			{
				bTaskFailed = true;
				break;
			}
		}
		break;
		case BOT_TASK_USE:   // USE object
		{
			int iState = m_CurrentTask->TaskInt();

			if (iState != -2 && iState != -1 && !m_CurrentTask->HasPath())
			{
				bTaskFailed = true;
				break;
			}

			edict_t* pToUse = m_CurrentTask->TaskEdict();

			if (pToUse == nullptr)
			{
				bTaskFailed = true;
				break;
			}

			if (gBotGlobals.IsMod(MOD_DMC) && pToUse->v.health > 0)
			{
				// shoot it to open it
				m_Tasks.FinishedCurrentTask();
				UpdateCondition(BOT_CONDITION_SEE_ENEMY);
				AddPriorityTask(CBotTask(BOT_TASK_NORMAL_ATTACK, 0, pToUse, 0, gpGlobals->time + 2.0f));
				break;
			}

			m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_EDICT;
			StopMoving();

			if (iState == 1)
			{
				float fUseTime = m_CurrentTask->TaskVector().x;

				if (fUseTime == 0.0f)
				{
					fUseTime = gpGlobals->time + m_CurrentTask->TaskFloat();

					m_CurrentTask->SetVector(Vector(fUseTime, 0, 0));
				}

				Use();

				if (fUseTime > gpGlobals->time)
				{
					// if its moving (momentary) keep holding it.
					if (!std::strncmp(STRING(pToUse->v.classname), "momentary", 9))// !BotFunc_EntityIsMoving(&pToUse->v) )
					{
						bDone = true;

						if (*STRING(pToUse->v.target))
						{
							edict_t* pDoor = nullptr;

							//if it targets a moving momentary door, keep holding it
							while ((pDoor = UTIL_FindEntityByTargetname(pDoor, STRING(pToUse->v.target))) != nullptr)
							{
								if (BotFunc_EntityIsMoving(&pDoor->v))
								{
									bDone = false;
									break;
								}
							}
						}
					}
				}
				else
					bDone = fUseTime <= gpGlobals->time;
			}
			else
			{
				bool bUse = false;

				if (pToUse)
				{/*
				 if ( !HasCondition(BOT_CONDITION_SEE_TASK_EDICT) )
				 {
				 TaskToAdd =
				 }
					*/
					Vector vEntityOrigin = EntityOrigin(pToUse);

					float fDistance2d = (vEntityOrigin - pev->origin).Length2D();

					if (fDistance2d < 24)
					{
						float fzComp = std::fabs(vEntityOrigin.z - pev->origin.z);

						if (fzComp > MAX_JUMP_HEIGHT)
						{
							bTaskFailed = true;
							break;
						}
					}

					//m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_EDICT;

					if (iState == -1 || DistanceFrom(vEntityOrigin) < 72)
					{
						if (UTIL_IsFacingEntity(pev, &pToUse->v))
						{
							if (m_CurrentTask->TaskInt() == -1)
							{
								if (RANDOM_LONG(0, 1))
								{
									Use();
									bDone = true;
								}
								break;
							}
							bUse = true;
						}
					}
					else
						SetMoveVector(vEntityOrigin);
				}
				else
					bUse = true;

				if (bUse)
				{
					m_CurrentTask->SetInt(1); // Set int to state 1, using
					Use();
				}
			}
		}
		break;
		case BOT_TASK_USE_HEV_CHARGER:
			// Use an hev charger, hold in the use key if close enough
			// if not move closer to it, if it doesnt have a path set
			// to it then fail the task.
		{
			if (!m_CurrentTask->HasPath())
			{
				bTaskFailed = true;
				break;
			}

			edict_t* pCharger = m_CurrentTask->TaskEdict();

			if (pCharger == nullptr)
			{
				bTaskFailed = true;
				break;
			}

			m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_EDICT;

			// It is done if the HEV charger has no energy left (Found from it's texture frame)
			// or the bot has max armor.
			bDone = pev->armorvalue >= VALVE_MAX_NORMAL_BATTERY || pCharger->v.frame != 0.0f;

			if (bDone == false)
			{
				Vector vOrigin = EntityOrigin(pCharger);

				if (DistanceFrom(vOrigin) > 72)
				{
					SetMoveVector(vOrigin);
				}
				else
				{
					if (RANDOM_LONG(0, 100))
						Use();

					StopMoving();
				}
			}
		}
		break;
		case BOT_TASK_USE_HEALTH_CHARGER:
		{
			if (!m_CurrentTask->HasPath())
			{
				bTaskFailed = true;
				break;
			}

			edict_t* pCharger = m_CurrentTask->TaskEdict();

			if (pCharger == nullptr)
			{
				bTaskFailed = true;
				break;
			}

			m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_EDICT;

			bDone = pev->health >= pev->max_health || pCharger->v.frame != 0.0f;

			if (bDone == false)
			{
				Vector vOrigin = EntityOrigin(pCharger);

				if (RANDOM_LONG(0, 100))
					Use();

				if (DistanceFrom(vOrigin) > 72)
				{
					SetMoveVector(vOrigin);
				}
				else
				{
					if (RANDOM_LONG(0, 100))
						Use();

					StopMoving();
				}
			}
		}
		break;
		case BOT_TASK_DEFEND: // DEFEND object

			if (m_CurrentTask->TaskFloat() == 0.0f)
				m_CurrentTask->SetFloat(gpGlobals->time + RANDOM_FLOAT(20.0f, 80.0f));

			if (m_CurrentTask->TaskFloat() < gpGlobals->time)
				bDone = true;

			if (gBotGlobals.IsMod(MOD_TS))
			{
				if (m_iTS_State != TS_State_Stunt)
					AltButton();
				else
					StopMoving();
			}
			else
				StopMoving();

			break;
		case BOT_TASK_USE_TANK: // like wait except dont look away from tank
		{
			edict_t* pTank = m_CurrentTask->TaskEdict();

			if (pTank != nullptr)
			{
				float fDist;

				fDist = DistanceFromEdict(pTank);

				if (!CanUseTank(pTank))
				{
					bTaskFailed = true;
					break;
				}

				if (!IsUsingTank())
				{
					UpdateCondition(BOT_CONDITION_CANT_SHOOT);

					m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_EDICT;

					if (pev->origin.x < pTank->v.absmin.x || pev->origin.x > pTank->v.absmax.x ||
						(pev->origin.y < pTank->v.absmin.y || pev->origin.y > pTank->v.absmax.y) ||
						(pev->origin.z < pTank->v.absmin.z || pev->origin.z > pTank->v.absmax.z))
					{
						SetMoveVector(EntityOrigin(pTank));
					}
					else
					{
						if (UTIL_IsFacingEntity(pev, &pTank->v))
						{
							if (RANDOM_LONG(0, 1))
							{
								Use();
								m_pTank = pTank;
							}
						}
					}
				}
				else
				{
					m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_VECTOR;

					if (m_CurrentTask->TaskInt() == 0)
					{
						pTank = nullptr;

						while ((pTank = UTIL_FindEntityInSphere(pTank, pev->origin, 72)) != nullptr)
						{
							if (std::strcmp("func_tank", STRING(pTank->v.classname)) == 0 ||
								std::strcmp("func_tankmortar", STRING(pTank->v.classname)) == 0 ||
								std::strcmp("func_tankrocket", STRING(pTank->v.classname)) == 0)
							{
								break;
							}
						}

						m_fNextUseTank = m_CurrentTask->TaskFloat() + RANDOM_FLOAT(5.0f, 20.0f);

						if (pTank == nullptr)
						{
							bTaskFailed = true;
							break;
						}

						m_CurrentTask->SetVector(pev->origin + (AbsOrigin(pTank) - pev->origin).Normalize() * 256);

						m_CurrentTask->SetFloat(gpGlobals->time + m_CurrentTask->TaskFloat());
						m_CurrentTask->SetInt(1);

						// dont use tank again for a while
					}

					StopMoving();

					if (m_CurrentTask->TaskFloat() < gpGlobals->time)
					{
						bDone = true;
						break;
					}
				}
			}
			else
			{
				bTaskFailed = true;
				break;
			}
		}
		break;
		case BOT_TASK_WAIT:
			// stop moving completly...
			// for certain time made when making task

			if (m_CurrentTask->TaskInt() == 0)
			{
				m_CurrentTask->SetFloat(gpGlobals->time + m_CurrentTask->TaskFloat());
				m_CurrentTask->SetInt(1);
			}

			if (m_CurrentTask->TaskFloat() < gpGlobals->time)
			{
				bDone = true;
				break;
			}

			StopMoving();

		break;
		case BOT_TASK_WEB:
		{
			if (!hasWeb() || m_iCurrentWaypointIndex == -1 || m_iPrevWaypointIndex == -1 || m_iCurrentWaypointIndex == m_iPrevWaypointIndex)
			{
				if (m_iLastFailedTask != BOT_TASK_WEB && hasWeb())
				{
					m_iCurrentWaypointIndex = WaypointLocations.NearestWaypoint(pev->origin, REACHABLE_RANGE, m_iPrevWaypointIndex, true, false, true);
					m_iLastFailedTask = BOT_TASK_WEB;
					break;
				}

				bTaskFailed = true;
				break;
			}

			if (m_pCurrentWeapon == nullptr || m_pCurrentWeapon->GetID() != static_cast<int>(NSWeapon::WEBSPINNER))
			{
				if (m_iLastFailedTask == BOT_TASK_CHANGE_WEAPON)
				{
					bTaskFailed = true;
					break;
				}

				AddPriorityTask(CBotTask(BOT_TASK_CHANGE_WEAPON, 0, nullptr, static_cast<int>(NSWeapon::WEBSPINNER)));

				break;
			}

			StopMoving();

			switch (m_CurrentTask->TaskInt())
			{
			case 0:
			{
				Vector wallLeft = CrossProduct((WaypointOrigin(m_iCurrentWaypointIndex) - WaypointOrigin(m_iPrevWaypointIndex)).Normalize(), Vector(0, 0, 1));

				m_CurrentTask->SetVector(pev->origin + wallLeft * 512.0f);

				m_CurrentTask->SetFloat(gpGlobals->time + 1.5f);
				m_CurrentTask->SetInt(1);
			}
			break;
			case 1:
				if (m_CurrentTask->TaskFloat() < gpGlobals->time)
				{
					Vector wallRight = CrossProduct((WaypointOrigin(m_iCurrentWaypointIndex) - WaypointOrigin(m_iPrevWaypointIndex)).Normalize(), Vector(0, 0, 1));

					PrimaryAttack();

					m_CurrentTask->SetVector(pev->origin - wallRight * 512.0f);

					m_CurrentTask->SetFloat(gpGlobals->time + 1.5f);
					m_CurrentTask->SetInt(2);
				}
				break;
			case 2:
				if (m_CurrentTask->TaskFloat() < gpGlobals->time)
				{
					PrimaryAttack();

					bDone = true;
				}
				break;
			}

			m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_VECTOR;
		}
		break;
		case BOT_TASK_DEPLOY_MINES:
			if (m_pEnemy != nullptr)
			{
				bDone = true;
				break;
			}

			if (gBotGlobals.IsNS())
			{
				CBotWeapon* pMines = m_Weapons.GetWeapon(static_cast<int>(NSWeapon::MINE));

				if (m_CurrentTask->TaskFloat() == 0.0f)
					m_CurrentTask->SetFloat(gpGlobals->time + 0.5f);

				if (!HasWeapon(static_cast<int>(NSWeapon::MINE)))
				{
					bDone = true;
					break;
				}

				if (pMines->OutOfAmmo())
				{
					bDone = true;
					break;
				}

				if (!pMines->HasWeapon(m_pEdict))
				{
					bDone = true;
					break;
				}

				if (m_pCurrentWeapon == nullptr || m_pCurrentWeapon != pMines)
				{
					if (m_iLastFailedTask == BOT_TASK_CHANGE_WEAPON)
					{
						bTaskFailed = true;
						break;
					}

					AddPriorityTask(CBotTask(BOT_TASK_CHANGE_WEAPON, 0, nullptr, static_cast<int>(NSWeapon::MINE)));

					break;
				}

				m_CurrentLookTask = BOT_LOOK_TASK_FACE_GROUND;

				if (m_CurrentTask->TaskFloat() < gpGlobals->time)
				{
					PrimaryAttack();
					m_CurrentTask->SetFloat(gpGlobals->time + 0.75f);

					if (m_CurrentTask->TaskInt() > 3) // 3 attempts
						bDone = true;

					m_CurrentTask->SetInt(m_CurrentTask->TaskInt() + 1);
				}
				else if (m_CurrentTask->TaskFloat() + 10.0f < gpGlobals->time)
				{
					bTaskFailed = true;
					break;
				}
			}
			else
				bTaskFailed = true;
			break;
		case BOT_TASK_SEARCH_FOR_ENEMY:
			// Stop for some time and look around (use search for enemy look task)
			// if see an enemy then complete.
			if (m_pEnemy || HasCondition(BOT_CONDITION_SEE_ENEMY))
			{
				bTaskFailed = true;
				break;
			}

			m_CurrentLookTask = BOT_LOOK_TASK_SEARCH_FOR_ENEMY;

			StopMoving();

			if (m_CurrentTask->TaskInt() == 0)
			{
				m_CurrentTask->SetFloat(gpGlobals->time + m_CurrentTask->TaskFloat());
				m_fSearchEnemyTime = m_CurrentTask->TaskFloat();
				m_CurrentTask->SetInt(1);
			}
			else
			{
				if (m_CurrentTask->TaskFloat() <= gpGlobals->time)
					bDone = true;
			}

			break;
		default:
			break;
		}

		m_CurrentTask = m_Tasks.CurrentTask();

		if (m_CurrentTask) // reliablity check
		{
			// Failed task?
			if (bTaskFailed)
			{
				BotEvent(BOT_EVENT_FAIL_TASK);

				if (m_CurrentTask->Task() == BOT_TASK_FIND_PATH)
				{
					m_iLastFailedWaypoint = -1;
				}

				m_iLastFailedTask = m_CurrentTask->Task();
				m_iLastFailedSchedule = m_CurrentTask->GetScheduleDesc();
				m_fFailedTaskTime = gpGlobals->time;

				bDone = true;
			}

			if (m_CurrentTask->Task() == BOT_TASK_FIND_PATH)
			{
				if (!m_Tasks.NoTasksLeft())
				{
					if (m_CurrentTask->HasPath() == false)
					{
						if (bPathFound)
						{
							m_bMoveToIsValid = true;
						}

						m_CurrentTask->SetPathInfo(bPathFound);
					}
				}
			}

			// Finished Task OK or FAILED?
			if (bDone)
			{
				CBotTask LastTask = *m_CurrentTask;

				BotEvent(BOT_EVENT_COMPLETE_TASK);

				m_iLastFailedTask = BOT_TASK_NONE;

				m_iLastBotTask = m_CurrentTask->Task();

				m_Tasks.FinishedCurrentTask(bTaskFailed); // done

				if (LastTask.Task() == BOT_TASK_NORMAL_ATTACK)
					m_pEnemy = nullptr;
			}
		}

		if (TaskToAdd.Task() != BOT_TASK_NONE)
			AddPriorityTask(TaskToAdd);

	}
}

bool CBot::CanFly() const
{
	return IsLerk() || (IsMarine() && HasJetPack())
		|| ((gBotGlobals.IsMod(MOD_GEARBOX) && HasWeapon(static_cast<int>(GearboxWeapon::GRAPPLE)))
			|| gBotGlobals.IsMod(MOD_DMC));
}

bool CBot::PrimaryAttack()
{
	/*if ( HasCondition(BOT_CONDITION_CANT_SHOOT) )
	{
	return false;
	}*/
	// Can't shoot while reloading
	if (pev->button & IN_RELOAD)
		return false;

	if (m_pCurrentWeapon && gBotGlobals.IsNS())
	{
		switch (m_pCurrentWeapon->GetID())
		{
			// TODO: Should this not be used as PrimaryAttack? [APG]RoboCop[CL]
			// clamitius (whichbot)
		case static_cast<int>(NSWeapon::LEAP):
			Impulse(ALIEN_ABILITY_LEAP);
			break;
		case static_cast<int>(NSWeapon::BLINK):
			Impulse(ALIEN_ABILITY_BLINK);
			break;
		case static_cast<int>(NSWeapon::CHARGE):
			Impulse(ALIEN_ABILITY_CHARGE);
			break;
		default:
			break;
		}
	}

	// Weapons with a fire_delay are paced to it; without one the trigger is held as before - [APG]RoboCop[CL]
	if (m_pCurrentWeapon != nullptr)
	{
		if (const float fDelay = m_pCurrentWeapon->GetFireDelay(); fDelay > 0.0f)
		{
			if (m_fNextPrimaryFireTime > gpGlobals->time)
				return false;

			m_fNextPrimaryFireTime = gpGlobals->time + fDelay;
		}
	}

	pev->button |= IN_ATTACK;

	return true;
}

void CBot::CheckStuck()
{
	const eClimbType iCurrentClimbState = GetClimbType();

	bool bCheckIfStuck = false;

	///////////////
	// Check Stuck

	// Stuck speed not invalid
	if (constexpr float epsilon = 0.00001f; std::abs(gBotGlobals.m_fBotStuckSpeed - -1.0f) > epsilon)
	{
		// check current task incase we dont want to check if stuck
		// i.e. dont want to kill ourselves if gestating in NS like what used to happen O_o
		m_CurrentTask = m_Tasks.CurrentTask();

		bCheckIfStuck = m_fIdealMoveSpeed > 0 && m_bMoveToIsValid && pev->waterlevel < 3 &&
			(!m_CurrentTask || (m_CurrentTask->Task() == BOT_TASK_FIND_PATH || m_CurrentTask->Task() == BOT_TASK_MOVE_TO_VECTOR));

		if (bCheckIfStuck)
		{
			switch (gBotGlobals.m_iCurrentMod)
			{
			case MOD_NS:
				if (IsAlien())
				{
					bCheckIfStuck = !IsGestating();
				}
				else if (IsMarine())
				{
					// If the bot has no task, it might just be waiting for orders
					if (!m_CurrentTask)
					{
						// Check if the entity is not a commander
						bCheckIfStuck = EntityIsCommander(nullptr);
					}
					// If still marked to check, ensure the bot is not digesting
					if (bCheckIfStuck)
					{
						bCheckIfStuck = (pev->flags & MASK_DIGESTING) == 0;
					}
				}
				break;
			default:
				break;
			}
		}
	}

	// Check if bot is REALLY stuck!
	if (bCheckIfStuck)//m_fIdealMoveSpeed > 1.0f )
	{
		// stuck inside something...
		if (pev->pContainingEntity != m_pEdict)
			m_bKill = true;
		// Last non move time not set
		if (m_fLastNoMove == 0.0f)
		{
			if (m_f3dVelocity <= gBotGlobals.m_fBotStuckSpeed)
				m_fLastNoMove = gpGlobals->time;
		}
		else
		{
			// bot already thinks its stuck
			if (m_f3dVelocity > gBotGlobals.m_fBotStuckSpeed)
				m_fLastNoMove = 0.0f;
			else if (m_fLastNoMove + 8.0f < gpGlobals->time)
				// Stuck , non moving for 8 seconds
			{
				// Kill self
				m_fLastNoMove = 0.0f;
				m_bKill = true;
			}
		}
	}
	else
		m_fLastNoMove = 0.0f;

	/////////////////////////
	// STUCK CODE          //
	/////////////////////////
	if (m_fStuckTime == 0.0f)
	{
		// Check if Stuck
		if (pev->waterlevel != 3)
			// not in water
		{
			if (iCurrentClimbState != BOT_CLIMB_NONE)
				// climbing or flying
			{
				// get direction
				const int iLadderDir = GetLadderDir();

				// DONT jump off
				pev->button &= ~IN_JUMP;

				if (iLadderDir == 1)
					// moving up
				{
					// If not moving very fast up the way we are stuck
					if (pev->velocity.z < BOT_STUCK_CLIMB_SPEED)
						m_fStuckTime = gpGlobals->time;
				}
				else if (iLadderDir == -1)
					// going down
				{
					// If not moving very fast down the way we are stuck
					if (pev->velocity.z > -BOT_STUCK_CLIMB_SPEED)
						m_fStuckTime = gpGlobals->time;
				}
			}
			else if (pev->flags & FL_DUCKING)
			{
				// if crouching, we move slower so stuck speed is real slow
				if (m_f2dVelocity < m_fMoveSpeed / 4)
					m_fStuckTime = gpGlobals->time;
			}
			// only stuck if we move less than half speed
			else if (m_f2dVelocity < m_fMoveSpeed / 2)
				m_fStuckTime = gpGlobals->time;
		}
		else
		{
			// swimming
			// moving slow (3d velocity since we are swimming)
			if (m_f3dVelocity < BOT_STUCK_SWIM_SPEED)
			{
				m_fStuckTime = gpGlobals->time;
			}
		}
	}
	else if (m_fStuckTime + 2.0f < gpGlobals->time)
	{
		if (pev->waterlevel == 3)
		{
			TraceResult tr;

			m_fUpTime = gpGlobals->time + RANDOM_FLOAT(2.0f, 3.0f);

			UTIL_TraceLine(GetGunPosition(), GetGunPosition() + Vector(0, 0, 64.0f), ignore_monsters, dont_ignore_glass, m_pEdict, &tr);

			if (tr.flFraction < 1.0f)
				m_fUpSpeed = -m_fMaxSpeed;
			else
				m_fUpSpeed = m_fMaxSpeed;
		}
		else
		{
			/// Bot is STUCK.
			// Climbing.. give more time before resetting, as ladder transitions are slow
			if (iCurrentClimbState != BOT_CLIMB_NONE)
			{
				if (m_fStuckTime + 4.0f < gpGlobals->time)
					UnSetLadderAngleAndMovement();
				else
					return; // still on ladder, give it more time
			}
			else // jump (maybe hit an obstacle)
				JumpAndDuck();

			if (IsSkulk())
				pev->button |= IN_FORWARD; // try walking up a wall if possible.

			m_iLastFailedWaypoint = m_iCurrentWaypointIndex;

			// got stuck trying to go from one waypoint to another
			// find the path we tried to travel and mark it as failed so
			// we don't go there again next time.
			if (m_iCurrentWaypointIndex != -1 && m_iPrevWaypointIndex != -1)
			{
				bool m_bFailPath = true;
				// Has a previous waypoint
				// we can work out the path the bot tried to use.

				if (gBotGlobals.IsNS() && (IsMarine() && m_iOrderType != ORDERTYPE_UNDEFINED))
					m_bFailPath = false;

				if (m_bFailPath)
				{
					// found the path
					PATH* pPath = BotNavigate_FindPathFromTo(m_iPrevWaypointIndex, m_iCurrentWaypointIndex, m_iTeam);

					// add it to failed paths
					if (pPath)
						m_stFailedPaths.AddFailedPath(pPath);
				}
			}

			// remove path info (don't know where we are going now...)
			m_CurrentTask = m_Tasks.CurrentTask();

			if (m_CurrentTask)
				m_CurrentTask->SetPathInfo(false);

			// NOT Strafing?
			if (m_fStrafeTime < gpGlobals->time)
			{
				// wall on the left of me so we'll strafe right for approx 2 seconds
				if (BotCheckWallOnLeft(this))
				{
					m_fStrafeTime = gpGlobals->time + RANDOM_FLOAT(1.5f, 2.5f);
					m_fStrafeSpeed = m_fMaxSpeed; // going right (positive speed)
				}
				// wall on the right so we'll strafe left for approx 2 seconds
				else if (BotCheckWallOnRight(this))
				{
					m_fStrafeTime = gpGlobals->time + RANDOM_FLOAT(1.5f, 2.5f);
					m_fStrafeSpeed = -m_fMaxSpeed; // going left (negative speed)
				}
			}
		}

		// reset stuck time for another check
		m_fStuckTime = 0.0f;
	}
	else if (m_fStuckTime + 1.0f < gpGlobals->time)
	{
		if (iCurrentClimbState == BOT_CLIMB_NONE)
			JumpAndDuck();

		gotStuck();
	}
	else
	{
		if (pev->waterlevel == 3)
			// swimming
		{
			// we're going faster than stuck speed, reset stuck time
			if (m_f3dVelocity >= BOT_STUCK_SWIM_SPEED)
			{
				m_fStuckTime = 0.0f;
			}
		}
		else if (iCurrentClimbState != BOT_CLIMB_NONE)
			// climbing or flying
		{
			const int iLadderDir = GetLadderDir();

			if (iLadderDir == 1)
				// going up
			{
				// we're going faster than stuck speed, reset stuck time.
				if (pev->velocity.z >= BOT_STUCK_CLIMB_SPEED)
					m_fStuckTime = 0.0f;
			}
			else if (iLadderDir == -1)
				// going down
			{
				// we're going faster than stuck speed, reset stuck time..
				if (pev->velocity.z <= -BOT_STUCK_CLIMB_SPEED)
					m_fStuckTime = 0.0f;
			}
		}
		else if (pev->flags & FL_DUCKING)
		{
			// we're going faster than stuck speed, reset stuck time...
			if (m_f2dVelocity >= m_fMoveSpeed / 4)
				m_fStuckTime = 0.0f;
		}
		else if (m_f2dVelocity >= m_fMoveSpeed / 2)
			m_fStuckTime = 0.0f;
	}
	//}

	// END STUCK CODE
	/////////////////////////
}

void CBotReputation::printRep(const CBot* forBot, edict_t* pPrintTo) const
{
	const CClient* pClient = gBotGlobals.m_Clients.GetClientByRepId(m_iPlayerRepId);
	const char* szName = STRING(pClient->GetPlayer()->v.netname);
	char* szBotName = forBot->m_szBotName;

	switch (m_iRep)
	{
	case 0:
		BotMessage(pPrintTo, 0, "%s really hates %s (%d)", szBotName, szName, m_iRep);
		break;
	case 1:
		BotMessage(pPrintTo, 0, "%s hates %s (%d)", szBotName, szName, m_iRep);
		break;
	case 2:
		BotMessage(pPrintTo, 0, "%s kind of hates %s (%d)", szBotName, szName, m_iRep);
		break;
	case 3:
		BotMessage(pPrintTo, 0, "%s doesn't like %s (%d)", szBotName, szName, m_iRep);
		break;
	case 4:
	case 5:
	case 6:
		BotMessage(pPrintTo, 0, "%s likes %s (%d)", szBotName, szName, m_iRep);
		break;
	case 7:
		BotMessage(pPrintTo, 0, "%s really likes %s (%d)", szBotName, szName, m_iRep);
		break;
	case 8:
		BotMessage(pPrintTo, 0, "%s loves %s (%d)", szBotName, szName, m_iRep);
		break;
	case 9:
		BotMessage(pPrintTo, 0, "%s really loves %s (%d)", szBotName, szName, m_iRep);
		break;
	case 10:
		BotMessage(pPrintTo, 0, "%s LURRVESS %s !!! (%d)", szBotName, szName, m_iRep);
		break;
	}
}

void CBot::UseTank(edict_t* pTank)
{
	const int iSchedId = m_Tasks.GetNewScheduleId();

	m_pTank = pTank;

	AddPriorityTask(CBotTask(BOT_TASK_USE_TANK, iSchedId, pTank, 0, RANDOM_FLOAT(12.0f, 22.0f)));

	//	CBotTask Tasks[] =
	//	{
	//		CBotTask(BOT_TASK_USE,0,pTank,-2),
	//	};

	m_Tasks.GiveSchedIdDescription(iSchedId, BOT_SCHED_USE_TANK);
}

bool CBot::IsUsingTank() const
{
	if (m_pTank)
	{
		if (std::strcmp(STRING(m_pTank->v.netname), STRING(m_pEdict->v.netname)) == 0)
		{
			return true;
		}
	}

	return false;
}

void CBot::workEnemyCosts(edict_t* pEntity, const Vector& vOrigin, const float fDistance)
{
	if (m_fNextWorkRangeCosts > gpGlobals->time)
		return;

	if (fDistance > 768.0f)
		return;

	//Vector lowest;
	constexpr int mid = BOT_COST_BUCKETS / 2;
	int enemyState;

	if (isInAnimate(pEntity))
		enemyState = 2;
	else if (IsEnemy(pEntity))
		enemyState = 1;
	else
	{
		const char* szClassname = const_cast<char*>(STRING(pEntity->v.classname));
		// grenade
		if ((pEntity->v.deadflag != DEAD_NO && std::strcmp(szClassname, "monster_robogrunt") == 0) ||
			UTIL_IsGrenadeRocket(pEntity))
			enemyState = 3;
		else if (EntityIsAlive(pEntity))
			enemyState = 0;
		else
			enemyState = 2; // inanimate
	}

	// Costs build up across every threat, so recompute the minimum over the whole grid - [APG]RoboCop[CL]
	m_fLowestEnemyCost = 99999.0f;

	for (int x = 0; x < BOT_COST_BUCKETS; x++)
	{
		const int posx = x - mid;

		for (int y = 0; y < BOT_COST_BUCKETS; y++)
		{
			const int posy = y - mid;

			// Where this bucket is in the world (z offset 0, since it's added to pev->origin)
			const Vector vBucket = pev->origin + Vector(
				static_cast<float>(posx) * BOT_COST_RANGE,
				static_cast<float>(posy) * BOT_COST_RANGE, 0.0f);

			// How exposed this bucket is to THIS threat
			const float fBucketDist = std::max(1.0f, (vBucket - vOrigin).Length2D());

			const float fCost = fRangeCosts[x][y] +
				m_GASurvival->get(static_cast<unsigned>(enemyState)) / (fBucketDist * fBucketDist) *
				(pEntity->v.size.Length() / pev->size.Length());

			fRangeCosts[x][y] = fCost;

			if (fCost < m_fLowestEnemyCost)
			{
				m_fLowestEnemyCost = fCost;
				m_vLowestEnemyCostVec = vBucket;
			}
		}
	}
}

void CBot::decideJumpDuckStrafe(const float fEnemyDist, const Vector& vEnemyOrigin)
{
	std::vector<ga_value> inputs;

	dec_jump->setWeights(m_pPersonalGAVals, 0, 5);
	dec_duck->setWeights(m_pPersonalGAVals, 5, 5);
	dec_strafe->setWeights(m_pPersonalGAVals, 10, 5);

	inputs.emplace_back(pev->velocity.Length() / pev->size.Length());
	inputs.emplace_back(fEnemyDist * 0.01f);
	inputs.emplace_back((vEnemyOrigin.z - pev->origin.z) * 0.1f);
	//inputs.emplace_back(pev->size.Length());
	if (m_pEnemy)
		inputs.emplace_back(pev->size.Length() / m_pEnemy->v.size.Length());
	else
		inputs.emplace_back(1);

	inputs.emplace_back(pev->flags & FL_ONGROUND && pev->movetype == MOVETYPE_WALK);

	dec_jump->input(inputs);
	dec_duck->input(inputs);
	dec_strafe->input(inputs);

	dec_jump->execute();
	dec_duck->execute();
	dec_strafe->execute();

	if (dec_jump->fired())
		Jump();
	if (dec_duck->fired())
		JumpAndDuck(); // try this
	//		Duck();
	if (m_fStrafeTime + 0.75f < gpGlobals->time)
	{
		const float fout = dec_strafe->getOutput();

		if (fout >= 0.75f || fout <= 0.25f)
			m_fStrafeSpeed = fout * m_fMaxSpeed;
	}

	inputs.clear();

	m_bUsedMelee = true;
}

// ---- The Specialists weapon handling [APG]RoboCop[CL] ----

// Spawn the loadout from the weapon-select GA genes: 0 primary, 1 pistol, 2 extra.
// Gene ranges match the old scheme so existing tsweaps.rld files still load - [APG]RoboCop[CL]
void CBot::TSBuyLoadout() const
{
	if (m_pTSWeaponSelect == nullptr)
		return;

	static constexpr std::array<TSWeapon, 16> s_Primaries = { // light -> heavy
		TSWeapon::Ump45, TSWeapon::Skorpion, TSWeapon::MiniUzi, TSWeapon::Sawedoff,
		TSWeapon::MP5K, TSWeapon::MP5SD, TSWeapon::HKPdw,
		TSWeapon::BenelliM3, TSWeapon::Mossberg500, TSWeapon::Spas12, TSWeapon::M4A1,
		TSWeapon::Ak47, TSWeapon::SteyrAug, TSWeapon::M16A4, TSWeapon::AkimboUzis, TSWeapon::Usas12 };

	static constexpr std::array<TSWeapon, 10> s_Pistols = { // light -> heavy
		TSWeapon::Glock18, TSWeapon::Glock20, TSWeapon::FiveSeven, TSWeapon::SocomMk23, TSWeapon::RugerMk1,
		TSWeapon::DesertEagle, TSWeapon::RagingBull,
		TSWeapon::AkimboBerettas, TSWeapon::Akimbocolts, TSWeapon::AkimboSocoms };

	// gene -> list index, stepping back to lighter entries until one fits the budget
	const auto pickFrom = [](const auto& list, const float fGene, const int iMaxWeight) -> TSWeapon
	{
		const float fClamped = std::clamp(fGene, 0.0f, 0.999f);
		int iIndex = static_cast<int>(fClamped * static_cast<float>(list.size()));

		while (iIndex > 0 && TS_GetWeaponWeight(static_cast<int>(list[static_cast<std::size_t>(iIndex)])) > iMaxWeight)
			--iIndex;

		return list[static_cast<std::size_t>(iIndex)];
	};

	const int iLightestPistol = TS_GetWeaponWeight(static_cast<int>(s_Pistols[0]));

	const TSWeapon iPrimary = pickFrom(s_Primaries, m_pTSWeaponSelect->get(0), TS_MAX_LOADOUT_WEIGHT - iLightestPistol);
	int iWeight = TS_GetWeaponWeight(static_cast<int>(iPrimary));

	const TSWeapon iPistol = pickFrom(s_Pistols, m_pTSWeaponSelect->get(1), TS_MAX_LOADOUT_WEIGHT - iWeight);
	iWeight += TS_GetWeaponWeight(static_cast<int>(iPistol));

	// Extra item only within budget, and never once TS has refused weapon switching: a grenade
	// or blade the bot can't trade out of is worse than nothing - [APG]RoboCop[CL]
	const float fExtra = m_pTSWeaponSelect->get(2);
	TSWeapon iExtra = static_cast<TSWeapon>(0);

	if (TSCanSwitchWeapons())
	{
		if (fExtra > 0.8f)
			iExtra = TSWeapon::Katana;
		else if (fExtra > 0.4f)
			iExtra = TSWeapon::M61Grenade;

		if (iExtra != static_cast<TSWeapon>(0) && iWeight + TS_GetWeaponWeight(static_cast<int>(iExtra)) > TS_MAX_LOADOUT_WEIGHT)
			iExtra = static_cast<TSWeapon>(0);
	}

	// Order matters: TS deploys whatever it was handed last, so the primary goes last and the
	// bot spawns holding a gun. bot_weapons.ini priorities can't help: they only steer a switch - [APG]RoboCop[CL]
	if (iExtra != static_cast<TSWeapon>(0))
		UTIL_makeTSweapon(m_pEdict, iExtra);

	UTIL_makeTSweapon(m_pEdict, iPistol);
	UTIL_makeTSweapon(m_pEdict, iPrimary);
}

int CBot::TSEmergencyWeaponId(const float fEnemyDist) const
{
	const int iCurrent = m_pCurrentWeapon ? m_pCurrentWeapon->GetID() : 0;

	return m_Weapons.GetTSReadyWeaponId(this, fEnemyDist, iCurrent, true);
}

void CBot::TSPressReload()
{
	if (m_pCurrentWeapon == nullptr || m_pCurrentWeapon->IsMelee())
		return;

	Reload();

	if (!m_pCurrentWeapon->ClipIsEmpty())
	{
		m_fTSReloadStartTime = 0.0f;
		return;
	}

	const int iId = m_pCurrentWeapon->GetID();

	if (m_fTSReloadStartTime == 0.0f || m_iTSReloadWeaponId != iId)
	{
		m_fTSReloadStartTime = gpGlobals->time;
		m_iTSReloadWeaponId = iId;
	}
	else if (m_fTSReloadStartTime + TS_RELOAD_TIMEOUT < gpGlobals->time)
	{
		// No ClipInfo or WeaponInfo after the reload: assume it went through rather than leave
		// the bot thinking its gun is empty
		const int iClip = std::min(m_pCurrentWeapon->getMaxClip(), std::max(0, m_pCurrentWeapon->getReserve()));

		m_pCurrentWeapon->UpdateWeapon(iClip);
		m_pCurrentWeapon->adjustReserve(-iClip);
		m_fTSReloadStartTime = 0.0f;
	}
}

void CBot::TSQueueEmptyWeaponDrop(const int iWeaponId)
{
	if (iWeaponId <= 0 || iWeaponId >= MAX_WEAPONS)
		return;

	const CBotWeapon* pWeapon = m_Weapons.GetWeapon(iWeaponId);

	if (pWeapon == nullptr || !pWeapon->HasWeapon(m_pEdict) || pWeapon->IsMelee() || !pWeapon->OutOfAmmo())
		return;

	// keep it if it's the only gun we have - an empty gun is still a threat to look at
	if (m_Weapons.GetTSReadyWeaponId(this, -1.0f, iWeaponId, false) == 0 &&
		m_Weapons.GetTSWeaponNeedingReload(iWeaponId) == 0)
		return;

	if (m_Tasks.HasTask(BOT_TASK_DROP_WEAPON))
		return;

	// normal (not priority) task: it runs once the current business is done
	AddTask(CBotTask(BOT_TASK_DROP_WEAPON, 0, nullptr, iWeaponId));
}

void CBot::TSWeaponThink()
{
	// What is really in the bot's hands, and any grenade about to go off nearby,
	// both come before any ammo decision.
	TSSyncHeldWeapon();
	TSTrackPunchAngle();
	TSUpdateClipEstimate();
	TSCheckGrenades();

	// Learn real weapon classnames only while the switch route is still unknown - [APG]RoboCop[CL]
	if (g_iTSSwitchMethod < 0 && !g_bTSSwitchImpossible)
		TSScanOwnedWeapons();

	if (m_pCurrentWeapon == nullptr)
		return;

	// Just took this weapon from the view model and its WeaponInfo hasn't
	// arrived: every count reads zero, which is not the same as empty.
	if (m_fTSWeaponAdoptedTime + 0.5f > gpGlobals->time &&
		m_pCurrentWeapon->getClip() <= 0 && m_pCurrentWeapon->getReserve() <= 0)
		return;

	const bool bEnemyVisible = m_pEnemy != nullptr && HasCondition(BOT_CONDITION_SEE_ENEMY);
	const float fEnemyDist = m_pEnemy ? DistanceFrom(EntityOrigin(m_pEnemy)) : -1.0f;
	const bool bCanSwitch = TSCanSwitchWeapons() && m_fTSLastWeaponSwitch + TS_WEAPON_SWITCH_COOLDOWN < gpGlobals->time;
	const TSWeaponClass iClass = TS_GetWeaponClass(m_pCurrentWeapon->GetID());

	if (iClass == TSWeaponClass::Grenade || iClass == TSWeaponClass::Explosive)
	{
		// A grenade in hand is only right with an enemy at throwing range and nothing in the air.
		// Otherwise get a gun out, or fists if the enemy is close
		const bool bThrowRange = bEnemyVisible && fEnemyDist >= TS_GRENADE_MIN_RANGE && fEnemyDist <= TS_GRENADE_MAX_RANGE;

		if ((!bThrowRange || m_fTSGrenadeThrowTime + TS_GRENADE_REARM_TIME > gpGlobals->time) && bCanSwitch)
		{
			int iSwap = m_Weapons.GetTSReadyWeaponId(this, -1.0f, 0, false);

			if (iSwap == 0 && bEnemyVisible && fEnemyDist < TS_GRENADE_MIN_RANGE)
				iSwap = static_cast<int>(TSWeapon::KungFu);

			// Nothing to say if that change is already being asked for
			if (iSwap && !IsCurrentWeapon(iSwap) && iSwap != m_iTSPendingWeaponId)
			{
				TSDebug("grenade in hand is wrong here (enemy %.0f units): switching to %d", fEnemyDist, iSwap);
				SwitchWeapon(static_cast<byte>(iSwap));
				m_fTSLastWeaponSwitch = gpGlobals->time;
			}
		}
		return;
	}

	if (m_pCurrentWeapon->IsMelee())
	{
		// Fists or a blade in hand with a loaded gun in the bag: get the gun
		// out unless we are already toe to toe.
		if ((!bEnemyVisible || fEnemyDist > TS_MELEE_EMERGENCY_RANGE) && bCanSwitch)
		{
			const int iGun = m_Weapons.GetTSReadyWeaponId(this, -1.0f, 0, false);

			if (iGun && !IsCurrentWeapon(iGun) && iGun != m_iTSPendingWeaponId)
			{
				TSDebug("holding melee %d with gun %d loaded: drawing it", m_pCurrentWeapon->GetID(), iGun);
				SwitchWeapon(static_cast<byte>(iGun));
				m_fTSLastWeaponSwitch = gpGlobals->time;
			}
		}
		return;
	}

	const bool bCanReload = m_pCurrentWeapon->CanReload();

	if (m_pCurrentWeapon->ClipIsEmpty())
	{
		if (bEnemyVisible)
		{
			// Safety net for a clip running dry outside the attack task. With switching ruled out
			// there's nothing to swap to, so this falls through to the reload below
			const int iSwitch = TSCanSwitchWeapons() ? TSEmergencyWeaponId(fEnemyDist) : 0;

			// Reloading beats swapping to fists, so once a reload is under way
			// let it finish rather than flip-flopping between the two.
			const bool bReloadStarted = m_fTSReloadStartTime > 0.0f && bCanReload;

			if (iSwitch && !IsCurrentWeapon(iSwitch) && iSwitch != m_iTSPendingWeaponId &&
				!(bReloadStarted && TS_GetWeaponClass(iSwitch) == TSWeaponClass::Melee))
			{
				if (bCanSwitch)
				{
					TSDebug("safety net: clip of %d empty, switching to %d", m_pCurrentWeapon->GetID(), iSwitch);
					SwitchWeapon(static_cast<byte>(iSwitch));
					m_fTSLastWeaponSwitch = gpGlobals->time;
				}
			}
			else if (bCanReload)
			{
				if (!m_Tasks.HasSchedule(BOT_SCHED_RUN_FOR_COVER))
					RunForCover(EntityOrigin(m_pEnemy));

				if (m_fTSReloadStartTime == 0.0f)
					TSDebug("safety net: clip of %d empty, reloading under fire (reserve %d)", m_pCurrentWeapon->GetID(), m_pCurrentWeapon->getReserve());

				TSPressReload();
			}
		}
		else if (bCanReload)
		{
			if (m_fTSReloadStartTime == 0.0f)
				TSDebug("quiet: reloading empty %d (reserve %d)", m_pCurrentWeapon->GetID(), m_pCurrentWeapon->getReserve());

			TSPressReload();
		}
		else if (m_pCurrentWeapon->OutOfAmmo())
		{
			// Bone dry: another gun out, and shed the dead weight later
			const int iGun = m_Weapons.GetTSReadyWeaponId(this, -1.0f, m_pCurrentWeapon->GetID(), false);

			TSQueueEmptyWeaponDrop(m_pCurrentWeapon->GetID());

			if (iGun && bCanSwitch)
			{
				TSDebug("gun %d is dry: switching to %d", m_pCurrentWeapon->GetID(), iGun);
				SwitchWeapon(static_cast<byte>(iGun));
				m_fTSLastWeaponSwitch = gpGlobals->time;
			}
		}

		return;
	}

	m_fTSReloadStartTime = 0.0f;

	// Rounds in the clip. Nothing more to do while an enemy is about.
	if (m_pEnemy != nullptr || m_fLastSeeEnemyTime + TS_SAFE_RELOAD_DELAY > gpGlobals->time)
		return;

	// Quiet: top up a part-used clip, like a player does after a fight
	if (bCanReload && m_pCurrentWeapon->LowOnClip())
	{
		TSPressReload();
		return;
	}

	if (m_fTSNextIdleWeaponCheck > gpGlobals->time)
		return;

	m_fTSNextIdleWeaponCheck = gpGlobals->time + RANDOM_FLOAT(1.0f, 2.0f);

	const int iCurrentId = m_pCurrentWeapon->GetID();

	// Any dry gun in the bag goes once there's something else to shoot with
	for (int i = 1; i < MAX_WEAPONS; i++)
	{
		if (i != iCurrentId)
			TSQueueEmptyWeaponDrop(i);
	}

	// Other guns with empty clips get reloaded too, then settle on the best one
	int iSwitchTo = m_Weapons.GetTSWeaponNeedingReload(iCurrentId);

	if (iSwitchTo == 0)
	{
		const int iBest = m_Weapons.GetTSReadyWeaponId(this, -1.0f, 0, false);

		if (iBest && iBest != iCurrentId && TS_GetWeaponPriority(iBest) > TS_GetWeaponPriority(iCurrentId))
			iSwitchTo = iBest;
	}

	// Nothing to do if that change is already being asked for - [APG]RoboCop[CL]
	if (iSwitchTo && bCanSwitch && iSwitchTo != m_iTSPendingWeaponId)
	{
		TSDebug("quiet: switching %d -> %d to reload it / hold the better gun", iCurrentId, iSwitchTo);
		SwitchWeapon(static_cast<byte>(iSwitchTo));
		m_fTSLastWeaponSwitch = gpGlobals->time;
	}
}

// Console output for "rcbot debug weapon 1": every TS weapon message and decision - [APG]RoboCop[CL]
void CBot::TSDebug(const char* fmt, ...) const
{
	if (!gBotGlobals.IsDebugLevelOn(BOT_DEBUG_WEAPON_LEVEL))
		return;

	char szBuffer[256];
	va_list argptr;

	va_start(argptr, fmt);
	vsnprintf(szBuffer, sizeof(szBuffer), fmt, argptr);
	va_end(argptr);

	BotMessage(nullptr, 0, "[TSWPN %6.1f %s] %s", gpGlobals->time, STRING(pev->netname), szBuffer);
}

// Never switch by writing m_pActiveItem in private data: the offset is guessed and it
// crashed the server - [APG]RoboCop[CL]
bool CBot::TSSendWeaponSelect(const int iId, const int iMethod)
{
	// TS has plenty of its own named commands, so a numeric weapon id is worth a try too - [APG]RoboCop[CL]
	if (iMethod == TS_SWITCH_WEAPONID)
	{
		FakeClientCommand(m_pEdict, "weapon %d", iId);
		return true;
	}

	if (iMethod == TS_SWITCH_SELECTWEAPON)
	{
		FakeClientCommand(m_pEdict, "selectweapon %d", iId);
		return true;
	}

	char szName[32];
	const bool bHasName = TS_WeaponBaseName(iId, szName, sizeof(szName));

	// Every route but usercmd and lastinv needs a name. Return false without one so the
	// caller moves on instead of burning a retry
	if (!bHasName && iMethod != TS_SWITCH_WEAPONSELECT && iMethod != TS_SWITCH_LASTINV)
		return false;

	if (bHasName)
	{
		switch (iMethod)
		{
		case TS_SWITCH_CLASSNAME:
			// A classname learned from the bot's own weapon entity wins; otherwise weapon_<mod name>
			if (iId > 0 && iId < MAX_WEAPONS && g_szTSWeaponClassname[iId][0])
				FakeClientCommand(m_pEdict, "%s", g_szTSWeaponClassname[iId]);
			else
				FakeClientCommand(m_pEdict, "weapon_%s", szName);
			return true;
		case TS_SWITCH_BARENAME:
			FakeClientCommand(m_pEdict, "%s", szName);
			return true;
		case TS_SWITCH_TSW:
			FakeClientCommand(m_pEdict, "tsw_%s", szName);
			return true;
		case TS_SWITCH_USE:
			FakeClientCommand(m_pEdict, "use weapon_%s", szName);
			return true;
		default:
			break;
		}
	}

	// "lastinv" only ever reaches the previously held weapon, so it is worth
	// sending only when that is what we are asking for.
	if (iMethod == TS_SWITCH_LASTINV)
	{
		if (m_iTSPrevWeaponId != iId)
			return false;

		FakeClientCommand(m_pEdict, "lastinv");
		return true;
	}

	// Queued rather than sent here: it has to be wrapped around this frame's
	// player move, which RunPlayerMove() does.
	m_iTSPendingSelectSend = iId;

	return true;
}

// CmdStart carrying the queued weapon change, with this frame's msec. RunPlayerMove() calls
// it just before the move and CmdEnd after, as the engine does for a real client - [APG]RoboCop[CL]
void CBot::TSSendPendingWeaponSelect()
{
	usercmd_t user;

	std::memset(&user, 0, sizeof(user));

	user.lerp_msec = 0;
	user.msec = m_iMsecVal;
	user.viewangles = pev->v_angle;

	user.forwardmove = m_fMoveSpeed;
	user.sidemove = m_fStrafeSpeed;
	user.upmove = m_fUpSpeed;

	user.lightlevel = 127;
	user.buttons = static_cast<unsigned short>(pev->button);
	user.impulse = static_cast<byte>(pev->impulse);

	user.weaponselect = static_cast<byte>(m_iTSPendingSelectSend);
	user.impact_index = 0;
	user.impact_position = Vector(0, 0, 0);

#ifndef RCBOT_META_BUILD
	CmdStart(m_pEdict, &user, 0);
#else
	MDLL_CmdStart(m_pEdict, &user, 0);
#endif
}

// Sweep for weapon entities this bot owns, to learn TS's real classnames for TS_SWITCH_CLASSNAME.
// Rarely finds any (TS kills the entity on hand-over); stops once the route search is over - [APG]RoboCop[CL]
void CBot::TSScanOwnedWeapons()
{
	if (m_fTSNextOwnedScan > gpGlobals->time)
		return;

	m_fTSNextOwnedScan = gpGlobals->time + 1.0f;

	for (int i = gpGlobals->maxClients + 1; i < gpGlobals->maxEntities; i++)
	{
		const edict_t* pEnt = INDEXENT(i);

		if (pEnt == nullptr || pEnt->free || pEnt->v.owner != m_pEdict)
			continue;

		const char* szClassname = STRING(pEnt->v.classname);

		if (szClassname == nullptr || !*szClassname)
			continue;

		const int iId = TS_GroundWeaponId(pEnt);

		if (iId > 0 && iId < MAX_WEAPONS && !g_szTSWeaponClassname[iId][0])
		{
			snprintf(g_szTSWeaponClassname[iId], sizeof(g_szTSWeaponClassname[iId]), "%s", szClassname);
			TSDebug(R"(weapon %d is entity "%s" (model "%s"))", iId, szClassname, STRING(pEnt->v.model));
		}
	}
}

// Ground truth for the current weapon: the view model the mod sets on deploy beats whatever
// WeaponInfo or SwitchWeapon() last said. Also retries a pending switch order - [APG]RoboCop[CL]
void CBot::TSSyncHeldWeapon()
{
	const int iHeld = TS_HeldWeaponIdFromModel(m_pEdict);

	if (iHeld == 0)
	{
		// Unknown model: report it once so the model table can be extended
		const char* szModel = STRING(pev->viewmodel);

		if (szModel && *szModel && szModel != m_szTSLastUnknownModel)
		{
			m_szTSLastUnknownModel = szModel;
			TSDebug(R"(unrecognised view model "%s" (weapon model "%s"))", szModel, STRING(pev->weaponmodel));
		}
	}
	else
	{
		if (iHeld != m_iTSConfirmedWeaponId)
		{
			m_iTSPrevWeaponId = m_iTSConfirmedWeaponId;
			m_iTSConfirmedWeaponId = iHeld;
		}

		if (!IsCurrentWeapon(iHeld))
		{
			if (CBotWeapon* pHeld = m_Weapons.GetWeapon(iHeld))
			{
				if (pHeld->GetID() == 0)
					pHeld->SetWeapon(iHeld, nullptr);

				pHeld->setHasWeapon(true);

				TSDebug("actually holding %d, thought %d (view model \"%s\")",
					iHeld, m_pCurrentWeapon ? m_pCurrentWeapon->GetID() : 0, STRING(pev->viewmodel));

				m_pCurrentWeapon = pHeld;

				// No clip or reserve figures until WeaponInfo arrives. Note the time so the zeroes
				// aren't read as "dry" and a full gun thrown away - [APG]RoboCop[CL]
				m_fTSWeaponAdoptedTime = gpGlobals->time;
			}
		}
	}

	// Only take a credit once nothing was consumed either side of the switch to explain it - [APG]RoboCop[CL]
	if (m_iTSCreditMethod >= 0 && m_fTSCreditTime + TS_SWITCH_CREDIT_DELAY < gpGlobals->time)
	{
		if (m_fTSWeaponLostTime + TS_AUTOSWITCH_GRACE < m_fTSCreditTime)
		{
			if (g_iTSSwitchMethod < 0)
			{
				g_iTSSwitchMethod = m_iTSCreditMethod;
				BotMessage(nullptr, 0, "[RCBOT] TS weapon switching works through \"%s\" - using it from now on",
					TSSwitchMethodName(g_iTSSwitchMethod));
			}
		}
		else
		{
			TSDebug("not crediting \"%s\" after all - a weapon was consumed around that switch",
				TSSwitchMethodName(m_iTSCreditMethod));
		}

		m_iTSCreditMethod = -1;
	}

	if (m_iTSPendingWeaponId == 0)
		return;

	// Only the view model confirms a switch; m_pCurrentWeapon proves nothing if we set it ourselves
	if (iHeld == m_iTSPendingWeaponId || (IsCurrentWeapon(m_iTSPendingWeaponId) && !m_bTSSwitchUnverified))
	{
		// A weapon that was just consumed makes TS draw the next one on its own,
		// so a change landing around then says nothing about the route tried.
		const bool bAutoSwitched = m_fTSWeaponLostTime + TS_AUTOSWITCH_GRACE > gpGlobals->time;

		TSDebug("switch to %d confirmed after %d attempt(s), %.2fs, via %s%s",
			m_iTSPendingWeaponId, m_iTSSwitchAttempts, gpGlobals->time - m_fTSSwitchOrderTime,
			TSSwitchMethodName(m_iTSLastSwitchMethod),
			bAutoSwitched ? " (the mod switched by itself - route not credited)" : "");

		// Assumed switches and the mod's own auto-switches must not settle the probe. The credit is
		// held back because the loss behind an auto-switch can be reported after the model changes
		if (g_iTSSwitchMethod < 0 && iHeld == m_iTSPendingWeaponId && !bAutoSwitched)
		{
			m_iTSCreditMethod = m_iTSLastSwitchMethod;
			m_fTSCreditTime = gpGlobals->time;
		}

		// Something got through, so weapon changing is possible after all
		if (!bAutoSwitched)
		{
			g_iTSTotalSwitchFailures = 0;
			g_iTSSwitchFailures = 0;
		}

		m_iTSPendingWeaponId = 0;
		m_iTSSwitchAttempts = 0;
		m_bTSSwitchUnverified = false;
	}
	else if (m_fTSSwitchOrderTime + TS_WEAPON_SWITCH_TIMEOUT < gpGlobals->time)
	{
		TSDebug("switch to %d FAILED after %d attempts, still holding %d (view model \"%s\")",
			m_iTSPendingWeaponId, m_iTSSwitchAttempts, m_pCurrentWeapon ? m_pCurrentWeapon->GetID() : 0, STRING(pev->viewmodel));
		m_iTSPendingWeaponId = 0;
		m_iTSSwitchAttempts = 0;
		m_bTSSwitchUnverified = false;

		// Enough refusals and the bots stop asking altogether.
		if (!g_bTSSwitchImpossible && g_iTSSwitchMethod < 0 &&
			++g_iTSTotalSwitchFailures >= TS_SWITCH_FAILURES_TO_GIVE_UP)
		{
			g_bTSSwitchImpossible = true;
			BotMessage(nullptr, 0, "[RCBOT] TS refused every weapon-change route over %d attempts - "
				"bots will fight with whatever they are holding", g_iTSTotalSwitchFailures);
		}

		// A route that keeps failing was not the answer after all - put it back
		// in the pool so the others get another turn.
		if (g_iTSSwitchMethod >= 0 && ++g_iTSSwitchFailures >= TS_SWITCH_FAILURES_TO_REPROBE)
		{
			BotMessage(nullptr, 0, "[RCBOT] \"%s\" failed %d switches in a row - trying the other routes again",
				TSSwitchMethodName(g_iTSSwitchMethod), g_iTSSwitchFailures);
			g_iTSSwitchMethod = -1;
			g_iTSSwitchFailures = 0;
		}

		// Back off before asking again. Without this a bot that cannot switch
		// re-orders the same doomed change every cooldown and does nothing else.
		m_fTSLastWeaponSwitch = gpGlobals->time + TS_WEAPON_SWITCH_BACKOFF;
	}
	else if (m_fTSSwitchOrderTime + TS_WEAPON_SWITCH_RETRY * static_cast<float>(m_iTSSwitchAttempts) < gpGlobals->time)
	{
		// While the route is unknown, each retry tries the next one; once known, repeat it.
		// Routes with nothing to send for this weapon are skipped rather than wasting a retry
		for (int i = 0; i < TS_SWITCH_METHOD_COUNT; i++)
		{
			m_iTSLastSwitchMethod = g_iTSSwitchMethod >= 0
				? g_iTSSwitchMethod
				: (m_iTSSwitchAttempts + i) % TS_SWITCH_METHOD_COUNT;

			if (TSSendWeaponSelect(m_iTSPendingWeaponId, m_iTSLastSwitchMethod))
			{
				m_iTSSwitchAttempts++;
				TSDebug("switch to %d retry %d: %s", m_iTSPendingWeaponId, m_iTSSwitchAttempts,
					TSSwitchMethodName(m_iTSLastSwitchMethod));
				break;
			}

			if (g_iTSSwitchMethod >= 0)
				break; // known route can't be sent for this weapon; nothing else to try
		}
	}
}

// False once TS has refused every weapon-change route too often to keep asking - [APG]RoboCop[CL]
bool CBot::TSCanSwitchWeapons()
{
	return !g_bTSSwitchImpossible;
}

const char* CBot::TSSwitchMethodName(const int iMethod)
{
	switch (iMethod)
	{
	case TS_SWITCH_WEAPONSELECT: return "weaponselect";
	case TS_SWITCH_CLASSNAME:    return "weapon_<name>";
	case TS_SWITCH_BARENAME:     return "<name>";
	case TS_SWITCH_TSW:          return "tsw_<name>";
	case TS_SWITCH_USE:          return "use weapon_<name>";
	case TS_SWITCH_LASTINV:      return "lastinv";
	case TS_SWITCH_WEAPONID:     return "weapon <id>";
	case TS_SWITCH_SELECTWEAPON: return "selectweapon <id>";
	default:                     return "?";
	}
}

// Count rounds out of the magazine, as TS sends no ClipInfo for bots. Conservative: a gun
// that should kick must kick before shots count, and WeaponInfo corrects it on reload - [APG]RoboCop[CL]
void CBot::TSUpdateClipEstimate()
{
	if (m_pCurrentWeapon == nullptr || m_pCurrentWeapon->IsMelee())
		return;

	// trigger released: the next pull starts a fresh burst
	if (m_fTSLastFirePress == 0.0f || m_fTSLastFirePress + TS_FIRE_RELEASE_TIME < gpGlobals->time)
	{
		m_fTSFireHeldSince = 0.0f;
		m_fTSLastShotTime = gpGlobals->time;
		return;
	}

	const int iId = m_pCurrentWeapon->GetID();
	const float fCycle = TS_GetWeaponCycleTime(iId);

	if (fCycle <= 0.0f || m_pCurrentWeapon->getClip() <= 0)
	{
		m_fTSLastShotTime = gpGlobals->time;
		return;
	}

	// Pulling the trigger doesn't prove a shot: for anything that kicks, wait for the view punch.
	// The clock moves on even when a round isn't counted, or the backlog comes out as phantom shots
	if (TS_GetWeaponRecoil(iId) >= TS_RECOIL_DETECT_MIN && m_fTSPunchLastSeen + 0.5f < gpGlobals->time)
	{
		m_fTSLastShotTime = gpGlobals->time;
		return;
	}

	int iShots = 0;

	while (m_fTSLastShotTime + fCycle <= gpGlobals->time && iShots < TS_MAX_SHOTS_PER_THINK)
	{
		m_fTSLastShotTime += fCycle;
		iShots++;
	}

	if (iShots == 0)
		return;

	const int iNewClip = std::max(0, m_pCurrentWeapon->getClip() - iShots);

	m_pCurrentWeapon->UpdateWeapon(iNewClip);
	m_iTSShotsFired += iShots;

	if (iNewClip == 0)
		TSDebug("clip estimate: weapon %d is dry (reserve %d)", iId, m_pCurrentWeapon->getReserve());
}

// Record a weapon from WStatus, trusting the id only if bot_weapons.ini knows it. It's assumed
// to have a full magazine until its WeaponInfo arrives, or the bot would never draw it - [APG]RoboCop[CL]
void CBot::TSNoteWeaponStatus(const int iId, const bool bHas)
{
	if (iId <= 0 || iId >= MAX_WEAPONS)
		return;

	// Must be a weapon the preset file knows, or the id isn't a weapon id
	if (gBotGlobals.m_WeaponPresets.GetPreset(MOD_TS, iId) == nullptr)
		return;

	CBotWeapon* pWeapon = m_Weapons.GetWeapon(iId);

	if (pWeapon == nullptr)
		return;

	if (!bHas)
	{
		if (!pWeapon->HasWeapon(m_pEdict))
			return;

		// Note the moment: the mod picks the next weapon by itself when one is
		// used up, and that must not be mistaken for a switch we asked for.
		m_fTSWeaponLostTime = gpGlobals->time;

		TSDebug("no longer carrying weapon %d", iId);
		m_Weapons.RemoveWeapon(iId);

		if (IsCurrentWeapon(iId))
			m_pCurrentWeapon = m_Weapons.GetWeapon(static_cast<int>(TSWeapon::KungFu));

		return;
	}

	if (pWeapon->HasWeapon(m_pEdict))
		return; // already known about

	// The per-bot weapon needs its entry in the game-wide table first, or it
	// comes back with no preset at all: no clip size, and melee by default.
	gBotGlobals.m_Weapons.AddWeapon(iId, "tsweapon", 0, 0, 0, 0, 0, 0, 0);

	m_Weapons.AddWeapon(iId);
	pWeapon = m_Weapons.GetWeapon(iId);

	if (pWeapon == nullptr)
		return;

	if (pWeapon->GetID() == 0)
		pWeapon->SetWeapon(iId, nullptr);

	pWeapon->setHasWeapon(true);

	if (pWeapon->getClip() <= 0 && pWeapon->getMaxClip() > 0)
		pWeapon->UpdateWeapon(pWeapon->getMaxClip());

	TSDebug("carrying weapon %d (assuming a full clip of %d until WeaponInfo says otherwise)",
		iId, pWeapon->getMaxClip());
}

// Called when the bot pulls the trigger on a gun, from the attack task.
void CBot::TSNoteFiring()
{
	if (m_pCurrentWeapon == nullptr || m_pCurrentWeapon->IsMelee())
		return;

	// fresh trigger pull: the first round goes now, not one cycle from now
	if (m_fTSFireHeldSince == 0.0f || m_fTSLastFirePress + TS_FIRE_RELEASE_TIME < gpGlobals->time)
	{
		m_fTSFireHeldSince = gpGlobals->time;
		m_fTSLastShotTime = gpGlobals->time - TS_GetWeaponCycleTime(m_pCurrentWeapon->GetID());
		m_iTSBurstStartShots = m_iTSShotsFired;
	}

	m_fTSLastFirePress = gpGlobals->time;
}

// True while the bot should stay on its run-for-cover schedule: it is either
// clearing a grenade or reloading a dry gun with nothing loaded to fall back on.
bool CBot::TSKeepingCover() const
{
	if (!m_Tasks.HasSchedule(BOT_SCHED_RUN_FOR_COVER))
		return false;

	// Covers clearing a blast and backing off from an enemy too close to throw at. A grenade has
	// no clip, so the ammo test below would never hold it on the cover schedule - [APG]RoboCop[CL]
	if (m_fTSEvadeUntil > gpGlobals->time)
		return true;

	return m_pCurrentWeapon && !m_pCurrentWeapon->IsMelee() && m_pCurrentWeapon->ClipIsEmpty();
}

// Get clear of where nearby live grenades (ours too) will land. The generic avoid-entity
// code never handled TS grenades - [APG]RoboCop[CL]
void CBot::TSCheckGrenades()
{
	if (m_fNextCheckCover > gpGlobals->time)
		return;

	// The thrown entity does not appear the instant the button goes down, so
	// keep looking for it for a moment before deciding it was never there.
	const bool bJustThrew = m_fTSGrenadeThrowTime > 0.0f && m_fTSGrenadeThrowTime + 1.6f > gpGlobals->time;
	edict_t* pEntity = nullptr;

	// Wider than the danger radius on purpose: a grenade thrown across a room
	// can bounce back, and we want to have been tracking it before it does.
	while ((pEntity = UTIL_FindEntityInSphere(pEntity, pev->origin, TS_GRENADE_SEARCH_RADIUS)) != nullptr)
	{
		if (pEntity == m_pEdict || !TS_IsGrenadeEntity(pEntity))
			continue;

		// where it will come to rest
		Vector vBlast = pEntity->v.origin;

		if (pEntity->v.velocity.Length() > 50.0f)
		{
			TraceResult tr;
			BotFunc_TraceToss(pEntity, m_pEdict, &tr);
			vBlast = tr.vecEndPos;
		}

		const bool bMine = pEntity->v.owner == m_pEdict;

		if (bJustThrew && bMine && !m_bTSGrenadeSeen)
		{
			m_bTSGrenadeSeen = true;
			TSDebug(R"(my grenade is entity "%s" model "%s" movetype %d)", STRING(pEntity->v.classname), STRING(pEntity->v.model), pEntity->v.movetype);
		}

		const float fDist = DistanceFrom(vBlast);

		if (fDist > TS_GRENADE_DANGER_RADIUS)
			continue;

		TSDebug("grenade \"%s\" (%s) landing %.0f units away: evading", STRING(pEntity->v.classname), bMine ? "mine" : "not mine", fDist);
		TSEvadeGrenade(vBlast);
		return;
	}

	// Threw one but never saw the entity: the classname/model test above needs
	// extending. Say so, and back off from where it was aimed just in case.
	if (bJustThrew && !m_bTSGrenadeSeen && m_fTSGrenadeThrowTime + 1.2f < gpGlobals->time)
	{
		m_bTSGrenadeSeen = true; // report once per throw
		TSDebug("threw a grenade but found no grenade entity within %.0f units", TS_GRENADE_SEARCH_RADIUS);

		if (DistanceFrom(m_vTSGrenadeTarget) < TS_GRENADE_DANGER_RADIUS + 100.0f)
			TSEvadeGrenade(m_vTSGrenadeTarget);
	}
}

// Get at least a blast radius from vBlast: a cover waypoint, else a waypoint away from it,
// else just run. No crouching, unlike RunForCover() - [APG]RoboCop[CL]
void CBot::TSEvadeGrenade(const Vector& vBlast)
{
	Vector vAway = pev->origin - vBlast;
	vAway.z = 0.0f;

	if (vAway.Length() < 16.0f)
	{
		UTIL_MakeVectors(pev->v_angle);
		vAway = -gpGlobals->v_forward;
		vAway.z = 0.0f;
	}

	vAway = vAway.Normalize();

	int iWpt = WaypointLocations.GetCoverWaypoint(pev->origin, vBlast, &m_FailedGoals);

	if (iWpt != -1 && (WaypointOrigin(iWpt) - vBlast).Length() < TS_GRENADE_DANGER_RADIUS)
		iWpt = -1;

	if (iWpt == -1)
	{
		iWpt = WaypointLocations.NearestWaypoint(pev->origin + vAway * 400.0f, 300.0f, -1, true, false, true, &m_FailedGoals);

		if (iWpt != -1 && (WaypointOrigin(iWpt) - vBlast).Length() < TS_GRENADE_DANGER_RADIUS)
			iWpt = -1;
	}

	// this outranks any reload-at-cover that is already queued
	if (m_Tasks.HasSchedule(BOT_SCHED_RUN_FOR_COVER))
		m_Tasks.FinishSchedule(BOT_SCHED_RUN_FOR_COVER);

	const int iScheduleId = m_Tasks.GetNewScheduleId();

	if (iWpt != -1)
		AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iScheduleId, nullptr, iWpt, -2));
	else
		AddPriorityTask(CBotTask(BOT_TASK_MOVE_TO_VECTOR, iScheduleId, nullptr, 0, 0.0f, pev->origin + vAway * 400.0f));

	m_Tasks.GiveSchedIdDescription(iScheduleId, BOT_SCHED_RUN_FOR_COVER);
	m_Tasks.SetTimeToCompleteSchedule(iScheduleId, 4.0f);

	m_fTSEvadeUntil = gpGlobals->time + 3.0f;
	m_fNextCheckCover = gpGlobals->time + 1.5f;
}

// Recoil survey: how hard each gun kicks pev->punchangle. Do NOT delete it as debug code:
// TSUpdateClipEstimate() uses m_fTSPunchLastSeen as proof a round was fired, and without
// it bots count shots they never fired and empty full magazines - [APG]RoboCop[CL]
void CBot::TSTrackPunchAngle()
{
	// Sampled every think for the clip estimate; only the reporting is debug-gated
	const Vector vPunch = pev->punchangle;
	const int iId = m_pCurrentWeapon ? m_pCurrentWeapon->GetID() : 0;

	// pitch is the one that matters for climb; yaw is the sideways wander
	if (std::fabs(vPunch.x) > 0.01f || std::fabs(vPunch.y) > 0.01f)
	{
		// a new gun mid-burst: close off the old reading first
		if (m_iTSPunchSamples > 0 && iId != m_iTSPunchWeaponId)
			TSReportPunch();

		if (m_iTSPunchSamples == 0)
		{
			m_iTSPunchWeaponId = iId;
			m_iTSPunchBurstShots = m_iTSShotsFired;
		}

		if (std::fabs(vPunch.x) > std::fabs(m_vTSPunchPeak.x))
			m_vTSPunchPeak.x = vPunch.x;

		if (std::fabs(vPunch.y) > std::fabs(m_vTSPunchPeak.y))
			m_vTSPunchPeak.y = vPunch.y;

		m_iTSPunchSamples++;
		m_fTSPunchLastSeen = gpGlobals->time;
		m_bTSPunchSeen = true;

		return;
	}

	// Kick has decayed back to nothing: that burst is over
	if (m_iTSPunchSamples > 0 && m_fTSPunchLastSeen + 0.4f < gpGlobals->time)
	{
		TSReportPunch();
		return;
	}

	// Plenty of rounds fired and the view never moved: TS isn't using punchangle
	if (!m_bTSPunchSeen && !m_bTSPunchReported && m_iTSShotsFired >= 30)
	{
		m_bTSPunchReported = true;
		TSDebug("no punchangle after %d rounds - TS does not appear to kick the view", m_iTSShotsFired);
	}
}

void CBot::TSReportPunch()
{
	if (m_iTSPunchSamples > 0)
	{
		const int iShots = m_iTSShotsFired - m_iTSPunchBurstShots;

		TSDebug("recoil: weapon %d peak punch %.2f pitch / %.2f yaw over %d shot(s), %d frame(s)",
			m_iTSPunchWeaponId, m_vTSPunchPeak.x, m_vTSPunchPeak.y, iShots, m_iTSPunchSamples);
	}

	m_vTSPunchPeak = Vector(0, 0, 0);
	m_iTSPunchSamples = 0;
	m_iTSPunchBurstShots = m_iTSShotsFired;
}

// Does a ground weapon improve the loadout? The aim is one loaded primary plus a pistol
// within the weight budget
bool CBot::TSWantsPickup(const edict_t* pPickup) const
{
	const int iId = TS_GroundWeaponId(pPickup);

	if (iId <= 0)
		return true; // unknown model: old behaviour, grab it

	const TSWeaponClass iClass = TS_GetWeaponClass(iId);
	const int iWeight = TS_GetWeaponWeight(iId);
	const int iCarried = m_Weapons.GetTSTotalWeight(m_pEdict);

	if (const CBotWeapon* pHeld = m_Weapons.GetWeapon(iId); pHeld && pHeld->HasWeapon(m_pEdict))
	{
		// already carry one: only worth it for the ammo if ours is running low
		return pHeld->OutOfAmmo() || pHeld->getReserve() < pHeld->getMaxClip();
	}

	switch (iClass)
	{
	case TSWeaponClass::Grenade:
		return iCarried + iWeight <= TS_MAX_LOADOUT_WEIGHT;
	case TSWeaponClass::Melee:
		return iId == static_cast<int>(TSWeapon::Katana) && iCarried + iWeight <= TS_MAX_LOADOUT_WEIGHT;
	case TSWeaponClass::Explosive:
	case TSWeaponClass::None:
		return false;
	default:
		break;
	}

	const bool bPrimary = TS_IsPrimaryClass(iClass);
	const int iHeld = m_Weapons.GetTSHeldWeaponOfRole(m_pEdict, bPrimary, false);
	const int iHeldWithAmmo = m_Weapons.GetTSHeldWeaponOfRole(m_pEdict, bPrimary, true);

	// Slot empty, or only holding a dry gun that is queued to be dropped:
	// take it if it fits, with some slack when there is no working gun at all.
	if (iHeldWithAmmo == 0)
	{
		const int iSlack = m_Weapons.GetTSReadyWeaponId(this, -1.0f, 0, false) == 0 ? 4 : 0;
		const int iFreed = iHeld ? TS_GetWeaponWeight(iHeld) : 0;

		return iCarried - iFreed + iWeight <= TS_MAX_LOADOUT_WEIGHT + iSlack;
	}

	// Slot filled: only a clearly better gun that still fits alongside
	if (TS_GetWeaponPriority(iId) > TS_GetWeaponPriority(iHeldWithAmmo))
		return iCarried + iWeight <= TS_MAX_LOADOUT_WEIGHT;

	return false;
}

bool CBot::hasWeb() const
{
	return m_Weapons.HasWeapon(m_pEdict, static_cast<int>(NSWeapon::WEBSPINNER));
}

bool CBot::isInAnimate(const edict_t* pEntity)
{
	return (pEntity->v.flags & (FL_WORLDBRUSH | FL_DORMANT | FL_KILLME)) > 0;
}

bool CBot::isFriendly(const edict_t* pEntity) const
{
	if (pEntity->v.team == m_pEdict->v.team)
		return true;

	if (pEntity->v.team == 0 && pEntity->v.health > 0)
		return true;

	return false;
}

void CBot::clearEnemyCosts()
{
	std::memset(fRangeCosts, 0, sizeof(float) * (BOT_COST_BUCKETS * BOT_COST_BUCKETS));

	m_fLowestEnemyCost = 99999.0f;
	m_vLowestEnemyCostVec = pev->origin;

	// Find an enemy
	if (WantToFindEnemy())
	{
		// we can find an enemy...
		edict_t* pOldEnemy = m_pEnemy;
		m_pEnemy = FindEnemy();

		if (pOldEnemy != m_pEnemy)
		{
			if (pOldEnemy)
				EnemyDown(pOldEnemy);
			if (m_pEnemy)
				EnemyFound(m_pEnemy);
		}
	}
	else
		m_pEnemy = nullptr;
}