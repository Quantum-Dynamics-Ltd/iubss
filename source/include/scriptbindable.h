#ifndef scriptBINDABLE_H
#define scriptBINDABLE_H
#include "compat.h"
 
//Function calls that return  a var_t or bindable_t are expected to give ownership of the return.
//This means the caller becomes an owner and is resposible for unsharing when no l; onger neeeded.

//Function arguments  that are as a var_t or bindbale_t  do not give ownership.
//This also means the caller will call unshare or transfer ownership to elsewhere, when the parameter is no longer needed.
//Because the caller may unshare after the called function returns, the called function must call share if they need to keep the pointer.

//The above handles most of the needed share and unshare requirements.

#include "..\include\scriptinterface.h"
// , long equ, long AddressTypeInterface

// invokeXXX return value
#define BINDING_HANDLED 0         // Bindable has done all thats needed.
#define BINDING_DEFAULT 1         // Have scriptinvocable handle the request using default behaviour
#define BINDING_EXEC_RETURN 2      // For invokeInvoke only, have the returned string evaluated.

// ScriptBindable is used to define the interface for a bindable.
// 

class DLL_EXPORT ubsbindable;

class DLL_EXPORT ScriptBindable
{
public:
	
	// @brief get as an integer
	virtual integer_t CALL_TYPE getAsInteger() = 0;
	// @brief get as a number
	virtual number_t CALL_TYPE getAsNumber() = 0;
	// @brief get as a (utf8) string
	virtual string_t CALL_TYPE getAsString() = 0;
	// @brief  A copy of the bindable is wanted. This might be thought of as getAsBindable
	// Auto create a new instance which automatically is shared and compliment an factory instance model.
	virtual ScriptBindable * CALL_TYPE copy() = 0;

	// @brief set to an integer
	virtual void CALL_TYPE setToInteger(integer_t integer) = 0;
	// @brief set to a number
	virtual void CALL_TYPE setToNumber(number_t number) = 0;
	// @brief set to a string
	virtual void CALL_TYPE setToString(string_t string) = 0;
	// @brief set to a bindable
	virtual void CALL_TYPE setToBindable(ScriptBindable *b) = 0;

	// @brief invoke
	// Note It is not usual to call this directly from addons or as an embeded
	virtual integer_t CALL_TYPE invoke(ScriptInterface *ifc) = 0;

	// @brief Select a member of the bindable - long should be integer_t
	virtual ScriptBindable *CALL_TYPE selectMember(string_t memberName, integer_t equ, integer_t AddressTypeInterface) = 0;
	// @brief Remove a member from the bindable
	virtual void  CALL_TYPE removeMember(string_t memberName) = 0;
	// @brief  Test if a member exists
	virtual integer_t  CALL_TYPE existsMember(string_t memberName) = 0;
	// @brief  Get the name of the next member in alphabetically sorted order
	// The author has changed this to be a string_t but the code base
	// cannot take a non pointer and must be updated with the designer authors
	// code updates.
	virtual integer_t  CALL_TYPE nextMemberName(string_t  *memberName) = 0;

	// @brief  Something has another reference to the bindable
	virtual void   CALL_TYPE share() = 0;
	// @brief  Something no longer has a reference to the bindable
	virtual void   CALL_TYPE unShare() = 0;
	// @brief  Get the name (usually the typename) of the item that has been bound
	virtual string_t CALL_TYPE getDescription(byte metatype) = 0;
	// @brief  Get the pointer to the item (or interface) that has been bound
	virtual void * CALL_TYPE getBinding() = 0;
	virtual ~ScriptBindable() {};

};

typedef ScriptBindable *ScriptBindable_t;
 
typedef ScriptBindable *bindable_t;
//typedef IUBSBind *bindable_t;
//typedef IUBSBind *ScriptBindable;

 
class DLL_EXPORT ubsbindable :public ScriptBindable
{
public:
};
 

#endif // scriptBINDBALE_H