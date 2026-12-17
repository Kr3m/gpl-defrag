#include "cg_local.h"
#include "cg_superhud_private.h"

/* Spectators element: requires server-side spectator tracking not available
 * in gpl-defrag. Element is disabled (returns NULL context). */

void* CG_SHUDElementSpectatorsCreate(const superhudConfig_t* config)
{
        (void)config;
        return NULL;
}

void CG_SHUDElementSpectatorsRoutine(void* context)
{
        (void)context;
}

void CG_SHUDElementSpectatorsDestroy(void* context)
{
        (void)context;
}
