// MQ2Map.cpp : Defines the entry point for the DLL application.
//

// PLUGIN_API is only to be used for callbacks.  All existing callbacks at this time
// are shown below. Remove the ones your plugin does not use.  Always use Initialize
// and Shutdown for setup and cleanup, do NOT do it in DllMain.

#include "MQ2Map.h"
#include "multi_pet.h"


unsigned long bmMapRefresh=0;

DWORD HighlightColor=0xFF700070;

CHAR MapSpecialClickString[16][MAX_STRING]=
{
    "",// unused, will always target
    "",//SHIFT 
    "/maphide id %i",//CTRL
    "",//CTRL|SHIFT
    "/highlight id %i",//LALT 
    "",//LALT|SHIFT
    "",//LALT|CTRL
    "",//LALT|SHIFT|CTRL
    "",//RALT
    "",//RALT|SHIFT
    "",//RALT|CTRL
    "",//RALT|SHIFT|CTRL
    "",//RALT|LALT
    "",//RALT|LALT|SHIFT
    "",//RALT|LALT|CTRL
    "" //RALT|LALT|SHIFT|CTRL
};

CHAR MapNameString[MAX_STRING]={"%N"};
CHAR MapTargetNameString[MAX_STRING]={"%N"};
SEARCHSPAWN MapFilterCustom = {0};
MAPFILTER MapFilterOptions[] = {
    {"All",          FALSE,-1,          TRUE,MAPFILTER_Invalid,TRUE,  "Enables/disables map functions", 1},
    {"PC",           TRUE,0xFF00FF,   TRUE,MAPFILTER_All,TRUE,      "Displays PCs", 1},
    {"PCConColor",   FALSE,-1,         TRUE,MAPFILTER_PC,FALSE,      "Displays PCs in consider colors", 1},
    {"Group",        FALSE,0x0080C0,   TRUE,MAPFILTER_PC,FALSE,      "Displays group members in a specific color"},
   {"Mount", TRUE, 0x707070, TRUE, MAPFILTER_All, TRUE, "Displays mounts"},
   {"NPC", TRUE, 0x404040, TRUE, MAPFILTER_All, TRUE, "Displays NPCs", 1},
   {"NPCConColor", FALSE, -1, TRUE, MAPFILTER_NPC, FALSE, "Displays NPCs in consider colors", 1},
   {"Untargetable", TRUE, 0x404040, TRUE, MAPFILTER_All, TRUE, "Displays Untargetable NPCs"},
   {"Pet", TRUE, 0x707070, TRUE, MAPFILTER_All, TRUE, "Displays pets"},
   {"Corpse", FALSE, 0x00C000, TRUE, MAPFILTER_All, TRUE, "Displays corpses"},
   {"Chest", TRUE, 0xC08000, TRUE, MAPFILTER_All, TRUE, "Displays chestesses"},
   {"Trigger", TRUE, 0xC08000, TRUE, MAPFILTER_All, TRUE, "Displays hidden triggers"},
   {"Trap", TRUE, 0xC08000, TRUE, MAPFILTER_All, TRUE, "Displays hidden traps"},
   {"Timer", TRUE, 0xC08000, TRUE, MAPFILTER_All, TRUE, "Displays hidden timers"},
   {"Ground", TRUE, 0xC0C0C0, TRUE, MAPFILTER_All, TRUE, "Displays ground items"},
   {"Target", TRUE, 0xC00000, TRUE, MAPFILTER_All, FALSE, "Displays your target"},
   {"TargetLine", TRUE, 0x808080, TRUE, MAPFILTER_Target, FALSE,
    "Displays a line to your target"},
   {"TargetRadius", TRUE, 0x808080, FALSE, MAPFILTER_Target,
    FALSE, "Sets radius of a circle around your target to # (omit or set to 0 to disable)"},
   {"TargetMelee", TRUE, 0xFF8080, FALSE, MAPFILTER_Target, FALSE,
    "Draws a melee-range circle around your target"},
   {"Vector", TRUE, -1, TRUE, MAPFILTER_All, TRUE, "Displays heading vectors"},
   {"Custom", TRUE, -1, FALSE, MAPFILTER_All, TRUE, "Sets custom filter (omit to disable)"},
   {"CastRadius", TRUE, 0x808080, FALSE, MAPFILTER_All, FALSE,
    "Sets radius of casting circle to # (omit or set to 0 to disable)"},
    {"NormalLabels", TRUE,-1,             TRUE,MAPFILTER_Invalid,TRUE, "Toggles non-MQ2 label display"},
   {"Menu", TRUE, -1, TRUE, MAPFILTER_Invalid, FALSE,
    "Allows display of right-click context menu"},
   {"SpellRadius", TRUE, 0x00C000, FALSE, MAPFILTER_All, FALSE,
    "Sets radius of 2nd casting circle to # (omit or set to 0 to disable)"},
   {"Aura", TRUE, 0x404040, TRUE, MAPFILTER_All, TRUE, "Displays Auras"},
   {"Object", TRUE, 0x404040, TRUE, MAPFILTER_All, TRUE, "Displays inanimate objects"},
   {"Banner", TRUE, 0x404040, TRUE, MAPFILTER_All, TRUE, "Displays banners"},
   {"Campfire", TRUE, 0x404040, TRUE, MAPFILTER_All, TRUE, "Displays campfires"},
   {"PCCorpse", FALSE, 0x00C000, TRUE, MAPFILTER_All, TRUE,
    "Displays PC corpses, when corpse setting is on", 1},
   {"NPCCorpse", TRUE, 0x00C000, TRUE, MAPFILTER_All, TRUE,
    "Displays NPC corpses, when corpse setting is on"},
   {"Mercenary", TRUE, 0x404040, TRUE, MAPFILTER_All, TRUE, "Displays mercenaries"},
   {"Named", TRUE, 0x404040, TRUE, MAPFILTER_All, TRUE, "Displays named NPCs"},
   {"TargetPath", TRUE, -1, TRUE, MAPFILTER_Target, FALSE,
    "Draws EQ Path to selected target"},
    {NULL,           FALSE,-1,         FALSE,MAPFILTER_Invalid,FALSE,  NULL}
};


PCSIDLWNDVFTABLE CMyMapViewWnd__OldvfTable=0;
PCSIDLWNDVFTABLE MapViewMap_OldvfTable=0;
DWORD CMyMapViewWnd__OldDestructor=0;
DWORD CMyMapViewWnd__OldHandleRButtonDown=0;
DWORD CMyMapViewWnd__OldPostDraw=0;
DWORD MapViewMap__OldHandleRButtonDown=0;

// MacroQuest's mq2map installs eqlib::WindowOverride on this same MapViewMap. That
// patcher copies a full 4 KB vtable image (eqlib::detail::vtableBytesCopySize) out of
// whatever pointer sits in pMapViewMapVfTable. Our copies are only sizeof(CSIDLWNDVFTABLE)
// bytes of heap, so that copy walked ~3.7 KB past the allocation and faulted as soon as
// it crossed an uncommitted heap page (mq2map.dll+0x6f17e on the first UI reload).
// Give our copies a full 4 KB of backing store, and only hand the window back when the
// pointer is still ours: once MacroQuest swaps its own table in, that table belongs to
// MacroQuest and deleting it here is a double free.
static const size_t kVTableCopyBytes = 0x1000;

static PCSIDLWNDVFTABLE s_pvfTableCopy = NULL;
static PCSIDLWNDVFTABLE s_pMapViewMapVfTableCopy = NULL;

static PCSIDLWNDVFTABLE AllocVTableCopy(PCSIDLWNDVFTABLE src)
{
    BYTE* mem = new BYTE[kVTableCopyBytes];
    ZeroMemory(mem, kVTableCopyBytes);
    if (src)
        memcpy(mem, src, sizeof(CSIDLWNDVFTABLE));
    return reinterpret_cast<PCSIDLWNDVFTABLE>(mem);
}

static void FreeVTableCopy(PCSIDLWNDVFTABLE& p)
{
    if (p)
    {
        delete[] reinterpret_cast<BYTE*>(p);
        p = NULL;
    }
}

// Restores the client's copies if (and only if) the window still points at them, then
// releases them. The naked destructor stub calls this after building the ebp frame that
// the delete machinery expects.
static __declspec(noinline) void RestoreMapViewWndVtables()
{
    CMapViewWnd* pWnd = ppMapViewWnd ? (CMapViewWnd*)*ppMapViewWnd : NULL;
    if (pWnd)
    {
        if (s_pvfTableCopy && pWnd->pvfTable == s_pvfTableCopy)
            pWnd->pvfTable = CMyMapViewWnd__OldvfTable;

        PEQMAPWINDOW mwnd = (PEQMAPWINDOW)pWnd;
        if (s_pMapViewMapVfTableCopy && mwnd->pMapViewMapVfTable == s_pMapViewMapVfTableCopy)
            mwnd->pMapViewMapVfTable = MapViewMap_OldvfTable;
    }

    FreeVTableCopy(s_pvfTableCopy);
    FreeVTableCopy(s_pMapViewMapVfTableCopy);
    CMyMapViewWnd__OldvfTable = NULL;
    MapViewMap_OldvfTable = NULL;
}

DWORD __declspec(naked) CMyMapViewWnd__Destructor(const BOOL Deallocate)
{
    __asm {   
        push ecx;
		push edx;//maybe a compiler issue, but if we dont push edx as well here, we will crash on /loadskin... -eqmule Oct 23 2015
		push eax;//it doesnt really matter what the reason is, because it wont hurt pushing it in older compilers
	}			 //cause we pop it anyway at the bottom of this func...
				 //the important thing is that esp is the same both on entering this func and on exit...
				 //(and it is now)

    if (CMyMapViewWnd__OldvfTable && MapViewMap_OldvfTable) { 
        // make our own little stack frame here
        // operator delete assumes that it is there
        // it uses (unnecessarily) ebp-4
        __asm {
            push    ebp
                push    eax
                push    eax
                mov            ebp, esp
        }
		RestoreMapViewWndVtables();
        __asm {
            pop     eax
                pop     eax
                pop     ebp
        }
    }

    __asm {
        pop eax;
		pop edx;
        pop ecx;
        jmp [CMyMapViewWnd__OldDestructor];
    }
}

bool RButtonDown()
{
    if (pCurrentMapLabel)
    {
        return MapSelectTarget();
    }
    if (!IsOptionEnabled(MAPFILTER_ContextMenu))
        return false;
    return true;
}
//int MapViewMap::HandleRButtonDown(const CXPoint& point, UINT Flags) - should probably just change to this
int __declspec(naked) MapViewMap__HandleRButtonDown(CXPoint& point, unsigned __int32 flags)
{
    __asm {   
        push ecx;
        push eax;
    }
    if (RButtonDown())
    {
        __asm {
            pop eax;
            pop ecx;
            jmp [MapViewMap__OldHandleRButtonDown];
        };
    }
    else
    {
        __asm {
            pop eax;
            pop ecx;
            xor eax, eax;
            retn 8;
        }
    }
} 


VOID __declspec(naked) CMyMapViewWnd__PostDraw()
{
    __asm {

        push esi;
        mov esi, ecx;

        call [MapUpdate];
        call [MapAttach];

        mov ecx, esi;
        call [CMyMapViewWnd__OldPostDraw];
        push eax;

        call [MapDetach];
        pop eax;
        mov ecx, esi;
        pop esi;
        ret;
    };
}

class CMyMapViewWnd
{
public:
    DWORD Constructor_Trampoline(class CXWnd *);
    DWORD Constructor_Detour(class CXWnd *wnd)
    {
		DWORD Ret = Constructor_Trampoline(wnd);
        CMapViewWnd *pWnd=(CMapViewWnd*)this;
		PEQMAPWINDOW mwnd = (PEQMAPWINDOW)pWnd;
        PCSIDLWNDVFTABLE pvfTable = AllocVTableCopy(pWnd->pvfTable);
        PCSIDLWNDVFTABLE pMapViewMapVfTable = AllocVTableCopy(((PEQMAPWINDOW)pWnd)->pMapViewMapVfTable);

        s_pvfTableCopy = pvfTable;
        s_pMapViewMapVfTableCopy = pMapViewMapVfTable;

        CMyMapViewWnd__OldvfTable=pWnd->pvfTable;
        pWnd->pvfTable=pvfTable;
		MapViewMap_OldvfTable = mwnd->pMapViewMapVfTable;
		mwnd->pMapViewMapVfTable = pMapViewMapVfTable;
		CMyMapViewWnd__OldPostDraw = (DWORD)mwnd->pMapViewMapVfTable->PostDraw2;
        CMyMapViewWnd__OldDestructor=(DWORD)pWnd->pvfTable->vector_deleting_destructor;
        pWnd->pvfTable->vector_deleting_destructor=CMyMapViewWnd__Destructor;
		mwnd->pMapViewMapVfTable->PostDraw2 = CMyMapViewWnd__PostDraw;
		MapViewMap__OldHandleRButtonDown = (DWORD)mwnd->pMapViewMapVfTable->HandleRButtonDown;
		mwnd->pMapViewMapVfTable->HandleRButtonDown = MapViewMap__HandleRButtonDown;
        return Ret;
    }

    static void StealVFTable()
    {
        if (CMapViewWnd *pWnd=(CMapViewWnd*)pMapViewWnd)
        {
            PCSIDLWNDVFTABLE pvfTable = AllocVTableCopy(pWnd->pvfTable);
            PCSIDLWNDVFTABLE pMapViewMapVfTable = AllocVTableCopy(((PEQMAPWINDOW)pWnd)->pMapViewMapVfTable);

            s_pvfTableCopy = pvfTable;
            s_pMapViewMapVfTableCopy = pMapViewMapVfTable;

            CMyMapViewWnd__OldvfTable=pWnd->pvfTable;
            pWnd->pvfTable=pvfTable;
            MapViewMap_OldvfTable=((PEQMAPWINDOW)pWnd)->pMapViewMapVfTable;
            ((PEQMAPWINDOW)pWnd)->pMapViewMapVfTable=pMapViewMapVfTable;
            CMyMapViewWnd__OldPostDraw=(DWORD)((PEQMAPWINDOW)pWnd)->pMapViewMapVfTable->PostDraw2;
            CMyMapViewWnd__OldDestructor=(DWORD)pWnd->pvfTable->vector_deleting_destructor;
            pWnd->pvfTable->vector_deleting_destructor=CMyMapViewWnd__Destructor;
            ((PEQMAPWINDOW)pWnd)->pMapViewMapVfTable->PostDraw2=CMyMapViewWnd__PostDraw;
            MapViewMap__OldHandleRButtonDown=(DWORD)((PEQMAPWINDOW)pWnd)->pMapViewMapVfTable->HandleRButtonDown;
            ((PEQMAPWINDOW)pWnd)->pMapViewMapVfTable->HandleRButtonDown=MapViewMap__HandleRButtonDown;
        }
    }

    static void RestoreVFTable()
    {
        if (pMapViewWnd)
        {
            if (CMyMapViewWnd__OldvfTable && MapViewMap_OldvfTable) { 
                RestoreMapViewWndVtables();
            }
        }
    }
};

DETOUR_TRAMPOLINE_EMPTY(DWORD CMyMapViewWnd::Constructor_Trampoline(class CXWnd *)); 

bool Update=true;

#ifndef ISXEQ
// Called once, when the plugin is to initialize
EQLIB_API VOID InitializeMapPlugin(VOID)
{

    unsigned long i;
    CHAR szBuffer[MAX_STRING]={0};
    MapInit();

    // Do not use Custom, since the string isn't stored
    MapFilterOptions[MAPFILTER_Custom].Enabled = 0;
    MapFilterOptions[MAPFILTER_NPCConColor].Enabled = 1;
    MapFilterOptions[MAPFILTER_NPC].Enabled = 1;
    MapFilterOptions[MAPFILTER_PC].Enabled = 1;
    MapFilterOptions[MAPFILTER_PCConColor].Enabled = 1;
	MapFilterOptions[MAPFILTER_NormalLabels].Enabled = 1;
    EzDetour(CMapViewWnd__CMapViewWnd,&CMyMapViewWnd::Constructor_Detour,&CMyMapViewWnd::Constructor_Trampoline);
    CMyMapViewWnd::StealVFTable();
   // AddMQ2Data("MapSpawn",dataMapSpawn);
}

// Called once, when the plugin is to shutdown
PLUGIN_API VOID ShutdownMapPlugin(VOID)
{
    Update=false;
    RemoveDetour(CMapViewWnd__CMapViewWnd);

    MapClear();
    CMyMapViewWnd::RestoreVFTable();
}

// This is called each time a spawn is added to a zone (inserted into EQ's list of spawns),
// or for each existing spawn when a plugin first initializes
// NOTE: When you zone, these will come BEFORE OnZoned
PLUGIN_API VOID OnAddSpawn(PSPAWNINFO pNewSpawn)
{
	    // your toon's spawn id changes and it's no longer zero to start
	    // don't added it all
		if (pNewSpawn) {
			if (PCHARINFO pMe = GetCharInfo()) {
				if (Update && pNewSpawn->SpawnID != 0 && pMe->pSpawn != pNewSpawn) {
					//DebugSpewAlways("MQ2Map::OnAddSpawn(%s) = %d", pNewSpawn->Name, pNewSpawn->SpawnID);
	        AddSpawn(pNewSpawn);
	    }
	}
	}

    if (MultiPet* mp = MultiPet::GetInstance())
        mp->OnAddSpawn((void*)pNewSpawn);
}

// This is called each time a spawn is removed from a zone (removed from EQ's list of spawns).
// It is NOT called for each existing spawn when a plugin shuts down.
PLUGIN_API VOID OnRemoveSpawn(PSPAWNINFO pSpawn)
{
	//DebugSpewAlways("MQ2Map::OnRemoveSpawn(%s) = %d", pSpawn->Name, pSpawn->SpawnID);
	if (Update && pSpawn)
        RemoveSpawn(pSpawn);

    if (MultiPet* mp = MultiPet::GetInstance())
        mp->OnRemoveSpawn((void*)pSpawn);
}

PLUGIN_API VOID SetMapGameState(DWORD GameState)
{
    if (GameState==3)
    {
        MapClear();
    }
}

#endif
