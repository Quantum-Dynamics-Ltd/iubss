// aibindable.h
// (c) Copyright Quantum Dynamics Ltd 2025
// AI ScriptBindable for UBS (Universal Binding Service)
// Win32 32-bit, Visual Studio 2015
//
// Self-contained AI service bindable. Wraps HTTP + JSON into
// uniform ScriptBindable interface.
//
// UBS Script usage:
//   ai.provider('claude');
//   ai.key('sk-ant-...');
//   ai.model('claude-sonnet-4-20250514');
//   ai.system('You are a helpful assistant');
//   ai.ask('What is 2+2?');
//   answer = ai.response;
//   tokens = ai.tokens;
//   err = ai.error;
//
// Local model (UBS64Classic, 24 Oct 2026) - an OpenAI compatible server on this
// computer (Foundry Local, Ollama): plain http, no key.
//   ai.provider = "local";
//   ai.host = "localhost";          // default for local
//   ai.port = 5273;                 // the server's port (foundry service status; Ollama 11434)
//   ai.model = "phi-3.5-mini";      // as the server names it
//   ai.timeout = 600;               // seconds to wait for the answer (default 300)
//   ai.ask("Summarise: ...");
//
// Request path (21 Nov 2026) - an OpenAI compatible service whose path is not /v1/chat/completions:
//   ai.provider = "openai";
//   ai.host = "<the service host>";
//   ai.path = "<the service path>";
//   ai.key = <the key>;
//   ai.model = "<the model>";
// Anything particular to one service belongs in the calling script, not in this object.
// REGISTRATION:
//   bindBindable("ai", new AIBindable());
//
// selectMember maps member name to equate once.
// invoke/get/set switch on equate. No string matching at runtime.

#ifndef AIBINDABLE_H
#define AIBINDABLE_H

#include "..\include\scriptinterface.h"
#include "..\include\scriptbindable.h"
#include <string>
#include <windows.h>
#include <winhttp.h>

// Member equates for switch dispatch
enum
{
    AI_EQU_NONE     = 0,
    AI_EQU_PROVIDER = 1,
    AI_EQU_KEY      = 2,
    AI_EQU_MODEL    = 3,
    AI_EQU_ASK      = 4,
    AI_EQU_RESPONSE = 5,
    AI_EQU_TOKENS   = 6,
    AI_EQU_ERROR    = 7,
    AI_EQU_STATUS   = 8,
    AI_EQU_SYSTEM   = 9,
    AI_EQU_HOST     = 10,   // UBS64Classic local provider (QD, 24 Oct 2026): host, port, secure and timeout
    AI_EQU_PORT     = 11,
    AI_EQU_SECURE   = 12,
    AI_EQU_TIMEOUT  = 13,
    AI_EQU_PATH     = 14    // the request path (21 Nov 2026); empty = the provider's own
};

class AIBindable : public ScriptBindable
{
public:
    AIBindable();
    ~AIBindable();

    // ScriptBindable interface
    integer_t CALL_TYPE getAsInteger();
    number_t  CALL_TYPE getAsNumber();
    string_t  CALL_TYPE getAsString();
    ScriptBindable* CALL_TYPE copy();

    void CALL_TYPE setToInteger(integer_t integer);
    void CALL_TYPE setToNumber(number_t number);
    void CALL_TYPE setToString(string_t string);
    void CALL_TYPE setToBindable(ScriptBindable* b);

    integer_t CALL_TYPE invoke(ScriptInterface* ifc);
    ScriptBindable* CALL_TYPE selectMember(string_t memberName, integer_t equ, integer_t addr);
    void CALL_TYPE removeMember(string_t memberName);
    integer_t CALL_TYPE existsMember(string_t memberName);
    integer_t CALL_TYPE nextMemberName(string_t  *memberName);

    void CALL_TYPE share();
    void CALL_TYPE unShare();
    string_t CALL_TYPE getDescription(byte metatype);
    void* CALL_TYPE getBinding();

	// Direct C++ method for owning classes (JarvisBindable brain thread)
	   std::string askDirect(const std::string &question);
       std::string getError();

private:
    // Dispatch
    int memberEqu;
    int shareCount;

    // Configuration (set by user)
    std::string provider;   // "claude", "openai", "deepseek"
    std::string apiKey;
    std::string model;
    std::string systemPrompt;
    std::string host;       // UBS64Classic local provider (QD, 24 Oct 2026): empty = the provider's own host
    int         port;       // 0 = the provider's default (443, or 11434 for local)
    int         secure;     // 1 https, 0 http; -1 = the provider's default
    int         timeoutSeconds;   // receive timeout for the answer
    std::string requestPath;      // the request path (21 Nov 2026): empty = the provider's own (/v1/messages, /v1/chat/completions)

    // Result state (set after ask)
    std::string response;
    std::string error;
    std::string tokensUsed;
    int httpStatus;

    // Temp return buffer for getAsString
    std::string tempReturn;

    // Internal HTTP POST - returns response body
    std::string doPost(const std::string &host, int port, bool useSecure, const std::string &path,
                       const std::string &body, const std::string &headers);

    // Build provider-specific request
    void doAsk(const std::string &prompt);
};

#endif // AIBINDABLE_H
