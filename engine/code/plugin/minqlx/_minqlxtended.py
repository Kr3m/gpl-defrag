# Copyright (C) 2026 Kevin Remisoski (Kr3m)
#
# This file is part of NOTQ3L. It is free software; you can redistribute it and/or modify it under
# the terms of the GNU General Public License as published by the Free Software Foundation; either
# version 2 of the License, or (at your option) any later version.
"""The engine module the minqlxtended package imports, for a NOTQL server.

Built on _notq3l (code/plugin/minqlx.c). The package itself is not part of NOTQ3L: the server's owner
installs it and names its folder with qlx_packagePath.
"""

import collections
import importlib
import queue
import re
import sys
import threading
import traceback

import _notq3l as _e

__version__ = "1.0.0-notq3l"
DEBUG = False

_handlers = {}
_tasks = queue.SimpleQueue()
_WAIT = 5.0


class EngineStateError(RuntimeError):
    """The engine is not in a state where that question has an answer."""


def _main(func):
    """Runs func on the server's thread; another thread waits for the next frame."""
    def call(*args, **kwargs):
        if threading.current_thread() is threading.main_thread():
            return func(*args, **kwargs)
        done, box = threading.Event(), []
        _tasks.put((func, args, kwargs, done, box))
        if not done.wait(_WAIT):
            raise EngineStateError("the server ran no frame in time")
        ok, value = box[0]
        if ok:
            return value
        raise value
    call.__name__ = func.__name__
    return call


def _run_tasks():
    for _ in range(_tasks.qsize()):
        func, args, kwargs, done, box = _tasks.get()
        try:
            box.append((True, func(*args, **kwargs)))
        except Exception as error:
            box.append((False, error))
        done.set()


def _in_game():
    return _main(_e.server)()[2]


# constants

RET_NONE, RET_STOP, RET_STOP_EVENT, RET_STOP_ALL, RET_USAGE = range(5)
PRI_HIGHEST, PRI_HIGH, PRI_NORMAL, PRI_LOW, PRI_LOWEST = range(5)
(CVAR_ARCHIVE, CVAR_USERINFO, CVAR_SERVERINFO, CVAR_SYSTEMINFO, CVAR_INIT, CVAR_LATCH, CVAR_ROM, CVAR_USER_CREATED,
 CVAR_TEMP, CVAR_CHEAT, CVAR_NORESTART) = (1 << n for n in range(11))
PRIV_NONE, PRIV_MOD, PRIV_ADMIN, PRIV_ROOT, PRIV_BANNED = 0, 1, 2, 3, -1
CS_FREE, CS_ZOMBIE, CS_CONNECTED, CS_PRIMED, CS_ACTIVE = range(5)
SS_DEAD, SS_LOADING, SS_GAME = range(3)

# In the order the package's enums and tuples rely on. The numbers are this game's own; a name it does
# not have gets a number nothing uses.
_NAMES = """
TEAM_FREE TEAM_RED TEAM_BLUE TEAM_SPECTATOR WP_GAUNTLET WP_MACHINEGUN WP_SHOTGUN WP_GRENADE_LAUNCHER
WP_ROCKET_LAUNCHER WP_LIGHTNING WP_RAILGUN WP_PLASMAGUN WP_BFG WP_GRAPPLING_HOOK WP_NAILGUN WP_PROX_LAUNCHER
WP_CHAINGUN WP_HMG WP_HANDS MAX_GENTITIES ET_GENERAL ET_PLAYER ET_ITEM ET_MISSILE ET_MOVER ET_BEAM ET_PORTAL
ET_SPEAKER ET_PUSH_TRIGGER ET_TELEPORT_TRIGGER ET_INVISIBLE ET_GRAPPLE ET_TEAM ET_EVENTS SVF_NOCLIENT SVF_CLIENTMASK
SVF_BOT SVF_BROADCAST SVF_PORTAL SVF_USE_CURRENT_ORIGIN SVF_SINGLECLIENT SVF_NOSERVERINFO SVF_CAPSULE
SVF_NOTSINGLECLIENT FL_GODMODE FL_NOTARGET FL_TEAMSLAVE FL_NO_KNOCKBACK FL_DROPPED_ITEM FL_NO_BOTS FL_NO_HUMANS
FL_FORCE_GESTURE EF_DEAD EF_TICKING EF_TELEPORT_BIT EF_AWARD_EXCELLENT EF_PLAYER_EVENT EF_BOUNCE EF_BOUNCE_HALF
EF_AWARD_GAUNTLET EF_NODRAW EF_FIRING EF_KAMIKAZE EF_MOVER_STOP EF_AWARD_CAP EF_TALK EF_CONNECTION EF_VOTED
EF_AWARD_IMPRESSIVE EF_AWARD_DEFEND EF_AWARD_ASSIST EF_AWARD_DENIED EF_TEAMVOTED STAT_HEALTH STAT_HOLDABLE_ITEM
STAT_RUNE STAT_WEAPONS STAT_ARMOR STAT_BSKILL STAT_CLIENTS_READY STAT_MAX_HEALTH STAT_SPINUP STAT_FLIGHT_THRUST
STAT_MAX_FLIGHT_FUEL STAT_CUR_FLIGHT_FUEL STAT_FLIGHT_REFUEL STAT_QUADKILLS STAT_ARMORTYPE STAT_KEY STAT_OTHER_HEALTH
STAT_OTHER_ARMOR PERS_ROUND_SCORE PERS_COMBOKILL_COUNT PERS_RAMPAGE_COUNT PERS_MIDAIR_COUNT PERS_REVENGE_COUNT
PERS_PERFORATED_COUNT PERS_HEADSHOT_COUNT PERS_ACCURACY_COUNT PERS_QUADGOD_COUNT PERS_FIRSTFRAG_COUNT
PERS_PERFECT_COUNT PW_REDFLAG PW_BLUEFLAG PW_NEUTRALFLAG PW_QUAD PW_BATTLESUIT PW_HASTE PW_INVIS PW_REGEN PW_FLIGHT
PW_INVULNERABILITY PW_FREEZE KEY_SILVER KEY_GOLD KEY_MASTER MOVER_POS1 MOVER_POS2 MOVER_1TO2 MOVER_2TO1 TR_STATIONARY
TR_INTERPOLATE TR_LINEAR TR_LINEAR_STOP TR_SINE TR_GRAVITY TR_CUSTOM_GRAVITY SAY_ALL SAY_TEAM SAY_TELL DAMAGE_RADIUS
DAMAGE_NO_ARMOR DAMAGE_NO_KNOCKBACK DAMAGE_NO_PROTECTION DAMAGE_NO_TEAM_PROTECTION MOD_UNKNOWN MOD_SHOTGUN
MOD_GAUNTLET MOD_MACHINEGUN MOD_GRENADE MOD_GRENADE_SPLASH MOD_ROCKET MOD_ROCKET_SPLASH MOD_PLASMA MOD_PLASMA_SPLASH
MOD_RAILGUN MOD_LIGHTNING MOD_BFG MOD_BFG_SPLASH MOD_WATER MOD_SLIME MOD_LAVA MOD_CRUSH MOD_TELEFRAG MOD_FALLING
MOD_SUICIDE MOD_TARGET_LASER MOD_TRIGGER_HURT MOD_NAIL MOD_CHAINGUN MOD_PROXIMITY_MINE MOD_KAMIKAZE MOD_JUICED
MOD_GRAPPLE MOD_SWITCH_TEAMS MOD_THAW MOD_LIGHTNING_DISCHARGE MOD_HMG MOD_RAILGUN_HEADSHOT EV_FOOTSTEP
EV_FOOTSTEP_METAL EV_FOOTSPLASH EV_FOOTWADE EV_SWIM EV_FALL_SHORT EV_FALL_MEDIUM EV_FALL_FAR EV_JUMP_PAD EV_JUMP
EV_WATER_TOUCH EV_WATER_LEAVE EV_WATER_UNDER EV_WATER_CLEAR EV_ITEM_PICKUP EV_GLOBAL_ITEM_PICKUP EV_NOAMMO
EV_CHANGE_WEAPON EV_DROP_WEAPON EV_FIRE_WEAPON EV_USE_ITEM0 EV_USE_ITEM1 EV_USE_ITEM2 EV_USE_ITEM3 EV_USE_ITEM4
EV_USE_ITEM5 EV_USE_ITEM6 EV_USE_ITEM7 EV_USE_ITEM8 EV_USE_ITEM9 EV_USE_ITEM10 EV_USE_ITEM11 EV_USE_ITEM12
EV_USE_ITEM13 EV_USE_ITEM14 EV_USE_ITEM15 EV_ITEM_RESPAWN EV_ITEM_POP EV_PLAYER_TELEPORT_IN EV_PLAYER_TELEPORT_OUT
EV_GRENADE_BOUNCE EV_GENERAL_SOUND EV_GLOBAL_SOUND EV_GLOBAL_TEAM_SOUND EV_BULLET_HIT_FLESH EV_BULLET_HIT_WALL
EV_MISSILE_HIT EV_MISSILE_MISS EV_MISSILE_MISS_METAL EV_RAILTRAIL EV_SHOTGUN EV_BULLET EV_PAIN EV_DEATH1 EV_DEATH2
EV_DEATH3 EV_DROWN EV_OBITUARY EV_POWERUP_QUAD EV_POWERUP_BATTLESUIT EV_POWERUP_REGEN EV_POWERUP_ARMORREGEN
EV_GIB_PLAYER EV_SCOREPLUM EV_PROXIMITY_MINE_STICK EV_PROXIMITY_MINE_TRIGGER EV_KAMIKAZE EV_OBELISKEXPLODE
EV_OBELISKPAIN EV_INVUL_IMPACT EV_JUICED EV_LIGHTNINGBOLT EV_DEBUG_LINE EV_TAUNT EV_TAUNT_YES EV_TAUNT_NO
EV_TAUNT_FOLLOWME EV_TAUNT_GETFLAG EV_TAUNT_GUARDBASE EV_TAUNT_PATROL EV_FOOTSTEP_SNOW EV_FOOTSTEP_WOOD
EV_ITEM_PICKUP_SPEC EV_OVERTIME EV_GAMEOVER EV_MISSILE_MISS_DMGTHROUGH EV_THAW_PLAYER EV_THAW_TICK EV_SHOTGUN_KILL
EV_POI EV_DEBUG_HITBOX EV_LIGHTNING_DISCHARGE EV_RACE_START EV_RACE_CHECKPOINT EV_RACE_FINISH EV_DAMAGEPLUM EV_AWARD
EV_INFECTED EV_NEW_HIGH_SCORE MAX_CLIENTS MAX_CONFIGSTRINGS CS_SERVERINFO CS_SYSTEMINFO CS_MUSIC CS_MESSAGE CS_MOTD
CS_WARMUP CS_SCORES1 CS_SCORES2 CS_VOTE_TIME CS_VOTE_STRING CS_VOTE_YES CS_VOTE_NO CS_GAME_VERSION CS_LEVEL_START_TIME
CS_INTERMISSION CS_ITEMS CS_BOTINFO CS_MODELS CS_SOUNDS CS_PLAYERS CS_LOCATIONS CS_LAST_GENERIC CS_FLAGSTATUS
CS_SCORES1PLAYER CS_SCORES2PLAYER CS_ROUND_WARMUP CS_ROUND_START_TIME CS_TEAMCOUNT_RED CS_TEAMCOUNT_BLUE
CS_SHADERSTATE CS_NEXTMAP CS_PRACTICE CS_FREECAM CS_PAUSE_START_TIME CS_PAUSE_END_TIME CS_TIMEOUTS_RED
CS_TIMEOUTS_BLUE CS_MODEL_OVERRIDE CS_PLAYER_CYLINDERS CS_DEBUGFLAGS CS_ENABLEBREATH CS_DMGTHROUGHDEPTH CS_AUTHOR
CS_AUTHOR2 CS_ADVERT_DELAY CS_PMOVEINFO CS_ARMORINFO CS_WEAPONINFO CS_PLAYERINFO CS_SCORE1STPLAYER CS_SCORE2NDPLAYER
CS_CLIENTNUM1STPLAYER CS_CLIENTNUM2NDPLAYER CS_ATMOSEFFECT CS_MOST_DAMAGEDEALT_PLYR CS_MOST_ACCURATE_PLYR
CS_REDTEAMBASE CS_BLUETEAMBASE CS_BEST_ITEMCONTROL_PLYR CS_MOST_VALUABLE_OFFENSIVE_PLYR
CS_MOST_VALUABLE_DEFENSIVE_PLYR CS_MOST_VALUABLE_PLYR CS_GENERIC_COUNT_RED CS_GENERIC_COUNT_BLUE CS_AD_SCORES
CS_ROUND_WINNER CS_CUSTOM_SETTINGS CS_ROTATIONMAPS CS_ROTATIONVOTES CS_DISABLE_VOTE_UI CS_ALLREADY_TIME
CS_INFECTED_SURVIVOR_MINSPEED CS_RACE_POINTS CS_DISABLE_LOADOUT CS_MATCH_GUID CS_STARTING_WEAPONS CS_STEAM_ID
CS_STEAM_WORKSHOP_IDS CS_MAX MODELINDEX_ARMORSHARD MODELINDEX_ARMORYELLOW MODELINDEX_ARMORRED MODELINDEX_ARMORGREEN
MODELINDEX_HEALTH5 MODELINDEX_HEALTH25 MODELINDEX_HEALTH50 MODELINDEX_HEALTHMEGA MODELINDEX_GAUNTLET
MODELINDEX_SHOTGUN MODELINDEX_MACHINEGUN MODELINDEX_GRENADELAUNCHER MODELINDEX_ROCKETLAUNCHER MODELINDEX_LIGHTNING
MODELINDEX_RAILGUN MODELINDEX_PLASMAGUN MODELINDEX_BFG10K MODELINDEX_GRAPPLINGHOOK MODELINDEX_SHELLS
MODELINDEX_BULLETS MODELINDEX_GRENADES MODELINDEX_CELLS MODELINDEX_LIGHTNINGAMMO MODELINDEX_ROCKETS MODELINDEX_SLUGS
MODELINDEX_BFGAMMO MODELINDEX_TELEPORTER MODELINDEX_MEDKIT MODELINDEX_QUADDAMAGE MODELINDEX_BATTLESUIT
MODELINDEX_HASTE MODELINDEX_INVISIBILITY MODELINDEX_REGENERATION MODELINDEX_FLIGHT MODELINDEX_REDFLAG
MODELINDEX_BLUEFLAG MODELINDEX_KAMIKAZE MODELINDEX_PORTAL MODELINDEX_INVULNERABILITY MODELINDEX_NAILS MODELINDEX_MINES
MODELINDEX_BELT MODELINDEX_SCOUT MODELINDEX_GUARD MODELINDEX_DAMAGE MODELINDEX_AMMOREGEN MODELINDEX_DOMINATIONPOINT
MODELINDEX_REDSKULL MODELINDEX_BLUESKULL MODELINDEX_NAILGUN MODELINDEX_PROXLAUNCHER MODELINDEX_CHAINGUN
MODELINDEX_SPAWNARMOR MODELINDEX_HEAVYMACHINEGUN MODELINDEX_HEAVYBULLETS MODELINDEX_AMMOPACK MODELINDEX_KEYSILVER
MODELINDEX_KEYGOLD MODELINDEX_KEYMASTER
""".split()

_ITEMS = {
    "ARMORSHARD": "item_armor_shard", "ARMORYELLOW": "item_armor_combat", "ARMORRED": "item_armor_body",
    "ARMORGREEN": "item_armor_jacket", "HEALTH5": "item_health_small", "HEALTH25": "item_health",
    "HEALTH50": "item_health_large", "HEALTHMEGA": "item_health_mega", "GAUNTLET": "weapon_gauntlet",
    "SHOTGUN": "weapon_shotgun", "MACHINEGUN": "weapon_machinegun", "GRENADELAUNCHER": "weapon_grenadelauncher",
    "ROCKETLAUNCHER": "weapon_rocketlauncher", "LIGHTNING": "weapon_lightning", "RAILGUN": "weapon_railgun",
    "PLASMAGUN": "weapon_plasmagun", "BFG10K": "weapon_bfg", "GRAPPLINGHOOK": "weapon_grapplinghook",
    "SHELLS": "ammo_shells", "BULLETS": "ammo_bullets", "GRENADES": "ammo_grenades", "CELLS": "ammo_cells",
    "LIGHTNINGAMMO": "ammo_lightning", "ROCKETS": "ammo_rockets", "SLUGS": "ammo_slugs", "BFGAMMO": "ammo_bfg",
    "TELEPORTER": "holdable_teleporter", "MEDKIT": "holdable_medkit", "QUADDAMAGE": "item_quad",
    "BATTLESUIT": "item_enviro", "HASTE": "item_haste", "INVISIBILITY": "item_invis", "REGENERATION": "item_regen",
    "FLIGHT": "item_flight", "REDFLAG": "team_CTF_redflag", "BLUEFLAG": "team_CTF_blueflag",
    "KAMIKAZE": "holdable_kamikaze", "PORTAL": "holdable_portal", "INVULNERABILITY": "holdable_invulnerability",
    "NAILS": "ammo_nails", "MINES": "ammo_mines", "BELT": "ammo_belt", "SCOUT": "item_scout", "GUARD": "item_guard",
    "DAMAGE": "item_doubler", "AMMOREGEN": "item_ammoregen", "REDSKULL": "item_redcube", "BLUESKULL": "item_bluecube",
    "NAILGUN": "weapon_nailgun", "PROXLAUNCHER": "weapon_prox_launcher", "CHAINGUN": "weapon_chaingun",
    "HEAVYMACHINEGUN": "weapon_hmg", "HEAVYBULLETS": "ammo_hmg", "AMMOPACK": "ammo_pack",
}
_missing = set()


def _load_constants():
    values = _e.constants()
    classnames = {}
    for number in range(1, 512):
        item = _e.item(number)
        if item is None:
            break
        classnames.setdefault(item[0], number)
    taken = collections.defaultdict(set)
    for name in _NAMES:
        if name in values:
            taken[name.split("_")[0]].add(values[name])
    for name in _NAMES:
        family = name.split("_")[0]
        if name in values:
            number = values[name]
        else:
            number = classnames.get(_ITEMS.get(name[11:])) if family == "MODELINDEX" else None
            if number is None:
                number = 1 << 24 if family in ("DAMAGE", "FL", "EF", "SVF") else 100000 if family == "CS" else 900
                step = number if number == 1 << 24 else 1
                while number in taken[family]:
                    number += step
                _missing.add(name)
            taken[family].add(number)
        globals()[name] = number


# struct sequences

def _struct(name, fields):
    base = collections.namedtuple(name, fields)

    def new(cls, sequence=()):
        return cls._make(sequence)
    return type(name, (base,), {
        "__slots__": (), "__new__": new, "__module__": __name__, "n_fields": len(base._fields),
        "n_sequence_fields": len(base._fields), "n_unnamed_fields": 0,
        "_make": classmethod(lambda cls, values: _checked(cls, len(base._fields), values)),
        "_replace": lambda self, **kw: _replace(self, kw)})


def _checked(cls, count, values):
    values = tuple(values)
    if len(values) != count:
        raise TypeError(f"{cls.__name__} takes {count} values, not {len(values)}")
    return tuple.__new__(cls, values)


def _replace(old, changes):
    unknown = set(changes) - set(old._fields)
    if unknown:
        raise TypeError(f"{type(old).__name__} has no field {', '.join(sorted(unknown))}")
    return type(old)(changes.get(name, value) for name, value in zip(old._fields, old))


PlayerInfo = _struct("PlayerInfo", "client_id name connection_state userinfo steam_id team privileges")
PlayerState = _struct("PlayerState", "is_alive position velocity health armor speed gravity noclip weapon weapons ammo "
                      "powerups holdable flight is_frozen keys flags god notarget")
PlayerStats = _struct("PlayerStats", "score kills deaths damage_dealt damage_taken time ping")
Vector3 = _struct("Vector3", "x y z")
Weapons = _struct("Weapons", "g mg sg gl rl lg rg pg bfg gh ng pl cg hmg hands")
Powerups = _struct("Powerups", "quad battlesuit haste invisibility regeneration invulnerability")
Flight = _struct("Flight", "fuel max_fuel thrust refuel")
Keys = _struct("Keys", "silver gold master")
DemoStatus = _struct("DemoStatus", "recording requested path")
ReliableStatus = _struct("ReliableStatus", "enabled watermark burst waiting queued merged bypassed backlog worst_backlog "
                         "worst_slot")
StreamSlot = _struct("StreamSlot", "slot active desynced resyncing requested gen name")
StreamStatus = _struct("StreamStatus", "enabled connected endpoint fingerprint pending lag high_water sent frames "
                       "dropped_ring dropped_link dropped_stall dropped_lag gaps resyncs reconnects error slots")
StatPowerups = _struct("StatPowerups", "spawnarmor redflag blueflag neutralflag quad battlesuit haste invisibility "
                       "regeneration flight invulnerability scout guard doubler armorregen freeze")
StatHoldables = _struct("StatHoldables", "teleporter medkit kamikaze portal invulnerability flight")
PlayerExpandedStats = _struct("PlayerExpandedStats", """
play_time server_rank server_rank_tied team_rank team_rank_tied kills deaths suicides team_kills team_killed
damage_dealt damage_taken captures assists defends holy_shits denials kill_streak max_kill_streak midair_shotgun_kills
quad_damage_kills xp dom_three_flags_time weapon_kills weapon_deaths shots_fired shots_hit weapon_damage_dealt
weapon_damage_taken weapon_pickups weapon_time ammo_pickups health_pickups mega_health_pickups
first_mega_health_pickups mega_health_pickup_time armor_pickups red_armor_pickups first_red_armor_pickups
red_armor_pickup_time yellow_armor_pickups first_yellow_armor_pickups yellow_armor_pickup_time green_armor_pickups
first_green_armor_pickups green_armor_pickup_time quad_damage_pickups battle_suit_pickups regeneration_pickups
haste_pickups invisibility_pickups medkit_pickups red_flag_pickups blue_flag_pickups neutral_flag_pickups
powerup_pickups holdable_pickups
""")

_WEAPONS = ("GAUNTLET", "MACHINEGUN", "SHOTGUN", "GRENADE_LAUNCHER", "ROCKET_LAUNCHER", "LIGHTNING", "RAILGUN", "PLASMAGUN",
            "BFG", "GRAPPLING_HOOK", "NAILGUN", "PROX_LAUNCHER", "CHAINGUN", "HMG", "HANDS")


# live views

_LEVEL, _ENTITY, _STATE, _SHARED, _CLIENT, _PS, _SESSION, _PERS = range(8)
_fields = {}

# the package's names where they are not the C name in snake case
_RENAMED = {
    _LEVEL: {"gentity_size": "gentitySize", "frametime": "msec", "intermission_time": "intermissiontime",
             "intermission_origin": "intermission_origin", "time_pause_begin": "pauseTime", "pause_begin": "pauseTime"},
    _ENTITY: {"method_of_death": "methodOfDeath", "nextthink": "nextthink"},
    _STATE: {"pos_type": "pos.trType", "pos_time": "pos.trTime", "pos_duration": "pos.trDuration", "pos_base": "pos.trBase",
             "pos_delta": "pos.trDelta", "apos_type": "apos.trType", "apos_time": "apos.trTime",
             "apos_duration": "apos.trDuration", "apos_base": "apos.trBase", "apos_delta": "apos.trDelta"},
    _SHARED: {},
    _CLIENT: {"last_client_killed": "lastkilled_client", "last_killed_client": "lasthurt_client"},
    _PS: {"bob_cycle": "bobCycle"},
    _SESSION: {},
    _PERS: {"captures": "teamState.captures", "assists": "teamState.assists", "defends": "teamState.basedefense"},
}


def _load_fields():
    _fields.clear()
    for number, (kind, name, type_, count, writable) in enumerate(_e.fields()):
        entry = (number, type_, count)
        _fields[kind, name] = entry
        _fields.setdefault((kind, re.sub(r"(?<=[a-z0-9])([A-Z])", r"_\1", name).lower()), entry)
    for kind, names in _RENAMED.items():
        for name, real in names.items():
            if (kind, real) in _fields:
                _fields[kind, name] = _fields[kind, real]


def _find(kind, name):
    entry = _fields.get((kind, name))
    if entry is None and not _fields:
        raise EngineStateError("no game is running")
    return entry


@_main
def _read(kind, index, name):
    number, type_, count = _find(kind, name)
    if type_ == 0 and count > 1:
        return IntArray(kind, index, name)
    if not _e.server()[2]:
        raise EngineStateError("no game is running")
    value = _e.get(index, number, 0)
    if type_ == 3:
        return Vector3(value)
    if type_ == 6:
        return None if value is None else Entity(value)
    return value


@_main
def _write(kind, index, name, value, element=0):
    if not _e.server()[2]:
        raise EngineStateError("no game is running")
    _e.set(index, _find(kind, name)[0], element, value)


class IntArray:
    __slots__ = ("_where",)

    def __init__(self, kind, index, name):
        self._where = kind, index, name

    def __len__(self):
        return _find(self._where[0], self._where[2])[2]

    def __getitem__(self, i):
        if isinstance(i, slice):
            return [self[n] for n in range(*i.indices(len(self)))]
        i = int(i)
        if i < 0:
            i += len(self)
        kind, index, name = self._where
        # a slot this game does not have reads as nothing held or counted
        if i >= 900:
            return 0
        if not 0 <= i < len(self):
            raise IndexError(i)
        return _main(_e.get)(index, _find(kind, name)[0], i)

    def __setitem__(self, i, value):
        i = int(i)
        if i < 0:
            i += len(self)
        if i >= 900:
            return
        if not 0 <= i < len(self):
            raise IndexError(i)
        _write(*self._where, int(value), i)

    def __iter__(self):
        return iter(self[:])

    def __repr__(self):
        return f"IntArray({self[:]})"


class _Fixed:
    """Values that are not in the game: they read as given and cannot be changed."""
    def __init__(self, **values):
        self.__dict__.update(values)

    def __setattr__(self, name, value):
        raise AttributeError(f"{name} is not part of NOTQL")


class _View:
    _kind = None
    _extra = {}
    _index = 0

    def __getattr__(self, name):
        if name.startswith("__"):
            raise AttributeError(name)
        if name in self._extra:
            return self._extra[name]
        if _find(self._kind, name) is None:
            raise AttributeError(f"{type(self).__name__}.{name} is not part of NOTQL")
        return _read(self._kind, self._index, name)

    def __setattr__(self, name, value):
        if name.startswith("_"):
            object.__setattr__(self, name, value)
        elif isinstance(getattr(type(self), name, None), property):
            object.__setattr__(self, name, value)
        elif _find(self._kind, name) is None:
            raise AttributeError(f"{type(self).__name__}.{name} is not part of NOTQL")
        else:
            _write(self._kind, self._index, name, value)

    def __eq__(self, other):
        return type(self) is type(other) and self._index == other._index

    def __hash__(self):
        return hash((type(self), self._index))

    def __repr__(self):
        return f"{type(self).__name__}({self._index})"


class RoundStateView(_Fixed):
    pass


class Level(_View):
    _kind = _LEVEL
    _extra = {"match_forfeited": False, "num_ready_clients": 0, "num_ready_humans": 0, "map_is_training_map": False,
              "domination_points": (), "domination_point_count": 0, "race_point_count": 0}

    @property
    def round(self):
        number = self.atdRoundNumber or self.arenaRoundNumber
        live = self.arenaRoundLive or (self.atdRoundNumber and self.atdRoundNumber == self.atdRoundNumberStarted)
        state = 0 if not number else 3 if live else 1
        return RoundStateView(round=number, current=state, next=state, time_next=0, start_time=0, turn=0,
                              prev_round_winning_team=0, touch=False, capture=False)

    @property
    def round_state(self):
        return self.round.current


class EntityState(_View):
    _kind = _STATE


class EntityShared(_View):
    _kind = _SHARED


class Entity(_View):
    _kind = _ENTITY

    def __init__(self, number):
        number = int(number)
        if not 0 <= number < MAX_GENTITIES:
            raise ValueError(f"no entity {number}")
        self._index = number

    @property
    def number(self):
        return self._index

    @property
    def client(self):
        return GameClient(self._index) if self._index < _main(_e.server)()[1] else None

    @property
    def s(self):
        return _at(EntityState, self._index)

    @property
    def r(self):
        return _at(EntityShared, self._index)


def _at(cls, index):
    view = cls.__new__(cls)
    view._index = index
    return view


class PlayerStateView(_View):
    _kind = _PS


class Session(_View):
    _kind = _SESSION
    _extra = {"privileges": 0, "muted": 0, "spec_only": 0, "play_queue": 0}


class TeamState(_View):
    _kind = _PERS


class Persistant(_View):
    _kind = _PERS
    _extra = {"country": "", "ready": False}

    @property
    def team_state(self):
        return _at(TeamState, self._index)

    @property
    def steam_id(self):
        return _steam_id(self._index, _main(_e.client)(self._index))


class ExpandedStats(_Fixed):
    pass


class RaceInfo(_Fixed):
    pass


class GameClient(_View):
    _kind = _CLIENT

    def __init__(self, client_id):
        client_id = int(client_id)
        if not 0 <= client_id < _main(_e.server)()[1]:
            raise ValueError(f"no client {client_id}")
        self._index = client_id

    @property
    def id(self):
        return self._index

    @property
    def ps(self):
        return _at(PlayerStateView, self._index)

    @property
    def sess(self):
        return _at(Session, self._index)

    @property
    def pers(self):
        return _at(Persistant, self._index)

    @property
    def race(self):
        return RaceInfo(racing_active=False)

    @property
    def expanded_stats(self):
        score = player_stats(self._index)
        return ExpandedStats(num_kills=score.kills, num_deaths=score.deaths, total_damage_dealt=score.damage_dealt,
                             total_damage_taken=score.damage_taken)


Netchan = collections.namedtuple("Netchan", "qport")


class Client:
    """The server's record of a connection, as it was when an attribute is read."""
    def __init__(self, client_id):
        self._index = int(client_id)

    def _info(self):
        return _main(_e.client)(self._index) or (0, 0, 0, 0, 0, 0, 0, "", "", "")

    id = property(lambda self: self._index)
    state = property(lambda self: self._info()[0])
    ping = property(lambda self: self._info()[2])
    rate = property(lambda self: self._info()[3])
    port = property(lambda self: self._info()[4])
    name = property(lambda self: self._info()[7])
    address = property(lambda self: self._info()[8])
    ip = property(lambda self: self._info()[8].rpartition(":")[0] or self._info()[8])
    userinfo = property(lambda self: self._info()[9])
    steam_id = property(lambda self: _steam_id(self._index, self._info()))
    netchan = property(lambda self: Netchan(self._info()[5]))


class Cvar:
    def __init__(self, name):
        self._name = name
        if _main(_e.cvar)(name) is None:
            raise ValueError(f"no cvar {name}")

    def _info(self):
        return _main(_e.cvar)(self._name)

    name = property(lambda self: self._name)
    string = property(lambda self: self._info()[0], lambda self, value: self.set(value))
    reset_string = property(lambda self: self._info()[1])
    default_string = property(lambda self: self._info()[1])
    latched_string = property(lambda self: self._info()[2])
    flags = property(lambda self: self._info()[3])
    modified = property(lambda self: bool(self._info()[4]))
    modification_count = property(lambda self: self._info()[5])
    minimum_string = maximum_string = property(lambda self: None)

    @property
    def value(self):
        match = re.match(r"\s*[-+]?(\d+\.?\d*|\.\d+)", self.string)
        return float(match[0]) if match else 0.0

    @property
    def integer(self):
        return int(self.value)

    def set(self, value, force=False):
        set_cvar(self._name, value, 0, force)


class Item:
    def __init__(self, number):
        self._number = int(number)
        info = _main(_e.item)(self._number)
        if info is None:
            raise ValueError(f"no item {number}")
        self.classname, self.pickup_name, self.icon, self.quantity, self.gi_type, self.gi_tag = info

    number = property(lambda self: self._number)
    pickup_sound = property(lambda self: None)
    item_timer = property(lambda self: False)
    mask_gametype_render_skip = mask_gametype_force_spawn = property(lambda self: 0)


class MatchState(_Fixed):
    @property
    def unpause_time(self):
        return level.pauseResumeTime


class Server:
    state = property(lambda self: _main(_e.server)()[0])


class ServerStatic:
    initialized = property(lambda self: True)


level = Level()
server = Server()
server_static = ServerStatic()
class _NoTeamLocks(tuple):
    def __setitem__(self, index, value):
        raise NotImplementedError("team locks are not part of NOTQL")


match_state = MatchState(auto_action_state=0, pause_caller=-1, paused_by_server=False, team_locked=_NoTeamLocks((0, 0, 0, 0)),
                         timeouts_used=(0, 0, 0, 0))


# functions

def _text(value):
    return str(value).replace("\0", "")


def register_handler(event, handler):
    if handler is None:
        _handlers.pop(event, None)
    else:
        _handlers[event] = handler


@_main
def console_print(text):
    _e.print(_text(text) + "\n")


@_main
def console_command(cmd):
    """The engine's command, or one of the few Quake Live admin commands the package uses."""
    words = _text(cmd).split(None, 2)
    name = words[0].lower() if words else ""
    if name == "put" and len(words) == 3 and words[1].isdigit():
        _e.set_team(int(words[1]), words[2])
    elif name == "addscore" and len(words) == 3 and words[1].isdigit():
        scores = GameClient(int(words[1])).ps.persistant
        scores[PERS_ROUND_SCORE] += int(words[2])
    elif name == "addteamscore" and len(words) == 3 and words[1].lower()[:1] in ("r", "b"):
        team = TEAM_RED if words[1].lower()[0] == "r" else TEAM_BLUE
        level.team_scores[team] += int(words[2])
        _e.set_configstring(CS_SCORES1 if team == TEAM_RED else CS_SCORES2, str(level.team_scores[team]))
    else:
        _e.command(_text(cmd))


@_main
def add_console_command(name):
    _e.add_command(_text(name))


@_main
def client_command(client_id, cmd):
    info = _e.client(client_id)
    if info is None:
        return False
    # what a plugin makes a player say goes through the handlers, as a typed command does
    cmd = _client_command(client_id, _text(cmd))
    if cmd is False:
        return False
    _e.client_command(client_id, cmd)
    return True


@_main
def send_server_command(client_id, cmd):
    if client_id is not None and _e.client(client_id) is None:
        return False
    _e.server_command(-1 if client_id is None else client_id, _text(cmd))
    return True


@_main
def get_cvar(name):
    info = _e.cvar(name)
    if info is None:
        return None
    return _ql_gametype(info[0]) if name.lower() == "g_gametype" else info[0]


@_main
def cvar(name):
    return None if _e.cvar(name) is None else Cvar(name)


def cvars():
    return iter(())


@_main
def set_cvar(name, value, flags=0, force=False):
    old = _e.cvar(name)
    _e.cvar_set(name, _text(value), flags, force)
    new = _e.cvar(name)
    if "cvar_changed" in _handlers and old is not None and old[0] != new[0]:
        _handlers["cvar_changed"](name, old[0], new[0])
    return Cvar(name)


@_main
def set_cvar_limit(name, value, minimum, maximum, flags=0):
    _e.cvar_limit(name, _text(value), _text(minimum), _text(maximum), flags)


# Quake Live's number for each of NOTQL's gametypes (bg_public.h): plugins compare Quake Live's
_QL_GAMETYPES = (0, 1, 0, 3, 5, 6, 7, 8, 0, 11, 5, 4, 9, 2, 10, 12)


def _ql_gametype(value):
    try:
        return str(_QL_GAMETYPES[int(value)])
    except (ValueError, IndexError):
        return value


def _serverinfo(value):
    value = re.sub(r"(\\g_gametype\\)([^\\]*)", lambda m: m.group(1) + _ql_gametype(m.group(2)), value)
    # Quake Live's serverinfo names the factory and the team size; plugins read them from there
    for key in ("g_factory", "g_factoryTitle", "teamsize"):
        if value and f"\\{key}\\" not in value:
            info = _e.cvar(key)
            if info is not None and "\\" not in info[0] and '"' not in info[0]:
                value += f"\\{key}\\{info[0]}"
    return value


@_main
def get_configstring(index):
    value = _e.get_configstring(index)
    return _serverinfo(value) if index == CS_SERVERINFO else value


@_main
def set_configstring(index, value):
    if not _e.set_configstring(index, _text(value)) and index < 100000:
        raise ValueError(f"configstring {index} cannot be set")


@_main
def map_exists(name):
    """NOTQ3L's own: whether the server has maps/<name>.bsp. The package's map_info reads Quake
    Live's folders, which NOTQL does not use."""
    return _e.map_exists(_text(name))


@_main
def get_userinfo(client_id):
    info = _e.client(client_id)
    return None if info is None else info[9]


@_main
def kick(client_id, reason=None):
    if _e.client(client_id) is None:
        raise ValueError(f"no client {client_id}")
    _e.drop(client_id, "was kicked" if not reason else f"was kicked: {_text(reason)}")


def _steam_id(client_id, info):
    if info is None:
        return 0
    return 90071996842377216 + client_id if info[1] else info[6]


@_main
def player_info(client_id):
    info = _e.client(client_id)
    if info is None:
        return None
    team = _read(_SESSION, client_id, "sessionTeam") if info[0] > CS_CONNECTED and _e.server()[2] else TEAM_SPECTATOR
    return PlayerInfo((client_id, info[7], info[0], info[9], _steam_id(client_id, info), team, PRIV_NONE))


@_main
def players_info():
    return [player_info(n) for n in range(_e.server()[1])]


@_main
def player_state(client_id):
    if _e.client(client_id) is None or not _e.server()[2]:
        return None
    client, entity = GameClient(client_id), Entity(client_id)
    ps = client.ps
    stats, now = ps.stats, level.time
    held, ammo, until = stats[STAT_WEAPONS], ps.ammo, ps.powerups
    numbers = [globals()["WP_" + name] for name in _WEAPONS]
    holdable = Item(stats[STAT_HOLDABLE_ITEM]).classname if stats[STAT_HOLDABLE_ITEM] > 0 else None
    return PlayerState((
        entity.health > 0 and client.sess.sessionTeam != TEAM_SPECTATOR, ps.origin, ps.velocity, entity.health,
        stats[STAT_ARMOR], ps.speed, ps.gravity, client.noclip, ps.weapon,
        Weapons(bool(number < 32 and held >> number & 1) for number in numbers),
        Weapons(ammo[number] if number < len(ammo) else 0 for number in numbers),
        Powerups(max(0, until[number] - now) for number in
                 (PW_QUAD, PW_BATTLESUIT, PW_HASTE, PW_INVIS, PW_REGEN, PW_INVULNERABILITY)),
        None if holdable is None else holdable.removeprefix("holdable_"), Flight((0, 0, 0, 0)), False,
        Keys((False, False, False)), entity.flags, bool(entity.flags & FL_GODMODE), bool(entity.flags & FL_NOTARGET)))


@_main
def player_stats(client_id):
    if _e.client(client_id) is None or not _e.server()[2]:
        return None
    return PlayerStats(_e.stats(client_id))


@_main
def player_expanded_stats(client_id):
    stats = player_stats(client_id)
    if stats is None:
        return None
    pers = GameClient(client_id).pers
    nothing = Weapons([0] * 15)
    values = {name: nothing for name in PlayerExpandedStats._fields if name.startswith(("weapon_", "shots_"))}
    values.update(
        powerup_pickups=StatPowerups([0] * 16), holdable_pickups=StatHoldables([0] * 6), play_time=stats.time,
        kills=stats.kills, deaths=stats.deaths, damage_dealt=stats.damage_dealt, damage_taken=stats.damage_taken,
        suicides=_read(_PERS, client_id, "stats.suicides"), team_kills=_read(_PERS, client_id, "stats.teamKills"),
        mega_health_pickups=_read(_PERS, client_id, "stats.MH"), red_armor_pickups=_read(_PERS, client_id, "stats.RA"),
        yellow_armor_pickups=_read(_PERS, client_id, "stats.YA"), green_armor_pickups=_read(_PERS, client_id, "stats.GA"),
        captures=pers.captures, assists=pers.assists, defends=pers.defends)
    return PlayerExpandedStats(values.get(name, 0) for name in PlayerExpandedStats._fields)


def entities(inuse=True, etype=None, start=0, stop=None, classname=None):
    for number in range(start, level.num_entities if stop is None else min(stop, MAX_GENTITIES)):
        entity = Entity(number)
        if inuse and not entity.inuse:
            continue
        if etype is not None and entity.s.e_type != etype or classname is not None and entity.classname != classname:
            continue
        yield entity


def items():
    number = 1
    while _main(_e.item)(number) is not None:
        yield Item(number)
        number += 1


def _item_number(item):
    if isinstance(item, int):
        return item
    for known in items():
        if known.classname == item:
            return known.number
    raise ValueError(f"no item {item!r}")


@_main
def callvote(vote, display, time=30, caller_id=-1):
    _e.callvote(_text(vote), _text(display), int(time) * 1000)


force_vote = _main(_e.force_vote)
player_spawn = _main(_e.spawn)
slay_with_mod = _main(_e.kill)
drop_holdable = _main(_e.drop_holdable)
remove_entity = _main(_e.remove_entity)


@_main
def set_position(client_id, position):
    return _e.place(client_id, *position)


@_main
def add_event(entity_id, event, event_parm=0):
    _e.add_event(entity_id, event, event_parm)


@_main
def spawn_item(item_id, x, y, z):
    return _e.spawn_item(_item_number(item_id), x, y, z)


@_main
def remove_dropped_items():
    found = [entity.number for entity in entities(etype=ET_ITEM) if entity.flags & FL_DROPPED_ITEM]
    for number in found:
        _e.remove_entity(number)
    return bool(found)


def dev_print_items():
    for entity in entities(etype=ET_ITEM):
        console_print(f"{entity.number} {entity.classname}")


def demo_status(client_id):
    return DemoStatus((False, False, None))


def stream_status():
    return StreamStatus((False, False, "", "", 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, "", ()))


def reliable_status():
    return ReliableStatus((False, 0, 0, 0, 0, 0, 0, 0, 0, -1))


@_main
def force_weapon_respawn_time(respawn_time):
    if int(respawn_time) < 0:
        raise ValueError("respawn time needs to be an integer 0 or greater")
    for entity in entities(etype=ET_ITEM):
        if entity.classname.startswith("weapon_"):
            entity.wait = int(respawn_time)
    return True


def _absent(name):
    def call(*args, **kwargs):
        raise NotImplementedError(f"{name} is not part of NOTQL")
    call.__name__ = name
    return call


for _name in ("destroy_kamikaze_timers", "drop_item", "link_entity", "replace_items",
              "respawn_item", "spawn_entity", "start_demo", "start_stream", "stop_demo", "stop_stream", "unlink_entity"):
    globals()[_name] = _absent(_name)


# what the engine and the game report

_seen = {"vote": None, "warmup": None, "teams": {}, "objectives": {}, "ended": False, "info": {}, "new_game": None}


def _fire(event, *args):
    handler = _handlers.get(event)
    return None if handler is None else handler(*args)


def _words(text):
    return [quoted or plain for quoted, plain in re.findall(r'"([^"]*)"?|([^\s"]+)', text)]


def _client_command(client_id, cmd):
    result = _fire("client_command", client_id, cmd)
    if result is False:
        return False
    if isinstance(result, str):
        cmd = result
    words = _words(cmd)
    name = words[0].lower() if words else ""
    # as ConcatArgs joins it in the game: what follows the command, without the outer quotes
    rest = " ".join(words[1:])
    if name in ("say", "say_team") and rest:
        if _fire("chat", client_id, -1, SAY_ALL if name == "say" else SAY_TEAM, rest) is False:
            return False
    elif name == "tell" and len(words) > 2 and words[1].isdigit() and _e.client(int(words[1])) is not None:
        if _fire("chat", client_id, int(words[1]), SAY_TELL, " ".join(words[2:])) is False:
            return False
    elif name in ("callvote", "cv") and len(words) > 1:
        if _fire("vote_called", client_id, words[1], " ".join(words[2:])) is False:
            return False
    elif name == "team" and len(words) > 1:
        if _fire("team_switch_attempt", client_id, _read(_SESSION, client_id, "sessionTeam"), words[1]) is False:
            return False
    return cmd


def _on_new_game(restart):
    _load_fields()
    if "minqlxtended" not in sys.modules:
        _load_constants()
        package = importlib.import_module("minqlxtended")
        package.initialize()
        _e.add_command("pycmd")
    _seen.update(vote=None, warmup=None, teams={}, objectives={}, ended=False)
    if not restart:
        _seen["info"] = {}
    # A new map has no serverinfo until the server has run its first frames, and the package's
    # Game needs it: new_game waits for it.
    if _e.get_configstring(CS_SERVERINFO):
        _fire("new_game", restart)
    else:
        _seen["new_game"] = restart


def _watch_info():
    # the engine dispatches neither serverinfo nor systeminfo, so changes are found here
    for index in (CS_SERVERINFO, CS_SYSTEMINFO):
        value = get_configstring(index)
        if _seen["info"].get(index) != value:
            _seen["info"][index] = value
            _fire("set_configstring", index, value)


def _on_frame():
    _run_tasks()
    _watch_info()
    if _seen["new_game"] is not None and _seen["info"].get(CS_SERVERINFO):
        restart, _seen["new_game"] = _seen["new_game"], None
        _fire("new_game", restart)
    _fire("frame")

    vote = (level.voteString, level.voteYes, level.voteNo) if level.voteTime else None
    if vote and not _seen["vote"]:
        _fire("vote_started", -1, vote[0])
    elif _seen["vote"] and not vote:
        text, yes, no = _seen["vote"]
        _fire("vote_ended", level.voteExecuteTime > level.time, text, yes, no)
    _seen["vote"] = vote

    warmup, before = level.warmupTime, _seen["warmup"]
    if before is not None and warmup != before:
        if warmup > 0:
            _fire("game_countdown")
        elif warmup == 0:
            _fire("game_start")
        elif warmup < 0 and before == 0:
            _fire("game_end", True)
    elif before is None and warmup == 0 and not level.intermissiontime:
        _fire("game_start")
    _seen["warmup"] = warmup
    if level.intermissionQueued and not _seen["ended"]:
        _seen["ended"] = True
        _fire("game_end", False)

    # between maps the players' teams are those of the last one: wait for the new game
    for number in range(_e.server()[1] if _seen["new_game"] is None else 0):
        info = _e.client(number)
        if info is None or info[0] != CS_ACTIVE:
            _seen["teams"].pop(number, None)
            _seen["objectives"].pop(number, None)
            continue
        team = _read(_SESSION, number, "sessionTeam")
        old = _seen["teams"].get(number, team)
        _seen["teams"][number] = team
        if old != team:
            _fire("team_switch", number, old, team)
        counts = tuple(_read(_PERS, number, "teamState." + name) for name in
                       ("captures", "flagrecovery", "assists", "basedefense", "carrierdefense", "fragcarrier"))
        for kind, (was, now) in enumerate(zip(_seen["objectives"].get(number, counts), counts)):
            if now > was:
                _fire("objective", number, kind, now)
        _seen["objectives"][number] = counts


def _on_begin(client_id):
    info = _e.client(client_id)
    if info is not None and not info[1]:
        _fire("player_loaded", client_id)


def _on_connect(client_id, first, bot):
    if first:
        return _fire("player_connect", client_id, bool(bot))
    return None


def _on_round(state, number, winner, msec):
    if state == 0:
        _fire("round_countdown", number)
    elif state == 1:
        _fire("round_start", number)
    else:
        _fire("round_end", number, winner, msec)


_EVENTS = {
    "new_game": _on_new_game,
    "frame": _on_frame,
    "client_command": _client_command,
    "connect": _on_connect,
    "begin": _on_begin,
    "round": _on_round,
    "spawn_server": lambda: _fire("spawn_server"),
    "server_command": lambda client_id, text: _fire("server_command", client_id, text),
    "configstring": lambda index, value: _fire("set_configstring", index, value),
    "disconnect": lambda client_id: _fire("player_disconnect", client_id, ""),
    "console_command": lambda text: _fire("custom_command", text.removeprefix("pycmd ")),
    "console_print": lambda text: _fire("console_print", text),
    "spawn": lambda client_id: _fire("player_spawn", client_id),
    "death": lambda victim, killer, mod: _fire("player_death", victim, killer, mod),
    "pickup": lambda client_id, name: _fire("item_pickup", client_id, name),
}


def _hook(event, *args):
    handler = _EVENTS.get(event)
    if handler is None:
        return None
    try:
        return handler(*args)
    except Exception:
        traceback.print_exc()
        return None
