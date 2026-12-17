#ifndef CG_SUPERHUD_PRIVATE_H
#define CG_SUPERHUD_PRIVATE_H

#include "cg_local.h"

/* Memory allocation.
 * Native .so: stdlib malloc/free.
 * QVM: no stdlib — use a bump pool defined in cg_superhud_private.c.
 *   The cgame module is reloaded on every map, so static variables start
 *   at zero each time; Z_Free is a no-op since pool memory is reclaimed
 *   automatically on the next module load. */
#ifdef Q3_VM
void *SHUD_PoolAlloc(int size);
#define Z_Malloc(size) SHUD_PoolAlloc(size)
#define Z_Free(ptr)    ((void)(ptr))
#else
#define Z_Malloc(size) malloc(size)
#define Z_Free(ptr)    free(ptr)
#endif

/* Missing q_shared macros */
#ifndef Vector4Set
#define Vector4Set(v,a,b,c,d) ((v)[0]=(a),(v)[1]=(b),(v)[2]=(c),(v)[3]=(d))
#endif
#ifndef Vector4Clear
#define Vector4Clear(v) Vector4Set(v,0,0,0,0)
#endif

/* Hash function used by the config parser dict */
int SHUD_GenerateHashValue(const char *fname, int size);
#define Com_GenerateHashValue(name, size) SHUD_GenerateHashValue(name, size)

/* Missing DS_ draw-string alignment flags */
#ifndef DS_HLEFT
#define DS_HLEFT      0         /* left is default */
#define DS_HCENTER    DS_CENTER  /* 0x8 */
#define DS_HRIGHT     DS_RIGHT   /* 0x10 */
#define DS_VTOP       0         /* vertical alignment not supported, ignore */
#define DS_VCENTER    0
#define DS_VBOTTOM    0
#endif

/* Missing Vector4 math macros */
#ifndef Vector4Subtract
#define Vector4Subtract(a,b,c) ((c)[0]=(a)[0]-(b)[0],(c)[1]=(a)[1]-(b)[1],(c)[2]=(a)[2]-(b)[2],(c)[3]=(a)[3]-(b)[3])
#endif
#ifndef Vector4MA
#define Vector4MA(v,s,b,o) ((o)[0]=(v)[0]+(s)*(b)[0],(o)[1]=(v)[1]+(s)*(b)[1],(o)[2]=(v)[2]+(s)*(b)[2],(o)[3]=(v)[3]+(s)*(b)[3])
#endif

/* Font stubs: gpl-defrag uses a single fixed font; index is always 0 */
int  SHUD_FontIndexFromName(const char *name);
void SHUD_FontSelect(int idx);
#define CG_FontIndexFromName(name) SHUD_FontIndexFromName(name)
#define CG_FontSelect(idx)         SHUD_FontSelect(idx)

#ifdef __cplusplus
extern "C" {
#endif

#define SUPERHUD_DEFAULT_FADEDELAY 1000.0

typedef enum
{
	SUPERHUD_ALIGNH_LEFT,
	SUPERHUD_ALIGNH_CENTER,
	SUPERHUD_ALIGNH_RIGHT,
} superhudAlignH_t;

typedef enum
{
	SUPERHUD_ALIGNV_TOP,
	SUPERHUD_ALIGNV_CENTER,
	SUPERHUD_ALIGNV_BOTTOM,
} superhudAlignV_t;

typedef enum
{
	SUPERHUD_COLOR_RGBA,
	SUPERHUD_COLOR_T,
	SUPERHUD_COLOR_E,
	SUPERHUD_COLOR_I,
} superhudColorType_t;

typedef struct
{
	superhudColorType_t type;
	vec4_t rgba;
} superhudColor_t;

typedef enum
{
	SUPERHUD_DIR_LEFT_TO_RIGHT,
	SUPERHUD_DIR_RIGHT_TO_LEFT,
	SUPERHUD_DIR_TOP_TO_BOTTOM,
	SUPERHUD_DIR_BOTTOM_TO_TOP,
} superhudDirection_t;

typedef enum
{
	SUPERHUD_ITTEAM_BLUE,
	SUPERHUD_ITTEAM_RED,
	SUPERHUD_ITTEAM_NEUTRAL,
	SUPERHUD_ITTEAM_OWN,
	SUPERHUD_ITTEAM_ENEMY,
} superhudItTeam_t;

typedef struct
{
	struct
	{
		superhudAlignH_t value;
		qboolean isSet;
	} alignH;
	struct
	{
		superhudAlignV_t value;
		qboolean isSet;
	} alignV;
	struct
	{
		vec4_t value;
		qboolean isSet;
	} angles;
	struct
	{
		superhudColor_t value;
		qboolean isSet;
	} bgcolor;
	struct
	{
		superhudColor_t value;
		qboolean isSet;
	} bgcolor2;
	struct
	{
		vec4_t value;
		qboolean isSet;
	} border;
	struct
	{
		superhudColor_t value;
		qboolean isSet;
	} borderColor;
	struct
	{
		superhudColor_t value;
		qboolean isSet;
	} borderColor2;
	struct
	{
		vec4_t value;
		qboolean isSet;
	} hlcolor;
	struct
	{
		superhudColor_t value;
		qboolean isSet;
	} color;
	struct
	{
		superhudColor_t value;
		qboolean isSet;
	} color2;
	struct
	{
		superhudDirection_t value;
		qboolean isSet;
	} direction;
	struct
	{
		qboolean isSet;
	} doublebar;
	struct
	{
		vec4_t value;
		qboolean isSet;
	} fade;
	struct
	{
		int value;
		qboolean isSet;
	} fadedelay;
	struct
	{
		qboolean isSet;
	} fill;
	struct
	{
		char value[MAX_QPATH];
		qboolean isSet;
	} font;
	struct
	{
		vec2_t value;
		qboolean isSet;
	} fontsize;
	struct
	{
		char value[MAX_QPATH];
		qboolean isSet;
	} image;
	struct
	{
		vec4_t value;
		qboolean isSet;
	} imagetc;
	struct
	{
		superhudItTeam_t value;
		qboolean isSet;
	} itTeam;
	struct
	{
		vec4_t value;
		qboolean isSet;
	} margins;
	struct
	{
		char value[MAX_QPATH];
		qboolean isSet;
	} model;
	struct
	{
		qboolean isSet;
	} monospace;
	struct
	{
		vec3_t value;
		qboolean isSet;
	} offset;
	struct
	{
		vec4_t value;
		qboolean isSet;
	} rect;
	struct
	{
		vec4_t value;
		qboolean isSet;
	} shadowColor;
	struct
	{
		int value;
		qboolean isSet;
	} style;
	struct
	{
		char value[MAX_QPATH];
		qboolean isSet;
	} text;
	struct
	{
		superhudAlignH_t value;
		qboolean isSet;
	} textAlign;
	struct
	{
		vec2_t value;
		qboolean isSet;
	} textOffset;
	struct
	{
		int value;
		qboolean isSet;
	} textStyle;
	struct
	{
		int value;
		qboolean isSet;
	} time;
	struct
	{
		int value;
		qboolean isSet;
	} visflags;
	struct
	{
		int value;
		qboolean isSet;
	} hlsize;
	struct
	{
		int value;
		qboolean isSet;
	} visiblity;
} superhudConfig_t;

typedef superhudConfig_t superhudElementDefault_t;

typedef enum
{
	SUPERHUD_ELEMENT_TYPE_DEFAULTS,
}
superhudElementType_t;

typedef struct
{
	union
	{
		superhudElementDefault_t def; //todo remove it, default have no content
	} value;
	superhudElementType_t type;
} superhudElementContent_t;

typedef struct configFileLine_s
{
	char* line;
	int size;
	int line_number;
	struct configFileLine_s* next;
} configFileLine_t;

typedef struct configFileInfo_s
{
	int pos; /* position in line */
	configFileLine_t* root;
	configFileLine_t* last_line;
} configFileInfo_t;

typedef enum
{
	SUPERHUD_CONFIG_OK,
	SUPERHUD_CONFIG_UNEXPECTED_CHARACTER,
	SUPERHUD_CONFIG_END_OF_FILE,
	SUPERHUD_CONFIG_END_OF_ELEMENT,
	SUPERHUD_CONFIG_WRONG_ELEMENT_NAME,
	SUPERHUD_CONFIG_WRONG_COMMAND_NAME,
	SUPERHUD_CONFIG_LOST_ELEMENT_BODY,
} superhudConfigParseStatus_t;

#define SE_IM         (1 << 0)  // 0x00000001
#define SE_IM_STR "im"
#define SE_TEAM_ONLY  (1 << 1)  // 0x00000002
#define SE_TEAM_ONLY_STR "teamonly"
#define SE_SPECT      (1 << 2)  // 0x00000004
#define SE_SPECT_STR      "spectator"
#define SE_DEAD       (1 << 3)  // 0x00000008
#define SE_DEAD_STR       "dead"
#define SE_DEMO_HIDE  (1 << 4)  // 0x00000010
#define SE_DEMO_HIDE_STR  "demohide"
#define SE_SCORES_HIDE  (1 << 5)  // 0x00000020
#define SE_SCORES_HIDE_STR  "scoreshide"
#define SE_KEY1_SHOW  (1 << 6)  // 0x00000040
#define SE_KEY1_SHOW_STR  "key1show"
#define SE_KEY2_SHOW  (1 << 7)  // 0x00000080
#define SE_KEY2_SHOW_STR  "key2show"
#define SE_KEY3_SHOW  (1 << 8)  // 0x00000100
#define SE_KEY3_SHOW_STR  "key3show"
#define SE_KEY4_SHOW  (1 << 9)  // 0x00000200
#define SE_KEY4_SHOW_STR  "key4show"
#define SE_SHOW_EMPTY  (1 << 10) // 0x00000400
#define SE_SHOW_EMPTY_STR  "showempty"
#define SE_GT_FFA 	(1 << 11) // 0x00000800
#define SE_GT_FFA_STR "gt_ffa"
#define SE_GT_TOURNEY   (1 << 12) // 0x00001000
#define SE_GT_TOURNEY_STR "gt_tourney"
#define SE_GT_TDM      (1 << 13) // 0x00002000
#define SE_GT_TDM_STR  "gt_tdm"
#define SE_GT_CTF       (1 << 14) // 0x00004000
#define SE_GT_CTF_STR   "gt_ctf"
#define SE_GT_FREEZETAG (1 << 15) // 0x00008000
#define SE_GT_FREEZETAG_STR "gt_freezetag"
#define SE_GT_CLANARENA (1 << 16) // 0x00010000
#define SE_GT_CLANARENA_STR "gt_clanarena"

#define SHUD_CHECK_SHOW_EMPTY(element) ( \
    ((element) != NULL) && \
    ((element)->config.visflags.isSet) && \
    (((element)->config.visflags.value & SE_SHOW_EMPTY) != 0) \
)

typedef struct superHUDConfigElement_s
{
	const char* name;
	int visibility;
	void* (*create)(const superhudConfig_t* config);
	void (*routine)(void* context);
	void (*destroy)(void* context);
	void* context;
	int order;
} superHUDConfigElement_t;

typedef struct superhudElementDictMember_s
{
	const superHUDConfigElement_t* element;
	struct superhudElementDictMember_s* next;
}
superhudElementDictMember_t;

typedef struct superhudElement_s
{
	superHUDConfigElement_t element;
	superhudConfig_t config;
	superhudElementContent_t content;
	struct superhudElement_s* next;
}
superhudElement_t;

typedef struct superHUDConfigCommand_s
{
	const char* name;
	superhudConfigParseStatus_t (*parse)(configFileInfo_t* finfo, superhudConfig_t* config);
	struct superHUDConfigCommand_s* next;
} superHUDConfigCommand_t;

typedef struct
{
	const superHUDConfigCommand_t* item;
	superhudConfigParseStatus_t status;
} superhudConfigParseCommand_t;

typedef struct
{
	const superHUDConfigElement_t* item;
	superhudConfigParseStatus_t status;
} superhudConfigParseElement_t;

#define SHUD_ELEMENT_INIT(E, CFG)                     \
    do{                                                 \
        E = Z_Malloc(sizeof(*E));                         \
        OSP_MEMORY_CHECK(E);                              \
        memset(E, 0, sizeof(*E));                         \
        memcpy(&E->config, CFG, sizeof(element->config)); \
    }while(0)

void CG_SHUDParserInit(void);
const superHUDConfigElement_t* CG_SHUDFindConfigElementItem(const char* name);
const superHUDConfigCommand_t* CG_SHUDFindConfigCommandItem(const char* name);

qboolean CG_SHUDFileInfoInit(configFileInfo_t* info, const char* fileContent);
void CG_SHUDFileInfoTeardown(configFileInfo_t* cfi);

qboolean CG_SHUDFileInfoGoToChar(configFileInfo_t* cfi, char to, qboolean next);
void CG_SHUDFileInfoSkipSpaces(configFileInfo_t* cfi);
qboolean CG_SHUDFileInfoSkipCommandEnd(configFileInfo_t* cfi);
const superhudConfigParseElement_t CG_SHUDFileInfoGetElementItem(configFileInfo_t* cfi);
const superhudConfigParseCommand_t CG_SHUDFileInfoGetCommandItem(configFileInfo_t* cfi);

void* CG_SHUDElementFPSCreate(const superhudConfig_t* config);
void CG_SHUDElementFPSRoutine(void* context);
void CG_SHUDElementFPSDestroy(void* context);

void* CG_SHUDElementSBHCCreate(const superhudConfig_t* config);
void CG_SHUDElementSBHCRoutine(void* context);
void CG_SHUDElementSBHCDestroy(void* context);

void* CG_SHUDElementSBHBCreate(const superhudConfig_t* config);
void CG_SHUDElementSBHBRoutine(void* context);
void CG_SHUDElementSBHBDestroy(void* context);

void* CG_SHUDElementSBHICreate(const superhudConfig_t* config);
void CG_SHUDElementSBHIRoutine(void* context);
void CG_SHUDElementSBHIDestroy(void* context);

void* CG_SHUDElementSBACCreate(const superhudConfig_t* config);
void CG_SHUDElementSBACRoutine(void* context);
void CG_SHUDElementSBACDestroy(void* context);

void* CG_SHUDElementSBABCreate(const superhudConfig_t* config);
void CG_SHUDElementSBABRoutine(void* context);
void CG_SHUDElementSBABDestroy(void* context);

void* CG_SHUDElementSBAICreate(const superhudConfig_t* config);
void CG_SHUDElementSBAIRoutine(void* context);
void CG_SHUDElementSBAIDestroy(void* context);

void* CG_SHUDElementSBAmBCreate(const superhudConfig_t* config);
void CG_SHUDElementSBAmBRoutine(void* context);
void CG_SHUDElementSBAmBDestroy(void* context);

void* CG_SHUDElementSBAmCCreate(const superhudConfig_t* config);
void CG_SHUDElementSBAmCRoutine(void* context);
void CG_SHUDElementSBAmCDestroy(void* context);

void* CG_SHUDElementSBAmICreate(const superhudConfig_t* config);
void CG_SHUDElementSBAmIRoutine(void* context);
void CG_SHUDElementSBAmIDestroy(void* context);

void* CG_SHUDElementVMWCreate(const superhudConfig_t* config);
void CG_SHUDElementVMWRoutine(void* context);
void CG_SHUDElementVMWDestroy(void* context);

void* CG_SHUDElementNGPCreate(const superhudConfig_t* config);
void CG_SHUDElementNGPRoutine(void* context);
void CG_SHUDElementNGPDestroy(void* context);

void* CG_SHUDElementNGCreate(const superhudConfig_t* config);
void CG_SHUDElementNGRoutine(void* context);
void CG_SHUDElementNGDestroy(void* context);

void* CG_SHUDElementDecorCreate(const superhudConfig_t* config);
void CG_SHUDElementDecorRoutine(void* context);
void CG_SHUDElementDecorDestroy(void* context);

void* CG_SHUDElementPlayerSpeedCreate(const superhudConfig_t* config);
void CG_SHUDElementPlayerSpeedRoutine(void* context);
void CG_SHUDElementPlayerSpeedDestroy(void* context);

void* CG_SHUDElementLocalTimeCreate(const superhudConfig_t* config);
void* CG_SHUDElementLocalDateCreate(const superhudConfig_t* config);
void CG_SHUDElementLocalTimeRoutine(void* context);
void CG_SHUDElementLocalTimeDestroy(void* context);

void* CG_SHUDElementChat1Create(const superhudConfig_t* config);
void* CG_SHUDElementChat2Create(const superhudConfig_t* config);
void* CG_SHUDElementChat3Create(const superhudConfig_t* config);
void* CG_SHUDElementChat4Create(const superhudConfig_t* config);
void* CG_SHUDElementChat5Create(const superhudConfig_t* config);
void* CG_SHUDElementChat6Create(const superhudConfig_t* config);
void* CG_SHUDElementChat7Create(const superhudConfig_t* config);
void* CG_SHUDElementChat8Create(const superhudConfig_t* config);
void* CG_SHUDElementChat9Create(const superhudConfig_t* config);
void* CG_SHUDElementChat10Create(const superhudConfig_t* config);
void* CG_SHUDElementChat11Create(const superhudConfig_t* config);
void* CG_SHUDElementChat12Create(const superhudConfig_t* config);
void* CG_SHUDElementChat13Create(const superhudConfig_t* config);
void* CG_SHUDElementChat14Create(const superhudConfig_t* config);
void* CG_SHUDElementChat15Create(const superhudConfig_t* config);
void* CG_SHUDElementChat16Create(const superhudConfig_t* config);
void CG_SHUDElementChatRoutine(void* context);
void CG_SHUDElementChatDestroy(void* context);

void* CG_SHUDElementSpecMessageCreate(const superhudConfig_t* config);
void CG_SHUDElementSpecMessageRoutine(void* context);
void CG_SHUDElementSpecMessageDestroy(void* context);

void* CG_SHUDElementSpectatorsCreate(const superhudConfig_t* config);
void CG_SHUDElementSpectatorsRoutine(void* context);
void CG_SHUDElementSpectatorsDestroy(void* context);

void* CG_SHUDElementFollowMessageCreate(const superhudConfig_t* config);
void CG_SHUDElementFollowMessageRoutine(void* context);
void CG_SHUDElementFollowMessageDestroy(void* context);

void* CG_SHUDElementGameTimeCreate(const superhudConfig_t* config);
void CG_SHUDElementGameTimeRoutine(void* context);
void CG_SHUDElementGameTimeDestroy(void* context);

void* CG_SHUDElementItemPickupCreate(const superhudConfig_t* config);
void CG_SHUDElementItemPickupRoutine(void* context);
void CG_SHUDElementItemPickupDestroy(void* context);

void* CG_SHUDElementItemPickupIconCreate(const superhudConfig_t* config);
void CG_SHUDElementItemPickupIconRoutine(void* context);
void CG_SHUDElementItemPickupIconDestroy(void* context);

void* CG_SHUDElementPlayerNameCreate(const superhudConfig_t* config);
void CG_SHUDElementPlayerNameRoutine(void* context);
void CG_SHUDElementPlayerNameDestroy(void* context);

#define SUPERHUD_UPDATE_TIME 50

void* CG_SHUDElementWeaponListCreate(const superhudConfig_t* config);
void CG_SHUDElementWeaponListRoutine(void* context);
void CG_SHUDElementWeaponListDestroy(void* context);

void* CG_SHUDElementGridCreate(const superhudConfig_t* config);

void* CG_SHUDElementDefragTimerCreate(const superhudConfig_t* config);
void CG_SHUDElementDefragTimerRoutine(void* context);
void CG_SHUDElementDefragTimerDestroy(void* context);

void* CG_SHUDElementDefragTimerBestCreate(const superhudConfig_t* config);
void CG_SHUDElementDefragTimerBestRoutine(void* context);
void CG_SHUDElementDefragTimerBestDestroy(void* context);
void CG_SHUDElementGridRoutine(void* context);
void CG_SHUDElementGridDestroy(void* context);

/*
 * cg_superhud_util.c
 */
typedef union
{
	struct
	{
		float x;
		float y;
		float w;
		float h;
	} named;
	vec4_t arr;
} superhudCoord_t;

typedef struct
{
	superhudCoord_t coord;
	int flags;
	vec4_t color_origin;
	vec4_t color;
	vec4_t shadowColor;
	vec4_t background;
	vec4_t border;
	vec4_t borderColor;
	int width;
	int fontIndex;
	const char* text;
} superhudTextContext_t;

typedef struct
{
	superhudCoord_t coord;
	superhudCoord_t coordPicture;
	qhandle_t image;
	vec4_t color;
	vec4_t color_origin;
} superhudDrawContext_t;

typedef struct
{
	superhudDirection_t direction;
	float max; // maximum coord for bar
	float koeff; //multiplier
	vec4_t bar[2]; // coord of two bars
	vec4_t color_top; // color of bar
	vec4_t color2_top; // color of top bar of doublebar
	vec4_t color_back; // color of background
	qboolean two_bars; // one or two bars
} superhudBarContext_t;

#define OSPHUD_TEAMOVERLAY_STR_SIZE 128
typedef struct
{
	int powerupOffsetChar;
	int powerupLenChar;
	float powerupOffsetPix;
	float powerupLenPix;

	int nameOffsetChar;
	int nameLenChar;
	float nameOffsetPix;
	float nameLenPix;

	int healthAndArmorOffsetChar;
	int healthAndArmorLenChar;
	float healthAndArmorOffsetPix;
	float healthAndArmorLenPix;

	int weaponOffsetChar;
	int weaponLenChar;
	float weaponOffsetPix;
	float weaponLenPix;

	int locationOffsetChar;
	int locationLenChar;
	float locationOffsetPix;
	float locationLenPix;

	int overlayWidthChar;
	float overlayWidthPix;
} shudTeamOverlay_t;

void CG_SHUDBarMakeContext(const superhudConfig_t* in, superhudBarContext_t* out, float max);
void CG_SHUDTextMakeContext(const superhudConfig_t* in, superhudTextContext_t* out);
void CG_SHUDDrawStretchPic(superhudCoord_t coord, const superhudCoord_t coordPicture, const float* color, qhandle_t shader);
void CG_SHUDDrawMakeContext(const superhudConfig_t* cfg, superhudDrawContext_t* out);

void CG_SHUDTextPrint(const superhudConfig_t* cfg, superhudTextContext_t* pos);
void CG_SHUDTextPrintNew(const superhudConfig_t* cfg, superhudTextContext_t* pos, qboolean colorOverride);
void CG_SHUDDrawStretchPicCtx(const superhudConfig_t* cfg, superhudDrawContext_t* out);
void CG_SHUDBarPrint(const superhudConfig_t* cfg, superhudBarContext_t* ctx, float value);
qboolean CG_SHUDFill(const superhudConfig_t* cfg);

team_t CG_SHUDGetOurActiveTeam(void);
qboolean CG_SHUDGetFadeColor(const vec4_t from_color, vec4_t out, const superhudConfig_t* cfg, int startTime);
void CG_SHUDFillWithColor(const superhudCoord_t* coord, const float* color);
void CG_SHUDElementCompileTeamOverlayConfig(int fontWidth, shudTeamOverlay_t* configOut);
void CG_SHUDConfigPickBgColor(const superhudConfig_t* config, float* color, qboolean alphaOverride);


typedef struct
{
	char message[MAX_SAY_TEXT];
	int time;
} superhudChatEntry_t;

typedef struct
{
	int time;
	int attacker;
	int target;
	int attackerTeam;
	int targetTeam;
	int mod;
	qboolean unfrozen;
	struct
	{
		qboolean isInitialized;
		qhandle_t iconShader;
		vec4_t attackerColor;
		vec4_t targetColor;
		char attackerName[MAX_QPATH];
		char targetName[MAX_QPATH];
		int maxVisibleChars;
		float baseX;
		float attackerWidth;
		float targetWidth;
		float spacing;
		int maxNameLenPix;
	} runtime;
} superhudObituariesEntry_t;

#define SHUD_MAX_OBITUARIES_LINES 8
#define SHUD_MAX_CHAT_LINES 16
#define SHUD_MAX_POWERUPS 8

typedef struct
{
	struct
	{
		int time;
		char message[256];
	} fragmessage;
	struct
	{
		int time;
		char message[256];
	} rankmessage;
	struct
	{
		superhudChatEntry_t line[SHUD_MAX_CHAT_LINES];
		unsigned int index;
	} chat;
	struct superhudPowerupsCache_t
	{
		struct superhudPowerupElement_t
		{
			int time;
			int powerup;
			qboolean isHoldable;
		} element[SHUD_MAX_POWERUPS];
		int numberOfActive;
		int lastUpdateTime;
	} powerupsCache;
} superhudGlobalContext_t;

superhudGlobalContext_t* CG_SHUDGetContext(void);
void CG_SHUDAvailableElementsInit(void);
const superHUDConfigElement_t* CG_SHUDAvailableElementsGet(void);

int CG_SHUDGetAmmo(int wpi);

void CG_SHUDFillAndFrameForText(superhudConfig_t* cfg, superhudTextContext_t* ctx);
qboolean CG_SHUDDrawBorder(const superhudConfig_t* cfg);
void CG_SHUDConfigPickBorderColor(const superhudConfig_t* config, float* color, qboolean alphaOverride);
void CG_SHUDDrawBorderDirect(const superhudCoord_t* coord, const vec4_t border, const vec4_t borderColor);
float CG_SHUDDrawStringLenPix(const char* str, float charWidth, int flags, int padding);

#ifdef __cplusplus
}
#endif

#endif
