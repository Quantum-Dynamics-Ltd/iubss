#ifndef script_INTERFACE_H
#define script_INTERFACE_H

#define MAJOR_VERSION 3
#define MINOR_VERSION 0
#define BUILD_VERSION 0
  
#include <math.h>
#include <stdint.h>
#include "compat.h"
 

typedef enum
{
	EXITREASON_NORMAL,
	EXITREASON_CONTINUE,
	EXITREASON_BREAK,
	EXITREASON_RETURN,
	EXITREASON_EXIT,
	EXITREASON_SCRIPT
}frameReason_t;

class DLL_EXPORT ScriptBindable;
//class DLL_EXPORT ScriptInvocable;
typedef ScriptBindable *bindable_t;
//typedef ScriptInvocable *scriptInvocable_t;
// Used by getParamType to denote the smallest type that will safely store ALL members.
// A conservative approach is taken and will not report a type simpler than needed, but may
// report a more complex type.
// These are in order a later "LIKE" can safely store and earlier "LIKE".
// INTEGER_LIKE, for example, can be safely stored as any other type. STRING_LIKE may
// or may not be able to be stored as an integer or number without loss of information.

typedef enum
{
	UNKNONW_LIKE,
	INTEGER_LIKE,
	NUMBER_LIKE,
	STRING_LIKE,
	COMPLEX_LIKE,
}typ_t;

class DLL_EXPORT ScriptInterface
{
public:
	// Call from Embeded in another language

	// compute Methods that take a string
	/* @brief: Take a cstring and compute -result discarded
	*/
	virtual void CALL_TYPE computeFromString(string_t str) = 0;

	/* @brief: Take a cstring and compute an integer
	*/
	virtual int32_t CALL_TYPE computeIntFromString(string_t str) = 0;

	/* @brief: Take a cstring and compute a number
	*/
	virtual number_t  CALL_TYPE computeNumberFromString(string_t str) = 0;

	/* @brief: Take a cstring and compute a string
	*/
	virtual string_t CALL_TYPE computeStrFromString(string_t str) = 0;

	/* @brief: Take a cstring and compute a bindable - use where the return may be a class or array etc
	*/
	virtual bindable_t CALL_TYPE computeBindableFromString(string_t str) = 0;

	// tokenisize - aka create a handle
	/* @brief: Called to allow the embeded app to have code stored by script
	* @notes: This sets up a var with an initial string and causes the string to be tokenized.
	*/
	virtual bindable_t CALL_TYPE tokenize(char *str) = 0;

	/* @brief: "free" a bindable. Often called to free memory consumed by "tokenized code"
	* @notes: This is done by decreasing the refcount of the scriptvar used to store the tokens.
	* In the usual case the var will not have been otherwise referenced and will be free'ed
	*/
	virtual void CALL_TYPE freeToken(bindable_t handle) = 0;

	// compute Methods that take a bindable_t aka a handle aka tokenized code

	/* @brief: Take a cstring and compute -result discarded
	*/
	virtual void CALL_TYPE compute(bindable_t handle) = 0;
	/* @brief: Take a bindable_t and compute an integer
	*/
	virtual int32_t CALL_TYPE computeInt(bindable_t handle) = 0;

	/* @brief: Take a bindable_t and compute a number
	*/
	virtual number_t CALL_TYPE computeNumber(bindable_t handle) = 0;

	/* @brief: Take a bindable_t and compute a string
	*/
	virtual string_t CALL_TYPE computeStr(bindable_t handle) = 0;

	/* @brief: Take a bindable_t and compute a string which is placed in outStr
	*/
	virtual void CALL_TYPE computeStringByRef(bindable_t handle, char *outStr, int dimLen) = 0;

	/* @brief: Take a bindable_t and compute a bindable - use where the return may be a class or array etc
	*/
	virtual bindable_t CALL_TYPE computeBindable(bindable_t handle) = 0;

	/* @brief: used to set up and invoke a bindable
	* bindable
	* parent class - optional can be NULL
	* args - can be empty or NULL
	*/
	virtual bindable_t CALL_TYPE computeBindableWithArgs(bindable_t bindable, bindable_t parent, bindable_t args) = 0;

	// Add bindings 
	/* @brief: Bind a bindable
	*/
	virtual void CALL_TYPE bindBindable(string_t name, bindable_t b) = 0;

	/* @brief: Bind a bindable that will be copied (have separate instance) on parsing
	*/
	virtual void CALL_TYPE bindCopyOnParseBindable(string_t name, bindable_t b) = 0;

	// Parameters

	/* @brief: Get the number of parameters
	*/
	virtual int  CALL_TYPE getParamCount(void) = 0;

	/* @brief: Get the simplest type that can contain the parameters value
	*/
	virtual typ_t CALL_TYPE getParamType(int p) = 0;

	/* @brief: Used by addons to get the parameter type
	* @note: Param one the first real param
	* param less than or equal 0 is the return value
	* param greater than the exists returns the empty value
	*/
	virtual int32_t  CALL_TYPE getParamAsInteger(int p) = 0;

	/* @brief: Used by addons to get a parameter as a number
	* @also; getParamType
	*/
	virtual number_t  CALL_TYPE getParamAsNumber(int p) = 0;

	/* @brief: Used by addons to get a parameter into a dimensioned string
	* @also; getParamType
	*/
	virtual void CALL_TYPE getParamAsStringByRef(int p, char *outStr, int dimLen) = 0;

	/* @brief: Used by addons to get a parameter as a string
	* @note: The value returned is a pointer and should be considered invalid after the next
	* call to an interface method
	* @also; getParamType
	*/
	virtual string_t CALL_TYPE getParamAsString(int p) = 0;

	/* @brief: Used by addons to get a parameter as a bindable
	* @also; getParamType
	*/
	virtual bindable_t CALL_TYPE getParamAsBindable(int p) = 0;

	// Returns used in bindings

	/* @brief: used by addons to return an integer
	*/
	virtual void  CALL_TYPE setReturnInteger(int32_t l) = 0;

	/* @brief: used by addons to return a number
	*/
	virtual void  CALL_TYPE setReturnNumber(number_t d) = 0;

	/* @brief: used by addons to return a c string
	*/
	virtual void  CALL_TYPE setReturnString(string_t s) = 0;

	/* @brief: used by addons to return a bindable
	* @note: IMPORTANT. This method takes ownership of the bindable
	* You will need to call b->share() before calling this method if you wish to retain ownwership.
	* You do not need to call b->unShare() after calling this method to release ownership.
	*/
	virtual void  CALL_TYPE setReturnBindable(bindable_t b) = 0;

	/* @brief: Used by addons to return self with a new inFocus
	* @note: Not all bindings have a inFocus and the inFocus will be ignored.
	*/
	virtual void  CALL_TYPE setReturnSelfWithInFocus(intptr_t inFocus) = 0;

	/* @brief: Used by addons to get a internal bindable
	*/
	virtual bindable_t CALL_TYPE getInternalBindable() = 0;

	// Setup and utils

	/* @brief: Used to load and run a textfile
	*/
	virtual int   CALL_TYPE runFile(string_t fileName) = 0;
 
	/* @brief: Used to create a log file for debugging and enable debugging
	*/
	virtual int CALL_TYPE logTo(string_t fileName) = 0;

	/* @brief: Used to write a message (line) to a log file for debugging
	*/
	virtual void CALL_TYPE log(string_t message) = 0;

	/* @brief: Used by addons to return the parent object/class as a bindable
	*/
	virtual bindable_t CALL_TYPE getThis() = 0;

	/* @brief: The script error number of this session - 0 when there is none
	* (as getError of the calc interface)
	*/
	virtual int  CALL_TYPE getError(void) = 0;

	/* @brief: The text of the script error - empty when there is none
	* (as getErrorMesg of the calc interface)
	*/
	virtual const char * CALL_TYPE getErrorMesg(void) = 0;

	/* @brief: Used by addons to create a bindable from an invocable
	*/
	//virtual bindable_t CALL_TYPE createBindableFromInvocable(scriptInvocable_t invocable, intptr_t bindingIdentifier, intptr_t inFocus, integer_t isString) = 0;

	 virtual bindable_t CALL_TYPE findglobalvar(string_t str) = 0;

	// 35 - command the engine: a command on a named property (QD, 1 Oct 2026).
	virtual void CALL_TYPE setproperty(string_t command, string_t propname, string_t strpropval) = 0;
	 
	virtual ~ScriptInterface() {};
};

/* factory procedeures */
#ifndef BUILDEXE
/* factory procedeures */
extern "C"
{
	DLL_EXPORT void destroyScript(ScriptInterface *c);
	DLL_EXPORT ScriptInterface *createScript();
	DLL_EXPORT char *scriptIntptrToCstring(intptr_t i);
	DLL_EXPORT intptr_t scriptCstringToIntptr(char *c);
	extern DLL_EXPORT intptr_t ScriptInterfaceVersion;
}
#endif

extern "C" inline DLL_EXPORT integer_t integerFromNumber(number_t n)
{
	return ((n > 0x7FFFFFFF || n < -0x7FFFFFFF) && isfinite(n)) ? INAN : (integer_t)n;
}

extern "C" inline DLL_EXPORT number_t numberFromInteger(integer_t i)
{
	return (i == INAN) ? NAN : (number_t)i;
}

#endif // ScriptInterface_H
