// aibindable.cpp
// (c) Copyright Quantum Dynamics Ltd 2025
// AI ScriptBindable for UBS (Universal Binding Service)
// Win32 32-bit, Visual Studio 2015
// https://claude.ai/public/artifacts/a395f84c-17ca-4bda-9d04-475d60d1d584
// Self-contained AI service ScriptBindable. No dependency on whttpbuiltins
// or global UBS state. Each AIBindable instance carries its own provider
// configuration and response state as C++ member variables.
// Uses shared jsonReadPath/jsonEscapeString helpers from jsonbuiltins.
//
// Supports: Claude (Anthropic), OpenAI, DeepSeek (extensible to others).
//
// Version history:
//   Version 8:
//     FIX NEW-2:  doPost read loop - malloc fail path now breaks loop
//                 rather than continuing with NULL buffer.
//     FIX NEW-12: WinHttpReadData return value now checked before
//                 appending dwDownloaded bytes to response body.
//   Version 9:
//     debug_dump_message calls added to all entry points and failure
//     paths for runtime audit of fixed code paths.
//   Version 10:
//     Debug note format corrected to AIBindable::method n.n throughout.
//  debug_dump_message("AIBindable::selectMember 3.2 unknown member %s\n", memberName);
// Debug message index (AIBindable::method n.n):
//   1.1   AIBindable::construct          - object constructed
//   2.1   AIBindable::destruct           - object destructed
//   3.1   AIBindable::selectMember       - member selected (name logged)
//   3.2   AIBindable::selectMember       - unknown member name
//   4.1   AIBindable::invoke             - entry (memberEqu logged)
//   4.2   AIBindable::invoke             - provider set
//   4.3   AIBindable::invoke             - provider - no param
//   4.4   AIBindable::invoke             - key set
//   4.5   AIBindable::invoke             - key - no param
//   4.6   AIBindable::invoke             - model set
//   4.7   AIBindable::invoke             - model - no param
//   4.8   AIBindable::invoke             - system set
//   4.9   AIBindable::invoke             - system - no param
//   4.10  AIBindable::invoke             - ask dispatching doAsk
//   4.11  AIBindable::invoke             - ask complete
//   4.12  AIBindable::invoke             - ask - no prompt param
//   4.13  AIBindable::invoke             - unhandled memberEqu
//   5.1   AIBindable::doAsk              - entry (provider logged)
//   5.2   AIBindable::doAsk              - apiKey presence logged
//   5.3   AIBindable::doAsk              - apiKey not set - returning
//   5.4   AIBindable::doAsk              - building Claude request
//   5.5   AIBindable::doAsk              - building OpenAI/DeepSeek request
//   5.6   AIBindable::doAsk              - unknown provider - returning
//   5.7   AIBindable::doAsk              - calling doPost
//   5.8   AIBindable::doAsk              - httpStatus logged
//   5.9   AIBindable::doAsk              - rawResponse empty flag logged
//   5.10  AIBindable::doAsk              - error logged
//   5.11  AIBindable::doAsk              - rawResponse snippet logged
//   5.12  AIBindable::doAsk              - response empty, checking API error
//   5.13  AIBindable::doAsk              - API error field extracted
//   5.14  AIBindable::doAsk              - no content, no error, generic error set
//   5.15  AIBindable::doAsk              - response extracted OK
//   5.16  AIBindable::doAsk              - rawResponse empty, no extraction
//   6.1   AIBindable::doPost             - entry
//   6.2   AIBindable::doPost             - malloc failed for wideHost
//   6.3   AIBindable::doPost             - malloc failed for widePath
//   6.4   AIBindable::doPost             - WinHttpOpen failed
//   6.5   AIBindable::doPost             - WinHttpConnect failed
//   6.6   AIBindable::doPost             - WinHttpOpenRequest failed
//   6.7   AIBindable::doPost             - malloc failed for wideHdrs
//   6.8   AIBindable::doPost             - sending request
//   6.9   AIBindable::doPost             - WinHttpSendRequest failed
//   6.10  AIBindable::doPost             - WinHttpReceiveResponse failed
//   6.11  AIBindable::doPost             - reading response body
//   6.12  AIBindable::doPost             - malloc failed in read loop
//   6.13  AIBindable::doPost             - WinHttpReadData failed
//   6.14  AIBindable::doPost             - non-200 status, setting error
//   6.15  AIBindable::doPost             - complete
//
// Script-facing members (UBS script usage: ai.member or ai.member('value')):
//   provider   - read/write string  - AI provider: "claude", "openai", "deepseek"
//   key        - read/write string  - API key for the selected provider
//   model      - read/write string  - model name (default: claude-sonnet-4-20250514)
//   system     - read/write string  - system prompt text
//   ask        - invoke only        - send prompt, returns response string
//   response   - read only string   - last response text
//   tokens     - read only string   - token count from last call
//   error      - read only string   - error message if last call failed
//   status     - read only integer  - HTTP status code from last call
//   host       - read/write string  - server host; empty = the provider's own (UBS64Classic local provider (QD, 24 Oct 2026))
//   port       - read/write integer - server port; 0 = provider default (443; local 11434)
//   secure     - read/write integer - 1 https, 0 http; -1 = provider default (local: http)
//   timeout    - read/write integer - seconds to wait for the answer (default 300)
//   path       - read/write string  - the request path; empty = the provider's own (21 Nov 2026)
//   provider "local": OpenAI chat completions on an http server on this computer (Foundry Local, Ollama); no key needed
//
// Provider endpoints (resolved in doAsk):
//   claude    -> api.anthropic.com  /v1/messages          HTTPS port 443
//   openai    -> api.openai.com     /v1/chat/completions  HTTPS port 443
//   deepseek  -> api.deepseek.com   /v1/chat/completions  HTTPS port 443
//
// Note on ScriptBindable lifecycle:
//   AIBindable is a ScriptBindable - selectMember sets internal memberEqu
//   and returns (bindable_t)this (not a new instance). invoke() executes
//   the selected member. share()/unShare() manage the reference count;
//   the object self-deletes when shareCount reaches zero.
//
// Note on askDirect():
//   askDirect(question) provides a direct C++ callable path into doAsk,
//   bypassing the UBS script interface. Useful for C++ callers that hold
//   an AIBindable* directly (e.g. ApplicationsCentre integration).
//
// REGISTRATION in script.cpp or addin init:
//   bindBindable("ai", createBindObject(new AIBindable()));

#include "aibindable.h"
#include "..\jason\jsonbuiltins.h"
#include "..\core\debug.h"
#include <string>

#pragma comment(lib, "winhttp.lib")

// ============================================================================
// Constructor / Destructor
// ============================================================================

AIBindable::AIBindable()
{
    debug_dump_message("AIBindable::construct 1.1\n", "");
    shareCount = 1;
    memberEqu = AI_EQU_NONE;
    httpStatus = 0;
    provider = "claude";
    model = "claude-sonnet-4-20250514";
    port = 0;
    secure = -1;
    timeoutSeconds = 300;
}

AIBindable::~AIBindable()
{
    debug_dump_message("AIBindable::destruct 2.1\n", "");
}

// ============================================================================
// Lifecycle
// ============================================================================

void CALL_TYPE AIBindable::share()
{
    shareCount++;
}

void CALL_TYPE AIBindable::unShare()
{
    shareCount--;
    if (shareCount <= 0)
        delete this;
}

// ============================================================================
// selectMember - map name to equate, return this
// ============================================================================

ScriptBindable* CALL_TYPE AIBindable::selectMember(string_t memberName, integer_t equ, integer_t addr)
{
    debug_dump_message("AIBindable::selectMember 3.1 %s\n", memberName);

    if      (strcmp(memberName, "provider") == 0) { memberEqu = AI_EQU_PROVIDER; }
    else if (strcmp(memberName, "key")      == 0) { memberEqu = AI_EQU_KEY;      }
    else if (strcmp(memberName, "model")    == 0) { memberEqu = AI_EQU_MODEL;    }
    else if (strcmp(memberName, "ask")      == 0) { memberEqu = AI_EQU_ASK;      }
    else if (strcmp(memberName, "response") == 0) { memberEqu = AI_EQU_RESPONSE; }
    else if (strcmp(memberName, "tokens")   == 0) { memberEqu = AI_EQU_TOKENS;   }
    else if (strcmp(memberName, "error")    == 0) { memberEqu = AI_EQU_ERROR;    }
    else if (strcmp(memberName, "status")   == 0) { memberEqu = AI_EQU_STATUS;   }
    else if (strcmp(memberName, "system")   == 0) { memberEqu = AI_EQU_SYSTEM;   }
    else if (strcmp(memberName, "host")     == 0) { memberEqu = AI_EQU_HOST;     }
    else if (strcmp(memberName, "port")     == 0) { memberEqu = AI_EQU_PORT;     }
    else if (strcmp(memberName, "secure")   == 0) { memberEqu = AI_EQU_SECURE;   }
    else if (strcmp(memberName, "timeout")  == 0) { memberEqu = AI_EQU_TIMEOUT;  }
    else if (strcmp(memberName, "path")     == 0) { memberEqu = AI_EQU_PATH;     }
    else
    {
        memberEqu = AI_EQU_NONE;
        debug_dump_message("AIBindable::selectMember 3.2 unknown member %s\n", memberName);
    }
	// If Bindable is managed by the core it must be shared in select member.
	this->share();
    return (bindable_t)this;
}

// ============================================================================
// invoke - switch on memberEqu
// ============================================================================

integer_t CALL_TYPE AIBindable::invoke(ScriptInterface* ifc)
{
    debug_dump_message("AIBindable::invoke 4.1 entry\n", (const char*)memberEqu);

    switch (memberEqu)
    {
    case AI_EQU_PROVIDER:
        if (ifc->getParamCount() > 0)
        {
            provider = ifc->getParamAsString(0);
            debug_dump_message("AIBindable::invoke 4.2 provider set\n", "");
        }
        else
            debug_dump_message("AIBindable::invoke 4.3 provider - no param\n", "");
        break;

    case AI_EQU_KEY:
        if (ifc->getParamCount() > 0)
        {
            apiKey = ifc->getParamAsString(0);
            debug_dump_message("AIBindable::invoke 4.4 key set\n", "");
        }
        else
            debug_dump_message("AIBindable::invoke 4.5 key - no param\n", "");
        break;

    case AI_EQU_MODEL:
        if (ifc->getParamCount() > 0)
        {
            model = ifc->getParamAsString(0);
            debug_dump_message("AIBindable::invoke 4.6 model set\n", "");
        }
        else
            debug_dump_message("AIBindable::invoke 4.7 model - no param\n", "");
        break;

    case AI_EQU_SYSTEM:
        if (ifc->getParamCount() > 0)
        {
            systemPrompt = ifc->getParamAsString(0);
            debug_dump_message("AIBindable::invoke 4.8 system set\n", "");
        }
        else
            debug_dump_message("AIBindable::invoke 4.9 system - no param\n", "");
        break;

    case AI_EQU_HOST:
        if (ifc->getParamCount() > 0) host = ifc->getParamAsString(0);
        break;
    case AI_EQU_PORT:
        if (ifc->getParamCount() > 0) port = ifc->getParamAsInteger(0);
        break;
    case AI_EQU_SECURE:
        if (ifc->getParamCount() > 0) secure = ifc->getParamAsInteger(0);
        break;
    case AI_EQU_TIMEOUT:
        if (ifc->getParamCount() > 0) timeoutSeconds = ifc->getParamAsInteger(0);
        break;
    case AI_EQU_PATH:
        if (ifc->getParamCount() > 0) requestPath = ifc->getParamAsString(0);
        break;

    case AI_EQU_ASK:
        if (ifc->getParamCount() > 0)
        {
            std::string prompt = ifc->getParamAsString(0);
            debug_dump_message("AIBindable::invoke 4.10 ask dispatching doAsk\n", "");
            doAsk(prompt);
            ifc->setReturnString(response.c_str());
            debug_dump_message("AIBindable::invoke 4.11 ask complete\n", "");
        }
        else
            debug_dump_message("AIBindable::invoke 4.12 ask - no prompt param\n", "");
        break;

    default:
        debug_dump_message("AIBindable::invoke 4.13 unhandled memberEqu\n", "");
        break;
    }

    return BINDING_HANDLED;
}

// ============================================================================
// getAsString - switch on memberEqu, return stored value
// ============================================================================
// Note: External Bindables return member properties as GetAsString
// Integer, Byte , Number ect convert to cstring or const *char
string_t CALL_TYPE AIBindable::getAsString()
{
    switch (memberEqu)
    {
    case AI_EQU_PROVIDER:  tempReturn = provider;     break;
    case AI_EQU_KEY:       tempReturn = apiKey;        break;
    case AI_EQU_MODEL:     tempReturn = model;         break;
    case AI_EQU_RESPONSE:  tempReturn = response;      break;
    case AI_EQU_TOKENS:    tempReturn = tokensUsed;    break;
    case AI_EQU_ERROR:     tempReturn = error;         break;
    case AI_EQU_SYSTEM:    tempReturn = systemPrompt;  break;
    case AI_EQU_HOST:      tempReturn = host;          break;
    case AI_EQU_PATH:      tempReturn = requestPath;   break;
    case AI_EQU_PORT: case AI_EQU_SECURE: case AI_EQU_TIMEOUT:
    {
        char buf[16];
        _itoa_s(getAsInteger(), buf, sizeof(buf), 10);
        tempReturn = buf;
        break;
    }
    case AI_EQU_STATUS:
    {
        char buf[16];
        _itoa_s(httpStatus, buf, sizeof(buf), 10);
        tempReturn = buf;
        break;
    }
    default:
        tempReturn = "";
        break;
    }
    return (string_t)tempReturn.c_str();
}

integer_t CALL_TYPE AIBindable::getAsInteger()
{
    switch (memberEqu)
    {
    case AI_EQU_STATUS:  return (integer_t)httpStatus;
    case AI_EQU_TOKENS:  return atoi(tokensUsed.c_str());
    case AI_EQU_PORT:    return (integer_t)port;
    case AI_EQU_SECURE:  return (integer_t)secure;
    case AI_EQU_TIMEOUT: return (integer_t)timeoutSeconds;
    default:             return 0;
    }
}

number_t CALL_TYPE AIBindable::getAsNumber()
{
    return (number_t)getAsInteger();
}

// ============================================================================
// setToString - switch on memberEqu, store value
// ============================================================================

void CALL_TYPE AIBindable::setToString(string_t s)
{
    switch (memberEqu)
    {
    case AI_EQU_PROVIDER:  provider = s;     break;
    case AI_EQU_KEY:       apiKey = s;        break;
    case AI_EQU_MODEL:     model = s;         break;
    case AI_EQU_SYSTEM:    systemPrompt = s;  break;
    case AI_EQU_HOST:      host = s;          break;
    case AI_EQU_PORT:      port = atoi(s);    break;
    case AI_EQU_SECURE:    secure = atoi(s);  break;
    case AI_EQU_TIMEOUT:   timeoutSeconds = atoi(s); break;
    case AI_EQU_PATH:      requestPath = s;   break;
    default:                                  break;
    }
}

void CALL_TYPE AIBindable::setToInteger(integer_t i)
{
    switch (memberEqu)
    {
    case AI_EQU_PORT:    port = (int)i;           break;
    case AI_EQU_SECURE:  secure = (int)i;         break;
    case AI_EQU_TIMEOUT: timeoutSeconds = (int)i; break;
    default:                                     break;
    }
}
void CALL_TYPE AIBindable::setToNumber(number_t n)          { setToInteger((integer_t)n); }
// A bindable value (borrowed - not released here): its text is assigned to the member in focus (21 Nov 2026).
void CALL_TYPE AIBindable::setToBindable(ScriptBindable* b)
{
    if (b == NULL || b == this)
        return;
    int target = memberEqu;                     // reading the value must not change the member being set
    string_t t = b->getAsString();
    std::string value = (t != NULL) ? t : "";
    memberEqu = target;
    setToString(value.c_str());
}

ScriptBindable* CALL_TYPE AIBindable::copy() {
	share();
	return this; // return this bindabl_t
	  }

// ============================================================================
// Member navigation stubs
// ============================================================================

void CALL_TYPE AIBindable::removeMember(string_t memberName) {}

integer_t CALL_TYPE AIBindable::existsMember(string_t memberName)
{
    if (strcmp(memberName, "provider") == 0) return 1;
    if (strcmp(memberName, "key")      == 0) return 1;
    if (strcmp(memberName, "model")    == 0) return 1;
    if (strcmp(memberName, "ask")      == 0) return 1;
    if (strcmp(memberName, "response") == 0) return 1;
    if (strcmp(memberName, "tokens")   == 0) return 1;
    if (strcmp(memberName, "error")    == 0) return 1;
    if (strcmp(memberName, "status")   == 0) return 1;
    if (strcmp(memberName, "system")   == 0) return 1;
    if (strcmp(memberName, "host")     == 0) return 1;
    if (strcmp(memberName, "port")     == 0) return 1;
    if (strcmp(memberName, "secure")   == 0) return 1;
    if (strcmp(memberName, "timeout")  == 0) return 1;
    if (strcmp(memberName, "path")     == 0) return 1;
    return 0;
}

integer_t CALL_TYPE AIBindable::nextMemberName(string_t  *memberName) { return 0; }
string_t  CALL_TYPE AIBindable::getDescription(byte metatype)        { return "AIBindable"; }
void*     CALL_TYPE AIBindable::getBinding()                         { return this; }

std::string AIBindable::askDirect(const std::string &question)
{
    doAsk(question);
    return response;
}

std::string AIBindable::getError()
{
    return error;
}

// ============================================================================
// doAsk - build provider-specific request, call doPost, parse response
// ============================================================================

void AIBindable::doAsk(const std::string &prompt)
{
    response.clear();
    error.clear();
    tokensUsed.clear();
    httpStatus = 0;

    debug_dump_message("AIBindable::doAsk 5.1 entry provider=%s\n", provider.c_str());
    debug_dump_message("AIBindable::doAsk 5.2 apiKey set=%s\n", apiKey.empty() ? "NO" : "YES");

    if (apiKey.empty() && provider != "local")      // UBS64Classic local provider (QD, 24 Oct 2026): a local server needs no key
    {
        debug_dump_message("AIBindable::doAsk 5.3 apiKey not set - returning\n", "");
        error = "API key not set";
        return;
    }

    std::string escapedPrompt = jsonEscapeString(prompt.c_str());

    std::string host;
    std::string path;
    std::string headers;
    std::string body;
    std::string responsePath;
    std::string tokensPath;

    // -----------------------------------------------------------------------
    // Claude API
    // -----------------------------------------------------------------------
    if (provider == "claude")
    {
        debug_dump_message("AIBindable::doAsk 5.4 building Claude request\n", "");

        host = "api.anthropic.com";
        path = "/v1/messages";

        headers  = "Content-Type: application/json\r\n";
        headers += "x-api-key: " + apiKey + "\r\n";
        headers += "anthropic-version: 2023-06-01\r\n";

        if (!systemPrompt.empty())
        {
            std::string escapedSystem = jsonEscapeString(systemPrompt.c_str());
            body  = "{\"model\":\"" + model + "\",\"max_tokens\":4096,";
            body += "\"system\":\"" + escapedSystem + "\",";
            body += "\"messages\":[{\"role\":\"user\",\"content\":\"" + escapedPrompt + "\"}]}";
        }
        else
        {
            body  = "{\"model\":\"" + model + "\",\"max_tokens\":4096,";
            body += "\"messages\":[{\"role\":\"user\",\"content\":\"" + escapedPrompt + "\"}]}";
        }

        responsePath = "content.0.text";
        tokensPath   = "usage.input_tokens";
        // NOTE BUG 3: input_tokens only. output_tokens not summed.
    }
    // -----------------------------------------------------------------------
    // OpenAI / DeepSeek API
    // -----------------------------------------------------------------------
    else if (provider == "openai" || provider == "deepseek" || provider == "local")
    {
        debug_dump_message("AIBindable::doAsk 5.5 building OpenAI/DeepSeek/local request\n", "");

        // UBS64Classic local provider (QD, 24 Oct 2026): "local" is an OpenAI compatible server on this computer (Foundry Local, Ollama).
        host = (provider == "openai") ? "api.openai.com" : (provider == "deepseek") ? "api.deepseek.com" : "localhost";
        path = "/v1/chat/completions";

        headers  = "Content-Type: application/json\r\n";
        if (!apiKey.empty())
            headers += "Authorization: Bearer " + apiKey + "\r\n";

        body = "{\"model\":\"" + model + "\",\"max_tokens\":4096,\"messages\":[";

        if (!systemPrompt.empty())
        {
            std::string escapedSystem = jsonEscapeString(systemPrompt.c_str());
            body += "{\"role\":\"system\",\"content\":\"" + escapedSystem + "\"},";
        }

        body += "{\"role\":\"user\",\"content\":\"" + escapedPrompt + "\"}]}";

        responsePath = "choices.0.message.content";
        tokensPath   = "usage.total_tokens";
    }
    else
    {
        debug_dump_message("AIBindable::doAsk 5.6 unknown provider - returning\n", "");
        error = "Unknown provider: " + provider;
        return;
    }

    debug_dump_message("AIBindable::doAsk 5.7 calling doPost\n", "");
    // UBS64Classic local provider (QD, 24 Oct 2026): the script may name the host, port and scheme; otherwise the provider's own.
    std::string useHost = this->host.empty() ? host : this->host;
    bool useSecure = (secure >= 0) ? (secure != 0) : (provider != "local");
    int usePort = (port > 0) ? port : (useSecure ? INTERNET_DEFAULT_HTTPS_PORT : (provider == "local" ? 11434 : INTERNET_DEFAULT_HTTP_PORT));
    std::string usePath = requestPath.empty() ? path : requestPath;    // the script's path when set (21 Nov 2026)
    std::string rawResponse = doPost(useHost, usePort, useSecure, usePath, body, headers);

#ifdef _DEBUG
    {
        char hbuf[16];
        _itoa_s(httpStatus, hbuf, sizeof(hbuf), 10);
        debug_dump_message("AIBindable::doAsk 5.8 httpStatus=%s\n", hbuf);
    }
#endif
    debug_dump_message("AIBindable::doAsk 5.9 rawResponse empty=%s\n", rawResponse.empty() ? "YES" : "NO");
    debug_dump_message("AIBindable::doAsk 5.10 error=%s\n", error.empty() ? "(none)" : error.c_str());

#ifdef _DEBUG
    if (!rawResponse.empty())
    {
        std::string snippet = rawResponse.substr(0, 200);
        debug_dump_message("AIBindable::doAsk 5.11 rawResponse snippet=%s\n", snippet.c_str());
    }
#endif

    if (!rawResponse.empty())
    {
        response   = jsonReadPath(rawResponse.c_str(), responsePath.c_str());
        tokensUsed = jsonReadPath(rawResponse.c_str(), tokensPath.c_str());

        if (response.empty())
        {
            debug_dump_message("AIBindable::doAsk 5.12 response empty - checking API error field\n", "");
            std::string apiError = jsonReadPath(rawResponse.c_str(), "error.message");
            if (!apiError.empty())
            {
                error = apiError;
                debug_dump_message("AIBindable::doAsk 5.13 API error extracted\n", "");
            }
            else if (error.empty())
            {
                error = "No response content found";
                debug_dump_message("AIBindable::doAsk 5.14 no content no error - set generic error\n", "");
            }
            // else: keep existing HTTP status error
        }
        else
        {
            error.clear();
            debug_dump_message("AIBindable::doAsk 5.15 response extracted OK\n", "");
        }
    }
    else
    {
        debug_dump_message("AIBindable::doAsk 5.16 rawResponse empty - no extraction\n", "");
    }
}

// ============================================================================
// doPost - WinHTTP POST, returns response body as string
// ============================================================================

std::string AIBindable::doPost(const std::string &host, int port, bool useSecure, const std::string &path,
                               const std::string &body, const std::string &hdrs)
{
    debug_dump_message("AIBindable::doPost 6.1 entry\n", "");

    std::string result;
    HINTERNET hSession = NULL;
    HINTERNET hConnect = NULL;
    HINTERNET hRequest = NULL;

    // Convert host to wide string
    int wideLen = MultiByteToWideChar(CP_UTF8, 0, host.c_str(), -1, NULL, 0);
    wchar_t *wideHost = (wchar_t *)malloc(wideLen * sizeof(wchar_t));
    if (wideHost == NULL)
    {
        debug_dump_message("AIBindable::doPost 6.2 malloc failed for wideHost\n", "");
        error = "Memory allocation failed";
        return result;
    }
    MultiByteToWideChar(CP_UTF8, 0, host.c_str(), -1, wideHost, wideLen);

    // Convert path to wide string
    int pathLen = MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, NULL, 0);
    wchar_t *widePath = (wchar_t *)malloc(pathLen * sizeof(wchar_t));
    if (widePath == NULL)
    {
        debug_dump_message("AIBindable::doPost 6.3 malloc failed for widePath\n", "");
        free(wideHost);
        error = "Memory allocation failed";
        return result;
    }
    MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, widePath, pathLen);

    // Open session
    hSession = WinHttpOpen(L"UBS-AI/1.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                           WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (hSession == NULL)
    {
        debug_dump_message("AIBindable::doPost 6.4 WinHttpOpen failed\n", "");
        error = "WinHttpOpen failed";
        free(wideHost);
        free(widePath);
        return result;
    }

    // UBS64Classic local provider (QD, 24 Oct 2026): a local model answers slowly; the receive timeout follows the timeout member.
    {
        int ms = (timeoutSeconds > 0 ? timeoutSeconds : 300) * 1000;
        WinHttpSetTimeouts(hSession, 30000, 30000, ms, ms);
    }

    // Connect
    hConnect = WinHttpConnect(hSession, wideHost, (INTERNET_PORT)port, 0);
    if (hConnect == NULL)
    {
        debug_dump_message("AIBindable::doPost 6.5 WinHttpConnect failed\n", "");
        error = "WinHttpConnect failed";
        WinHttpCloseHandle(hSession);
        free(wideHost);
        free(widePath);
        return result;
    }

    // Open request
    hRequest = WinHttpOpenRequest(hConnect, L"POST", widePath,
                                  NULL, WINHTTP_NO_REFERER,
                                  WINHTTP_DEFAULT_ACCEPT_TYPES,
                                  useSecure ? WINHTTP_FLAG_SECURE : 0);
    if (hRequest == NULL)
    {
        debug_dump_message("AIBindable::doPost 6.6 WinHttpOpenRequest failed\n", "");
        error = "WinHttpOpenRequest failed";
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);
        free(wideHost);
        free(widePath);
        return result;
    }

    free(wideHost);
    free(widePath);

    // Add headers
    if (!hdrs.empty())
    {
        int hdrLen = MultiByteToWideChar(CP_UTF8, 0, hdrs.c_str(), -1, NULL, 0);
        wchar_t *wideHdrs = (wchar_t *)malloc(hdrLen * sizeof(wchar_t));
        if (wideHdrs == NULL)
        {
            debug_dump_message("AIBindable::doPost 6.7 malloc failed for wideHdrs\n", "");
            error = "Memory allocation failed for request headers";
            WinHttpCloseHandle(hRequest);
            WinHttpCloseHandle(hConnect);
            WinHttpCloseHandle(hSession);
            return result;
        }
        MultiByteToWideChar(CP_UTF8, 0, hdrs.c_str(), -1, wideHdrs, hdrLen);
        WinHttpAddRequestHeaders(hRequest, wideHdrs, (DWORD)-1L,
                                 WINHTTP_ADDREQ_FLAG_ADD | WINHTTP_ADDREQ_FLAG_REPLACE);
        free(wideHdrs);
    }

    // Send request
    debug_dump_message("AIBindable::doPost 6.8 sending request\n", "");
    BOOL bSent = WinHttpSendRequest(hRequest,
                                    WINHTTP_NO_ADDITIONAL_HEADERS, 0,
                                    (LPVOID)body.c_str(), (DWORD)body.size(),
                                    (DWORD)body.size(), 0);
    if (!bSent)
    {
        debug_dump_message("AIBindable::doPost 6.9 WinHttpSendRequest failed\n", "");
        error = "WinHttpSendRequest failed";
        WinHttpCloseHandle(hRequest);
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);
        return result;
    }

    // Receive response
    BOOL bReceived = WinHttpReceiveResponse(hRequest, NULL);
    if (!bReceived)
    {
        debug_dump_message("AIBindable::doPost 6.10 WinHttpReceiveResponse failed\n", "");
        error = "WinHttpReceiveResponse failed";
        WinHttpCloseHandle(hRequest);
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);
        return result;
    }

    // Get status code
    DWORD statusCode = 0;
    DWORD statusSize = sizeof(statusCode);
    WinHttpQueryHeaders(hRequest,
                        WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                        WINHTTP_HEADER_NAME_BY_INDEX,
                        &statusCode, &statusSize, WINHTTP_NO_HEADER_INDEX);
    httpStatus = (int)statusCode;

    debug_dump_message("AIBindable::doPost 6.11 reading response body\n", "");

    // Read response body
    DWORD dwSize = 0;
    DWORD dwRead = 0;
    do
    {
        dwSize = 0;
        WinHttpQueryDataAvailable(hRequest, &dwSize);
        if (dwSize == 0)
            break;

        char *pBuf = (char *)malloc(dwSize + 1);
        if (pBuf == NULL)
        {
            debug_dump_message("AIBindable::doPost 6.12 malloc failed in read loop - breaking\n", "");
            break;
        }

        ZeroMemory(pBuf, dwSize + 1);
        if (WinHttpReadData(hRequest, pBuf, dwSize, &dwRead))
            result.append(pBuf, dwRead);
        else
            debug_dump_message("AIBindable::doPost 6.13 WinHttpReadData failed\n", "");
        free(pBuf);

    } while (dwSize > 0);

    // Cleanup
    WinHttpCloseHandle(hRequest);
    WinHttpCloseHandle(hConnect);
    WinHttpCloseHandle(hSession);

    if (httpStatus != 200)
    {
        debug_dump_message("AIBindable::doPost 6.14 non-200 status setting error\n", "");
        if (error.empty())
        {
            char buf[64];
            _itoa_s(httpStatus, buf, sizeof(buf), 10);
            error  = "HTTP status: ";
            error += buf;
        }
    }

    debug_dump_message("AIBindable::doPost 6.15 complete\n", "");
    return result;
}
