#include "cg_superhud_private.h"

#ifdef Q3_VM
/* Bump pool for QVM builds. 64 KB is ample for one full HUD load:
 * file content + parser temporaries + element list nodes + element
 * contexts all fit comfortably within this budget. */
#define SHUD_POOL_SIZE (512 * 1024)
static char g_shud_pool[SHUD_POOL_SIZE];
static int  g_shud_pool_used;   /* zero-initialised by C standard */
void *SHUD_PoolAlloc(int size) {
    void *p;
    size = (size + 3) & ~3;
    if (g_shud_pool_used + size > SHUD_POOL_SIZE) { return NULL; }
    p = g_shud_pool + g_shud_pool_used;
    g_shud_pool_used += size;
    return p;
}
#endif

int SHUD_GenerateHashValue(const char *fname, int size) {
    int i = 0;
    int hash = 0;
    while (fname[i] != '\0') {
        char letter = (char)tolower((unsigned char)fname[i]);
        if (letter == '.') break;
        if (letter == '\\') letter = '/';
        hash += (int)(letter) * (i + 119);
        i++;
    }
    hash = (hash ^ (hash >> 10) ^ (hash >> 20));
    hash &= (size - 1);
    return hash;
}

int SHUD_FontIndexFromName(const char *name) { (void)name; return 0; }
void SHUD_FontSelect(int idx) { (void)idx; }

static superhudGlobalContext_t superhudGlobalContext;

static superHUDConfigElement_t superHUDConfigItemElements[] =
{
	{ "!default", 0, },
	{ "defragtimer", SE_IM | SE_DEAD, CG_SHUDElementDefragTimerCreate, CG_SHUDElementDefragTimerRoutine, CG_SHUDElementDefragTimerDestroy },
	{ "defragtimer_best", SE_IM | SE_SPECT | SE_DEAD, CG_SHUDElementDefragTimerBestCreate, CG_SHUDElementDefragTimerBestRoutine, CG_SHUDElementDefragTimerBestDestroy },
	{ "fps", SE_IM | SE_SPECT | SE_DEAD, CG_SHUDElementFPSCreate, CG_SHUDElementFPSRoutine, CG_SHUDElementFPSDestroy },
	{ "followmessage", 0, CG_SHUDElementFollowMessageCreate, CG_SHUDElementFollowMessageRoutine, CG_SHUDElementFollowMessageDestroy },
	{ "gametime", SE_IM | SE_SPECT | SE_DEAD, CG_SHUDElementGameTimeCreate, CG_SHUDElementGameTimeRoutine, CG_SHUDElementGameTimeDestroy },
	{ "grid", 0, CG_SHUDElementGridCreate, CG_SHUDElementGridRoutine, CG_SHUDElementGridDestroy },
	{ "itempickup", 0, CG_SHUDElementItemPickupCreate, CG_SHUDElementItemPickupRoutine, CG_SHUDElementItemPickupDestroy },
	{ "itempickupicon", 0, CG_SHUDElementItemPickupIconCreate, CG_SHUDElementItemPickupIconRoutine, CG_SHUDElementItemPickupIconDestroy },
	{ "localtime", SE_IM | SE_SPECT | SE_DEAD, CG_SHUDElementLocalTimeCreate, CG_SHUDElementLocalTimeRoutine, CG_SHUDElementLocalTimeDestroy },
	{ "localdate", SE_IM | SE_SPECT | SE_DEAD, CG_SHUDElementLocalDateCreate, CG_SHUDElementLocalTimeRoutine, CG_SHUDElementLocalTimeDestroy },
	{ "netgraph", SE_IM | SE_SPECT | SE_DEAD | SE_DEMO_HIDE, CG_SHUDElementNGCreate, CG_SHUDElementNGRoutine, CG_SHUDElementNGDestroy },
	{ "netgraphping", SE_IM | SE_SPECT | SE_DEAD | SE_DEMO_HIDE, CG_SHUDElementNGPCreate, CG_SHUDElementNGPRoutine, CG_SHUDElementNGPDestroy },
	{ "playerspeed", 0, CG_SHUDElementPlayerSpeedCreate, CG_SHUDElementPlayerSpeedRoutine, CG_SHUDElementPlayerSpeedDestroy },
	{ "player_name", 0, CG_SHUDElementPlayerNameCreate, CG_SHUDElementPlayerNameRoutine, CG_SHUDElementPlayerNameDestroy },
	{ "chat1", SE_IM | SE_SPECT | SE_DEAD, CG_SHUDElementChat1Create, CG_SHUDElementChatRoutine, CG_SHUDElementChatDestroy },
	{ "chat2", SE_IM | SE_SPECT | SE_DEAD, CG_SHUDElementChat2Create, CG_SHUDElementChatRoutine, CG_SHUDElementChatDestroy },
	{ "chat3", SE_IM | SE_SPECT | SE_DEAD, CG_SHUDElementChat3Create, CG_SHUDElementChatRoutine, CG_SHUDElementChatDestroy },
	{ "chat4", SE_IM | SE_SPECT | SE_DEAD, CG_SHUDElementChat4Create, CG_SHUDElementChatRoutine, CG_SHUDElementChatDestroy },
	{ "chat5", SE_IM | SE_SPECT | SE_DEAD, CG_SHUDElementChat5Create, CG_SHUDElementChatRoutine, CG_SHUDElementChatDestroy },
	{ "chat6", SE_IM | SE_SPECT | SE_DEAD, CG_SHUDElementChat6Create, CG_SHUDElementChatRoutine, CG_SHUDElementChatDestroy },
	{ "chat7", SE_IM | SE_SPECT | SE_DEAD, CG_SHUDElementChat7Create, CG_SHUDElementChatRoutine, CG_SHUDElementChatDestroy },
	{ "chat8", SE_IM | SE_SPECT | SE_DEAD, CG_SHUDElementChat8Create, CG_SHUDElementChatRoutine, CG_SHUDElementChatDestroy },
	{ "chat9", SE_IM | SE_SPECT | SE_DEAD, CG_SHUDElementChat9Create, CG_SHUDElementChatRoutine, CG_SHUDElementChatDestroy },
	{ "chat10", SE_IM | SE_SPECT | SE_DEAD, CG_SHUDElementChat10Create, CG_SHUDElementChatRoutine, CG_SHUDElementChatDestroy },
	{ "chat11", SE_IM | SE_SPECT | SE_DEAD, CG_SHUDElementChat11Create, CG_SHUDElementChatRoutine, CG_SHUDElementChatDestroy },
	{ "chat12", SE_IM | SE_SPECT | SE_DEAD, CG_SHUDElementChat12Create, CG_SHUDElementChatRoutine, CG_SHUDElementChatDestroy },
	{ "chat13", SE_IM | SE_SPECT | SE_DEAD, CG_SHUDElementChat13Create, CG_SHUDElementChatRoutine, CG_SHUDElementChatDestroy },
	{ "chat14", SE_IM | SE_SPECT | SE_DEAD, CG_SHUDElementChat14Create, CG_SHUDElementChatRoutine, CG_SHUDElementChatDestroy },
	{ "chat15", SE_IM | SE_SPECT | SE_DEAD, CG_SHUDElementChat15Create, CG_SHUDElementChatRoutine, CG_SHUDElementChatDestroy },
	{ "chat16", SE_IM | SE_SPECT | SE_DEAD, CG_SHUDElementChat16Create, CG_SHUDElementChatRoutine, CG_SHUDElementChatDestroy },
	{ "specmessage", SE_SPECT, CG_SHUDElementSpecMessageCreate, CG_SHUDElementSpecMessageRoutine, CG_SHUDElementSpecMessageDestroy },
	{ "spectators", SE_IM, CG_SHUDElementSpectatorsCreate, CG_SHUDElementSpectatorsRoutine, CG_SHUDElementSpectatorsDestroy },
	{ "statusbar_ammobar", 0, CG_SHUDElementSBAmBCreate, CG_SHUDElementSBAmBRoutine, CG_SHUDElementSBAmBDestroy },
	{ "statusbar_ammoicon", 0, CG_SHUDElementSBAmICreate, CG_SHUDElementSBAmIRoutine, CG_SHUDElementSBAmIDestroy },
	{ "statusbar_ammocount", 0, CG_SHUDElementSBAmCCreate, CG_SHUDElementSBAmCRoutine, CG_SHUDElementSBAmCDestroy },
	{ "statusbar_healthbar", 0, CG_SHUDElementSBHBCreate, CG_SHUDElementSBHBRoutine, CG_SHUDElementSBHBDestroy },
	{ "statusbar_healthicon", 0, CG_SHUDElementSBHICreate, CG_SHUDElementSBHIRoutine, CG_SHUDElementSBHIDestroy },
	{ "statusbar_healthcount", 0, CG_SHUDElementSBHCCreate, CG_SHUDElementSBHCRoutine, CG_SHUDElementSBHCDestroy },
	{ "statusbar_armorbar", 0, CG_SHUDElementSBABCreate, CG_SHUDElementSBABRoutine, CG_SHUDElementSBABDestroy },
	{ "statusbar_armoricon", 0, CG_SHUDElementSBAICreate, CG_SHUDElementSBAIRoutine, CG_SHUDElementSBAIDestroy },
	{ "statusbar_armorcount", 0, CG_SHUDElementSBACCreate, CG_SHUDElementSBACRoutine, CG_SHUDElementSBACDestroy },
	{ "votemessageworld", SE_IM | SE_SPECT | SE_DEAD, CG_SHUDElementVMWCreate, CG_SHUDElementVMWRoutine, CG_SHUDElementVMWDestroy },
	{ "weaponlist", 0, CG_SHUDElementWeaponListCreate, CG_SHUDElementWeaponListRoutine, CG_SHUDElementWeaponListDestroy },
	{ "predecorate", 0, CG_SHUDElementDecorCreate, CG_SHUDElementDecorRoutine, CG_SHUDElementDecorDestroy },
	{ "postdecorate", 0, CG_SHUDElementDecorCreate, CG_SHUDElementDecorRoutine, CG_SHUDElementDecorDestroy },
	{ NULL },
};

void CG_SHUDAvailableElementsInit(void)
{
	int i = 0;

	while (superHUDConfigItemElements[i].name)
	{
		superHUDConfigItemElements[i].order = i;
		++i;
	}
}

const superHUDConfigElement_t* CG_SHUDAvailableElementsGet(void)
{
	return &superHUDConfigItemElements[0];
}

superhudGlobalContext_t* CG_SHUDGetContext(void)
{
	return &superhudGlobalContext;
}
