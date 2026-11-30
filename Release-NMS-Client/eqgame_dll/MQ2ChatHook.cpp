/*****************************************************************************
MQ2Main.dll: MacroQuest2's extension DLL for EverQuest
Copyright (C) 2002-2003 Plazmic, 2003-2005 Lax

This program is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License, version 2, as published by
the Free Software Foundation.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.
******************************************************************************/

#if !defined(CINTERFACE)
//#error /DCINTERFACE
#endif

#define DBG_SPEW


#include "MQ2Main.h"
#include "vault_window.h"
#include <intrin.h>


// NMS: recursion probe for the chat link crash.
//
// A chat link the client can parse sends it into unbounded recursion until the stack is gone
// (STATUS_STACK_OVERFLOW, EIP inside __chkstk). Every level comes back through this detour, so
// counting depth here catches the loop while there is still stack to write a report with - and
// returning stops it instead of dying.
static volatile LONG g_chatDepth = 0;
static volatile LONG g_chatDepthReported = 0;

static void NmsReportChatRecursion(LONG depth, const char *msg)
{
	if (InterlockedExchange(&g_chatDepthReported, 1) != 0) {
		return;
	}

	char buf[8192];
	int n = sprintf_s(buf, sizeof(buf), "chat recursion depth %ld" "\r\n" "message: %.300s" "\r\n" "stack:" "\r\n", depth, msg ? msg : "(null)");
	__try {
		const DWORD *sp = (const DWORD *)_AddressOfReturnAddress();
		for (int i = 0; i < 200 && n < (int)sizeof(buf) - 24; ++i) {
			n += sprintf_s(buf + n, sizeof(buf) - n, "  %08X: %08X" "\r\n", (DWORD)(sp + i), sp[i]);
		}
	}
	__except (EXCEPTION_EXECUTE_HANDLER) {
	}

	char path[MAX_PATH] = {};
	if (GetModuleFileNameA(nullptr, path, MAX_PATH)) {
		char *slash = strrchr(path, '\\');
		if (slash) {
			strcpy(slash + 1, "nms_recursion.txt");
			HANDLE h = CreateFileA(path, GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
			if (h != INVALID_HANDLE_VALUE) {
				DWORD wrote = 0;
				WriteFile(h, buf, (DWORD)n, &wrote, nullptr);
				CloseHandle(h);
			}
		}
	}
}

struct NmsChatDepthGuard {
	~NmsChatDepthGuard() { InterlockedDecrement(&g_chatDepth); }
};

class CChatHook 
{ 
public: 
    VOID Trampoline(PCHAR szMsg, DWORD dwColor, bool EqLog, bool dopercentsubst); 
    VOID Detour(PCHAR szMsg, DWORD dwColor, bool EqLog, bool dopercentsubst) 
    { 
        // See NmsReportChatRecursion: bail out before the stack dies instead of taking the
        // client down, and record what the recursion looked like once.
        const LONG nms_depth = InterlockedIncrement(&g_chatDepth);
        NmsChatDepthGuard nms_guard;
        if (nms_depth > 40) {
            NmsReportChatRecursion(nms_depth, szMsg);
            gbInChat = FALSE;
            return;
        }

        //DebugSpew("CChatHook::Detour(%s)",szMsg); 
        gbInChat = TRUE; 


        //CheckChatForEvent(szMsg);

        BOOL Filtered=FALSE;

        // NMS: Nautilus Vault protocol lines (VAULTDATA|...) are machine data for the
        // client add-on - consume them here and never show them in chat. CRAFTDATA| is the
        // Craft Hoard tab's burst and TOMESDATA| the Tome tab's; both are consumed the same way.
        if (szMsg && !strncmp(szMsg, "VAULTDATA|", 10)) {
            VaultWnd::OnIncomingChat(szMsg);
            gbInChat = FALSE;
            return;
        }
        if (szMsg && !strncmp(szMsg, "CRAFTDATA|", 10)) {
            VaultWnd::OnCraftChat(szMsg);
            gbInChat = FALSE;
            return;
        }
        if (szMsg && !strncmp(szMsg, "TOMESDATA|", 10)) {
            VaultWnd::OnTomeChat(szMsg);
            gbInChat = FALSE;
            return;
        }

        // NMS: Suppress the echoed #autoskill say command to keep chat clean
        if (szMsg && strstr(szMsg, "You say, '") && strstr(szMsg, "#autoskill")) {
            Filtered = TRUE;
        }

        // NMS: Suppress native "Welcome Screen" error message on login.
        if (szMsg && strstr(szMsg, "launching the welcome screen")) {
            Filtered = TRUE;
        }

        // NMS: Suppress "Your song ends." message for non-bard multiclass characters.
        // BRD = class 8 = bit 7 in the bitmask. Only suppress if bitmask is active and doesn't include BRD.
        extern uint32_t g_cauth_bitmask;
        if (szMsg && g_cauth_bitmask != 0 && !(g_cauth_bitmask & (1 << 7))) {
            if (strstr(szMsg, "Your song ends.")) {
                Filtered = TRUE;
            }
        }

        PFILTER Filter = gpFilters; 
        while (Filter && !Filtered) { 
            if (!Filter->pEnabled || (*Filter->pEnabled)) { 
                if (*Filter->FilterText == '*') {
                    if (strstr(szMsg,Filter->FilterText+1)) 
                        Filtered = TRUE;
                } else { 
                    if (!strnicmp(szMsg,Filter->FilterText,Filter->Length)) 
                        Filtered = TRUE; 
                }
            } 
            Filter = Filter->pNext; 
        } 

        if (!Filtered) { 
            //if (gTelnetServer && gTelnetConnection && !gPauseTelnetOutput) TelnetServer_Write(szMsg); 
            BOOL SkipTrampoline;
			//OnDPSIncomingChat(szMsg, dwColor);
            //Benchmark(bmPluginsIncomingChat,SkipTrampoline=PluginsIncomingChat(szMsg,dwColor));
			Trampoline(szMsg, dwColor, EqLog, dopercentsubst); 
        } 
        gbInChat = FALSE; 
    } 

    VOID TellWnd_Trampoline(char *message,char *name,char *name2,void *unknown,int color,bool b);
    VOID TellWnd_Detour(char *message,char *name,char *name2,void *unknown,int color,bool b)
    {
        char szMsg[MAX_STRING];
        BOOL SkipTrampoline;
        gbInChat=true;

        sprintf(szMsg,"%s tells you, '%s'",name,message);

       // Benchmark(bmPluginsIncomingChat,SkipTrampoline=PluginsIncomingChat(szMsg,color));
       TellWnd_Trampoline(message,name,name2,unknown,color,b);

        gbInChat=false;
    }

    VOID UPCNotificationFlush_Trampoline();
    VOID UPCNotificationFlush_Detour()
    {
        PEVERQUEST eq = (PEVERQUEST)this;
        char szBuf[MAX_STRING] = {0};

        if(eq->ChannelQty > 0)
        {
            int len = 0;
            char *pTmp;

            if(eq->bJoinedChannel)
            {
                pTmp = "* %s has entered channel ";
            }
            else
            {
                pTmp = "* %s has left channel ";
            }

            sprintf(szBuf, pTmp, eq->ChannelPlayerName);

            for(DWORD i = 0; i < eq->ChannelQty; i++)
            {
                if(i)
                {
                    pTmp = ", %s:%d";
                }
                else
                {
                    pTmp = "%s:%d";
                }

                len = strlen(szBuf);
                sprintf(&szBuf[len], pTmp, eq->ChannelName[i], eq->ChannelNumber[i] + 1);
            }
        }

        UPCNotificationFlush_Trampoline();
    }
}; 

DETOUR_TRAMPOLINE_EMPTY(VOID CChatHook::Trampoline(PCHAR szMsg, DWORD dwColor, bool EqLog, bool dopercentsubst)); 
DETOUR_TRAMPOLINE_EMPTY(VOID CChatHook::TellWnd_Trampoline(char *message,char *name,char *name2,void *unknown,int color,bool b)); 
DETOUR_TRAMPOLINE_EMPTY(VOID CChatHook::UPCNotificationFlush_Trampoline());

VOID dsp_chat_no_events(const char *Text,int Color,bool EqLog, bool dopercentsubst)
{
    ((CChatHook*)pEverQuest)->Trampoline((PCHAR)Text,Color,EqLog, dopercentsubst);
}

unsigned int __stdcall MQ2DataVariableLookup(char * VarName, char * Value)
{
    strcpy(Value,VarName);
    if (!GetCharInfo()) return strlen(Value);
    return strlen(ParseMacroParameter(GetCharInfo()->pSpawn,Value));
}

VOID InitializeChatHook()
{
    DebugSpew("Initializing chat hook");

    // initialize Blech
    EzDetour(CEverQuest__dsp_chat,&CChatHook::Detour,&CChatHook::Trampoline);
    EzDetour(CEverQuest__DoTellWindow,&CChatHook::TellWnd_Detour,&CChatHook::TellWnd_Trampoline);
    EzDetour(CEverQuest__UPCNotificationFlush,&CChatHook::UPCNotificationFlush_Detour,&CChatHook::UPCNotificationFlush_Trampoline);
}

VOID ShutdownChatHook()
{
    RemoveDetour(CEverQuest__dsp_chat);
    RemoveDetour(CEverQuest__DoTellWindow);
    RemoveDetour(CEverQuest__UPCNotificationFlush);
}
