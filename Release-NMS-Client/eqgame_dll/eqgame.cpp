#include "..\Detours\inc\detours.h"
#include "MQ2Main.h"
#include "core_init.h"
#include "d3d9.h"
#include "dinput8.h"
#include "eqmac.h"
#include "eqmac_functions.h"
#include "multi_pet.h"
#include "pet_window.h"
#include "xorstr.h"
#include "waypoint_window.h"
#include "loot_window.h"
#include "who_multiclass.h"
#include "nms_window.h"
#include "core_log.h"


#include <Psapi.h>
#include <Windows.h>
#include <dinput.h>
#include <intrin.h>
#include <list>
#include <map>
#include <set>
#include <stdio.h>
#include <string.h>
#include <tlhelp32.h>
#include <vector>

#include "nms_lon_link.h"

static MultiPet g_multiPet;
static PetWindow g_petWindow;
static WhoMulticlass g_whoMulticlass;

// CAuth deferred handshake globals
uint32_t g_cauth_bitmask = 0;
bool            g_cauth_sent    = false;
static volatile DWORD *g_zone_udp_con = nullptr; // real UdpConnection* captured from Send hook

// Drop the cached zone connection. Must be called whenever the client leaves a
// zone or changes game state: the old UdpConnection is freed during zoning and
// sending on the stale pointer faults inside UdpConnection::Send's critical
// section (observed on 2027-01-02 during an inter-zone transition).
void NMS_InvalidateZoneUdpConnection() {
    g_zone_udp_con = nullptr;
}

// Deferred CAuth handshake (defined below; invoked from the live UdpSend hook).
void FireCAuthHandshake();



extern "C" {
__declspec(dllexport) DWORD NvOptimusEnablement = 0x00000001;
}
extern "C" {
__declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;
}

extern bool was_background;
extern void LoadIniSettings();
extern HMODULE heqwMod;
HANDLE myproc = 0;
bool title_set = false;
bool first_maximize = true;
bool can_fullscreen = false;

bool is_digits(const std::string &str) {
  return str.find_first_not_of("0123456789") == std::string::npos;
}

bool ResolutionStored = false;
DWORD resx = 0;
DWORD resy = 0;
DWORD bpp = 0;
DWORD refresh = 0;
HMODULE eqmain_dll = 0;
BOOL bExeChecksumrequested = 0;
BOOL g_mouseWheelZoomIsEnabled = true;
unsigned int g_buffWindowTimersFontSize = 3;
bool has_focus = true;
WINDOWINFO stored_window_info;
WINDOWPLACEMENT g_wpPrev = {sizeof(g_wpPrev)};
bool start_fullscreen = false;
bool in_full_screen = false;
bool startup = true;
POINT posPoint;
DWORD o_MouseEvents = 0x0055B3B9;
DWORD o_MouseCenter = 0x0055B722;

typedef signed int(__cdecl *ProcessGameEvents_t)();
ProcessGameEvents_t return_ProcessGameEvents;
ProcessGameEvents_t return_ProcessMouseEvent;
ProcessGameEvents_t return_SetMouseCenter;

DWORD d3ddev = 0;
DWORD eqgfxMod = 0;
BOOL bWindowedMode = true;

#define DLL_VERSION_NUMBER (uint64_t)140

typedef struct _detourinfo {
  DWORD_PTR tramp;
  DWORD_PTR detour;
} detourinfo;
std::map<DWORD, _detourinfo> ourdetours;

#define FUNCTION_AT_ADDRESS(function, offset)                                  \
  __declspec(naked) function {                                                 \
    __asm {mov eax, offset}                                                      \
    ;                                                                          \
    __asm {jmp eax}                                                             \
    ;                                                                          \
  }

#define EQ_FUNCTION_flush_mouse 0x0055B5B9
#ifdef EQ_FUNCTION_flush_mouse
FUNCTION_AT_ADDRESS(signed int EQ_flush_mouse(), EQ_FUNCTION_flush_mouse);
#endif

void PatchA(LPVOID address, const void *dwValue, SIZE_T dwBytes) {
  unsigned long oldProtect;
  VirtualProtect((void *)address, dwBytes, PAGE_EXECUTE_READWRITE, &oldProtect);
  FlushInstructionCache(GetCurrentProcess(), (void *)address, dwBytes);
  memcpy((void *)address, dwValue, dwBytes);
  VirtualProtect((void *)address, dwBytes, oldProtect, &oldProtect);
}

// --- Evolution tab enumeration patch -------------------------------------
// The Evolution tab populate (sub_692050) iterates client item-array
// indices 0..22 (worn slots) only, so loose evolving items - including
// lineage augs sitting in bags or main inventory - never appear in the tab
// and players have no visible marker for them. The populate's loop tail is
//
//   0x6922AC  83 FD 16        cmp ebp, 16h
//   0x6922AF  0F 8E rel32     jle loop_head (0x6920C0)
//
// This patch redirects the jle into a cave that compares the index against
// a wider bound before falling through to the loop-exit path. Out-of-range
// indices return null from the item accessor (it bounds-checks against the
// array size) and are skipped by the populate's own null check. Socketed
// augments are sub-items of their worn parent, not array entries - they
// accrue and evolve server-side regardless of this listing.
// Static VAs for the populate's loop tail. Every use below is rebased with
// the tree-wide (static - 0x400000) + baseAddress convention: the exe does
// not reliably load at its preferred base (mandatory ASLR relocates even
// non-DYNAMIC_BASE images), and an uncorrected read here faults during
// DllMain, which the loader surfaces as 0xc0000142 at client start.
// Listing bound for the Evolution tab populate. 22 = the stock loop's own
// bound (worn slots only); 32767 = the whole client item array (bag/bank items
// list too). Which one is live is EvolvingItems:TabExcludeInventoryItems
// (server rule), delivered by the TAB_CONFIG evolve packet at zone-in; the
// default here matches the rule's default so the tab behaves the same even
// before the first packet arrives.
static DWORD EvoTabEnumerationBound = 22;
// Mirrors the rule for the uid-path append gate.
static DWORD g_evoExcludeInventory = 1;

static void InitializeEvolvingTabDetours();
static void InitializeConsiderAgnosticFix();

static void InitializeEvolvingTabPatch() {
  __try {
    const DWORD base = baseAddress;
    if (!base) {
      return;
    }
    const DWORD EvoPopulateCmpAddr = 0x006922AC - 0x400000 + base; // 83 FD 16 (cmp ebp, 16h)
    const DWORD EvoPopulateJleAddr = 0x006922AF - 0x400000 + base; // 0F 8E rel32
    const DWORD EvoLoopHeadAddr    = 0x006920C0 - 0x400000 + base; // loop head
    const DWORD EvoLoopExitAddr    = 0x006922B5 - 0x400000 + base; // loop exit (mov ecx, [esi+2ACh])

    // Signature guard: only patch the known build, skip gracefully otherwise.
    unsigned char expected[] = {0x83, 0xFD, 0x16, 0x0F, 0x8E};
    unsigned char actual[5]  = {};
    memcpy(actual, (const void *)EvoPopulateCmpAddr, 5);
    if (memcmp(actual, expected, 5) != 0) {
      return;
    }

  BYTE *cave = (BYTE *)VirtualAlloc(nullptr, 32, MEM_COMMIT | MEM_RESERVE,
                                    PAGE_EXECUTE_READWRITE);
  if (!cave) {
    return;
  }

  // mov eax, [bound]; cmp ebp, eax; jle loop_head; jmp loop_exit
  BYTE code[] = {
      0xA1, 0x00, 0x00, 0x00, 0x00,               // mov eax, [bound_abs32]
      0x3B, 0xE8,                                  // cmp ebp, eax
      0x0F, 0x8E, 0x00, 0x00, 0x00, 0x00,          // jle loop_head (rel32)
      0xE9, 0x00, 0x00, 0x00, 0x00,                // jmp loop_exit (rel32)
  };

  *(DWORD *)(code + 1) = (DWORD)&EvoTabEnumerationBound;

  DWORD jle_next = (DWORD)cave + 13;               // after the 6-byte jle
  *(DWORD *)(code + 9) = EvoLoopHeadAddr - jle_next;

  DWORD jmp_next = (DWORD)cave + 18;               // after the 5-byte jmp
  *(DWORD *)(code + 14) = EvoLoopExitAddr - jmp_next;

  memcpy(cave, code, sizeof(code));

  // Redirect the loop tail's jle into the cave (jmp rel32 + nop padding).
  BYTE redirect[6];
  redirect[0] = 0xE9;
  *(DWORD *)(redirect + 1) = (DWORD)cave - (EvoPopulateJleAddr + 5);
  redirect[5] = 0x90;

    PatchA((LPVOID)EvoPopulateJleAddr, redirect, 6);

    InitializeEvolvingTabDetours();
  }
  __except (EXCEPTION_EXECUTE_HANDLER) {
    // A patch fault must never fail client load; the tab just stays stock.
  }
}

// --- Crash-site capture ----------------------------------------------------
// A wild jump (EIP outside every module) tells us nothing about the call that made it.
// This vectored handler writes the real faulting context and the top of the stack to
// nms_veh.txt next to eqgame.exe on the first access violation, then lets Windows carry
// on with its own handling. Diagnostic only: it never alters execution.
#define NMS_NL "\n"

static HANDLE g_crashLog = INVALID_HANDLE_VALUE;
// The log buffer must not live on the faulting stack: on a stack overflow there is no
// room left for sprintf's locals, which is why the previous attempt logged nothing.
static char g_crashLogBuf[16384];

// Opens the crash log at load time and notes that the hook ran at all - if this line never
// appears, the logger never initialised and a missing capture means nothing.
static void NmsCrashLogOpen()
{
  char path[MAX_PATH] = {};
  if (!GetModuleFileNameA(nullptr, path, MAX_PATH)) {
    return;
  }
  char *slash = strrchr(path, '\\');
  if (!slash) {
    return;
  }
  strcpy(slash + 1, "nms_veh.txt");
  g_crashLog = CreateFileA(path, GENERIC_WRITE, FILE_SHARE_READ, nullptr,
                           CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
  if (g_crashLog != INVALID_HANDLE_VALUE) {
    DWORD wrote = 0;
    const char hello[] = "nms crash logger armed\n";
    WriteFile(g_crashLog, hello, (DWORD)(sizeof(hello) - 1), &wrote, nullptr);
    FlushFileBuffers(g_crashLog);
  }
}

// Reserves stack below the guard page for the exception dispatcher. A 0xC00000FD arrives
// with the stack already at the guard page, so without this the handler cannot even run and
// the overflow branch of the logger stays silent. Must run on the thread that will overflow,
// which is the game's main thread: the loader calls DllMain on it.
static void NmsArmStackOverflowCapture()
{
  typedef BOOL (WINAPI *SetThreadStackGuarantee_t)(PULONG);
  HMODULE k32 = GetModuleHandleA("kernel32.dll");
  if (!k32) {
    return;
  }
  SetThreadStackGuarantee_t setGuarantee =
      (SetThreadStackGuarantee_t)GetProcAddress(k32, "SetThreadStackGuarantee");
  if (!setGuarantee) {
    return;
  }
  ULONG guarantee = 0x40000; // 256 KB: enough for sprintf, the __try frames and WriteFile
  const ULONG prior = guarantee;
  const BOOL ok = setGuarantee(&guarantee);
  if (g_crashLog != INVALID_HANDLE_VALUE) {
    char note[128];
    const int m = sprintf(note, "stack guarantee armed ok=%d prior=%X want=%X" NMS_NL,
                          ok ? 1 : 0, (unsigned)prior, (unsigned)guarantee);
    DWORD wrote = 0;
    WriteFile(g_crashLog, note, (DWORD)m, &wrote, nullptr);
    FlushFileBuffers(g_crashLog);
  }
}

static LONG WINAPI NmsCrashLogger(EXCEPTION_POINTERS *ep)
{
  if (!ep || !ep->ExceptionRecord) {
    return EXCEPTION_CONTINUE_SEARCH;
  }
  // Access violations are the usual fault, but the crash we are chasing is a stack
  // overflow (0xC00000FD) from unbounded recursion - and the recursion frames are what
  // name the function, so capture that one too.
  const DWORD code = ep->ExceptionRecord->ExceptionCode;
  if (code != EXCEPTION_ACCESS_VIOLATION && code != 0xC00000FD) {
    return EXCEPTION_CONTINUE_SEARCH;
  }

  const CONTEXT *c = ep->ContextRecord;
  const DWORD eip = (DWORD)c->Eip;
  const DWORD faultAddr = (ep->ExceptionRecord->NumberParameters >= 2)
                              ? (DWORD)ep->ExceptionRecord->ExceptionInformation[1] : 0;
  // Depth of the faulting thread's own stack, straight from its TEB. This is what separates
  // the recursion from an ordinary bad pointer, and it is recorded either way.
  const DWORD teb = __readfsdword(0x18);
  const DWORD stackBase = *(const DWORD *)(teb + 0x04);
  const DWORD stackLimit = *(const DWORD *)(teb + 0x08);
  const DWORD depth = (stackBase > (DWORD)c->Esp) ? stackBase - (DWORD)c->Esp : 0;

  // Capture policy. The faults worth a capture are: a stack overflow, any fault on the NULL
  // page (a wild pointer), and any fault at all once this thread's stack is more than 1 MB
  // deep - at that point whichever instruction finally faults, the recursion frames below it
  // are the evidence. Everything else keeps the old filters, because IsBadReadPtr probes by
  // faulting and logging those can wedge the client.
  const BOOL overflow = (code == 0xC00000FD);
  const BOOL nullPage = (code == EXCEPTION_ACCESS_VIOLATION && faultAddr < 0x10000);
  const BOOL deep = (depth > 0x100000);
  const DWORD eqBase = (DWORD)GetModuleHandleA(nullptr);
  const BOOL inGame = (eip >= eqBase && eip < eqBase + 0x12C5000);
  // No EIP filter any more. IsBadReadPtr probes by faulting on purpose, and the old filter
  // let three of those crowd out the fatal fault, so the capture showed only noise. Every
  // fault now gets one line in strict order; only the ones that can be the real crash get
  // the expensive stack scan.
  static volatile LONG seen = 0;
  const LONG index = InterlockedIncrement(&seen);
  if (index > 32) {
    return EXCEPTION_CONTINUE_SEARCH;
  }
  char *buf = g_crashLogBuf;
  const BOOL interesting = overflow || nullPage || deep || inGame;
  int n = sprintf(buf,
      "#%02d EXC %08X eip=%08X addr=%08X depth=%X esp=%08X ebp=%08X eax=%08X ecx=%08X ovf=%d null=%d game=%d" NMS_NL,
      (int)index, (DWORD)code, eip, faultAddr, (unsigned)depth, (DWORD)c->Esp,
      (DWORD)c->Ebp, (DWORD)c->Eax, (DWORD)c->Ecx,
      overflow ? 1 : 0, nullPage ? 1 : 0, inGame ? 1 : 0);
  // Every frame above ESP is intact, so the deepest bytes are the recursion. A fixed window
  // lands inside one frame's locals when the stride is ~0x1400, so scan by content as well:
  // list every word in the first 24 KB that is a code address in eqgame. A recursion repeats
  // its return address at a fixed stride, which shows up as an obvious ladder of "st" values.
  {
    const DWORD esp = (DWORD)c->Esp;
    const DWORD *sp = (const DWORD *)esp;
    __try {
      for (int i = 0; i < (interesting ? 32 : 0) && n < (int)sizeof(g_crashLogBuf) - 64; ++i) {
        n += sprintf(buf + n, "  +%04X %08X" NMS_NL, i * 4, sp[i]);
      }
      if (interesting) {
        n += sprintf(buf + n, "CODE WORDS IN [ESP, ESP+6000)" NMS_NL);
      }
      int hits = 0;
      const int maxHits = interesting ? 96 : 0;
      for (int i = 0; i < 0x1800 && hits < maxHits && n < (int)sizeof(g_crashLogBuf) - 64; ++i) {
        const DWORD v = sp[i];
        if (v >= baseAddress && v < baseAddress + 0x12C5000) {
          n += sprintf(buf + n, "  +%04X %08X  st %08X" NMS_NL, i * 4, v,
                       v - baseAddress + 0x400000);
          ++hits;
        }
      }
    }
    __except (EXCEPTION_EXECUTE_HANDLER) {
    }
  }

  // The file handle is opened once at load: CreateFile inside a first-chance handler can
  // deadlock on a loader lock the faulting thread already holds.
  if (g_crashLog != INVALID_HANDLE_VALUE) {
    DWORD wrote = 0;
    WriteFile(g_crashLog, buf, (DWORD)n, &wrote, nullptr);
    FlushFileBuffers(g_crashLog);
  }
  return EXCEPTION_CONTINUE_SEARCH;
}

// --- Evolving-group widening in the client's link body ----------------------
// sub_7BBC50 builds the body field by field: "%05X" for the item id (widened to "%08X"
// by the say-link patch), then "%1d%04X%02X" for is_evolving / evolve group / level.
// The %04X argument is *the item id again* (item object +0xEC), not a real evolve group,
// so any item id above 0xFFFF needs more than four digits. "%04X" pads and never
// truncates: the body grows past 77, the reader (which consumes a fixed 77) leaves the
// tail of the hash in front of the name ("53Blood Spotted Robe (Legendary)").
// The server's own builder puts the item's LoreGroup there, which is 0 for these items,
// so client-made links should send 0 too. Signature-guarded and fault-tolerant: only the
// known build is patched, and any fault leaves the link merely a couple of characters long.
static void ApplyEvolvingGroupLinkMask()
{
  __try {
    const DWORD movAddr = (((DWORD)0x007BBDA7 - 0x400000) + baseAddress);
    const unsigned char expected[6] = {0x8B, 0x86, 0xEC, 0x00, 0x00, 0x00}; // mov eax, [esi+0xEC]
    unsigned char actual[6]        = {};
    memcpy(actual, (const void *)movAddr, sizeof(actual));
    if (memcmp(actual, expected, sizeof(expected)) != 0) {
      return;
    }

    BYTE *cave = (BYTE *)VirtualAlloc(nullptr, 32, MEM_COMMIT | MEM_RESERVE,
                                      PAGE_EXECUTE_READWRITE);
    if (!cave) {
      return;
    }

    BYTE code[] = {
        0x8B, 0x86, 0xEC, 0x00, 0x00, 0x00,        // mov eax, [esi+0xEC]
        0x25, 0x00, 0x00, 0x00, 0x00,              // and eax, 0  -> emit "0000" like the server
        0xE9, 0x00, 0x00, 0x00, 0x00,              // jmp back (rel32)
    };
    // The rel32 operand starts at offset 12, immediately after the 0xE9 opcode at 11.
    // Writing it at 11 overwrote the opcode itself, so the cave ran "mov eax,[esi+0EC];
    // and eax,0" and then executed the four displacement bytes as instructions - which is
    // exactly the wild jump to <cave>+0x11 (EIP always ends 0x0011, high half varying with
    // where VirtualAlloc landed) and the reporter recursion behind every "client crash".
    *(DWORD *)(code + 12) = (movAddr + 6) - ((DWORD)cave + 16);
    memcpy(cave, code, sizeof(code));

    BYTE redirect[6];
    redirect[0] = 0xE9;
    *(DWORD *)(redirect + 1) = (DWORD)cave - (movAddr + 5);
    redirect[5] = 0x90;
    PatchA((LPVOID)movAddr, redirect, 6);
  }
  __except (EXCEPTION_EXECUTE_HANDLER) {
    // Leave the link two characters long rather than fail client load.
  }
}

// --- Friend consider display patch ------------------------------------------
// The consider renderer (sub_522E20, the OP_Consider 0x742b S->C handler's
// worker) reads the faction byte at packet+8 and owns the full
// faction->phrase switch (string ids 12212-12220, ally..scowls, 1:1 with the
// server's FACTION_VALUE) -- but the switch is gated on SpawnType != 0
// (spawn+0x125), so player targets always fall to the stock Indifferent line
// and the server's consider byte (4 = Amiably for /friend targets, 1 reserved
// for the spouse round) is never rendered. Full decode:
// Release-NMS-Deploy/consider-display-re-findings.md. The gate is exactly
// one conditional jump:
//
//   0x522FA1  80 BA 25 01 00 00 00   cmp byte ptr [edx+125h], 0
//   0x522FA8  0F 84 C6 00 00 00      jz 0x523074   (indifferent line)
//   0x522FAE  83 FF 01               cmp edi, 1    (faction switch begins)
//
// NOPing the 6-byte jz drops players into the switch too; the next
// instruction re-sets flags with its own cmp, so no stale state leaks.
// Faction 5 -- the stock Indifferent byte -- matches no case and lands on
// the same 12216 string as before, so stranger cons are byte-for-byte
// unchanged. Corpses never reach this renderer (the 0x742b dispatcher
// answers them first), NPC cons keep their stock switch path, and the
// level-phrase/con-color path reads the real SpawnType elsewhere, so only
// the regards line can differ. A stock EQEmu server sends faction 1
// (Ally) for every player con, so this dll would show warmly cons there --
// it ships with the NMS client package and is supported on the NMS server.
static void InitializeConsiderGatePatch() {
  __try {
    const DWORD base = baseAddress;
    if (!base) {
      return;
    }
    const DWORD ConsiderGateCmpAddr = 0x00522FA1 - 0x400000 + base; // cmp byte [edx+125h],0
    const DWORD ConsiderGateJzAddr  = 0x00522FA8 - 0x400000 + base; // 0F 84 rel32

    // Signature guard: only patch the known build, skip gracefully otherwise.
    unsigned char expected[] = {
        0x80, 0xBA, 0x25, 0x01, 0x00, 0x00, 0x00, // cmp byte ptr [edx+125h], 0
        0x0F, 0x84, 0xC6, 0x00, 0x00, 0x00,       // jz 0x523074 (indifferent line)
    };
    unsigned char actual[sizeof(expected)] = {};
    memcpy(actual, (const void *)ConsiderGateCmpAddr, sizeof(expected));
    if (memcmp(actual, expected, sizeof(expected)) != 0) {
      return;
    }

    BYTE nops[6] = {0x90, 0x90, 0x90, 0x90, 0x90, 0x90};
    PatchA((LPVOID)ConsiderGateJzAddr, nops, 6);
  }
  __except (EXCEPTION_EXECUTE_HANDLER) {
    // A patch fault must never fail client load; the con stays stock.
  }
}

// --- Evolution tab socketed-aug rows (Phase 2) ------------------------------
// The populate only lists client item-ARRAY entries; socketed augments live
// nested inside their parent, so no loop bound can reach them. The server's
// per-kill EvolveItem pushes (OP_EvolveItem action 0, the EvolveItemToggle
// wire shape) are the only signal naming them client-side. Tap the client's
// evolve handler (sub_461120, __cdecl, rets clean: verified 'retn') to
// collect those unique ids, then after every populate pass resolve each id
// through the client's uid lookup (sub_586180, top-level items ONLY - nested
// augment children are not registered in it, so a miss falls through to the
// child search below) and append a row mirroring the stock column build:
//   rowAdd   sub_8580C0 __stdcall(&cxstr, -1, tag, 0, nullptr) -> row index
//   col icon sub_857540 __thiscall(ctrl, row, col, iconRes)
//   col text sub_8575B0 __thiscall(ctrl, row, col, &cxstr)
//   strings  sub_805C20/sub_805DE0 __thiscall(&cxstr, cstr); free sub_805B20
//            __stdcall(buf); "%%d%%" via sub_8079C0 __cdecl(&cxstr, fmt, int)
// Item state offsets: progress double +32, evolve level +264 (0x108),
// activated byte +306 (0x132), isEvolving +268. Every fetched item holds a
// reference (+4 refcount) that must be released (InterlockedDecrement,
// vtable+4 dtor at zero) - the stock populate's own discipline.
// Dedupe: one walk of the same array the trampoline just listed (non-null +
// isEvolving), compared by resolved pointer, so worn/bagged items - whose
// uids also appear in the pushes - never double-row.

typedef void *(__thiscall *EvoLookup_t)(void *thiz, void **out, unsigned int uidLo,
                                        unsigned int uidHi, void *slotOut);
typedef void   (__thiscall *EvoAccessor_t)(void *arrThis, void **out, int index);
// sub_8580C0 is __thiscall: ecx = the list control, five stack args
// (stock: mov ecx,[esi+2ACh] ... push 0,0,tag,-1,&cxstr). Calling it without
// ecx faults inside the control.
typedef int    (__thiscall *EvoRowAdd_t)(void *ctrl, void *cx, int insertAt, int tag,
                                         int arg4, const char *src);
typedef void   (__thiscall *EvoColIcon_t)(void *ctrl, int row, int col, unsigned int iconRes);
typedef void   (__thiscall *EvoColText_t)(void *ctrl, int row, int col, void *cx);
typedef void * (__thiscall *EvoStrFromCstr_t)(void *cx, const char *cstr);
typedef void   (__stdcall  *EvoStrFree_t)(void *buf);
typedef void * (__cdecl   *EvoFmtPct_t)(void *cx, const char *fmt, ...);
typedef unsigned int (__thiscall *EvoIconId_t)(void *item);
typedef unsigned int (__thiscall *EvoIconRes_t)(void *iconMgr, unsigned int iconId);
typedef const char *(__thiscall *EvoItemCstr_t)(void *item);
typedef const char *(__thiscall *EvoStrTbl_t)(void *tbl, unsigned int id, unsigned int arg);
typedef void   (__thiscall *EvoCtrlVoid_t)(void *ctrl);
// sub_8582A0: deleteRow - selection fixup (ctrl+0x1f8), removal (0x859ad0), update.
typedef void   (__thiscall *EvoDeleteRow_t)(void *ctrl, int row);
typedef void   (__thiscall *EvoItemDtor_t)(void *item, int flag);

static DWORD EvoRebase(DWORD staticVa) {
  return staticVa - 0x400000 + baseAddress;
}

// --- Consider: agnostic / unknown deity alignment ---------------------------
// The player-con renderer (sub_522E20) maps a deity id to the PvP alignment
// team through sub_59E880: 201..216 -> 1 good, 2 neutral or 3 evil. Any other
// id -- including both Agnostic ids (140 and 396) -- fell through to 0, which
// breaks the pvpcon==4 player-con renderer in two ways:
//   * the (AVATAR) alignment line selects on target team 1/2/3 and leaves the
//     line buffer unset for 0, so it prints "NULL";
//   * an agnostic local player has team 0 and misses the neutral (2) and
//     good/evil (1/3) demeanour cases, falling through to the threatening line.
//
// Map unknown deity ids to the neutral team for the renderer, and let the
// renderer see an agnostic local player as a neutral deity for the duration of
// the call so EQPlayer::NotOnSameDeity compares against the neutral list too
// (the raw agnostic id is absent from every list and would be treated as a
// different team from neutral followers). Both stock helpers and the local
// player's real deity are left untouched outside the consider call.
DETOUR_TRAMPOLINE_EMPTY(int __cdecl ConsiderRender_Trampoline(void *pcData, void *spawn, void *packet));

int __cdecl ConsiderRender_Detour(void *pcData, void *spawn, void *packet) {
  DWORD original_deity = 0;
  DWORD *local_deity = nullptr;
  __try {
    void *local = *(void **)EvoRebase(0x00DD2630); // pinstLocalPlayer
    if (local) {
      local_deity = (DWORD *)((char *)local + 0x518);
      const DWORD deity = *local_deity;
      if (deity < 201 || deity > 216) {
        original_deity = deity;
        *local_deity = 202; // Brell Serilis, a neutral-team deity
      }
    }
  }
  __except (EXCEPTION_EXECUTE_HANDLER) {
    local_deity = nullptr;
  }
  const int result = ConsiderRender_Trampoline(pcData, spawn, packet);
  if (local_deity) {
    *local_deity = original_deity;
  }
  return result;
}

static void InitializeConsiderAgnosticFix() {
  __try {
    const DWORD base = baseAddress;
    if (!base) {
      return;
    }

    // sub_59E880 default path: xor eax,eax; ret; lea ecx,[ecx] @ 0x0059E8AE.
    const DWORD DeityTeamDefaultAddr = 0x0059E8AE - 0x400000 + base;
    unsigned char expected_default[] = {0x33, 0xC0, 0xC3, 0x8D, 0x49, 0x00};
    unsigned char actual_default[sizeof(expected_default)] = {};
    memcpy(actual_default, (const void *)DeityTeamDefaultAddr, sizeof(expected_default));
    if (memcmp(actual_default, expected_default, sizeof(expected_default)) == 0) {
      unsigned char neutral[] = {0xB8, 0x02, 0x00, 0x00, 0x00, 0xC3}; // mov eax,2; ret
      PatchA((LPVOID)DeityTeamDefaultAddr, neutral, sizeof(neutral));
    }

    // Renderer entry sub_522E20: sub esp,0x520; cmp dword [esp+0x528],0; ...
    const DWORD ConsiderRenderAddr = 0x00522E20 - 0x400000 + base;
    unsigned char expected_render[] = {0x81, 0xEC, 0x20, 0x05, 0x00, 0x00, 0x83, 0xBC};
    unsigned char actual_render[sizeof(expected_render)] = {};
    memcpy(actual_render, (const void *)ConsiderRenderAddr, sizeof(expected_render));
    if (memcmp(actual_render, expected_render, sizeof(expected_render)) == 0) {
      AddDetour(ConsiderRenderAddr, (PBYTE)ConsiderRender_Detour,
                (PBYTE)ConsiderRender_Trampoline, 20);
    }
  }
  __except (EXCEPTION_EXECUTE_HANDLER) {
    // A patch fault must never fail client load; cons stay stock.
  }
}


// Phase-2 diagnostics: nms_client_evolve.log records the tap/append chain so
// a missing aug row names the stage that dropped it. Off in shipped builds -
// the log grows by tens of KB per login and only matters while the tab itself
// is being debugged. Build with /DNMS_EVOLVE_DIAG=1 to get it back.
#ifndef NMS_EVOLVE_DIAG
#define NMS_EVOLVE_DIAG 0
#endif

#if NMS_EVOLVE_DIAG
static void EvoDiag(const char *fmt, ...) {
  FILE *f = fopen("nms_client_evolve.log", "a");
  if (!f) {
    return;
  }
  SYSTEMTIME st;
  GetLocalTime(&st);
  fprintf(f, "[%02d:%02d:%02d.%03d] ", st.wHour, st.wMinute, st.wSecond,
          st.wMilliseconds);
  va_list args;
  va_start(args, fmt);
  vfprintf(f, fmt, args);
  va_end(args);
  fprintf(f, "\n");
  fclose(f);
}
#else
// Diagnostics compiled out: the call sites stay in the source, the shipped
// build makes every one of them a no-op and no log file is ever opened.
#define EvoDiag(...) ((void)0)
#endif

// Rows built from socketed augments carry tag 0x40000000 | tagSlot, where
// tagSlot is 1-based: the stock paint loop (sub_856D10) special-cases a row
// whose tag is EXACTLY 0x40000000, so slot 0 is never used and at most 255
// children fit. The item accessor is hooked to map that tag back to the
// augment CONTENTS so the client's "Toggle Selected" acts on the augment
// instead of resolving the tag as an array index and acting on its parent.
static const int kMaxChildRows = 255;
static unsigned __int64 g_childRowUids[kMaxChildRows + 1];
static int g_childRowCount = 0;
static void *g_childArrThis = nullptr;
static int g_childBound = 0;

static unsigned __int64 g_evolveUids[512];
struct EvoTrackEntry {
  unsigned int pct;
  unsigned int itemId; // server item id from pkt+4; 0 = server not updated yet
  unsigned char act;
};
static EvoTrackEntry g_evolveTrack[512];
static unsigned char g_evolveLogged[512]; // last verdict written for this uid
static int g_evolveUidCount = 0;

// Returns true only for a uid seen for the first time.
static bool EvolveTrackUid(unsigned __int64 uid, unsigned int pct,
                           unsigned int itemId, unsigned char act) {
  for (int i = 0; i < g_evolveUidCount; i++) {
    if (g_evolveUids[i] == uid) {
      g_evolveTrack[i].pct = pct; // latest push wins
      g_evolveTrack[i].act = act;
      if (itemId) {
        g_evolveTrack[i].itemId = itemId;
      }
      return false;
    }
  }
  if (g_evolveUidCount >= 512) {
    // A full table would go blind for the rest of the session; drop the oldest
    // half instead. The next kill refills whatever is still live.
    memmove(g_evolveUids, g_evolveUids + 256, sizeof(g_evolveUids[0]) * 256);
    memmove(g_evolveTrack, g_evolveTrack + 256, sizeof(g_evolveTrack[0]) * 256);
    memmove(g_evolveLogged, g_evolveLogged + 256, 256);
    g_evolveUidCount = 256;
    EvoDiag("tap table full, dropped the oldest 256 entries");
  }
  int n = g_evolveUidCount++;
  g_evolveUids[n] = uid;
  g_evolveTrack[n].pct = pct;
  g_evolveTrack[n].itemId = itemId;
  g_evolveTrack[n].act = act;
  g_evolveLogged[n] = 0;
  return true;
}

DETOUR_TRAMPOLINE_EMPTY(void __cdecl EvolveHandler_Trampoline(void *pkt, void *arg2));

void __cdecl EvolveHandler_Detour(void *pkt, void *arg2) {
  __try {
    if (pkt) {
      unsigned int action = *(unsigned int *)pkt;
      // TAB_CONFIG (EvolvingItems:TabExcludeInventoryItems): the zone-in
      // publish tells the dll which listing bound to use. Swallow it - the
      // stock handler has no case for this action.
      if (action == 5) {
        const DWORD exclude = (*(DWORD *)((char *)pkt + 16)) & 1u;
        if (exclude != g_evoExcludeInventory) {
          g_evoExcludeInventory = exclude;
          EvoTabEnumerationBound = exclude ? 22 : 32767;
          EvoDiag("tab config: exclude inventory %u, bound %u", exclude,
                  EvoTabEnumerationBound);
        }
        return;
      }
      unsigned __int64 uid = *(unsigned __int64 *)((char *)pkt + 8);
      // EvolveItemToggle: action @0, unknown_004 @4 (spare, now the item id),
      // unique_id @8, percentage @16, activated @20 (u32 on the wire).
      if (action == 0 && uid &&
          EvolveTrackUid(uid, *(unsigned int *)((char *)pkt + 16),
                         *(unsigned int *)((char *)pkt + 4),
                         *(BYTE *)((char *)pkt + 20))) {
        EvoDiag("tap new uid %I64u pct=%u act=%u itemid=%u", (unsigned __int64)uid,
                *(unsigned int *)((char *)pkt + 16),
                (unsigned)*(BYTE *)((char *)pkt + 20),
                *(unsigned int *)((char *)pkt + 4));
      }
    }
  }
  __except (EXCEPTION_EXECUTE_HANDLER) {
  }
  EvolveHandler_Trampoline(pkt, arg2);
}

static void EvoReleaseItem(void *item) {
  if (!item) {
    return;
  }
  LONG refs = InterlockedDecrement((volatile LONG *)((char *)item + 4));
  if (refs == 0) {
    void *vtable = *(void **)item;
    ((EvoItemDtor_t)(*(void **)((char *)vtable + 4)))(item, 1);
  }
}

// Locate the row currently carrying this tag (count @ ctrl+0x1d8, row array @
// ctrl+0x1dc, 0x128 per row, tag @ row+0x10); -1 when absent.
static int EvolveFindRowByTag(void *ctrl, int tag) {
  int count = *(int *)((char *)ctrl + 0x1D8);
  void *rows = *(void **)((char *)ctrl + 0x1DC);
  for (int r = 0; rows && r < count && r < 4096; r++) {
    if (*(int *)((char *)rows + 0x128 * r + 0x10) == tag) {
      return r;
    }
  }
  return -1;
}

// Column writes for one appended row, shared by the insert path and the
// post-refresh rewrite (SEH-guarded by the callers).
static void EvolveWriteColumns(void *ctrl, int row, void *item, int pctOv,
                               int actOv) {
  const char *empty      = (const char *)EvoRebase(0x00A17E80); // Directory ""
  void *iconMgr          = (void *)*(DWORD *)EvoRebase(0x00F71398);
  void *strTbl           = (void *)*(DWORD *)EvoRebase(0x00DD25C4);
  EvoStrFromCstr_t build = (EvoStrFromCstr_t)EvoRebase(0x00805C20);
  EvoStrFromCstr_t apply = (EvoStrFromCstr_t)EvoRebase(0x00805DE0);
  EvoStrFree_t     release = (EvoStrFree_t)EvoRebase(0x00805B20);
  EvoColIcon_t     colIcon = (EvoColIcon_t)EvoRebase(0x00857540);
  EvoColText_t     colText = (EvoColText_t)EvoRebase(0x008575B0);
  EvoIconId_t      iconIdOf = (EvoIconId_t)EvoRebase(0x007B2FB0);
  EvoIconRes_t     iconResOf = (EvoIconRes_t)EvoRebase(0x00665A60);
  EvoItemCstr_t    nameOf = (EvoItemCstr_t)EvoRebase(0x007B06E0);
  EvoStrTbl_t      strOf = (EvoStrTbl_t)EvoRebase(0x007D0660);
  EvoFmtPct_t      fmt = (EvoFmtPct_t)EvoRebase(0x008079C0);

  void *cx = nullptr;
  unsigned int res = iconResOf(iconMgr, iconIdOf(item));
  colIcon(ctrl, row, 0, res);

  build(&cx, nameOf(item));
  colText(ctrl, row, 1, &cx);
  if (cx) {
    release(cx);
  }
  cx = nullptr;

  char buf[16];
  sprintf(buf, "%d", *(int *)((char *)item + 264));
  build(&cx, buf);
  colText(ctrl, row, 2, &cx);
  if (cx) {
    release(cx);
  }
  cx = nullptr;

  int pct = pctOv >= 0 ? pctOv : (int)*(double *)((char *)item + 32);
  fmt(&cx, "%d%%", pct);
  colText(ctrl, row, 3, &cx);
  if (cx) {
    release(cx);
  }
  cx = nullptr;

  unsigned char active = actOv >= 0 ? (unsigned char)actOv
                                    : *(BYTE *)((char *)item + 306);
  if (active) {
    apply(&cx, strOf(strTbl, 13219, 0)); // "yes"
  } else {
    apply(&cx, empty);
  }
  colText(ctrl, row, 4, &cx);
  if (cx) {
    release(cx);
  }
  cx = nullptr;
}

static int EvolveAppendRow(void *ctrl, void *item, int tag, int pctOv,
                           int actOv) {
  __try {
  const char *empty      = (const char *)EvoRebase(0x00A17E80); // Directory ""
  void *iconMgr          = (void *)*(DWORD *)EvoRebase(0x00F71398);
  void *strTbl           = (void *)*(DWORD *)EvoRebase(0x00DD25C4);
  EvoStrFromCstr_t build = (EvoStrFromCstr_t)EvoRebase(0x00805C20);
  EvoStrFree_t     release = (EvoStrFree_t)EvoRebase(0x00805B20);
  EvoRowAdd_t      rowAdd = (EvoRowAdd_t)EvoRebase(0x008580C0);

  if (!iconMgr || !strTbl) {
    EvoDiag("icon/string table not ready - not appending");
    return -1;
  }

  void *cxRow = nullptr;
  build(&cxRow, empty);
  // Insert exactly like the stock populate does (sort flag untouched). The
  // sorted path positions an EMPTY new row and returns a stale index, but the
  // tag scan below locates the row wherever it landed, so the stale index no
  // longer matters. The unsorted append this replaced skips the control's
  // cell-storage path: three column writes (insert-time, tag-scanned, and the
  // post-refresh rewrite) all landed on the scan-verified row and the first
  // appended row still rendered blank - the cells themselves never existed.
  int row = rowAdd(ctrl, &cxRow, -1, tag, 0, nullptr);
  // The control may move the row during the insert; the tag travels with it,
  // so locate the row that actually carries our tag and write the columns
  // there.
  {
    int found = EvolveFindRowByTag(ctrl, tag);
    int count = *(int *)((char *)ctrl + 0x1D8);
    if (row < 64) {
      EvoDiag("row tag %08x: insert returned %d, scan found %d count %d", tag, row,
              found, count);
    }
    if (found >= 0) {
      row = found;
    }
  }
  if (cxRow) {
    release(cxRow);
  }
  cxRow = nullptr;

  EvolveWriteColumns(ctrl, row, item, pctOv, actOv);
  return row;
  }
  __except (EXCEPTION_EXECUTE_HANDLER) {
    EvoDiag("row build FAULTED (tag %d pct %d)", tag, pctOv);
  }
  return -1;
}

// One throwaway row that absorbs the first append after the stock populate.
// The row-array grow doubles capacity (count*2+8, sub_8595D0), so the first
// append is the only realloc, and that one row renders blank no matter how
// its columns are written (five write strategies all landed on the
// scan-verified row). The caller deletes this row once the real rows are in.
static int EvolveAppendSacrificial(void *ctrl) {
  __try {
    const char *empty      = (const char *)EvoRebase(0x00A17E80);
    EvoStrFromCstr_t build = (EvoStrFromCstr_t)EvoRebase(0x00805C20);
    EvoStrFree_t     release = (EvoStrFree_t)EvoRebase(0x00805B20);
    EvoRowAdd_t      rowAdd = (EvoRowAdd_t)EvoRebase(0x008580C0);
    void *cxRow = nullptr;
    build(&cxRow, empty);
    // 0x20000000 has no augment-tag bit: the accessor hook passes it to the
    // stock bounds-checked accessor, which answers null for it.
    int row = rowAdd(ctrl, &cxRow, -1, 0x20000000, 0, nullptr);
    if (cxRow) {
      release(cxRow);
    }
    return row;
  }
  __except (EXCEPTION_EXECUTE_HANDLER) {
    EvoDiag("sacrificial append FAULTED");
  }
  return -1;
}

// --- socketed-augment child rows -------------------------------------------
// Socketed augments are CONTENTS children of their parent's contents array
// (pContentsArray @+0xa8, count @+0xac, augs in slots 0..5). They are NOT in
// the client's uid registry, so the stock handler's lookup misses them and
// their instance fields (+0x20 progress, +0x132 activated) keep their
// parse-time values; the wire item packet carries augments as bare item ids,
// with no instance id and no progress block. Live progress therefore has to
// come from the push, and the child has to be found by something else.
//
// Two handles are tried, cheapest first:
//   * the child's own uid at +0xf8 (only works if children carry one - the
//     one-shot dump below is what answers that);
//   * the item id the server now writes into EvolveItemToggle.unknown_004,
//     matched against the child's ITEMINFO::ItemNumber.
// The dump is unconditional: gating it behind a lookup miss means it only runs
// after an aug actually accrues, which is exactly the event under test.
static bool g_evoDumpedThisZone = false;
static void *g_evoLastWin = nullptr;
static int g_evoLastUidCount = -1;

static int EvoChildCount(void *parent) {
  int n = *(int *)((char *)parent + 0xAC);
  if (n < 0) {
    return 0;
  }
  return n > 0x14 ? 0x14 : n;
}

// The item definition is reached through vtable slot 2 (byte offset 8): the
// icon getter does exactly this before reading ITEMINFO::IconNumber at +0xf8.
typedef void *(__thiscall *EvoGetDef_t)(void *item);
static void *EvoItemDef(void *item) {
  void *vtable = *(void **)item;
  if (!vtable) {
    return nullptr;
  }
  return ((EvoGetDef_t)(*(void **)((char *)vtable + 8)))(item);
}

static int EvoItemDefId(void *item) {
  void *def = EvoItemDef(item);
  if (!def) {
    return 0;
  }
  return *(int *)((char *)def + 0xEC); // ITEMINFO::ItemNumber
}

static void EvolveDumpChildren(EvoAccessor_t accessor, void *arrThis, int bound) {
  __try {
  int lines = 0;
  int parents = 0;
  for (int i = 0; i <= bound && lines < 160 && parents < 48; i++) {
    void *parent = nullptr;
    accessor(arrThis, &parent, i);
    if (!parent) {
      continue;
    }
    int n = EvoChildCount(parent);
    if (n > 0) {
      parents++;
      EvoDiag("CHILD parent idx=%d ptr=%p def=%d uid=%I64u n=%d", i, parent,
              EvoItemDefId(parent),
              *(unsigned __int64 *)((char *)parent + 0xF8), n);
      lines++;
      void *arr = *(void **)((char *)parent + 0xA8);
      for (int s = 0; arr && s < n && lines < 160; s++) {
        void *child = *(void **)((char *)arr + s * 4);
        if (!child) {
          continue;
        }
        EvoDiag("CHILD   s=%d ptr=%p def=%d uid=%I64u evo=%u lvl=%d pct=%d act=%u",
                s, child, EvoItemDefId(child),
                *(unsigned __int64 *)((char *)child + 0xF8),
                (unsigned)*(BYTE *)((char *)child + 268),
                *(int *)((char *)child + 264),
                (int)*(double *)((char *)child + 32),
                (unsigned)*(BYTE *)((char *)child + 306));
        lines++;
      }
    }
    EvoReleaseItem(parent);
  }
  EvoDiag("child dump done lines=%d parents=%d", lines, parents);
  }
  __except (EXCEPTION_EXECUTE_HANDLER) {
    // A bad contents entry loses the dump, never the pass.
    EvoDiag("child dump FAULTED (SEH swallowed)");
  }
}

// Resolve one pushed id to a child CONTENTS and take a reference on it (the
// caller releases). uid 0 = match by item id; def 0 = match by uid.
static void *EvolveFindChild(EvoAccessor_t accessor, void *arrThis, int bound,
                             unsigned __int64 uid, unsigned int def,
                             bool requireEvolving) {
  for (int i = 0; i <= bound; i++) {
    void *parent = nullptr;
    accessor(arrThis, &parent, i);
    if (!parent) {
      continue;
    }
    void *arr = *(void **)((char *)parent + 0xA8);
    void *found = nullptr;
    int n = EvoChildCount(parent);
    for (int s = 0; arr && s < n; s++) {
      void *child = *(void **)((char *)arr + s * 4);
      if (!child) {
        continue;
      }
      bool hit = false;
      if (uid) {
        hit = *(unsigned __int64 *)((char *)child + 0xF8) == uid;
      }
      if (!hit && def) {
        hit = (unsigned)EvoItemDefId(child) == def &&
              (!requireEvolving || *(BYTE *)((char *)child + 268));
      }
      if (hit) {
        InterlockedIncrement((volatile LONG *)((char *)child + 4));
        found = child;
        break;
      }
    }
    EvoReleaseItem(parent);
    if (found) {
      return found;
    }
  }
  return nullptr;
}

// The client resolves a row's tag through the item accessor (sub_42DEC0); an
// augment row's tag is not an array index, so hook it and return the socketed
// CONTENTS. Everything else goes straight to the trampoline.
// __thiscall cannot be spelled on a free function here; __fastcall carries the
// same this-in-ecx / args-on-stack shape (the edx slot is unused).
DETOUR_TRAMPOLINE_EMPTY(void __fastcall EvoAccess_Trampoline(void *arrThis,
                                                             void *unusedEdx,
                                                             void **out,
                                                             int index));

void __fastcall EvoAccess_Detour(void *arrThis, void *unusedEdx, void **out,
                                 int index) {
  if (out && (index & 0x40000000)) {
    *out = nullptr;
    const int slot = index & 0x3FFFFFFF;
    if (slot >= 0 && slot < g_childRowCount && g_childArrThis) {
      *out = EvolveFindChild((EvoAccessor_t)EvoAccess_Trampoline, g_childArrThis,
                             g_childBound, g_childRowUids[slot], 0, false);
    } else {
      // The draw/refresh path resolving an augment tag to null would blank
      // the row - keep the first few misses so the log can name it.
      static int misses = 0;
      if (misses < 20) {
        misses++;
        EvoDiag("accessor miss tag %08x slot %d childRowCount %d arrThis %p",
                (unsigned)index, slot, g_childRowCount, g_childArrThis);
      }
    }
    return;
  }
  EvoAccess_Trampoline(arrThis, unusedEdx, out, index);
}

// Rows added from pushed uids (rather than an augment slot or array index)
// still need a unique tag: EvolveAppendRow re-locates its row by tag after
// the insert, so the old shared -1 made every such row write into the first
// one. Keep 0x40000000 set with a slot far above g_childRowCount so the
// accessor hook answers null for them exactly as it did for -1 (they stay
// non-toggleable), and avoid the exact 0x40000000 the paint loop special-
// cases. n is the uid's index in g_evolveUids, unique within a populate pass.
static int UidRowTag(int n) {
  return (int)(0x40000000u | (0x10000u + (unsigned)n));
}

// The stock Evolution page refreshes ~5x/sec; stock populate rebuilds the rows
// and zeroes the list's top-row pixel offset (+0x17C) and top-row index
// (+0x20C). Capture both just before the trampoline and put them back after
// our append pass, or the list snaps to row 1 on every refresh (the log showed
// the loop firing every ~210 ms while scrolling).
static void *g_evoScrollCtrl = nullptr;
static int   g_evoScrollTop = 0;
static int   g_evoScrollFlag = 0;

static void EvoSaveScrollState() {
  __try {
    void *win = (void *)*(DWORD *)EvoRebase(0x00D1FC8C);
    if (!win) {
      return;
    }
    void *ctrl = *(void **)((char *)win + 0x2AC);
    if (!ctrl) {
      return;
    }
    g_evoScrollCtrl = ctrl;
    g_evoScrollTop = *(int *)((char *)ctrl + 0x17C);
    g_evoScrollFlag = *(int *)((char *)ctrl + 0x20C);
  } __except (EXCEPTION_EXECUTE_HANDLER) {
  }
}

static void EvolveTabAppendPass() {
  __try {
    // The child walk does not need any packet: socketed augments must list the
    // moment the tab opens, before the first push of the session.
    if (!baseAddress) {
      return;
    }
    void *win = (void *)*(DWORD *)EvoRebase(0x00D1FC8C);
    if (!win) {
      return;
    }
    void *ctrl = (void *)*(DWORD *)((char *)win + 0x2AC); // EI_ItemList
    if (!ctrl) {
      return;
    }
    void *mgr = (void *)*(DWORD *)EvoRebase(0x00DD261C);
    if (!mgr) {
      return;
    }

    DWORD q = *(DWORD *)((char *)mgr + 8);
    void *arrThis = (char *)mgr + *(DWORD *)(q + 4) + 8;
    EvoAccessor_t accessor = (EvoAccessor_t)EvoRebase(0x0042DEC0);
    int bound = (int)EvoTabEnumerationBound;
    if (bound > 32767) {
      bound = 32767;
    }

    // The inventory window is rebuilt per zone/character: re-arm the dump.
    if (win != g_evoLastWin) {
      g_evoLastWin = win;
      g_evoDumpedThisZone = false;
      EvoDiag("populate win %p ctrl %p mgr %p base %p uids %d", win, ctrl, mgr,
              (void *)baseAddress, g_evolveUidCount);
    }
    if (!g_evoDumpedThisZone) {
      g_evoDumpedThisZone = true;
      EvolveDumpChildren(accessor, arrThis, bound);
    }

    // One walk mirrors the trampoline's own pass: keep the pointers it listed
    // (non-null + isEvolving) and their array indices, release everything.
    static void *listed[32768];
    static int listedIdx[32768];
    int listedCount = 0;
    for (int i = 0; i <= bound; i++) {
      void *it = nullptr;
      accessor(arrThis, &it, i);
      if (it) {
        if (*(BYTE *)((char *)it + 268) && listedCount < 32768) {
          listed[listedCount] = it;
          listedIdx[listedCount] = i;
          listedCount++;
        }
        EvoReleaseItem(it);
      }
    }

    bool appended = false;
    static unsigned __int64 childUids[256];
    static unsigned __int64 childLogged[128];
    static int childLoggedCount = 0;
    int childAppended = 0;
    // Augment rows this pass appended (tag slot -> the pct/act overrides
    // used), for the post-refresh column rewrite.
    static int rwSlot[256];
    static int rwPct[256];
    static int rwAct[256];
    int rwCount = 0;
    int sacrificialRow = -1;
    g_childRowCount = 0;

    // Socketed evolving augments are CONTENTS children of a parent and are
    // never in the item array, so the stock loop cannot list them and the uid
    // pushes only exist once they accrue. Walk the parents' contents and give
    // every evolving child a row: live pct/activated from the tracked push when
    // one has arrived, else the child's own values. A child whose uid is in the
    // array already is a bagged item the stock loop listed - skip it.
    EvoLookup_t lookup = (EvoLookup_t)EvoRebase(0x00586180);
    {
      // Publish the slot table up front: the control refreshes layout on every
      // insert and resolves the new row's tag, so the accessor hook must be
      // able to answer for slot N before that insert happens.
      g_childArrThis = arrThis;
      g_childBound = bound;
      g_childRowCount = 0;
      sacrificialRow = EvolveAppendSacrificial(ctrl);
      if (sacrificialRow >= 0) {
        appended = true;
      }
      for (int i = 0; i <= bound && childAppended < kMaxChildRows; i++) {
        void *parent = nullptr;
        accessor(arrThis, &parent, i);
        if (!parent) {
          continue;
        }
        void *arr = *(void **)((char *)parent + 0xA8);
        int n = EvoChildCount(parent);
        for (int s = 0; arr && s < n && childAppended < kMaxChildRows; s++) {
          void *child = *(void **)((char *)arr + s * 4);
          if (!child || !*(BYTE *)((char *)child + 268)) {
            continue;
          }
          unsigned __int64 cuid = *(unsigned __int64 *)((char *)child + 0xF8);
          if (!cuid) {
            continue;
          }
          // A bag's contents are separate client copies, so pointer identity
          // with the array entry fails; the shared ITEM DEFINITION does not.
          // Skip any child whose definition a listed item already represents:
          // bag contents duplicate a row, a socketed augment does not.
          void *def = EvoItemDef(child);
          bool inArray = false;
          for (int k = 0; k < listedCount && !inArray; k++) {
            inArray = EvoItemDef(listed[k]) == def;
          }
          static int scanned = 0;
          if (scanned < 16) {
            scanned++;
            EvoDiag("childscan uid %I64u child %p def %p inArray %d", cuid, child, def,
                    inArray ? 1 : 0);
          }
          if (inArray) {
            continue;
          }
          bool seen = false;
          for (int k = 0; k < childAppended && !seen; k++) {
            seen = childUids[k] == cuid;
          }
          if (seen) {
            continue;
          }
          int pct = -1;
          int act = -1;
          for (int k = 0; k < g_evolveUidCount; k++) {
            if (g_evolveUids[k] == cuid) {
              pct = (int)g_evolveTrack[k].pct;
              act = (int)g_evolveTrack[k].act;
              break;
            }
          }
            // Tag the row with 0x40000000 | (slot + 1) so the client's
            // "Toggle Selected" resolves this row to the augment, not to its
            // parent. The +1 is load-bearing: the stock paint loop
            // (sub_856D10) special-cases a row whose tag is EXACTLY
            // 0x40000000 and routes it to vtable+364 instead of the cell
            // draw, which silently blanked the first appended row in every
            // build before this one.
            const int slot = childAppended;
            const int tagSlot = slot + 1;
            childUids[childAppended++] = cuid;
            g_childRowUids[tagSlot] = cuid;
            g_childRowCount = tagSlot + 1;
            int rowIdx = EvolveAppendRow(
                ctrl, child, (int)(0x40000000u | (unsigned)tagSlot), pct, act);
            appended = true;
            if (rowIdx >= 0 && rwCount < 256) {
              rwSlot[rwCount] = tagSlot;
              rwPct[rwCount] = pct;
              rwAct[rwCount] = act;
              rwCount++;
            }
          bool once = true;
          for (int k = 0; k < childLoggedCount; k++) {
            once = once && childLogged[k] != cuid;
          }
          if (once && childLoggedCount < 128) {
            childLogged[childLoggedCount++] = cuid;
            EvoItemCstr_t nameFn = (EvoItemCstr_t)EvoRebase(0x007B06E0);
            const char *nm = nameFn(child);
            EvoDiag("child row uid %I64u parent idx=%d slot=%d row=%d tag=%08x pct=%d act=%d name=%s",
                    cuid, i, s, rowIdx, (unsigned)(0x40000000u | (unsigned)slot), pct,
                    act, nm ? nm : "(null)");
          }
        }
        EvoReleaseItem(parent);
      }
      static int lastChildAppended = -1;
      if (childAppended != lastChildAppended) {
        lastChildAppended = childAppended;
        EvoDiag("child walk listed=%d appended=%d uids=%d", listedCount,
                childAppended, g_evolveUidCount);
      }
      g_childRowCount = childAppended ? childAppended + 1 : 0;
      g_childArrThis = arrThis;
      g_childBound = bound;
    }

    for (int n = 0; n < g_evolveUidCount; n++) {
      unsigned __int64 uid = g_evolveUids[n];
      // Already given a row by the child walk (a socketed aug with a push).
      bool childDone = false;
      for (int k = 0; k < childAppended && !childDone; k++) {
        childDone = childUids[k] == uid;
      }
      if (childDone) {
        continue;
      }
      void *item = nullptr;
      struct {
        unsigned int lo;
        unsigned short hi;
      } slot = {0, 0};
      lookup(mgr, &item, (unsigned int)uid, (unsigned int)(uid >> 32), &slot);
      if (!item) {
        EvoTrackEntry &t = g_evolveTrack[n];
        void *child =
            t.itemId ? EvolveFindChild(accessor, arrThis, bound, 0, t.itemId, true)
                     : nullptr;
        if (!child) {
          child = EvolveFindChild(accessor, arrThis, bound, uid, 0, false);
        }
        if (!child && t.itemId) {
          child = EvolveFindChild(accessor, arrThis, bound, 0, t.itemId, false);
        }
        if (child) {
          EvolveAppendRow(ctrl, child, UidRowTag(n), (int)t.pct, (int)t.act);
          appended = true;
          if (g_evolveLogged[n] != 3) {
            g_evolveLogged[n] = 3;
            EvoDiag("uid %I64u child row appended child=%p def=%d pct=%u act=%u",
                    (unsigned __int64)uid, child, EvoItemDefId(child), t.pct,
                    (unsigned)t.act);
          }
          EvoReleaseItem(child);
        } else if (g_evolveLogged[n] != 4) {
          g_evolveLogged[n] = 4;
          EvoDiag("uid %I64u NO child match itemid=%u", (unsigned __int64)uid,
                  t.itemId);
        }
        continue;
      }

      // Inventory exclusion (EvolvingItems:TabExcludeInventoryItems): the uid
      // lookup below searches the whole item array regardless of the bound,
      // so a push for a bag/bank item still resolves here. The bound-22 stock
      // loop already listed every worn item, so skip this append entirely
      // while the tab is excluding inventory.
      if (g_evoExcludeInventory) {
        EvoReleaseItem(item);
        continue;
      }

      int idx = -1;
      bool dup = false;
      for (int i = 0; i < listedCount; i++) {
        if (listed[i] == item) {
          dup = true;
          idx = listedIdx[i];
          break;
        }
      }
      if (!dup) {
        EvolveAppendRow(ctrl, item, UidRowTag(n), -1, -1);
        appended = true;
        if (g_evolveLogged[n] != 2) {
          g_evolveLogged[n] = 2;
          EvoDiag("uid %I64u appended idx=%d def=%d lvl=%d pct=%d",
                  (unsigned __int64)uid, idx, EvoItemDefId(item),
                  *(int *)((char *)item + 264),
                  (int)*(double *)((char *)item + 32));
        }
      } else if (g_evolveLogged[n] != 1) {
        g_evolveLogged[n] = 1;
        EvoDiag("uid %I64u listed idx=%d def=%d (dup-skip)", (unsigned __int64)uid,
                idx, EvoItemDefId(item));
      }
      EvoReleaseItem(item);
    }

    if (sacrificialRow >= 0) {
      ((EvoDeleteRow_t)EvoRebase(0x008582A0))(ctrl, sacrificialRow);
      sacrificialRow = -1;
      EvoDiag("sacrificial row deleted");
    }
    if (appended) {
      // Same post-loop refresh the stock populate performs.
      ((EvoCtrlVoid_t)(*(void **)((char *)*(void **)ctrl + 388)))(ctrl);

      // The refresh/draw path clears or bypasses the columns of (at least)
      // the first appended row: the tag scan proves the writes landed and
      // the row sorts on its name, yet the row renders blank. Re-write every
      // augment row's columns after the refresh has run; harmless for the
      // rows that survived it.
      __try {
        int rewritten = 0;
        for (int k = 0; k < rwCount && k < 256; k++) {
          const int tag = (int)(0x40000000u | (unsigned)rwSlot[k]);
          const int row = EvolveFindRowByTag(ctrl, tag);
          if (row < 0) {
            continue;
          }
          void *child = EvolveFindChild((EvoAccessor_t)EvoRebase(0x0042DEC0),
                                        arrThis, bound, g_childRowUids[rwSlot[k]],
                                        0, false);
          if (child) {
            EvolveWriteColumns(ctrl, row, child, rwPct[k], rwAct[k]);
            EvoReleaseItem(child);
            rewritten++;
          }
        }
        EvoDiag("post-refresh rewrite rows=%d of %d", rewritten, rwCount);
        // Readback datum: where did the first augment row land after the
        // refresh, and is the row array still carrying it?
        const int firstRow = EvolveFindRowByTag(ctrl, (int)0x40000000u);
        EvoDiag("post-refresh tag 40000000 row=%d count=%d", firstRow,
                *(int *)((char *)ctrl + 0x1D8));
      }
      __except (EXCEPTION_EXECUTE_HANDLER) {
        EvoDiag("post-refresh rewrite FAULTED (SEH swallowed)");
      }
    }
    if (appended || g_evolveUidCount != g_evoLastUidCount) {
      g_evoLastUidCount = g_evolveUidCount;
      EvoDiag("pass uids=%d listed=%d appended=%d", g_evolveUidCount, listedCount,
              appended ? 1 : 0);
    }
    if (win) {
      EvoDiag("post-hook state=%d dirty=%d", *(int *)((char *)win + 0x2F4),
              *(BYTE *)((char *)win + 0x2F8));
      if (g_evoScrollCtrl == ctrl) {
        *(int *)((char *)ctrl + 0x17C) = g_evoScrollTop;
        *(int *)((char *)ctrl + 0x20C) = g_evoScrollFlag;
        EvoDiag("restored scroll top=%x flag=%x", g_evoScrollTop, g_evoScrollFlag);
      }
    }
  }
  __except (EXCEPTION_EXECUTE_HANDLER) {
    EvoDiag("append pass FAULTED (SEH swallowed)");
  }
}

// The populate is __usercall(a1@ecx window, a2@edi arg), so a plain detour
// would clobber edi. This shim calls the trampoline with the untouched
// entry registers (the call itself matches the original's entry stack
// shape), then appends the tracked rows, then returns to the caller.
DETOUR_TRAMPOLINE_EMPTY(void __cdecl EvolvePopulate_Trampoline());

__declspec(naked) void EvolvePopulate_Shim() {
  __asm {
    pushad
    call EvoSaveScrollState
    popad
    call EvolvePopulate_Trampoline
    call EvolveTabAppendPass
    ret
  }
}

// Deactivated evolving items are drawn in red. The inventory item-button
// update (sub_694D20) picks a colour pair from +0x10c (evolving) and +0x132
// (activated) and stores it on the button:
//   694ef6  cmp byte ptr [eax+10Ch], 0
//   694efd  jz  not-evolving
//   694eff  cmp byte ptr [eax+132h], 0
//   694f09  jz  loc_694F17
//   694f0b  push 0FF00FF00h / push 0FF009600h   (activated: green)
//   694f17  push 0FFFF0000h / push 0FF960000h   (deactivated: red)
//   694f21  call sub_69A680                     (store the pair on the button)
// The non-evolving path calls sub_69A680(0xFFC0C0C0, 0xFFFFFFFF) (neutral grey
// + white). Give the deactivated branch that same pair - in its push order the
// bytes are push -1 (0xFFFFFFFF) then push 0xFFC0C0C0 - so "switched off" no
// longer paints the inventory red. Active stays green.
static void PatchEvolvingTint() {
  __try {
    const unsigned char want[10] = {0x68, 0x00, 0x00, 0xFF, 0xFF,
                                    0x68, 0x00, 0x00, 0x96, 0xFF};
    unsigned char have[10] = {};
    DWORD at = EvoRebase(0x00694F17);
    memcpy(have, (const void *)at, sizeof(have));
    if (memcmp(have, want, sizeof(want)) != 0) {
      EvoDiag("tint patch: signature mismatch, left stock");
      return;
    }
    const unsigned char neutral[10] = {0x68, 0xFF, 0xFF, 0xFF, 0xFF,
                                       0x68, 0xC0, 0xC0, 0xC0, 0xFF};
    PatchA((LPVOID)at, neutral, sizeof(neutral));
    EvoDiag("tint patch: deactivated evolving items render neutral");
  }
  __except (EXCEPTION_EXECUTE_HANDLER) {
    EvoDiag("tint patch FAULTED (SEH swallowed)");
  }
}

static void InitializeEvolvingTabDetours() {
  if (!baseAddress) {
    return;
  }
  // Both detours ride the populate's loop-tail signature guard in the
  // caller, so the addresses below match the loaded exe. AddDetour (not the
  // void AddDetourf wrapper) so an attach failure is recorded, not swallowed.
  BOOL tap = AddDetour(EvoRebase(0x00461120), (PBYTE)EvolveHandler_Detour,
                       (PBYTE)EvolveHandler_Trampoline, 20);
  BOOL pop = AddDetour(EvoRebase(0x00692050), (PBYTE)EvolvePopulate_Shim,
                       (PBYTE)EvolvePopulate_Trampoline, 20);
  EvoDiag("attach handler 0x461120 -> %d, populate 0x692050 -> %d (base %p)",
          (int)tap, (int)pop, (void *)baseAddress);
  BOOL acc = AddDetour(EvoRebase(0x0042DEC0), (PBYTE)EvoAccess_Detour,
                       (PBYTE)EvoAccess_Trampoline, 20);
  EvoDiag("attach accessor 0x42DEC0 -> %d", (int)acc);
  PatchEvolvingTint();
}


char bMySEQDetected = 3;

// Function Addr's
DWORD CXWndActivateAddr = 0x864100;
DWORD ValueSellMerchantAddr = 0x5E1690;
DWORD IsItemRentable = 0x5E0620;
DWORD IsItemDroppable = 0x5E06A0;
DWORD GetItemValue = 0x5E0800;
DWORD SetCCreateCameraAddr = 0x004950F0;
DWORD SelectCharacterAddr = 0x004F1A03;
typedef int(__fastcall *Activate_t)(CXWnd *thisptr);
typedef int(__fastcall *ValueSellMerchant_t)(DWORD *thisptr, float a2,
                                             float a3);
typedef int(__fastcall *SelectCharacter_t)(DWORD *thisptr, int a1, int a2,
                                           int a3);
typedef int(__fastcall *SetCCreateCamera_t)(DWORD thisptr);
Activate_t return_ActivateDet;
ValueSellMerchant_t return_ValueSellMerchantDet;
SetCCreateCamera_t return_SetCCreateCameraDet;
SelectCharacter_t return_SelectCharacterDet;
bool FirstSel = false;

DWORD currTime = 0;
bool SetTime = false;

std::map<std::string, LONGLONG> simpleFileList;

DWORD timeGetTimeVal = 0;

int __fastcall ValueSellMerchantHook(DWORD *thisptr, float a2, float a3) {
  int retVal = return_ValueSellMerchantDet(thisptr, a2, a3);
  int isDroppable =
      ((int(__thiscall *)(LPVOID, int))IsItemRentable)((LPVOID)thisptr, 1);
  int isRentable =
      ((int(__thiscall *)(LPVOID, int))IsItemDroppable)((LPVOID)thisptr, 1);
  int itemValue =
      ((int(__thiscall *)(LPVOID, int))GetItemValue)((LPVOID)thisptr, 1);
  if (retVal <= 0 && isDroppable && isRentable && itemValue > 0)
    retVal = 1;
  return retVal;
}

bool IsEvil(int race, int class_, int deity) {
  bool result = false; // eax in disasm

  if (race == 9 || race == 10 || race == 6 || race == 128)
    result = true;
  if (class_ == 11 || class_ == 5)
    result = true;
  if (deity == 1 || deity == 3 || deity == 4 || deity == 201 || deity == 203 ||
      deity == 206)
    result = true;
  return result;
}

char __fastcall SetCCreateCameraHook(DWORD thisptr) {
  if (pLocalPlayer && pDisplay && GetGameState() == GAMESTATE_CHARSELECT) {
    bool evil = IsEvil(pLocalPlayer->Data.Race, pLocalPlayer->Data.Class,
                       pLocalPlayer->Data.Deity);

    // For "load"
    // pLocalPlayer->Data.Z = 12.75f;
    // pLocalPlayer->Data.Y = 5.0f;
    // pLocalPlayer->Data.X = -316.0f;

    pLocalPlayer->Data.X = -254.48f;
    pLocalPlayer->Data.Y = 494.71f;
    pLocalPlayer->Data.Z = -271.0f;

    // if (evil)
    //{

    //	pLocalPlayer->Data.Z = -78.0f;
    //	pLocalPlayer->Data.X = -2466.0f;
    //	pLocalPlayer->Data.Y = -9;
    //	//pLocalPlayer->Data.Z = 12.75f;
    //	//pLocalPlayer->Data.Y = 5.0f;
    //	//pLocalPlayer->Data.X = -316.0f;
    //}
    // else
    //{
    //	//pLocalPlayer->Data.X = 0.0f;
    //	//pLocalPlayer->Data.Y = 0.0f;
    //	//pLocalPlayer->Data.Z = 10.0f;
    //}
    double result = 0.0f;
  }

  return return_SetCCreateCameraDet(thisptr);
  ;
}

int __fastcall SelectCharacterHook(DWORD *thisptr, int a2, int a3, int a4) {
  int retVal = return_SelectCharacterDet(thisptr, a2, a3, a4);

  if (pLocalPlayer && pDisplay && GetGameState() == GAMESTATE_CHARSELECT) {
    // bool evil = IsEvil(pLocalPlayer->Data.Race, pLocalPlayer->Data.Class,
    // pLocalPlayer->Data.Deity); if (evil)
    //{
    //	pLocalPlayer->Data.Z = 12.75f;
    //	pLocalPlayer->Data.Y = 5.0f;
    //	pLocalPlayer->Data.X = -316.0f;
    // }
    // else
    //{
    //	pLocalPlayer->Data.X = 0.0f;
    //	pLocalPlayer->Data.Y = 0.0f;
    //	pLocalPlayer->Data.Z = 10.0f;
    // }	{
    pLocalPlayer->Data.X = -254.48f;
    pLocalPlayer->Data.Y = 494.71f;
    pLocalPlayer->Data.Z = -271.0f;

    double result = 0.0f;
    result = ((DWORD(__thiscall *)(LPVOID, int, int))0x0049D620)(
        (LPVOID)pDisplay, 12, 0); // position on ground
    result = ((DWORD(__thiscall *)(LPVOID))0x00496AF0)(
        (LPVOID)pDisplay); // update player
    ((int(__thiscall *)(LPVOID))0x59ECF0)((LPVOID)pLocalPlayer); // move player
  }

  return retVal;
}

int fsize(FILE *fp) {

  int sz = 0;

  if (fp) {
    int prev = ftell(fp);
    fseek(fp, 0L, SEEK_END);
    sz = ftell(fp);
    fseek(fp, prev, SEEK_SET); // go back to where we were
  }
  return sz;
}
// 43C187 in Titanium

std::vector<std::string> splitpath(const std::string &str,
                                   const std::set<char> delimiters) {
  std::vector<std::string> result;

  char const *pch = str.c_str();
  char const *start = pch;
  for (; *pch; ++pch) {
    if (delimiters.find(*pch) != delimiters.end()) {
      if (start != pch) {
        std::string str(start, pch);
        result.push_back(str);
      } else {
        result.push_back("");
      }
      start = pch + 1;
    }
  }
  result.push_back(start);

  return result;
}

typedef HANDLE(__stdcall *CreateFileA_t)(LPCSTR s3dFile, DWORD a2, DWORD a3,
                                         LPSECURITY_ATTRIBUTES a4, DWORD a5,
                                         DWORD a6, HANDLE hTemplateFile);
CreateFileA_t return_CreateFileA;
HANDLE __stdcall /*CDisplay::*/
CreateFileAHook(LPCSTR s3dFile, DWORD a2, DWORD a3, LPSECURITY_ATTRIBUTES a4,
                DWORD a5, DWORD a6, HANDLE hTemplateFile) {
  std::string data = s3dFile;
  std::set<char> delims{'/'};

  std::vector<std::string> path = splitpath(data, delims);

  std::string dataFile = path.back();
  std::transform(dataFile.begin(), dataFile.end(), dataFile.begin(), ::tolower);

  if (strlen(dataFile.c_str()) > 1 && strstr(dataFile.c_str(), "s3d") != 0) {

    HANDLE file = return_CreateFileA(
        s3dFile, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL,
        OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file) {
      LARGE_INTEGER size;
      if (!GetFileSizeEx(file, &size)) {
        CloseHandle(file);
        return return_CreateFileA(s3dFile, a2, a3, a4, a5, a6, hTemplateFile);
      }
      simpleFileList[dataFile] = size.QuadPart;
      CloseHandle(file);
    }
  }
  return return_CreateFileA(s3dFile, a2, a3, a4, a5, a6, hTemplateFile);
}

// 4EECA0

int __fastcall CXWndActivateHook(CXWnd *thisptr) {
  // if ((DWORD)thisptr->pvfTable == (DWORD)0x009de408) //AltAdv Again
  //{
  //	((int(__thiscall*) (LPVOID, bool, bool, bool)) 0x00865290) (thisptr, 0,
  // 1, 1); 	return 0;
  // }

  if ((DWORD *)thisptr->pvfTable == (DWORD *)0x009ECDA8) // Leadership
  {
    ((int(__thiscall *)(LPVOID, bool, bool, bool))0x00865290)(thisptr, 0, 1, 1);
    return 0;
  }

  // if ((DWORD*)thisptr->pvfTable == (DWORD*)0x009EE940) //Leadership
  //{
  //	((int(__thiscall*) (LPVOID, bool, bool, bool)) 0x00865290) (thisptr, 0,
  // 1, 1); 	return 0;
  // }

  // if ((DWORD*)thisptr->pvfTable == (DWORD*)0x0064E9C0) //Adventure Window
  // Stats
  //{
  //	((int(__thiscall*) (LPVOID, bool, bool)) 0x005A0A80) (thisptr, 0, 1);
  //	return 0;
  // }

  // if ((DWORD*)thisptr->pvfTable == (DWORD*)0x0064E878) //Adventure Request
  //{
  //	((int(__thiscall*) (LPVOID, bool, bool)) 0x005A0A80) (thisptr, 0, 1);
  //	return 0;
  // }

  // if ((DWORD*)thisptr->pvfTable == (DWORD*)0x00653698) //DZ Window
  //{
  //	((int(__thiscall*) (LPVOID, bool, bool)) 0x005A0A80) (thisptr, 0, 1);
  //	return 0;
  // }

  // if ((DWORD*)thisptr->pvfTable == (DWORD*)0x0065BEB8) //Raid Window
  //{
  //	((int(__thiscall*) (LPVOID, bool, bool)) 0x005A0A80) (thisptr, 0, 1);
  //	return 0;
  // }

  // if ((DWORD*)thisptr->pvfTable == (DWORD*)0x00655B68) //Guild Management
  //{
  //	((int(__thiscall*) (LPVOID, bool, bool)) 0x005A0A80) (thisptr, 0, 1);
  //	return 0;
  // }

  // if ((DWORD*)thisptr->pvfTable == (DWORD*)0x00654598) // Find Location
  // Window
  //{
  //	((int(__thiscall*) (LPVOID, bool, bool)) 0x005A0A80) (thisptr, 0, 1);
  //	return 0;
  // }

  // if ((DWORD*)thisptr->pvfTable == (DWORD*)0x0065DE10) // Quest Journal
  //{
  //	((int(__thiscall*) (LPVOID, bool, bool)) 0x005A0A80) (thisptr, 0, 1);
  //	return 0;
  // }

  // if ((DWORD*)thisptr->pvfTable == (DWORD*)0x006538F0) // DZ Switch List
  //{
  //	((int(__thiscall*) (LPVOID, bool, bool)) 0x005A0A80) (thisptr, 0, 1);
  //	return 0;
  // }

  // if ((DWORD*)thisptr->pvfTable == (DWORD*)0x0065f5b0) // Journal
  //{
  //	((int(__thiscall*) (LPVOID, bool, bool)) 0x005A0A80) (thisptr, 0, 1);
  //	return 0;
  // }

  // if ((DWORD*)thisptr->pvfTable == (DWORD*)0x0064c220) // Tribute
  //{
  //	((int(__thiscall*) (LPVOID, bool, bool)) 0x005A0A80) (thisptr, 0, 1);
  //	return 0;
  // }

  // if ((DWORD*)thisptr->pvfTable == (DWORD*)0x00656f28) // Storyline
  //{
  //	((int(__thiscall*) (LPVOID, bool, bool)) 0x005A0A80) (thisptr, 0, 1);
  //	return 0;
  // }

  return return_ActivateDet(thisptr);
}

void __cdecl ResetMouseFlags() {
  DWORD ptr = *(DWORD *)0x00809DB4;
  if (ptr) {
    *(BYTE *)(ptr + 85) = 0;
    *(BYTE *)(ptr + 86) = 0;
    *(BYTE *)(ptr + 87) = 0;
    *(BYTE *)(ptr + 88) = 0;
  }

  *(DWORD *)0x00809320 = 0;
  *(DWORD *)0x0080931C = 0;
  *(DWORD *)0x00809324 = 0;
  *(DWORD *)0x00809328 = 0;
  *(DWORD *)0x0080932C = 0;
}

std::list<std::string> x86ProcessModuleList;

char bDetectedMQ2 = 0;

struct Checksum_Struct {
  uint16_t opcode;
  uint64_t checksum;
  char HDDSerial[512];
  char GPUString[256];
  char CPUBrandString[256];
  char CRC1[4];
  char CRC2[4];
  char CRC3[4];
  char CRC4[4];
  char CRC5[4];
  char DisplayW[4];
  char DisplayH[4];
};

struct SimpleChecksum_Struct {
  uint16_t opcode;
  uint64_t checksum;
  uint8_t data[3];
};

struct ProcessListEntry_Struct {
  char zoneName[260];
};

struct MacEntry_Struct {
  uint16_t opcode;
  BYTE address[8];
};

struct ProcessList_Struct {
  uint16_t opcode;
  uint8_t count;
  ProcessListEntry_Struct process[200];
};

struct FileList_Struct {
  uint16_t opcode;
  int NumEntries;
  ProcessListEntry_Struct Keys[200];
  uint64_t Values[200];
};

enum Options {
  NothingFound = 0,
  MQ2MainDetected = 1 << 0,
  ShowEQServerDetected = 1 << 1,
  ShowEQClientDetected = 1 << 2,
  MQ2ProcessDetected = 1 << 3,
  KenetixDetected = 1 << 4,
  EQTrainerDetected = 1 << 5,
  MMOLoader = 1 << 6,
  ShowEQTitleBar = 1 << 7
};

__int64 FileSize(const char *name) {
  struct _stat64 buf;
  if (_stat64(name, &buf) != 0)
    return -1; // error, could use errno to find out more

  return buf.st_size;
}

DETOUR_TRAMPOLINE_EMPTY(DWORD WINAPI GetModuleFileNameA_tramp(HMODULE, LPTSTR,
                                                              DWORD));

DWORD WINAPI GetModuleFileNameA_detour(HMODULE hMod, LPTSTR outstring,
                                       DWORD nSize) {
  DWORD allocsize = nSize;
  DWORD ret = GetModuleFileNameA_tramp(hMod, outstring, nSize);
  if (bExeChecksumrequested) {
    if (strstr(outstring, "eqgame.exe")) {
      bExeChecksumrequested = 0;
      PCHAR szProcessName = 0;
      szProcessName = strrchr(outstring, '\\');
      szProcessName[0] = '\0';
      sprintf_s(outstring, allocsize, "%s\\dinput8.dll", outstring);
    }
  }
  return ret;
}

DETOUR_TRAMPOLINE_EMPTY(unsigned char __cdecl SendExe_Tramp(DWORD));

unsigned char __cdecl SendExe_Tramp(DWORD);
unsigned char __cdecl SendExe_Detour(DWORD con) { return SendExe_Tramp(con); }

typedef struct BankRequest_Struct {
  uint8_t requestType;
  uint32_t entityid;
  float rate;
};

PLUGIN_API BOOL OnRecvInitBankerPacket(DWORD Type, PVOID Packet, DWORD Size) {
  if ((Size < 5) || !Packet) {
    return true;
  }

  BankRequest_Struct *bnkRequest = (BankRequest_Struct *)Packet;

  auto bankerNPC = bnkRequest->entityid > 0
                       ? (PSPAWNINFO)GetSpawnByID(bnkRequest->entityid)
                       : nullptr;

  if (bankerNPC) {
    if (bankerNPC->pSpawn) {
      EQPlayer *bankerPlayer = (EQPlayer *)bankerNPC->pSpawn;
      if (bankerPlayer) {
        switch (bnkRequest->requestType) {
        case 0: {
          pCurrentlyInteracting++;
          if (pBankWnd && ((CXWnd*)pBankWnd)->IsReallyVisible()) {
            ((CXWnd*)pBankWnd)->Show(false, false);
          }
          pMerchantWnd->Activate(bankerPlayer, bnkRequest->rate, 3, 2592000);
          break;
        }
        case 1: {
          if (pMerchantWnd && ((CXWnd*)pMerchantWnd)->IsReallyVisible()) {
            ((CXWnd*)pMerchantWnd)->Show(false, false);
          }
          pBankWnd->Activate(bankerPlayer);
          break;
        }
        default: {
          break;
        }
        }
      }
    }
  }

  return true;
}

#pragma pack(push, 1)
struct MulticlassCharSelectEntry_Struct {
  uint32_t classBitmask;
};

struct MulticlassCharSelect_Struct {
  uint32_t CharCount;
  MulticlassCharSelectEntry_Struct Entries[0];
};

struct CharSelectEquip {
  uint32_t Material;
  uint32_t Unknown1;
  uint32_t EliteModel;
  uint32_t HerosForgeModel;
  uint32_t Unknown2;
  uint32_t Color;
};

// NMS: Standard RoF2 Character Select Entry - Fixed for NMS server offsets
struct CharacterSelectEntry_Struct {
  char Name[64];
  uint32_t Class;
  uint32_t Race;
  uint8_t Level;
  uint8_t ShroudClass;
  uint32_t ShroudRace;
  uint16_t Zone;
  uint16_t Instance;
  uint8_t Gender;
  uint8_t Face;
  CharSelectEquip Equip[9];
  uint8_t Unknown15;
  uint8_t Unknown19;
  uint32_t DrakkinTattoo;
  uint32_t DrakkinDetails;
  uint32_t Deity;
  uint32_t PrimaryIDFile;
  uint32_t SecondaryIDFile;
  uint8_t HairColor;
  uint8_t BeardColor;
  uint8_t EyeColor1;
  uint8_t EyeColor2;
  uint8_t HairStyle;
  uint8_t Beard;
  uint8_t GoHome;
  uint8_t Tutorial;
  uint32_t DrakkinHeritage;
  uint8_t Unknown1;
  uint8_t Enabled;
  uint32_t LastLogin;
  uint8_t Unknown2;
};

struct CharacterSelect_Struct {
  uint32_t CharCount;
  uint32_t TotalChars;
  CharacterSelectEntry_Struct Entries[0];
};

#pragma pack(push, 1)
// NMS: Character Select Entry Data for NMS (Variable Length Names - skips name part)
struct CharacterSelectEntry_NMS_Data {
  uint8_t Class;
  uint32_t Race;
  uint8_t Level;
  uint8_t ShroudClass;
  uint32_t ShroudRace;
  uint16_t Zone;
  uint16_t Instance;
  uint8_t Gender;
  uint8_t Face;
  CharSelectEquip Equip[9];
  uint8_t Unknown15;
  uint8_t Unknown19;
  uint32_t DrakkinTattoo;
  uint32_t DrakkinDetails;
  uint32_t Deity;
  uint32_t PrimaryIDFile;
  uint32_t SecondaryIDFile;
  uint8_t HairColor;
  uint8_t BeardColor;
  uint8_t EyeColor1;
  uint8_t EyeColor2;
  uint8_t HairStyle;
  uint8_t Beard;
  uint8_t GoHome;
  uint8_t Tutorial;
  uint32_t DrakkinHeritage;
  uint8_t Unknown1;
  uint8_t Enabled;
  uint32_t LastLogin;
  uint8_t Unknown2;
};
#pragma pack(pop)

struct CharSelectInfo {
  char Name[64];
  uint32_t Classes;
  uint32_t OriginalClass;
};

CharSelectInfo g_CharSelectInfo[250] = {0};
uint32_t g_CharSelectCount = 0;

// NMS: Helper to process NMS character select packet (Sequential & Safe Parse)
void ProcessNMSCharSelect(char *buf, size_t size) {
  if (size < 4) return;

  uint32_t charCount = *(uint32_t *)buf;
  if (charCount == 0 || charCount > 250) return;

  size_t offset = 4;
  uint32_t charIndex = 0;

  while (charIndex < charCount && offset < size) {
    char *namePtr = buf + offset;

    // Find the length of the name up to the null-terminator
    size_t nameLen = 0;
    while (offset + nameLen < size && namePtr[nameLen] != '\0' && nameLen < 64) {
      nameLen++;
    }

    // Safety bounds check
    if (offset + nameLen >= size || namePtr[nameLen] != '\0') {
      break;
    }

    // The rest of the NMS Character Select Entry starts immediately after the null-terminator
    size_t dataOffset = offset + nameLen + 1;
    if (dataOffset + 274 > size) {
      break;
    }

    uint8_t *pData = (uint8_t *)(buf + dataOffset);

    // Save multiclass bitmask and set overrides
    strncpy_s(g_CharSelectInfo[charIndex].Name, sizeof(g_CharSelectInfo[charIndex].Name), namePtr, 63);
    g_CharSelectInfo[charIndex].Classes = *(uint32_t *)(pData + 243); // Deity field used for class bitmask
    g_CharSelectInfo[charIndex].OriginalClass = pData[0]; // Save original class ID before overriding

    // Override Class and ShroudClass to trigger GetClassDesc_Detour
    pData[0] = (uint8_t)(200 + charIndex);
    pData[6] = (uint8_t)(200 + charIndex);

    charIndex++;
    g_CharSelectCount = charIndex;

    // Move to next packed entry
    offset = dataOffset + 274;
  }
}


bool g_blockOutgoingPackets = false;
bool g_forceSkillAvailable = false;

extern BYTE GetSpoofClassForSkill(int skillId);

void TriggerLocalAbilityUI(int targetSkillId) {
  if (!pLocalPlayer || !EQADDR_DOABILITYLIST || !cmdDoAbility || !pCSkillMgr) {
    return;
  }

  int foundIdx = -1;
  for (int i = 0; i < 24; ++i) {
    if (EQADDR_DOABILITYLIST[i] == (DWORD)targetSkillId) {
      foundIdx = i;
      break;
    }
  }

  if (foundIdx != -1) {
    char szBuf[16];
    if (foundIdx >= 4 && foundIdx <= 9) {
      sprintf_s(szBuf, sizeof(szBuf), "%d", foundIdx - 3);
    } else if (foundIdx >= 0 && foundIdx <= 3) {
      sprintf_s(szBuf, sizeof(szBuf), "%d", foundIdx + 7);
    } else if (foundIdx >= 10 && foundIdx <= 17) {
      sprintf_s(szBuf, sizeof(szBuf), "%d", foundIdx + 1);
    } else {
      return;
    }

    BYTE spoofClass = GetSpoofClassForSkill(targetSkillId);
    PSPAWNINFO pPlayer = (PSPAWNINFO)pLocalPlayer;
    BYTE savedClass = pPlayer ? pPlayer->Class : 0;
    PCHARINFO2 pCI2 = GetCharInfo2();
    BYTE savedCI2Class = pCI2 ? (BYTE)pCI2->Class : 0;

    if (spoofClass > 0 && pPlayer) {
      pPlayer->Class = spoofClass;
      if (pCI2) pCI2->Class = spoofClass;
    }

    g_blockOutgoingPackets = true;
    g_forceSkillAvailable = true;

    cmdDoAbility((PSPAWNINFO)pLocalPlayer, szBuf);

    g_blockOutgoingPackets = false;
    g_forceSkillAvailable = false;

    if (spoofClass > 0 && pPlayer) {
      pPlayer->Class = savedClass;
      if (pCI2) pCI2->Class = savedCI2Class;
    }
  }
}


// ---------------------------------------------------------------------------
// NMS: shroud transforms need no client patch any more (retired 2026-11-15)
//
// The server used to apply a shroud with a runtime OP_Shroud self-transform,
// and that path needed three byte patches: NOP the 'mov [flt_DD2630],0' that
// nulled the local-player pointer (0x4C2F60), force the completion branch
// (0x4C2F85), and retarget the profile store at 0x579255 so the wire dword at
// block+0x350C landed in BaseProfile+0x340C instead of +0x3408. There were also
// /sit+/stand and hotbar re-show nudges for the class rebuild the transform
// caused.
//
// Form changes are a same-zone reload now: the server applies the form to the
// character before the zone-in profile is serialized, so the client builds it
// from the ordinary profile and OP_Shroud is never sent. All of the above is
// gone with it; the remaining AA pane scan bound below is a content contract,
// not shroud code.
//
// Keep ShroudPatchLog: its byte guard is what records a silently skipped patch.
// ---------------------------------------------------------------------------


// NMS: status log for the client byte-guards. Always compiled in: a guard
// mismatch means a patch silently did not apply, which a released build should
// record. Success lines are one short line per patch at startup.
static void ShroudPatchLog(const char *fmt, ...) {
  FILE *f = fopen("nms_client_patch.log", "a");
  if (!f)
    return;
  SYSTEMTIME st;
  GetLocalTime(&st);
  fprintf(f, "[%02d:%02d:%02d.%03d] ", st.wHour, st.wMinute, st.wSecond,
          st.wMilliseconds);
  va_list args;
  va_start(args, fmt);
  vfprintf(f, fmt, args);
  va_end(args);
  fprintf(f, "\n");
  fclose(f);
}

// NMS: power-source (Energeian orb) support. The server pushes per-instance
// charge via OP_PowerSource (0x4c89) as {slot, bag, charge, capacity}; the
// stock client handler expects a different bulk format, so this dll owns the
// opcode: it writes capacity into the item template's MaxPower (+0x588) and
// calls the native CONTENTS::SetPower (0x7B0F70), which clamps and refreshes
// the power bar. NMS_PS_DIAG additionally logs packet/dump detail to
// nms_client_powersource.log (keep 0 for release).
#ifndef NMS_PS_DIAG
#define NMS_PS_DIAG 0
#endif

static void PSLog(const char *fmt, ...) {
  FILE *f = fopen("nms_client_powersource.log", "a");
  if (!f)
    return;
  SYSTEMTIME st;
  GetLocalTime(&st);
  fprintf(f, "[%02d:%02d:%02d.%03d] ", st.wHour, st.wMinute, st.wSecond,
          st.wMilliseconds);
  va_list args;
  va_start(args, fmt);
  vfprintf(f, fmt, args);
  va_end(args);
  fprintf(f, "\n");
  fclose(f);
}

// Shim for reading the item template exactly like the native power setter:
// calling GetTpl() through a recast pointer dispatches vtbl[2] (thiscall).
struct PSCtl_Shim {
  virtual void *shim0();
  virtual void *shim1();
  virtual void *GetTpl();
};

// Shim to call the native CONTENTS::SetPower (eqgame 0x7B0F70, thiscall):
// clamps the value to [0, template MaxPower] and sets the dirty flag so the
// power bar UI refreshes.
struct PSSetPower_Shim {
  void SetPower(int value);
};

// NMS: apply a power-source packet {slot, bag, charge, capacity} ourselves.
// The stock 0x4c89 client handler expects a different (bulk) format and
// rejects small packets, so we own this opcode end to end.
static bool PSApplyPowerPacket(char *buf, size_t size) {
  if (!buf || size < 16)
    return false;
  const unsigned slot = *(unsigned *)(buf + 0);
  const unsigned bag = *(unsigned *)(buf + 4);
  const unsigned charge = *(unsigned *)(buf + 8);
  const unsigned capacity = *(unsigned *)(buf + 12);
  if (slot != 21 || bag != 0 || capacity == 0)
    return false;

  __try {
    PCHARINFO2 ci = GetCharInfo2();
    if (!ci || !ci->pInventoryArray)
      return false;
    PCONTENTS ps = ci->pInventoryArray->Inventory.PowerSource;
    if (!ps)
      return false;

    // 1) Template MaxPower gates and clamps everything; write it first.
    PSCtl_Shim *proxy = (PSCtl_Shim *)ps;
    unsigned char *tpl = (unsigned char *)proxy->GetTpl();
    if (!tpl)
      return false;
    *(unsigned *)(tpl + 0x588) = capacity;

    // 2) Native SetPower (clamps + marks dirty so the bar redraws).
    union {
      void (PSSetPower_Shim::*fn)(int);
      DWORD addr;
    } u;
    const DWORD base = (DWORD)GetModuleHandleA(NULL);
    u.addr = (DWORD)0x7B0F70 - 0x400000 + base;
    (((PSSetPower_Shim *)ps)->*u.fn)((int)charge);

    static unsigned last_charge = 0xFFFFFFFF;
    static unsigned last_cap = 0;
    if (charge != last_charge || capacity != last_cap) {
      last_charge = charge;
      last_cap = capacity;
      PITEMINFO it2 = ps->Item2;
      PSLog("applied power=%u capacity=%u tpl=%08X tpl_id=%u", charge,
            capacity, (unsigned)tpl, it2 ? (unsigned)it2->ItemNumber : 0);
    }
    return true;
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    PSLog("apply faulted (suppressed)");
    return false;
  }
}

#if NMS_PS_DIAG
// Dump the local player's power-source slot. Offsets per EQData.h:
//   CONTENTS::Power     @0x110  (per-instance current charge, 0x4c89 target)
//   CONTENTS::ItemSlot  @0x0b6  (client's own slot id for this item)
//   ITEMINFO::MaxPower  @0x588  (from the item packet's iqbs.Power field)
static void PSDumpContents(const char *when) {
  // NOTE: GetCharInfo2() dereferences pCharData which is not valid until the
  // player is fully in game — 0x00d2 also fires at character select, so the
  // whole body must stay inside the SEH guard.
  __try {
    PCHARINFO2 ci = GetCharInfo2();
    if (!ci || !ci->pInventoryArray) {
      PSLog("[%s] no charinfo/inventory", when);
      return;
    }
    PCONTENTS ps = ci->pInventoryArray->Inventory.PowerSource;
    if (!ps) {
      PSLog("[%s] powersource slot empty", when);
      return;
    }
    PITEMINFO it = ps->Item1;
    PSLog("[%s] ps=%08X power=%u slot=%u slot2=%04X item=%08X id=%u maxpower=%u name='%s'",
          when, (unsigned)ps, (unsigned)ps->Power, (unsigned)ps->ItemSlot,
          (unsigned)ps->ItemSlot2, (unsigned)it,
          it ? (unsigned)it->ItemNumber : 0, it ? (unsigned)it->MaxPower : 0,
          it ? it->Name : "");

    // Read the template the way SetPower does: virtual fn vtbl[2] (slot +8)
    // returns a pointer whose +0x588 is the clamp max. Also dump Item2.
    __try {
      PSCtl_Shim *proxy = (PSCtl_Shim *)ps;
      unsigned char *tpl = proxy ? (unsigned char *)proxy->GetTpl() : 0;
      unsigned maxp_tpl = tpl ? *(unsigned *)(tpl + 0x588) : 0;
      PITEMINFO it2 = ps->Item2;
      PSLog("[%s] vtbltpl=%08X tpl_maxpower=%u | item1=%08X item2=%08X item2_id=%u item2_maxpower=%u",
            when, (unsigned)tpl, maxp_tpl, (unsigned)ps->Item1,
            (unsigned)it2, it2 ? (unsigned)it2->ItemNumber : 0,
            it2 ? (unsigned)it2->MaxPower : 0);
      // Sentinel probe: hex windows over the template tail (StackSize/MaxPower/
      // Purity region) and the contents power region.
      if (tpl) {
        char hex[200];
        size_t off = 0;
        for (int i = 0x570; i < 0x5A8; i += 4) {
          off += (size_t)sprintf_s(hex + off, sizeof(hex) - off, "%08X ",
                                   *(unsigned *)(tpl + i));
        }
        PSLog("[%s] tpl[0x570..0x5A8]: %s", when, hex);
      }
      {
        char hex[120];
        size_t off = 0;
        for (int i = 0x0F8; i < 0x118; i += 4) {
          off += (size_t)sprintf_s(hex + off, sizeof(hex) - off, "%08X ",
                                   *(unsigned *)((unsigned char *)ps + i));
        }
        PSLog("[%s] ps[0x0F8..0x118]: %s", when, hex);
      }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
      PSLog("[%s] vtbl template read faulted", when);
    }

    // Equipment binding summary: which slots hold a CONTENTS whose template
    // failed to bind (Item1 == 0)? Compares the orb against known-good items.
    {
      int with_item = 0, unbound = 0;
      char missing[256];
      size_t off = 0;
      missing[0] = '\0';
      for (int i = 0; i < 23; ++i) {
        PCONTENTS c = ci->pInventoryArray->InventoryArray[i];
        if (!c)
          continue;
        if (c->Item1) {
          ++with_item;
        } else {
          ++unbound;
          off += (size_t)sprintf_s(missing + off, sizeof(missing) - off, "%s%d",
                                   (off ? "," : ""), i);
        }
      }
      PSLog("[%s] bind: ok=%d unbound=%d slots=[%s]", when, with_item,
            unbound, missing);
    }
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    PSLog("[%s] charinfo/contents read faulted (suppressed)", when);
  }
}

// RoF2 OP_ItemPacket (0x368e) wire layout:
//   [0x00] PacketType u32 (105 = char inventory), [0x04] item serialization
//   ItemSerializationHeader: +0x04 17-byte uid string, +0x1D slot_type u8,
//   +0x1E main_slot u16  (i.e. wire offsets 0x19/0x1A inside the serialization)
static void PSLogItemPacket(const char *buf, size_t size) {
  if (size < 32)
    return;
  unsigned packet_type = (unsigned)*(const uint32_t *)(buf + 0);
  unsigned main_slot = (unsigned)*(const uint16_t *)(buf + 4 + 26);
  bool has_orb = false;
  if (size > 9) {
    for (size_t i = 0; i + 9 < size; ++i) {
      if (memcmp(buf + i, "Energeian", 9) == 0) {
        has_orb = true;
        break;
      }
    }
  }
  if (!has_orb && main_slot != 21 && main_slot != 13)
    return;
  PSLog("itempacket size=%u type=%u main_slot=%u orb=%s", (unsigned)size,
        packet_type, main_slot, has_orb ? "yes" : "no");
  if (!has_orb && main_slot != 13)
    return;
  char path[MAX_PATH];
  SYSTEMTIME st;
  GetLocalTime(&st);
  sprintf_s(path, sizeof(path),
            "nms_psitem_s%02u_%02u%02u%02u_%03u.bin",
            main_slot, st.wHour, st.wMinute, st.wSecond,
            (unsigned)(GetTickCount() % 1000));
  FILE *f = fopen(path, "wb");
  if (f) {
    fwrite(buf, 1, size, f);
    fclose(f);
    PSLog("dumped to %s", path);
  }
}
#endif

// The client's AA pane builder walks AA ids 0..49998 only
// (eqgame+0x608CDF: 'cmp eax,0C34Fh' / jl), so every rank row above that is
// invisible to the window no matter what the row contains. EQS content does
// exceed it (the 61xxx-62xxx and 9xxxx custom bands, and the shroud bands), so
// widen the bound to 100000. This is a content contract, not shroud code: it
// applies to every character whether or not a form exists.
static void ApplyAAPaneScanFix(DWORD baseAddress) {
  const DWORD pBound = (DWORD)0x00608CE0 - 0x400000 + baseAddress;
  const unsigned char expect[4] = {0x4F, 0xC3, 0x00, 0x00};  // 0xC34F = 49999
  if (memcmp((const void *)pBound, expect, sizeof(expect)) == 0) {
    const unsigned int bound = 100000;
    PatchA((LPVOID)pBound, &bound, sizeof(bound));
    ShroudPatchLog("AA pane scan bound widened to %u @ %08X", bound, pBound);
  } else {
    const unsigned char *pb = (const unsigned char *)pBound;
    ShroudPatchLog("AA pane scan bound patch SKIPPED: %02X %02X %02X %02X @ %08X",
                   pb[0], pb[1], pb[2], pb[3], pBound);
  }
}


unsigned char __fastcall HandleWorldMessage_Trampoline(
    DWORD * con, DWORD edx, unsigned __int32 unk, unsigned __int16 opcode,
    char *buf, size_t size);



// Legends of Norrath (the in-game card game). eqgame hands the card game's DLL
// --username= and --sessionID= on its command line (setters 0x7A14B0 /
// 0x7A1460, argv built at 0x7A192E). On live the Station login filled the
// session id; on our server eqgame always passes "", so the card game fell
// back to its username/password box. With a session id it logs in by itself
// (LoginCommand_SendSessionID) as the EQ account -- no box. The card game's
// service accepts any id; anything of value goes through the zone server.
//
// This REPLACES the setter -- the original is never called. Its two copy
// loops jump back to 0x7A1462, inside the 5 bytes the detour overwrites, so
// running the trampoline crashed eqgame the moment it set the id at startup.
// Buffer 0xF800D0 is 0x40 bytes (the next global is 0xF80110).
DETOUR_TRAMPOLINE_EMPTY(void __cdecl LoNSetSessionID_Tramp(const char *));
void __cdecl LoNSetSessionID_Detour(const char *session) {
  // The token zone sent (OP_NMSLoNSession) is the only login world's card service
  // accepts; until it arrives, a placeholder the service refuses.
  if (const char *token = NMSLoN::Token()) {
    session = token;
  }
  if (!session || !*session) {
    session = "NMS";
  }
  char *buf = (char *)(((DWORD)0x00F800D0 - 0x400000) + baseAddress);
  _snprintf_s(buf, 0x40, _TRUNCATE, "--sessionID=%s", session);
}

// Legends of Norrath: the "Session Login -- Entering main lobby..." box never
// leaves on its own. WASessionLoginDialog's login-result handler (LoN RVA
// 0x4A6E50, __thiscall(dialog, event)) only sets that status on success and
// waits for a screen switch our service never triggers; its failure path closes
// the box with QWidget::close. So after a successful result, queue the same
// close for Qt's next pass -- QTimer::singleShot(0, box, SLOT(close())) -- rather
// than closing the box inside its own handler. Event fields come from LoN RVA
// 0xACAA0 (__thiscall(event, index)): each field has its type at +8 and value
// at +4; field 0 = success (type 1, bool), field 1 = reason (type 2, int; 0x4C =
// "register a username first", which must keep the box).
typedef const BYTE *(__thiscall *LoNEventArg_t)(void *event, int index);
typedef void(__cdecl *QtSingleShot_t)(int msec, void *receiver, const char *member);
typedef void(__fastcall *LoNLoginResult_t)(void *dialog, void *edx, void *event);
static LoNEventArg_t s_LoNEventArg = nullptr;
static QtSingleShot_t s_QtSingleShot = nullptr;
static LoNLoginResult_t s_LoNLoginResult_Tramp = nullptr;

void __fastcall LoNLoginResult_Detour(void *dialog, void *edx, void *event) {
  if (s_LoNLoginResult_Tramp) {
    s_LoNLoginResult_Tramp(dialog, edx, event);
  }
  if (!dialog || !event || !s_LoNEventArg || !s_QtSingleShot) {
    return;
  }
  const BYTE *ok = s_LoNEventArg(event, 0);
  const BYTE *why = s_LoNEventArg(event, 1);
  const bool success = ok && *(const int *)(ok + 8) == 1 && ok[4] != 0;
  const int reason = (why && *(const int *)(why + 8) == 2) ? *(const int *)(why + 4) : 0;
  if (success && reason != 0x4C) {
    s_QtSingleShot(0, dialog, "1close()");
  }
}

static bool NMS_StartsWithTCG(const char *s) {
  return s && (s[0] == 'T' || s[0] == 't') && (s[1] == 'C' || s[1] == 'c') &&
         (s[2] == 'G' || s[2] == 'g');
}

// 1 = a card-game window is on screen, 0 = none is, -1 = the UI is not up yet or could not
// be read (the caller must not judge the card game by it then).
//
// eqgame hosts Legends of Norrath without giving it a window of its own: the game draws
// into offscreen surfaces that eqgame blits into the UI screen "TCGWnd" (research/
// eqlib_LoN/LoN.h 55.1). A shown TCG screen is therefore the card game being on screen,
// and no TCG screen is the card game having closed -- the second close signal the
// soundtrack needs, because a close after a skirmish can leave LegendsOfNorrath.dll
// mapped. Read-only, and throttled to four scans a second: it runs from the frame pulse.
static int NMS_TCGWindowShown() {
  static int   s_shown = -1;
  static DWORD s_nextScan = 0;
  const DWORD now = GetTickCount();
  if (s_nextScan && (int)(now - s_nextScan) < 0) return s_shown;
  s_nextScan = now + 250;

  s_shown = -1;
  if (!ppWndMgr || !*ppWndMgr) return s_shown;
  PCXWNDMGR mgr = (PCXWNDMGR)*ppWndMgr;
  if (!mgr->pWindows || mgr->Count == 0 || mgr->Count > 4096) return s_shown;

  __try {
    for (DWORD i = 0; i < mgr->Count; ++i) {
      PCSIDLWND wnd = (PCSIDLWND)mgr->pWindows[i];
      if (!wnd) break;
      CXMLData *xml = ((CXWnd *)wnd)->GetXMLData();
      if (!xml || xml->Type != UI_Screen) continue;
      char id[64] = {0}, name[64] = {0};
      if (xml->ScreenID.Ptr) GetCXStr(xml->ScreenID.Ptr, id, sizeof(id));
      if (xml->Name.Ptr)     GetCXStr(xml->Name.Ptr, name, sizeof(name));
      if (!NMS_StartsWithTCG(id) && !NMS_StartsWithTCG(name)) continue;
      if (wnd->dShow) { s_shown = 1; return s_shown; }
    }
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    s_shown = -1;   // the UI was mid-rebuild; the next scan will tell
    return s_shown;
  }
  s_shown = 0;
  return s_shown;
}

// Called every frame (MQ2Pulse.cpp). LegendsOfNorrath.dll only loads when the
// player opens the card game, and closing it normally UNLOADS it (Qt too); the
// next open loads a fresh copy, usually at another address. (A close after a
// skirmish has been seen to leave the DLL mapped.) So the hook goes in on every
// load -- hooking only the first one left the box stuck on every later open until
// EQ was restarted. Only if the handler's first bytes are the
// build this was written against.
//
// DetourFunction builds a fresh trampoline per hook and keeps no list, so a hook
// whose DLL has since unloaded is simply forgotten: nothing ever writes into the
// freed memory (MQ's RemoveOurDetours would, at EQ exit).
void NMSLoNPulse() {
  static HMODULE seen = nullptr;
  HMODULE lon = GetModuleHandleA("LegendsOfNorrath.dll");
  // Casual PvP host patches: checked every frame, so a copy reloaded at the
  // same address is patched again too.
  NMSLoN::PvPHostPulse(lon);
  // Single-player game teardown: tells the soundtrack a skirmish / scenario / tutorial
  // ended even when the client sent no end report (a quit mid-play).
  NMSLoN::GamePulse(lon);
  // Soundtrack: the 2013 embedded build has no audio of its own (nms_lon_link.cpp).
  NMSLoN::MusicPulse(lon, NMS_TCGWindowShown());
  if (lon == seen) {
    return;
  }
  seen = lon;
  s_LoNLoginResult_Tramp = nullptr;  // the previous copy's code is gone
  s_QtSingleShot = nullptr;
  s_LoNEventArg = nullptr;
  if (!lon) {
    return;
  }
  HMODULE qtcore = GetModuleHandleA("QtCore4.dll");
  const BYTE *handler = (const BYTE *)lon + 0x4A6E50;
  const BYTE *getter = (const BYTE *)lon + 0xACAA0;
  if (!qtcore || handler[0] != 0x6A || handler[1] != 0xFF || handler[2] != 0x68 ||
      getter[0] != 0x56 || getter[1] != 0x8B || getter[2] != 0xF1) {
    return;  // a different LoN build: leave the box alone
  }
  QtSingleShot_t shot = (QtSingleShot_t)GetProcAddress(
      qtcore, "?singleShot@QTimer@@SAXHPAVQObject@@PBD@Z");
  if (!shot) {
    return;
  }
  s_QtSingleShot = shot;
  s_LoNEventArg = (LoNEventArg_t)getter;
  s_LoNLoginResult_Tramp = (LoNLoginResult_t)DetourFunction((PBYTE)handler, (PBYTE)LoNLoginResult_Detour);
}


unsigned char __fastcall HandleWorldMessage_Detour(DWORD *con, DWORD edx,
                                                   unsigned __int32 unk,
                                                   unsigned __int16 opcode,
                                                   char *buf, size_t size) {
  if (opcode == 0x2d18) { // OP_ZoneChange (S->C): old zone connection is being torn down
    NMS_InvalidateZoneUdpConnection();
  }
#if NMS_PS_DIAG
  // RoF2 OP_ItemPacket: log the orb's item serialization (and any slot-21 item)
  if (opcode == 0x368e) {
    PSLogItemPacket(buf, size);
  }
  // RoF2 OP_PowerSource: fully owned — apply charge/capacity via the native
  // SetPower and skip the stock handler (it expects a different format).
  if (opcode == 0x4c89) {
    PSLog("recv opcode=0x4c89 size=%u [0]=%u [4]=%u [8]=%u [12]=%u",
          (unsigned)size,
          size >= 4 ? (unsigned)*(uint32_t *)(buf + 0) : 0,
          size >= 8 ? (unsigned)*(uint32_t *)(buf + 4) : 0,
          size >= 12 ? (unsigned)*(uint32_t *)(buf + 8) : 0,
          size >= 16 ? (unsigned)*(uint32_t *)(buf + 12) : 0);
    if (PSApplyPowerPacket(buf, size)) {
      PSDumpContents("after-apply");
      return 1;
    }
    // Fallback: let the native handler see it (it rejects <40-byte packets).
    unsigned char ps_ret =
        HandleWorldMessage_Trampoline(con, edx, unk, opcode, buf, size);
    PSDumpContents("after-handler-fallback");
    return ps_ret;
  }
#else
  // RoF2 OP_PowerSource: apply charge/capacity via the native SetPower; fall
  // back to the stock handler (which rejects small packets) on any failure.
  if (opcode == 0x4c89 && PSApplyPowerPacket(buf, size))
    return 1;
#endif
  // Capture the real zone UdpConnection* via the Send hook instead — see UdpSend_Detour
  // Capture bitmask from OP_ServerAuthStats for deferred CAuth response
  if (opcode == 0x1338 && size >= 4) {
      uint32_t count = *(uint32_t *)buf;
      if (count < 1000 && size >= 4 + (count * 12)) {
          for (uint32_t i = 0; i < count; ++i) {
              uint32_t key = *(uint32_t *)(buf + 4 + (i * 12));
              uint64_t val = *(uint64_t *)(buf + 8 + (i * 12));
              if (key == 1) { // eStatClassesBitmask
                  g_cauth_bitmask = (uint32_t)val;
                  break;
              }
          }
      }
  }

  if (opcode == 0x1340) {
    // Determine start of struct based on whether opcode is embedded in buf
    // (In HandleWorldMessage, opcode is passed separately, but buffer might still start with it in some server emulators. 
    // EQEmu WorldMessage typically doesn't include the opcode in the buffer.)
    MulticlassCharSelect_Struct *pPacket = (MulticlassCharSelect_Struct *)buf;
    
    // Safety check against malicious/corrupted size
    if (pPacket->CharCount > 0 && pPacket->CharCount < 250) {
      // Ensure we don't read past the end of the buffer
      if (size >= sizeof(uint32_t) + (pPacket->CharCount * sizeof(MulticlassCharSelectEntry_Struct))) {
        for (uint32_t i = 0; i < pPacket->CharCount; i++) {
          g_CharSelectInfo[i].Classes = pPacket->Entries[i].classBitmask;
        }
      }
    }
    return 1; // suppress packet
  }

  // NMS: Hook OP_SendCharInfo (0x4513 / 0x00d2) to read multiclass data (Multiclass way)
  if (opcode == 0x4513 || opcode == 0x00d2) {
    ProcessNMSCharSelect(buf, size);
#if NMS_PS_DIAG
    PSDumpContents("charinfo");
#endif
  }
  {
    WhoMulticlass *wm = WhoMulticlass::GetInstance();
    if (wm && !wm->OnIncomingMessage((uint32_t)opcode, buf, (uint32_t)size))
      return 1;
  }


  // Dispatch incoming packets to MultiPet (handles OP_PetList 0x1341).
  // Returns false to suppress the packet.
  {
    MultiPet *mp = MultiPet::GetInstance();
    if (mp && !mp->OnIncomingMessage((uint32_t)opcode, buf, (uint32_t)size))
      return 1; // MultiPet suppressed this packet — do not forward to client
  }

  switch (opcode) {
  // 0x6989 (OP_DisciplineTimer) must pass through UNTOUCHED: the banded TimerID (>=20) is the
  // g_discTimers map key. A pre-banding relic here rewrote it mod-20 "for" the native 20-slot
  // array, which sent the server's AA-reduced ready-time to the wrong key and left discs stuck
  // on their full base recast (Hastened Furious/Defensive Poses bug).
  case 0x1338:
    OnRecvServerAuthStatLabelPacket(opcode, buf, size);
    break;
  case 0x1339: {
      // New per-skill combat timer payload (magic 'NMSK'): consume it for the
      // per-skill timer table. Anything else keeps the legacy banker handling.
      if (NMS_CombatTimers_OnPacket(buf, (uint32_t)size)) {
          return 1;
      }
      OnRecvInitBankerPacket(opcode, buf, size);
      HandleWorldMessage_Trampoline(con, edx, unk, opcode, buf, size);
      return 1;
  }
  case 0x140A: // OP_NMSWindowData -- script windows (arcade)
      NMSWin::Manager::Get().OnPacket(buf, size);
      return 1; // Suppress from native client
      break;
  case 0x1402: // OP_WaypointList
      WaypointsWnd::OnIncomingPacket(opcode, buf, size);
      return 1; // Suppress from native client
      break;
  case 0x140C: // OP_NmsLootOffer -- /nmsloot personal loot offers (our window's protocol)
      LootWnd::OnIncomingPacket(opcode, buf, size);
      return 1; // Suppress from native client
      break;
  case 0x141C: // OP_NMSLoNSession -- the card game's login token + where to relay it
      NMSLoN::OnSession(buf, size);
      return 1; // Suppress: RoF2 knows nothing about this opcode
  case 0x1341:
    // OP_PetList is handled by MultiPet above.
    // This case is kept to avoid routing the opcode elsewhere if
    // MultiPet is not initialized (falls through to trampoline).
    break;
  case 0x6b6d: { // OP_AltCurrency
    unsigned char ret = HandleWorldMessage_Trampoline(con, edx, unk, opcode, buf, size);
    if (gGameState == GAMESTATE_INGAME && pLocalPlayer && ppInventoryWnd && *ppInventoryWnd && ((CXWnd*)*ppInventoryWnd)->IsReallyVisible()) {
      CXWnd* pButton = ((CSidlScreenWnd*)*ppInventoryWnd)->GetChildItem("AltCurr_DisplayMissingButton");
      if (pButton) {
        ((CXWnd*)*ppInventoryWnd)->WndNotification(pButton, XWM_LCLICK, nullptr);
      }
    }
    return ret;
  }
  default:
    break;
  }
  return HandleWorldMessage_Trampoline(con, edx, unk, opcode, buf, size);
}

DETOUR_TRAMPOLINE_EMPTY(unsigned char __fastcall WorldRoutePacket_Trampoline(
    void *thisPtr, void *edx, void *connection, char *buf, uint32_t size));

// --- World Authentication Hook (for early packets during login) ---
unsigned char __fastcall WorldRoutePacket_Detour(void *thisPtr, void *edx,
                                                 void *connection, char *buf,
                                                 uint32_t size) {
  if (!buf || size < 2)
    return WorldRoutePacket_Trampoline(thisPtr, edx, connection, buf, size);

  unsigned __int16 opcode = *(unsigned __int16 *)buf;

  if (opcode == 0x4c44) { // OP_ZoneServerInfo: new zone connection about to be established
    NMS_InvalidateZoneUdpConnection();
  }

  if (opcode == 0x1340) {
    if (size >= 2 + sizeof(uint32_t)) {
      // Skip the 2-byte opcode at the start of the buffer
      MulticlassCharSelect_Struct *pPacket =
          (MulticlassCharSelect_Struct *)(buf + 2);

      if (pPacket->CharCount > 0 && pPacket->CharCount < 250) {
        if (size >= 2 + sizeof(uint32_t) + (pPacket->CharCount * sizeof(MulticlassCharSelectEntry_Struct))) {
          for (uint32_t i = 0; i < pPacket->CharCount; i++) {
            g_CharSelectInfo[i].Classes = pPacket->Entries[i].classBitmask;
          }
        }
      }
    }
    return 1; // suppress packet
  }

  // NMS: Hook OP_SendCharInfo (0x4513 / 0x00d2) in WorldRoute (Multiclass way)
  if (opcode == 0x4513 || opcode == 0x00d2) {
    if (size >= 2 + 4) {
      ProcessNMSCharSelect(buf + 2, size - 2);
    }
  }
#if NMS_PS_DIAG
  if (opcode == 0x368e && buf && size >= 6) {
    PSLogItemPacket(buf + 2, size - 2); // strip 2-byte wire opcode prefix
  }
  if (opcode == 0x00d2) {
    PSDumpContents("charinfo-worldroute");
  }
#endif

  return WorldRoutePacket_Trampoline(thisPtr, edx, connection, buf, size);
}

DETOUR_TRAMPOLINE_EMPTY(unsigned char __fastcall UdpRoutePacket_Trampoline(
    void *thisPtr, void *edx, uint32_t unk, unsigned __int16 opcode, char *buf,
    uint32_t size));

// --- UDP Connection Hook ---
unsigned char __fastcall UdpRoutePacket_Detour(void *thisPtr, void *edx,
                                               uint32_t unk,
                                               unsigned __int16 opcode,
                                               char *buf, uint32_t size) {
#if NMS_PS_DIAG
  // Temporary: opcode histogram (deduped) so we can see which packets route
  // through this layer at zone-in.
  {
    static unsigned __int16 last_op = 0xFFFF;
    static uint32_t last_sz = 0;
    static unsigned rep = 0;
    static unsigned total = 0;
    if (total < 4000) {
      if (opcode == last_op && size == last_sz) {
        ++rep;
      } else {
        if (rep > 0)
          PSLog("udp op=0x%04x size=%u (x%u)", last_op, (unsigned)last_sz, rep);
        PSLog("udp op=0x%04x size=%u", opcode, (unsigned)size);
        last_op = opcode;
        last_sz = size;
        rep = 0;
        ++total;
      }
    }
  }
  if (opcode == 0x368e && buf) {
    PSLogItemPacket(buf, size);
  }
  if (opcode == 0x00d2) {
    PSDumpContents("charinfo-udp");
  }
#endif
  if (opcode == 0x4513 || opcode == 0x00d2) {
    if (size >= 4) {
      ProcessNMSCharSelect(buf, size);
    }
  }

  // OP_DisciplineTimer is now intercepted and unshifted in HandleWorldMessage_Detour

  return UdpRoutePacket_Trampoline(thisPtr, edx, unk, opcode, buf, size);
}

DETOUR_TRAMPOLINE_EMPTY(unsigned char __fastcall HandleWorldMessage_Trampoline(
    DWORD *con, DWORD edx, unsigned __int32 unk, unsigned __int16 opcode,
    char *buf, size_t size));

unsigned char __fastcall SendMessage_Trampoline(DWORD *, unsigned __int32,
                                                unsigned __int32, char *buf,
                                                size_t, DWORD, DWORD);

// UdpConnection::Send hook — captures the real zone UdpConnection* (this/ECX)
// Called constantly by the game, so g_zone_udp_con is populated within milliseconds of zone load.
// Signature: __thiscall -> hooked as __fastcall with dummy EDX
bool __fastcall UdpSend_Detour(DWORD *con, DWORD edx, DWORD arg1, const char *buf, size_t size);
DETOUR_TRAMPOLINE_EMPTY(bool __fastcall UdpSend_Trampoline(DWORD *con, DWORD edx, DWORD arg1, const char *buf, size_t size));

bool __fastcall UdpSend_Detour(DWORD *con, DWORD edx, DWORD arg1, const char *buf, size_t size) {
    if (g_blockOutgoingPackets) {
        return true;
    }
    // Capture once we're in zone (bitmask received = we're past world auth)
    if (con && g_cauth_bitmask) {
        g_zone_udp_con = con;
        // Safe point for deferred packets: con is the connection the game is
        // sending on right now. Never use a cached pointer from Render/Heartbeat
        // for these because zoning frees the old UdpConnection.
        FireCAuthHandshake();
        NMSWin::Manager::Get().FlushPendingHelloOnLiveConnection();
    }
    // NMS: Slam (UseSkill 111) runs through Bash (skill 10) inside DoAttack and
    // the stock send path labels the packet skill 10. While a Slam attack is on
    // the stack, retag the outgoing OP_CombatAbility as skill 111 so the server
    // times Slam separately from Bash. Buffer layout: u16 opcode (0x3eba),
    // u32 target, u32 atk/slot (100 for a combat skill), u32 skill; size 14.
    if (g_nmsSlamPacketActive && buf && size == 14) {
        uint16_t opcode = 0;
        uint32_t atk = 0, skill = 0;
        memcpy(&opcode, buf, sizeof(opcode));
        memcpy(&atk, buf + 6, sizeof(atk));
        memcpy(&skill, buf + 10, sizeof(skill));
        if (opcode == 0x3eba && atk == 100 && skill == 10) {
            const uint32_t slam_skill = 111;
            memcpy(const_cast<char*>(buf) + 10, &slam_skill, sizeof(slam_skill));
        }
    }
    return UdpSend_Trampoline(con, edx, arg1, buf, size);
}


// Called from UdpSend_Detour while con is the connection the game is using now.
void FireCAuthHandshake()
{
    // DISABLED — g_cauth_send_con was CEverQuest*, not UdpConnection*. Now using g_zone_udp_con.
    // Re-enabled below using the correct pointer.
    if (g_cauth_sent || g_cauth_bitmask == 0 || !g_zone_udp_con)
        return;

    if (!pLocalPlayer)
        return;

    uint32_t spawnID = ((PSPAWNINFO)pLocalPlayer)->SpawnID;
    if (spawnID == 0)
        return;

    uint32_t private_key = 352236586;
    uint64_t hashValue   = (uint64_t)g_cauth_bitmask * (uint64_t)spawnID;

    // XOR the 8-byte hash with the key exactly as the server does
    char *hb = (char *)&hashValue;
    char *kb = (char *)&private_key;
    for (size_t i = 0; i < sizeof(hashValue); ++i)
        hb[i] ^= kb[i % sizeof(private_key)];

    // Build the full packet: 2-byte opcode + AuthResponse_Struct (char[256] + int)
    // Total = 262 bytes.  authHash[0..7] = XOR'd hash, rest zero, unk = 0.
    static char pkt[262];
    memset(pkt, 0, sizeof(pkt));
    uint16_t oc = 0x7777;
    memcpy(pkt,     &oc, 2);  // opcode
    memcpy(pkt + 2, hb,  8);  // authHash[0..7]
    // authHash[8..255] zero, unk (pkt+258) zero



    UdpSend_Trampoline((DWORD*)g_zone_udp_con, 0, 0, pkt, sizeof(pkt));
    g_cauth_sent = true;

}


EQClasses::CXWnd* FindAAChildRecursive(EQClasses::CXWnd* parent, const char* name) {
    if (!parent) return nullptr;
    EQClasses::CXWnd* child = parent->GetChildItem((PCHAR)name);
    if (child) return child;

    CXWND* pRawParent = (CXWND*)parent;
    if (pRawParent) {
        CXWND* curr = (CXWND*)pRawParent->pFirstChildWnd;
        while (curr) {
            EQClasses::CXWnd* found = FindAAChildRecursive((EQClasses::CXWnd*)curr, name);
            if (found) return found;
            curr = (CXWND*)curr->pNextSiblingWnd;
        }
    }
    return nullptr;
}

unsigned char __fastcall SendMessage_Detour(DWORD *con, unsigned __int32 unk,
                                            unsigned __int32 channel, char *buf,
                                            size_t size, DWORD a6, DWORD a7) {
  DWORD retval = 0;
  bExeChecksumrequested = 1;
  uint16_t opcode = 0;
  memcpy(&opcode, buf, 2);


  SimpleLog("SendMessage_Detour: Opcode 0x%04x, size %u", opcode, size);

  if (g_blockOutgoingPackets) {
      SimpleLog("SendMessage_Detour: Outgoing packet blocked by g_blockOutgoingPackets");
      return 1; // Suppress outgoing packets simulated from the UI detour
  }

  if (WaypointsWnd::OnOutgoingPacket((uint16_t)opcode, buf, size)) {
      SimpleLog("SendMessage_Detour: Outgoing packet suppressed by WaypointsWnd");
      return 1; // Suppressed
  }

  // NMS: Hook OP_AAAction (0x424e or 0x01e9) to rewrite action from aaActionBuy (3) to aaActionBuyAll (4) if "Train All" checkbox is checked
  if ((opcode == 0x424e || opcode == 0x01e9) && size >= 18) {
    SimpleLog("SendMessage_Detour: Intercepted AAAction packet. pAAWnd is %p", pAAWnd);
    if (pAAWnd) {
      EQClasses::CCheckBoxWnd* chk = nullptr;
      const char* names[] = {
        "AA_TrainAllCheckbox", "AA_TrainAllCheckBox",
        "TrainAllCheckbox", "TrainAllCheckBox",
        "AA_TrainAll", "TrainAll",
        "TrainAllBtn", "TrainAllButton"
      };
      for (const char* name : names) {
        chk = (EQClasses::CCheckBoxWnd*)FindAAChildRecursive((EQClasses::CXWnd*)pAAWnd, name);
        if (chk) {
          SimpleLog("SendMessage_Detour: Found checkbox: %s (Checked: %d)", name, chk->Checked);
          break;
        }
      }

      if (chk && chk->Checked) {
        uint32_t* pAction = (uint32_t*)(buf + 2);
        uint32_t* pAbility = (uint32_t*)(buf + 6);
        SimpleLog("SendMessage_Detour: Train All is checked! Overriding action %u for ability %u to aaActionBuyAll (4)", *pAction, *pAbility);
        if (*pAction == 3) { // aaActionBuy
          *pAction = 4; // aaActionBuyAll
        }
      } else if (!chk) {
        SimpleLog("SendMessage_Detour: Did NOT find Train All checkbox recursively!");
      }
    }
  }

  if (opcode == 0xf13 || opcode == 0x578f) {
    if (isMQ2PreventionEnabled) {
      DWORD var = 0;
      auto charToBreak = rand();
      var = (((DWORD)0x009DD250 - 0x400000) + baseAddress);
      PatchA((DWORD *)var, (DWORD *)&charToBreak, 4);

      charToBreak = rand();
      var = (((DWORD)0x009DD254 - 0x400000) + baseAddress);
      PatchA((DWORD *)var, (DWORD *)&charToBreak, 4);

      charToBreak = rand();
      var = (((DWORD)0x009DD258 - 0x400000) + baseAddress);
      PatchA((DWORD *)var, (DWORD *)&charToBreak, 4);

      charToBreak = rand();
      var = (((DWORD)0x009DD25C - 0x400000) + baseAddress);
      PatchA((DWORD *)var, (DWORD *)&charToBreak, 4);

      charToBreak = rand();
      var = (((DWORD)0x009DD260 - 0x400000) + baseAddress);
      PatchA((DWORD *)var, (DWORD *)&charToBreak, 4);
    }

    if (isChecksumFixEnabled && opcode == 0xf13) {
      SimpleLog("SendMessage_Detour: isChecksumFixEnabled is true, overriding checksum");
      Checksum_Struct *cs = (Checksum_Struct *)buf;
      SimpleChecksum_Struct *scs = new SimpleChecksum_Struct;
      memset(scs, 0, sizeof(SimpleChecksum_Struct));
      scs->opcode = 0xf13;
      scs->checksum = cs->checksum;

      retval = SendMessage_Trampoline(con, unk, channel, (char *)scs,
                                      sizeof(Checksum_Struct), a6, a7);

      delete scs;

      return retval;
    }
  }
  retval = SendMessage_Trampoline(con, unk, channel, buf, size, a6, a7);
  return retval;
}

DETOUR_TRAMPOLINE_EMPTY(unsigned char __fastcall SendMessage_Trampoline(
    DWORD *, unsigned __int32, unsigned __int32, char *buf, size_t, DWORD,
    DWORD));
DETOUR_TRAMPOLINE_EMPTY(unsigned char __fastcall SetDeviceGammaRamp_Trampoline(
    HDC hdc, LPVOID lpRamp));

signed int ProcessGameEvents_Hook() {
  DWORD oldTimeGetTimeVal = 0;
  return return_ProcessGameEvents();
}

void SkipLicense() {
  // char str[255];
  // DWORD ff;
  // sprintf(str, "%d",*(DWORD*)(0x807DFC));
  // MessageBox(NULL, str, NULL, MB_OK);
  // DWORD offset = (DWORD)eqmain_dll + 0x255D2;
  // const char test1[] = { 0xEB }; // , 0x90, 0x90, 0x90, 0x90, 0x90};
  // PatchA((DWORD*)offset, &test1, sizeof(test1));
}

void SkipSplash() {
  // Set timer for intro splash screens to 0

  ////gypsies
  // const char test1[] = { 0x90, 0x90, 0x90 };
  // PatchA((DWORD*)0x004798ED, &test1, sizeof(test1));

  ////skeletons
  // const char test2[] = { 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90 };
  // PatchA((DWORD*)0x0048276F, &test2, sizeof(test2));

  ////PVP Attack
  // const char test3[] = { 0xEB, 0x39, 0x90, 0x90, 0x90, 0x90 };
  // PatchA((DWORD*)0x0047EC22, &test3, sizeof(test3));

  // const char test4[] = { 0xEB, 0x09, 0x90, 0x90, 0x90, 0x90 };
  // PatchA((DWORD*)0x0047EC78, &test4, sizeof(test4));

  // const char test5[] = { 0xEB, 0xD8, 0x90, 0x90, 0x90, 0x90 };
  // PatchA((DWORD*)0x000047EC83, &test5, sizeof(test5)); // 0047EC83 | EB D8 |
  // jmp eqgame.47EC5D                       | item bonuses
  /*const char test3[] = { 0x2a, 0x06 };
  PatchA((DWORD*)0x0051E323, &test3, sizeof(test3));
  PatchA((DWORD*)0x0051E521, &test3, sizeof(test3));
  PatchA((DWORD*)0x0051E5FB, &test3, sizeof(test3));*/
  /*const char test1[] = { 0x00, 0x00 }


  //gypsies

  DWORD offset = (DWORD)eqmain_dll + 0x21998;
  PatchA((DWORD*)offset, &test1, sizeof(test1));

  const char test2[] = { 0x01 }; // , 0x90, 0x90, 0x90, 0x90, 0x90};

  const char test3[] = { 0x90, 0x90, 0x90, 0xEB, 0x36 }; // , 0x90, 0x90, 0x90,
  0x90, 0x90};

  const char test4[] = { 0x57 }; // , 0x90, 0x90, 0x90, 0x90, 0x90};

  const char test5[] = { 0x90, 0x90, 0x90, 0x90 }; // , 0x90, 0x90, 0x90, 0x90,


  const char test6[] = { 0xE9, 0xB6, 0x02, 0x00, 0x00, 0x90, 0x90, 0x90, 0x90,
  0x90, 0x90, 0x90 }; // , 0x90, 0x90, 0x90, 0x90,

  const char test7[] = { 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90 };

  const char test8[] = { 0x3B, 0xC1, 0x81, 0xC7, 0xE8, 0x03, 0x00, 0x00 };

  //Dual Wield for rangers
  PatchA((DWORD*)0x004D2800, &test2, sizeof(test2));
  PatchA((DWORD*)0x004D280C, &test2, sizeof(test2));
  PatchA((DWORD*)0x004D2828, &test2, sizeof(test2));
  //Meditate
  PatchA((DWORD*)0x004D304C, &test2, sizeof(test2));
  //Double Attack
  PatchA((DWORD*)0x004D25FD, &test2, sizeof(test2));

  //Mana at any level on rangers fix
  PatchA((DWORD*)0x004B949C, &test3, sizeof(test3));

  //Target label shows name
  PatchA((DWORD*)0x0043622A, &test4, sizeof(test4));

  //Instantly scribe spells
  PatchA((DWORD*)0x00043514F, &test5, sizeof(test5));

  //No local coord evac on zoning fail
  //PatchA((DWORD*)0x0005461F4, &test6, sizeof(test6));

  //Bard songs have modifier when calculating the value sent by the server, even
  if you're not a bard. Use 1.0 multiplier for non-bard spells on the server.
  PatchA((DWORD*)0x004CA16A, &test7, sizeof(test7));

  //Increase stat cap increase granted by AAs to be 1000 instead of 25 max.
  PatchA((DWORD*)0x004B7D45, &test8, sizeof(test8));
  */

  // PatchA((void*)0x0050C06E, "\x00", 1); //Group pet health removal
  // PatchA((void*)0x00545001, "\xEB", 1); //Self pet health removal
  // PatchA((void*)0x005540D1, "\xEB", 1); //Skills (open/inspect) removal
  // PatchA((void*)0x0046356A, "\xE9\xD6\x0D\x00\x00\x90\x90\x90\x90", 9);
  // //Find Window removal (Button exists, but does nothing.)
  // PatchA((void*)0x00464141, "\xE9\xFF\x01\x00\x00\x90\x90\x90\x90", 9); //DZ
  // Window (All forms of hotkey disabled.) PatchA((void*)0x004642F2,
  // "\xEB\x51\x90", 3); //Task Selection Window disabled.
  // PatchA((void*)0x004A71D6, "\xE9\x2D\x01\x00", 4); //Left Click Shows Target
  // Help Disabled and cannot be re-enabled. return_ActivateDet =
  // (Activate_t)DetourFunction((PBYTE)CXWndActivateAddr,
  // (PBYTE)CXWndActivateHook); // Almost all non-classic windows have been
  // disabled. return_ValueSellMerchantDet =
  // (ValueSellMerchant_t)DetourFunction((PBYTE)ValueSellMerchantAddr,
  // (PBYTE)ValueSellMerchantHook); // Items sold to greedy merchants that are
  // sold at 0cp are now sold at 1cp return_SetCCreateCameraDet =
  // (SetCCreateCamera_t)DetourFunction((PBYTE)0x507b30,
  // (PBYTE)SetCCreateCameraHook); // Character Creation screen hook for
  // position based on class/race/deity. return_SelectCharacterDet =
  // (SelectCharacter_t)DetourFunction((PBYTE)SelectCharacterAddr,
  // (PBYTE)SelectCharacterHook); // Character Selection screen hook for
  // position based on class/race/deity. PatchA((void*)0x004AAA15, "\xB8", 1);
  // //For Character Selection. Tells client to load "load.s3d" instead of
  // "clz.eqg". PatchA((void*)0x0063EF73, "pickchar.xmi", 12); //Writes
  // "pickchar.xmi" to unused memory in eqgame.exe PatchA((void*)0x009C8C2C,
  // "load\x00", 5); // Use load instead of "CLZ" PatchA((void*)0x0044B7D8,
  // "\x68\x73\xEF\x63", 4); //Makes a PUSH load the above into memory instead
  // of "eqtheme.mp3" for future use. PatchA((void*)0x0044B83D, "\xEB", 1);
  // //Force-loads "opener4.xmi" when opening the character selection screen
  // into theme position 1. PatchA((void*)0x0044B895, "\x14", 1); //Instead of
  // assigning "opener4.xmi" to both positions which Titanium does by default,
  // we overwrite position 4 (char select) with the pickchar.xmi asset
}

// --- Multiclass GetClassDesc Hook ---
static char s_classDescBuffer[256];

static const char *s_classNames[] = {
    "Warrior",  "Cleric",    "Paladin",   "Ranger",   "Shadowknight", "Druid",
    "Monk",     "Bard",      "Rogue",     "Shaman",   "Necromancer",  "Wizard",
    "Magician", "Enchanter", "Beastlord", "Berserker"};

static const char *s_classAbbrevs[] = {
    "War",  "Clr",    "Pal",   "Rng",   "Shd", "Dru",
    "Mnk",  "Brd",    "Rog",   "Shm",   "Nec",  "Wiz",
    "Mag",  "Enc",    "Bst",   "Ber"};

static bool BuildClassAbbrFromMask(uint32_t mask, char *outBuffer,
                                   size_t maxLen) {
  outBuffer[0] = '\0';
  bool first = true;
  for (int i = 0; i < 16; ++i) {
    if (mask & (1u << i)) {
      if (!first)
        strcat_s(outBuffer, maxLen, "/");
      strcat_s(outBuffer, maxLen, s_classAbbrevs[i]);
      first = false;
    }
  }

  if (first)
    return false;

  return true;
}

DETOUR_TRAMPOLINE_EMPTY(char *__fastcall GetClassDesc_Trampoline(void *thisPtr,
                                                                 void *edx,
                                                                 int classId));

static char *__fastcall GetClassDesc_Detour(void *thisPtr, void *edx,
                                            int classId) {
  char* result = nullptr;
  if (classId >= 1000) {
    uint32_t mask = classId - 1000;
    if (BuildClassAbbrFromMask(mask, s_classDescBuffer,
                               sizeof(s_classDescBuffer))) {
      result = s_classDescBuffer;
    } else {
      result = GetClassDesc_Trampoline(thisPtr, edx, 1);
    }
  } else if (classId <= 0 || classId > 450) {
    result = GetClassDesc_Trampoline(thisPtr, edx, 1);
  } else if (classId >= 200 && classId < 450) {
    uint32_t slot = classId - 200;
    uint32_t mask = g_CharSelectInfo[slot].Classes;
    if (mask != 0 && BuildClassAbbrFromMask(mask, s_classDescBuffer,
                                            sizeof(s_classDescBuffer))) {
      result = s_classDescBuffer;
    } else {
      uint32_t origClass = g_CharSelectInfo[slot].OriginalClass;
      if (origClass > 0 && origClass <= 16) {
        result = GetClassDesc_Trampoline(thisPtr, edx, origClass);
      } else {
        result = GetClassDesc_Trampoline(thisPtr, edx, 1); // Warrior
      }
    }
  } else {
    result = GetClassDesc_Trampoline(thisPtr, edx, classId);
  }
  return result;
}

void PatchSaveBypass() {}
DWORD wpsaddress = 0;
DWORD swAddress = 0;
DWORD cwAddress = 0;
DWORD swlAddress = 0;
DWORD uwAddress = 0;

PVOID pHandler;
bool bInitalized = false;

// DirectXSetupGetVersion
int __stdcall DirectXSetupGetVersion(DWORD *lpdwVersion,
                                     DWORD *lpdwMinorVersion) {
  return 1;
}

BOOL __stdcall SetDeviceGammaRamp_Hook(HDC hdc, LPVOID lpRamp) { return 1; }

extern CRITICAL_SECTION gDetourCS;

void InitHooks() {
  // rename("arena.eqg", "arena.eqg.bak");
  // rename("highpasshold.eqg", "highpasshold.eqg.bak");
  // rename("nektulos.eqg", "nektulos.eqg.bak");
  // rename("lavastorm.eqg", "lavastorm.eqg.bak");

  InitOffsets();
  GetEQPath(gszEQPath);
  // Diagnostic only, and off by default: a first-chance handler also sees the faults
  // IsBadReadPtr raises internally on every probe, and writing files from exception
  // context is not safe - it can wedge the client mid-render.
  if (isCrashLoggerEnabled) {
    NmsCrashLogOpen();
    AddVectoredExceptionHandler(1, NmsCrashLogger);
  }
  // After the log is open so the arm result lands in the same file.
  if (isStackOverflowCaptureEnabled) {
    NmsArmStackOverflowCapture();
  }
  InitializeCriticalSection(&gDetourCS);
  InitializeEvolvingTabPatch();
  InitializeConsiderGatePatch();
  InitializeConsiderAgnosticFix();

  if (isMQInjectsEnabled) {
    InitializeMQ2Detours();
    InitializeDisplayHook();
    InitializeChatHook();
    InitializeMQ2Commands();
    InitializeMQ2Windows();
    InitializeMQ2Pulse();
    InitializeMQ2Spawns();
    InitializeMapPlugin();
    InitializeMQ2ItemDisplay();
    InitializeMQ2Labels();
  }

  // heqwMod
  // wpsaddress = (DWORD)GetProcAddress(hkernel32Mod,
  // "WritePrivateProfileStringA"); HMODULE huser32Mod =
  // GetModuleHandleA("user32.dll");
  //
  // swAddress = (DWORD)GetProcAddress(huser32Mod, "ShowWindow");
  // cwAddress = (DWORD)GetProcAddress(huser32Mod, "CreateWindowExA");
  // swlAddress = (DWORD)GetProcAddress(huser32Mod, "SetWindowLong");
  // EzDetour(0x004F2ED0, SendExeChecksum_Detour, SendExeChecksum_Trampoline);
  // EzDetour(0x004AA8BC, &Eqmachooks::CDisplay__Render_World_Detour,
  // &Eqmachooks::CDisplay__Render_World_Trampoline); EzDetour(cwAddress,
  // CreateWindowExA_Detour, CreateWindowExA_Trampoline); here to fix the no
  // items on corpse bug - eqmule wpsaddress =
  // (DWORD)GetProcAddress(hkernel32Mod, "WritePrivateProfileStringA"); HMODULE
  // huser32Mod = GetModuleHandleA("user32.dll");
  //
  // swAddress = (DWORD)GetProcAddress(huser32Mod, "ShowWindow");
  // cwAddress = (DWORD)GetProcAddress(huser32Mod, "CreateWindowExA");
  // swlAddress = (DWORD)GetProcAddress(huser32Mod, "SetWindowLong");
  // EzDetour(0x004F2ED0, SendExeChecksum_Detour, SendExeChecksum_Trampoline);
  // EzDetour(0x004AA8BC, &Eqmachooks::CDisplay__Render_World_Detour,
  // &Eqmachooks::CDisplay__Render_World_Trampoline); EzDetour(cwAddress,
  // CreateWindowExA_Detour, CreateWindowExA_Trampoline); here to fix the no
  // items on corpse bug - eqmule EzDetour(0x00537E4B,
  // &Eqmachooks::CEverQuest__StripName_Detour,
  // &Eqmachooks::CEverQuest__StripName_Trampoline); EzDetour(0x00537D39,
  // &Eqmachooks::CEverQuest__TrimName_Detour,
  // &Eqmachooks::CEverQuest__TrimName_Trampoline);

  if (!baseAddress)
    return;
  InitOptions();



  // NMS: Enable AA exp slider to work at level 1
  if (isAAEnabledAtLvl1) {
    DWORD var = 0;
    // Patch 1: Button enable check On
    var = (((DWORD)0x0060A22F - 0x400000) + baseAddress);
    PatchA((DWORD*)var, "\x01", 1);
    
    // Patch 2: Button enable check Off
    var = (((DWORD)0x0060A1D4 - 0x400000) + baseAddress);
    PatchA((DWORD*)var, "\x01", 1);
    
    // Patch 3:  AA level req
    var = (((DWORD)0x0060A132 - 0x400000) + baseAddress);
    PatchA((DWORD*)var, "\x00", 1); 

    // Patch 4: Activate AA Labels at level 1
    var = (((DWORD)0x004A4589 - 0x400000) + baseAddress);
    PatchA((DWORD*)var, "\x90\x90\x90\x90\x90\x90", 6);
  }

  DWORD var = (((DWORD)0x008C4CE0 - 0x400000) + baseAddress);
  EzDetour((DWORD)var, SendMessage_Detour, SendMessage_Trampoline);

  var = (((DWORD)0x004C3250 - 0x400000) + baseAddress);
  EzDetour((DWORD)var, HandleWorldMessage_Detour,
           HandleWorldMessage_Trampoline);

  // NMS: AA pane scan bound (content contract; see ApplyAAPaneScanFix above)
  ApplyAAPaneScanFix(baseAddress);

  // Hook UdpConnection::Send (0x8C51F0) to capture the real zone UdpConnection* for CAuth
  var = (((DWORD)0x008C51F0 - 0x400000) + baseAddress);
  EzDetour((DWORD)var, UdpSend_Detour, UdpSend_Trampoline);

  // Hook WorldAuthenticationHandler::OnRoutePacket (0x5629C0)
  var = (((DWORD)0x005629C0 - 0x400000) + baseAddress);
  EzDetour((DWORD)var, WorldRoutePacket_Detour, WorldRoutePacket_Trampoline);

  // Hook UdpConnection::OnRoutePacket (0x8C5070) -- DISABLED due to freezes
  // var = (((DWORD)0x008C5070 - 0x400000) + baseAddress);
  // EzDetour((DWORD)var, UdpRoutePacket_Detour, UdpRoutePacket_Trampoline);

  var = (((DWORD)CEverQuest__GetClassDesc_x - 0x400000) + baseAddress);
  EzDetour((DWORD)var, GetClassDesc_Detour, GetClassDesc_Trampoline);

  // DWORD var = (((DWORD)CXWndActivateAddr - 0x400000) + baseAddress);

  // return_ActivateDet = (Activate_t)DetourFunction((PBYTE)var,
  // (PBYTE)CXWndActivateHook); // Almost all non-classic windows have been
  // disabled.

  // NMS Use classic load screen
  // var = ((0x00507b30 - 0x400000) + baseAddress);
  // return_SetCCreateCameraDet =
  //    (SetCCreateCamera_t)DetourFunction((PBYTE)var,
  //    (PBYTE)SetCCreateCameraHook);
  // var = (((DWORD)0x009C8C2C - 0x400000) + baseAddress);

  // PatchA((DWORD*)var, "relic\x00", 6); // Use load instead of "CLZ"

  if (isSpellDataCRCEnabled) {
    // basedata as spell CRC begin
    var = (((DWORD)0x00AA6980 - 0x400000) + baseAddress);
    PatchA((DWORD *)var, "spells_us.txt", 13);

    DWORD varToPatch = (((DWORD)0x00AA6980 - 0x400000) + baseAddress);
    var = (((DWORD)0x004EEAAB - 0x400000) + baseAddress);
    PatchA((DWORD *)var, (void *)&varToPatch, 4);
    // basedata as spell CRC end
  }

  if (isHeroicDisabled) {
    var = (((DWORD)0x0044410C - 0x400000) + baseAddress);
    PatchA((DWORD *)var, "\x90\x90\xEB", 3); // Remove heroic Stamina

    var = (((DWORD)0x00442B36 - 0x400000) + baseAddress);
    PatchA((DWORD *)var, "\x90\x90\xEB", 3); // Remove heroic int
    var = (((DWORD)0x00442BB6 - 0x400000) + baseAddress);
    PatchA((DWORD *)var, "\x90\x90\xEB", 3); // Remove heroic wis
  }

  if (isOldModelHorseSupportEnabled) {
    DebugSpew("enabling old model mount support");
    var = (((DWORD)0x0058DE28 - 0x400000) + baseAddress);
    PatchA((DWORD *)var, "\x32\xC0", 2); // No mount models
  }

  if (isAllowIllegalAugmentsEnabled) {
    var = (((DWORD)0x006a8448 - 0x400000) + baseAddress);
    PatchA((DWORD *)var, "\x90\x90\x90\x90\x90\x90", 6);
  }

  // var = (((DWORD)0x004538AE - 0x400000) + baseAddress);
  // PatchA((DWORD*)var, "\x90\x90\xEB", 3); // Fix Max HP setting
  // 0065CC71
  // var = (((DWORD)0x0065CC09 - 0x400000) + baseAddress);
  // PatchA((DWORD*)var, "\x90\x90\x90\x90", 4); // Fix tradeskill containers

  // Say Link stuff
  /*DWORD varArray = (((DWORD)0x009BFF6D - 0x400000) + baseAddress);
  var = (((DWORD)0x004ED03B - 0x400000) + baseAddress);
  PatchA((DWORD *)var, "\x4C", 1); // Say Link stuff
  var = (((DWORD)0x004ED051 - 0x400000) + baseAddress);
  PatchA((DWORD *)var, (DWORD *)&varArray, 4); // Say Link stuff
  var = (((DWORD)0x004ED072 - 0x400000) + baseAddress);
  PatchA((DWORD *)var, (DWORD *)&varArray, 4); // Say Link stuff
  var = (((DWORD)0x007BBC9A - 0x400000) + baseAddress);
  PatchA((DWORD *)var, (DWORD *)&varArray, 4); // Say Link stuff
  var = (((DWORD)0x007BBD77 - 0x400000) + baseAddress);
  PatchA((DWORD *)var, (DWORD *)&varArray, 4); // Say Link stuff
  var = (((DWORD)0x009BFF6D - 0x400000) + baseAddress);
  PatchA((DWORD *)var, "\x25\x30\x38\x58", 4); // Say Link stuff
  var = (((DWORD)0x00A1ACE0 - 0x400000) + baseAddress);
  PatchA((DWORD *)var, "\x4F", 1); // Say Link stuff
  var = (((DWORD)0x004ED062 - 0x400000) + baseAddress);
  PatchA((DWORD *)var, "\x08", 1); // Say Link stuff
  var = (((DWORD)0x004ED083 - 0x400000) + baseAddress);
  PatchA((DWORD *)var, "\x08", 1); // Say Link stuff*/

  // var = (((DWORD)0x0063C36F - 0x400000) + baseAddress);
  // PatchA((DWORD*)var, "\x90\x90\x90\x90", 4); // Bazaar trader anywhere

  // var = (((DWORD)0x0063978E - 0x400000) + baseAddress);
  // PatchA((DWORD*)var, "\x90\x90\xEB", 3); // Bazaar trader anywhere

  // var = (((DWORD)0x006AB6AF - 0x400000) + baseAddress);
  // PatchA((DWORD*)var, "\x90\x90\xE9\xA5\x00", 5); // nop / jmp dmg bonus

  // var = (((DWORD)0x006AB6B6 - 0x400000) + baseAddress);
  // PatchA((DWORD*)var, "\x90", 1); // nop / jmp dmg bonus

  // var = (((DWORD)0x00632DE6 - 0x400000) + baseAddress);
  // PatchA((DWORD*)var, "\x90\x90", 2); // nop trader check

  // var = (((DWORD)0x00632DDF - 0x400000) + baseAddress);
  // PatchA((DWORD*)var, "\x90\x90", 2); // nop trader check

  // var = (((DWORD)0x00632DF6 - 0x400000) + baseAddress);
  // PatchA((DWORD*)var, "\x90\x90", 2); // nop trader check

  // var = (((DWORD)0x00632E08 - 0x400000) + baseAddress);
  // PatchA((DWORD*)var, "\x90\x90", 2); // nop trader check

  if (isPatchmeDisabled) {
    var = (((DWORD)0x005FE751 - 0x400000) + baseAddress);
    PatchA((DWORD *)var, "\xEB\x1C\x90\x90\x90", 5); // patchme req bypass
  }

  // Saylink parser: expand item/say-link ID fields from 5 to 8 hex digits so this
  // server's large custom item IDs (up to ~9M) render/parse as clickable links.
  // This is the ORIGINAL known-good RoF2 saylink patch: write "%08X" (zero-padded)
  // into unused padding at 0x9BFF6D and point ALL FOUR field-format push-sites there.
  // (An earlier byte-diff-derived version pointed two sites at "%8X" — SPACE-padded —
  // which corrupted client-generated item links; see the 2026-07-23 saylink debug.)
  if (isSaylinkFixEnabled) {
    DWORD varArray = (((DWORD)0x009BFF6D - 0x400000) + baseAddress);
    var = (((DWORD)0x004ED03B - 0x400000) + baseAddress);
    PatchA((DWORD *)var, "\x4C", 1);                       // link body length 55 -> 76
    var = (((DWORD)0x004ED051 - 0x400000) + baseAddress);
    PatchA((DWORD *)var, (DWORD *)&varArray, 4);           // field-format ptr -> "%08X"
    var = (((DWORD)0x004ED072 - 0x400000) + baseAddress);
    PatchA((DWORD *)var, (DWORD *)&varArray, 4);           // field-format ptr (2) -> "%08X"
    var = (((DWORD)0x007BBC9A - 0x400000) + baseAddress);
    PatchA((DWORD *)var, (DWORD *)&varArray, 4);           // field-format ptr (3) -> "%08X"
    var = (((DWORD)0x007BBD77 - 0x400000) + baseAddress);
    PatchA((DWORD *)var, (DWORD *)&varArray, 4);           // field-format ptr (4) -> "%08X"
    var = (((DWORD)0x009BFF6D - 0x400000) + baseAddress);
    PatchA((DWORD *)var, "\x25\x30\x38\x58", 4);           // write "%08X" into padding
    // Required, despite looking vestigial. IDA shows 0xA1ACE0 as the base of an array that
    // three UI tree geometry walkers index (dword_A1ACE0[v5[40]]), which made this look like a
    // stray element-0 write; retested 2026-11-29 by disabling it and the client then failed to
    // parse link bodies at all - the payload's zeros were printed as text and the teleport
    // saylinks lost their opening bracket ("--> [00000000000000000000Telepo]"). Keep it.
    var = (((DWORD)0x00A1ACE0 - 0x400000) + baseAddress);
    PatchA((DWORD *)var, "\x4F", 1);                       // link body size const 58 -> 79

    var = (((DWORD)0x004ED062 - 0x400000) + baseAddress);
    PatchA((DWORD *)var, "\x08", 1);                       // field stride 5 -> 8
    var = (((DWORD)0x004ED083 - 0x400000) + baseAddress);
    PatchA((DWORD *)var, "\x08", 1);                       // field stride 5 -> 8 (2)
    // Make a client-built body structurally identical to the server's own links.
    // sub_7BBC50 formats three fields the server leaves at zero - is_evolving, the evolve
    // group (which it fills with the item id) and the evolve level - plus a computed hash.
    // A body carrying those parses back and then crashes the client (wild jump through a
    // truncated 64-bit pointer), while server-built bodies (SayLinkEngine: zeros there)
    // render fine. Emit zeros: same 7 characters, so the body stays 77.
    var = (((DWORD)0x00A023A4 - 0x400000) + baseAddress);
    PatchA((DWORD *)var, "0000000", 8);                    // "%1d%04X%02X" -> seven zeros
    {
      BYTE *zeroHash = (BYTE *)VirtualAlloc(nullptr, 16, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
      if (zeroHash) {
        memcpy(zeroHash, "00000000", 9);
        var = (((DWORD)0x007BBE07 - 0x400000) + baseAddress);
        PatchA((DWORD *)var, (DWORD *)&zeroHash, 4);       // hash "%08X" -> "00000000"
      }
    }
  }

  // The evolve-group slot is the one four-digit field in the body that the client fills with
  // the item id: %04X pads but never truncates, so any id above 0xFFFF pushed the body to 79
  // characters and the reader spilled the hash tail in front of the name. Masking it is
  // independent of widening the reader, so it stays on even with the widening off.
  if (isEvolvingLinkMaskEnabled) {
    ApplyEvolvingGroupLinkMask();
  }

  // var = (((DWORD)0x006A3FB0 - 0x400000) + baseAddress);
  // PatchA((DWORD*)var, "\x90\x90\xEB", 3); // nop / jmp dmg bonus #2

  var = (((DWORD)0x0057F2C7 - 0x400000) + baseAddress);

  // var = (((DWORD)0x0069A3D1 - 0x400000) + baseAddress);
  // PatchA((DWORD*)var, "\xB8\x60\xEA\x00\x00\x90", 6); //reuse time hack, up
  // to 1 minute

  // Spells BEGIN
  //   var = (((DWORD)0x00433c24 - 0x400000) + baseAddress);
  //      PatchA((DWORD*)var, "\xB0\x01", 2);

  // var = (((DWORD)0x00647562 - 0x400000) + baseAddress);
  //      PatchA((DWORD*)var, "\x10", 1);

  // var = (((DWORD)0x006475F7 - 0x400000) + baseAddress);
  //      PatchA((DWORD*)var, "\x10", 1);

  // var = (((DWORD)0x00647853 - 0x400000) + baseAddress);
  //      PatchA((DWORD*)var, "\x10", 1);

  // var = (((DWORD)0x00648051 - 0x400000) + baseAddress);
  //      PatchA((DWORD*)var, "\x10", 1);

  // var = (((DWORD)0x006484A2 - 0x400000) + baseAddress);
  //      PatchA((DWORD*)var, "\x10", 1);

  // var = (((DWORD)0x00648DBC - 0x400000) + baseAddress);
  //      PatchA((DWORD*)var, "\x10", 1);

  // var = (((DWORD)0x00648F02 - 0x400000) + baseAddress);
  //      PatchA((DWORD*)var, "\x10", 1);

  // var = (((DWORD)0x00648F4E - 0x400000) + baseAddress);
  //      PatchA((DWORD*)var, "\x10", 1);

  // var = (((DWORD)0x00649149 - 0x400000) + baseAddress);
  //      PatchA((DWORD*)var, "\x10", 1);

  // var = (((DWORD)0x0064920D - 0x400000) + baseAddress);
  //      PatchA((DWORD*)var, "\x10", 1);

  if (isMaxHPFixEnabled) {
    var = (((DWORD)0x00444158 - 0x400000) + baseAddress);
    PatchA((DWORD *)var, "\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90",
           12); // Fix max HP cap

    var = (((DWORD)0x00449F64 - 0x400000) + baseAddress);
    PatchA((DWORD *)var, "\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90",
           13); // Fix current HP cap
  }

  // var = (((DWORD)0x0045F26E - 0x400000) + baseAddress);
  // PatchA((DWORD*)var, "\x90\x90\x90\x90\x90\xE9\xB3\x01\x00\x00\x90", 11); //
  // Disable regen ticks // maybe hp

  // var = (((DWORD)0x0045E376 - 0x400000) + baseAddress);
  // PatchA((DWORD*)var, "\x90\x90\x90\x90\x90\x90\x90\x90", 8); // No
  // unconscious pls

  // var = (((DWORD)0x0045E381 - 0x400000) + baseAddress);
  // PatchA((DWORD*)var, "\x90\x90\x90\x90\x90\x90\x90\x90", 8); // No
  // unconscious pls

  // var = (((DWORD)0x00449E3B - 0x400000) + baseAddress);
  // PatchA((DWORD*)var, "\x90\x90\x90\x90\x90\x90\x90\xE9\x1B\x01\x00\x00\x90",
  // 13); // HP fix - the real deal

  // var = (((DWORD)0x00449F62 - 0x400000) + baseAddress); // HP fix - the real
  // deal PatchA((DWORD*)var, "\x90\x90", 2);

  // var = (((DWORD)0x00444308 - 0x400000) + baseAddress);
  // PatchA((DWORD*)var, "\x90\x90\xEB\x64",
  // 4); // Fix current mana amounts

  // var = (((DWORD)0x00444198 - 0x400000) + baseAddress);
  // PatchA((DWORD*)var, "\x90\x90\xEB\x64",
  // 4); // Fix current endur

  if (isFoodDrinkSpamDisabled) {
    var = (((DWORD)0x0045AE9F - 0x400000) + baseAddress);
    PatchA((DWORD *)var, "\x90\x90\xE9\x76\x03\x00\x00\x90",
           8); // Fix food/drink spam
  }
  if (isCombatDamageDoubleAppliedFixEnabled) {
    var = (((DWORD)0x0045385D - 0x400000) + baseAddress);
    PatchA((DWORD *)var,
           "\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90"
           "\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90",
           30); // hp damage in combat abilities fix
  }

  // var = (((DWORD)0x00409776 - 0x400000) + baseAddress);
  // PatchA((DWORD*)var, "\x05", 1); // Monk armor fix

  // var = (((DWORD)0x00409793 - 0x400000) + baseAddress);
  // PatchA((DWORD*)var, "\x05", 1); // Monk armor fix

  // var = (((DWORD)0x004097DC - 0x400000) + baseAddress);
  // PatchA((DWORD*)var, "\x05", 1); // Monk armor fix

  // var = (((DWORD)0x00409882 - 0x400000) + baseAddress);
  // PatchA((DWORD*)var, "\xFB", 1); // Monk armor fix

  // var = (((DWORD)0x004098AD - 0x400000) + baseAddress);
  // PatchA((DWORD*)var, "\x05", 1); // Monk armor fix

  // var = (((DWORD)0x00409953 - 0x400000) + baseAddress);
  // PatchA((DWORD*)var, "\xFB", 1); // Monk armor fix

  // var = (((DWORD)0x00409968 - 0x400000) + baseAddress);
  // PatchA((DWORD*)var, "\x05", 1); // Monk armor fix

  // var = (((DWORD)0x00443631 - 0x400000) + baseAddress);
  // PatchA((DWORD*)var, "\xB0\x01\x5E\xC2\x04\x00\x90", 7); // Group marker in
  // a party of 2

  // var = (((DWORD)0x004972AC - 0x400000) + baseAddress);
  // PatchA((DWORD*)var,
  // "\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90",
  // 35); // Nop the gamma slider

  // var = (((DWORD)0x00709AC1 - 0x400000) + baseAddress);
  // PatchA((DWORD*)var, "\x90\x90\x90\x90\x90\x90\xE9\xD0\x00\x90",
  //  10); // Nop the gamma slider

  if (isMQ2PreventionEnabled) {
    auto charToBreak = rand();

    var = (((DWORD)0x009DD250 - 0x400000) + baseAddress);
    PatchA((DWORD *)var, (DWORD *)&charToBreak, 4);

    charToBreak = rand();
    var = (((DWORD)0x009DD254 - 0x400000) + baseAddress);
    PatchA((DWORD *)var, (DWORD *)&charToBreak, 4);

    charToBreak = rand();
    var = (((DWORD)0x009DD258 - 0x400000) + baseAddress);
    PatchA((DWORD *)var, (DWORD *)&charToBreak, 4);

    charToBreak = rand();
    var = (((DWORD)0x009DD25C - 0x400000) + baseAddress);
    PatchA((DWORD *)var, (DWORD *)&charToBreak, 4);

    charToBreak = rand();
    var = (((DWORD)0x009DD260 - 0x400000) + baseAddress);
    PatchA((DWORD *)var, (DWORD *)&charToBreak, 4);
  }

  if (isGammaRestoreOnCrashEnabled) {
    HMODULE hkernel32Mod = GetModuleHandle("kernel32.dll");
    DWORD gmfadress = (DWORD)GetProcAddress(hkernel32Mod, "GetModuleFileNameA");
    EzDetour(gmfadress, GetModuleFileNameA_detour, GetModuleFileNameA_tramp);
    HMODULE gdi32mod = GetModuleHandle("gdi32.dll");
    DWORD jmpToDeviceGamma =
        (DWORD)GetProcAddress(gdi32mod, "SetDeviceGammaRamp");
    EzDetour(jmpToDeviceGamma, SetDeviceGammaRamp_Hook,
             SetDeviceGammaRamp_Trampoline);
  }

  // Legends of Norrath: a session id instead of the password box (see
  // LoNSetSessionID_Detour).
  var = (((DWORD)0x007A1460 - 0x400000) + baseAddress);
  EzDetour((DWORD)var, LoNSetSessionID_Detour, LoNSetSessionID_Tramp);
  // ...and point the card game at our server (nms_lon_link.cpp).
  NMSLoN::Install(baseAddress);

  // EzDetour(0x00537E4B, &Eqmachooks::CEverQuest__StripName_Detour,
  // &Eqmachooks::CEverQuest__StripName_Trampoline); EzDetour(0x00537D39,
  // &Eqmachooks::CEverQuest__TrimName_Detour,
  // &Eqmachooks::CEverQuest__TrimName_Trampoline);

  // return_CreateFileA =
  // (CreateFileA_t)DetourFunction((PBYTE)GetProcAddress(hkernel32Mod,
  // "CreateFileA"),(PBYTE)CreateFileAHook); EzDetour(wpsaddress,
  // WritePrivateProfileStringA_detour, WritePrivateProfileStringA_tramp);
  // EQMACMQ_REAL_CBuffWindow__RefreshBuffDisplay =
  // (EQ_FUNCTION_TYPE_CBuffWindow__RefreshBuffDisplay)DetourFunction((PBYTE)EQ_FUNCTION_CBuffWindow__RefreshBuffDisplay,
  // (PBYTE)EQMACMQ_DETOUR_CBuffWindow__RefreshBuffDisplay); heqwMod =
  // GetModuleHandle("eqw.dll");

  // return_ProcessGameEvents =
  // (ProcessGameEvents_t)DetourFunction((PBYTE)__ProcessGameEvents,
  // (PBYTE)return_ProcessGameEvents); return_SetMouseCenter =
  // (ProcessGameEvents_t)DetourFunction((PBYTE)o_MouseCenter,
  // (PBYTE)SetMouseCenter_Hook);

  // eqgfxMod = *(DWORD*)(0x007F9C50);
  // d3ddev = (DWORD)(eqgfxMod + 0x00A4F92C);
  //
  // EzDetour(0x0055A4F4, WndProc_Detour, WndProc_Trampoline);
  //// This detours key press down handler, so we can capture alt-enter to
  /// switch video modes
  // EzDetour(0x00525B04, ProcessKeyDown_Detour, ProcessKeyDown_Trampoline);
  //
  // EzDetour(0x00538CE6, CEverQuest__DisplayScreen_Detour,
  // CEverQuest__DisplayScreen_Trampoline);

  //// Add MGB for Beastlords
  // EzDetour(0x004B8231, sub_4B8231_Detour, sub_4B8231_Trampoline);

  ////this one is here for eqplaynice - eqmule

  // EzDetour(0x0055AFE2, &Eqmachooks::CDisplay__Process_Events_Detour,
  // &Eqmachooks::CDisplay__Process_Events_Trampoline);

  // EzDetour(EQ_FUNCTION_HandleMouseWheel, HandleMouseWheel_Detour,
  // char szDefault[255];
  // sprintf(szDefault, "%s", "TRUE");
  // DWORD error = GetPrivateProfileStringA("Options", "WindowedMode",
  // szDefault, szResult, 255, "./eqclient.ini"); if (GetLastError())
  //{
  //	WritePrivateProfileStringA("Options", "WindowedMode", szDefault,
  //"./eqclient.ini");
  // }
  // if (!strcmp(szResult, "FALSE")) {
  //	bWindowedMode = false;
  //	start_fullscreen = true;
  // }
  //
  // sprintf(szDefault, "%d", 32);
  // error = GetPrivateProfileStringA("VideoMode", "BitsPerPixel", szDefault,
  // szResult, 255, "./eqclient.ini"); if (!GetLastError())
  //{
  //	// if set to 16 bit, change to 32
  //	if (!strcmp(szResult, "16"))
  //		WritePrivateProfileStringA_tramp("VideoMode", "BitsPerPixel",
  // szDefault, "./eqclient.ini");
  // }
  // else {
  //	// we do not have one set
  //	DEVMODE dm;
  //	// initialize the DEVMODE structure
  //	ZeroMemory(&dm, sizeof(dm));
  //	dm.dmSize = sizeof(dm);
  //	DWORD bits = 32;
  //	DWORD freq = 40;
  //	if (0 != EnumDisplaySettings(NULL, ENUM_CURRENT_SETTINGS, &dm))
  //	{
  //		// get default display settings
  //		bits = dm.dmBitsPerPel;
  //		freq = dm.dmDisplayFrequency;
  //	}
  //	sprintf(szDefault, "%d", freq);
  //	WritePrivateProfileStringA_tramp("VideoMode", "RefreshRate", szDefault,
  //"./eqclient.ini"); 	sprintf(szDefault, "%d", bits);
  //	WritePrivateProfileStringA_tramp("VideoMode", "BitsPerPixel", szDefault,
  //"./eqclient.ini");
  // }
  // bInitalized=true;
  g_multiPet.Initialize();
  g_petWindow.Initialize();
  g_whoMulticlass.Initialize();
}


void ExitHooks() {
  if (!bInitalized) {
    return;
  }

  // RemoveDetour(0x4E829F); // HandleWorldMessage

  g_petWindow.Shutdown();
  g_whoMulticlass.Shutdown();
  g_multiPet.Shutdown();
}
BOOL ParseINIFile(PCHAR lpINIPath) {
  CHAR Filename[MAX_STRING] = {0};
  CHAR MQChatSettings[MAX_STRING] = {0};
  CHAR CustomSettings[MAX_STRING] = {0};
  CHAR ClientINI[MAX_STRING] = {0};
  CHAR szBuffer[MAX_STRING] = {0};
  CHAR ClientName[MAX_STRING] = {0};
  CHAR FilterList[MAX_STRING * 10] = {0};
  GetEQPath(gszEQPath);

  sprintf(Filename, "%s\\Edge.ini", lpINIPath);
  sprintf(ClientINI, "%s\\eqgame.ini", lpINIPath);
  strcpy(gszINIFilename, Filename);

  DebugSpew("Expected Client version: %s %s", __ExpectedVersionDate,
            __ExpectedVersionTime);
  DebugSpew("    Real Client version: %s %s", __ActualVersionDate,
            __ActualVersionTime);

  // note: __ClientOverride is always #defined as 1 or 0
#if (!__ClientOverride)
  if (strncmp(__ExpectedVersionDate, (const char *)__ActualVersionDate,
              strlen(__ExpectedVersionDate)) ||
      strncmp(__ExpectedVersionTime, (const char *)__ActualVersionTime,
              strlen(__ExpectedVersionTime))) {
    MessageBox(NULL, "Incorrect client version", "Edge", MB_OK);
    return FALSE;
  }
#endif

  gbAlwaysDrawMQHUD = false;
  gbHUDUnderUI = false;

  DefaultFilters();

  return TRUE;
}

bool __cdecl MQ2Initialize() {
  if (!InitOffsets()) {
    DebugSpewAlways("InitOffsets returned false - thread aborted.");
    g_Loaded = FALSE;
    return false;
  }

  if (!ParseINIFile("eqclient.ini")) {
    DebugSpewAlways("ParseINIFile returned false - thread aborted.");
    g_Loaded = FALSE;
    return false;
  }
  srand((unsigned int)time(0));
  ZeroMemory(gDiKeyName, sizeof(gDiKeyName));
  unsigned long i;
  for (i = 0; gDiKeyID[i].Id; i++) {
    gDiKeyName[gDiKeyID[i].Id] = gDiKeyID[i].szName;
  }

  ZeroMemory(szEQMappableCommands, sizeof(szEQMappableCommands));
  for (i = 0; i < nEQMappableCommands; i++) {
    if ((DWORD)EQMappableCommandList[i] == 0 ||
        (DWORD)EQMappableCommandList[i] > (DWORD)__AC1_Data)
      continue;
    szEQMappableCommands[i] = EQMappableCommandList[i];
  }
  gnNormalEQMappableCommands = i;

  // as long nEQMappableCommands is right and these remain at the end, these
  // should never need updating who uses the unknowns anyway? - ieatacid
  szEQMappableCommands[nEQMappableCommands - 23] = "UNKNOWN0x10d";
  szEQMappableCommands[nEQMappableCommands - 22] = "UNKNOWN0x10e";
  szEQMappableCommands[nEQMappableCommands - 21] = "UNKNOWN0x10f";
  szEQMappableCommands[nEQMappableCommands - 20] = "UNKNOWN0x110";
  szEQMappableCommands[nEQMappableCommands - 19] = "CHAT_SEMICOLON";
  szEQMappableCommands[nEQMappableCommands - 18] = "CHAT_SLASH";
  szEQMappableCommands[nEQMappableCommands - 17] = "UNKNOWN0x113";
  szEQMappableCommands[nEQMappableCommands - 16] = "UNKNOWN0x114";
  szEQMappableCommands[nEQMappableCommands - 15] = "INSTANT_CAMP";
  szEQMappableCommands[nEQMappableCommands - 14] = "UNKNOWN0x116";
  szEQMappableCommands[nEQMappableCommands - 13] = "UNKNOWN0x117";
  szEQMappableCommands[nEQMappableCommands - 12] = "CHAT_EMPTY";
  szEQMappableCommands[nEQMappableCommands - 11] = "TOGGLE_WINDOWMODE";
  szEQMappableCommands[nEQMappableCommands - 10] = "UNKNOWN0x11a";
  szEQMappableCommands[nEQMappableCommands - 9] = "UNKNOWN0x11b";
  szEQMappableCommands[nEQMappableCommands - 8] =
      "CHANGEFACE"; // maybe? something that requires models.
  szEQMappableCommands[nEQMappableCommands - 7] = "UNKNOWN0x11d";
  szEQMappableCommands[nEQMappableCommands - 6] = "UNKNOWN0x11e";
  szEQMappableCommands[nEQMappableCommands - 5] = "UNKNOWN0x11f";
  szEQMappableCommands[nEQMappableCommands - 4] = "UNKNOWN0x120";
  szEQMappableCommands[nEQMappableCommands - 3] = "UNKNOWN0x121";
  szEQMappableCommands[nEQMappableCommands - 2] = "UNKNOWN0x122";
  szEQMappableCommands[nEQMappableCommands - 1] = "UNKNOWN0x123";

  for (nColorAdjective = 0; szColorAdjective[nColorAdjective];
       nColorAdjective++) {
  }
  for (nColorAdjectiveYou = 0; szColorAdjectiveYou[nColorAdjectiveYou];
       nColorAdjectiveYou++) {
  }
  for (nColorExpletive = 0; szColorExpletive[nColorExpletive];
       nColorExpletive++) {
  }
  for (nColorSyntaxError = 0; szColorSyntaxError[nColorSyntaxError];
       nColorSyntaxError++) {
  }
  for (nColorMacroError = 0; szColorMacroError[nColorMacroError];
       nColorMacroError++) {
  }
  for (nColorMQ2DataError = 0; szColorMQ2DataError[nColorMQ2DataError];
       nColorMQ2DataError++) {
  }
  for (nColorFatalError = 0; szColorFatalError[nColorFatalError];
       nColorFatalError++) {
  }
#ifndef ISXEQ
  InitializeParser();
#endif

  if (isMQInjectsEnabled) {
    InitializeMQ2Detours();
    InitializeDisplayHook();
    InitializeChatHook();
    InitializeMQ2Spawns();
    InitializeMQ2Pulse();
    InitializeMQ2Commands();
    InitializeMQ2Windows();
    InitializeMapPlugin();
    // InitializeMQ2KeyBinds();
  }

  return true;
}

// ***************************************************************************
// Function:    MQ2Start
// Description: Where we start execution during the insertion
// ***************************************************************************
DWORD WINAPI MQ2Start() {
  PCHAR lpINIPath = "";
  strcpy(gszINIPath, lpINIPath);
  CHAR szBuffer[MAX_STRING] = {0};

  if (!MQ2Initialize())
    return 1;
  return 0;
}

// dinput8.cpp : Defines the exported functions for the DLL application.
//

#include "IDirectInput8Hook.h"
AddressLookupTable<void> ProxyAddressLookupTable = AddressLookupTable<void>();

DirectInput8CreateProc m_pDirectInput8Create;
DllCanUnloadNowProc m_pDllCanUnloadNow;
DllGetClassObjectProc m_pDllGetClassObject;
DllRegisterServerProc m_pDllRegisterServer;
DllUnregisterServerProc m_pDllUnregisterServer;
GetdfDIJoystickProc m_pGetdfDIJoystick;
bool WINAPI DllMain(HMODULE hModule, DWORD dwReason, LPVOID lpReserved) {
  static HMODULE dinput8dll = nullptr;
  CHAR szFilename[MAX_STRING] = {0};

  switch (dwReason) {
  case DLL_PROCESS_ATTACH:
    // Load dll
    char path[MAX_PATH];
    GetSystemDirectoryA(path, MAX_PATH);
    strcat_s(path, "\\dinput8.dll");
    dinput8dll = LoadLibraryA(path);

    PCHAR szProcessName;
    ghModule = (HMODULE)hModule;
    ghInstance = (HINSTANCE)hModule;

    GetModuleFileName(ghModule, szFilename, MAX_STRING);
    szProcessName = strrchr(szFilename, '\\');
    szProcessName[0] = '\0';
    strcat(szFilename, "\\eqgame.ini");

    GetModuleFileName(NULL, szFilename, MAX_STRING);

    szProcessName = strrchr(szFilename, '.');
    szProcessName[0] = '\0';
    szProcessName = strrchr(szFilename, '\\') + 1;
    InitHooks();
    // remove full information about my command line
    // memset(&pbi.PebBaseAddress->ProcessParameters->ImagePathName.Buffer, 0,
    // pbi.PebBaseAddress->ProcessParameters->ImagePathName.Length);

    // Get function addresses
    m_pDirectInput8Create = (DirectInput8CreateProc)GetProcAddress(
        dinput8dll, "DirectInput8Create");
    m_pDllCanUnloadNow =
        (DllCanUnloadNowProc)GetProcAddress(dinput8dll, "DllCanUnloadNow");
    m_pDllGetClassObject =
        (DllGetClassObjectProc)GetProcAddress(dinput8dll, "DllGetClassObject");
    m_pDllRegisterServer =
        (DllRegisterServerProc)GetProcAddress(dinput8dll, "DllRegisterServer");
    m_pDllUnregisterServer = (DllUnregisterServerProc)GetProcAddress(
        dinput8dll, "DllUnregisterServer");
    m_pGetdfDIJoystick =
        (GetdfDIJoystickProc)GetProcAddress(dinput8dll, "GetdfDIJoystick");
    break;

  case DLL_PROCESS_DETACH:
    CoUninitialize();
    FreeLibrary(dinput8dll);
    break;
  }

  return true;
}

HRESULT WINAPI DirectInput8Create(HINSTANCE hinst, DWORD dwVersion,
                                  REFIID riidltf, LPVOID *ppvOut,
                                  LPUNKNOWN punkOuter) {
  if (!m_pDirectInput8Create) {
    return E_FAIL;
  }

  HRESULT hr =
      m_pDirectInput8Create(hinst, dwVersion, riidltf, ppvOut, punkOuter);

  if (SUCCEEDED(hr)) {
    genericQueryInterface(riidltf, ppvOut);
  }

  return hr;
}

HRESULT WINAPI DllCanUnloadNow() {
  if (!m_pDllCanUnloadNow) {
    return E_FAIL;
  }

  return m_pDllCanUnloadNow();
}

HRESULT WINAPI DllGetClassObject(IN REFCLSID rclsid, IN REFIID riid,
                                 OUT LPVOID FAR *ppv) {
  if (!m_pDllGetClassObject) {
    return E_FAIL;
  }

  HRESULT hr = m_pDllGetClassObject(rclsid, riid, ppv);

  if (SUCCEEDED(hr)) {
    genericQueryInterface(riid, ppv);
  }

  return hr;
}

HRESULT WINAPI DllRegisterServer() {
  if (!m_pDllRegisterServer) {
    return E_FAIL;
  }

  return m_pDllRegisterServer();
}

HRESULT WINAPI DllUnregisterServer() {
  if (!m_pDllUnregisterServer) {
    return E_FAIL;
  }

  return m_pDllUnregisterServer();
}

LPCDIDATAFORMAT WINAPI GetdfDIJoystick() {
  if (!m_pGetdfDIJoystick) {
    return nullptr;
  }

  return m_pGetdfDIJoystick();
}

VOID SendEQMessage(DWORD PacketType, PVOID pData, DWORD Length) {
    if (!g_zone_udp_con) return;

    // Use a temporary buffer to pack the opcode and data
    // Zone packets start with a 2-byte opcode.
    std::vector<char> pkt(Length + 2);
    uint16_t opcode = (uint16_t)PacketType;
    memcpy(pkt.data(), &opcode, 2);
    if (pData && Length > 0) {
        memcpy(pkt.data() + 2, pData, Length);
    }

    UdpSend_Trampoline((DWORD*)g_zone_udp_con, 0, 0, pkt.data(), pkt.size());
}
