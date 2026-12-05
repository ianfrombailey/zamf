/*
    This is the implementation of the C interface to libjson
    This file may be included in any C++ application, but it will
    be completely ignored if JSON_LIBRARY isn't defined.  The
    only reason JSON_LIBRARY should be defined is when compiling libjson
    as a library
*/
#include "libjson.h"
#ifdef JSON_LIBRARY

    #include "JSONNode.h"
    #include "JSONWorker.h"
    #include "JSONValidator.h"
    #include "JSONStream.h"
	#include "JSONGlobals.h"
    #include <stdexcept>  //some methods throw exceptions
    #ifdef JSON_MEMORY_MANAGE
	   #define MANAGER_INSERT(x) json_global(NODE_HANDLER).insert(x)
	   #define MANAGER_STREAM_INSERT(x) json_global(STREAM_HANDLER).insert(x)
    #else
	   #define MANAGER_INSERT(x) x
	   #define MANAGER_STREAM_INSERT(x) x
    #endif

    static const json_char * EMPTY_CSTRING(JSON_TEXT(""));

	#ifdef JSON_MEMORY_POOL
		#include "JSONMemoryPool.h"
		extern memory_pool<NODEPOOL> json_node_mempool;
		void * json_node_pool_allocate(void) json_nothrow; // port: locked
	#endif

    // 0032d02c
    inline json_char * toCString(const json_string & str) json_nothrow {
	   const size_t len = (str.length() + 1) * sizeof(json_char);
	   #ifdef JSON_MEMORY_MANAGE
		  return (json_char *)json_global(STRING_HANDLER).insert(std::memcpy(json_malloc<json_char>(len), str.c_str(), len));
	   #else
		  return (json_char *)std::memcpy(json_malloc<json_char>(len), str.c_str(), len);
	   #endif
    }

    /*
	   stuff that's in namespace libjson
    */
    // 0032d080
    void json_free(void * str){
	   JSON_ASSERT_SAFE(str, JSON_TEXT("freeing null ptr"), return;);
	   #ifdef JSON_MEMORY_MANAGE
		  json_global(STRING_HANDLER).remove(str);
	   #endif
	   libjson_free<void>(str);
    }

    // 0032d0e4
    void json_delete(JSONNODE * node){
	   JSON_ASSERT_SAFE(node, JSON_TEXT("deleting null ptr"), return;);
	   #ifdef JSON_MEMORY_MANAGE
		  json_global(NODE_HANDLER).remove(node);
	   #endif
	   JSONNode::deleteJSONNode((JSONNode *)node);
    }

    #ifdef JSON_MEMORY_MANAGE
	   void json_free_all(void){
		  json_global(STRING_HANDLER).clear();
	   }

	   void json_delete_all(void){
		  json_global(NODE_HANDLER).clear();
	   }
    #endif

    #ifdef JSON_READ_PRIORITY
	   // 0032d1f0
	   JSONNODE * json_parse(json_const json_char * json){
		  JSON_ASSERT_SAFE(json, JSON_TEXT("null ptr to json_parse"), return 0;);
		  json_try {
			 //use this constructor to simply copy reference instead of copying the temp
			 return MANAGER_INSERT(JSONNode::newJSONNode_Shallow(JSONWorker::parse(TOCONST_CSTR(json))));
		  } json_catch (std::invalid_argument, (void)0; )
		  #ifndef JSON_NO_EXCEPTIONS
			 return 0;
		  #endif
	   }

	   // 0032d2f8
	   JSONNODE * json_parse_unformatted(json_const json_char * json){
		  JSON_ASSERT_SAFE(json, JSON_TEXT("null ptr to json_parse"), return 0;);
		  json_try {
			 //use this constructor to simply copy reference instead of copying the temp
			 return MANAGER_INSERT(JSONNode::newJSONNode_Shallow(JSONWorker::parse_unformatted(TOCONST_CSTR(json))));
		  } json_catch(std::invalid_argument, (void)0; )
		  #ifndef JSON_NO_EXCEPTIONS
			 return 0;
		  #endif
	   }
    #endif

    // 0032d400
    json_char * json_strip_white_space(json_const json_char * json){
	   JSON_ASSERT_SAFE(json, JSON_TEXT("null ptr to json_strip_white_space"), return 0;);
	   return toCString(JSONWorker::RemoveWhiteSpaceAndComments(TOCONST_CSTR(json), false));
    }

    #ifdef JSON_VALIDATE
	   #ifdef JSON_DEPRECATED_FUNCTIONS
		  // 0032d4c0
		  JSONNODE * json_validate(json_const json_char * json){
			 JSON_ASSERT_SAFE(json, JSON_TEXT("null ptr to json_validate"), return 0;);
			 if (json_is_valid(json)){
				return json_parse(json);
			 }
			 return 0;
		  }
	   #endif
	   // 0032d540
	   json_bool_t json_is_valid(json_const json_char * json){
		  JSON_ASSERT_SAFE(json, JSON_TEXT("null ptr to json_is_valid"), return (json_bool_t)false;);
		  #ifdef JSON_SECURITY_MAX_STRING_LENGTH
			 if (json_unlikely(strlen(json) > JSON_SECURITY_MAX_STRING_LENGTH)){
				JSON_FAIL(JSON_TEXT("Exceeding JSON_SECURITY_MAX_STRING_LENGTH"));
				return false;
			 }
		  #endif
		  return (json_bool_t)JSONValidator::isValidRoot(JSONWorker::RemoveWhiteSpaceAndComments(json, false).c_str());
	   }

	   // 0032d674
	   json_bool_t json_is_valid_unformatted(json_const json_char * json){
		  JSON_ASSERT_SAFE(json, JSON_TEXT("null ptr to json_is_valid_unformatted"), return (json_bool_t)true;);
		  #ifdef JSON_SECURITY_MAX_STRING_LENGTH
			 if (json_unlikely(strlen(json) > JSON_SECURITY_MAX_STRING_LENGTH)){
				JSON_FAIL(JSON_TEXT("Exceeding JSON_SECURITY_MAX_STRING_LENGTH"));
				return false;
			 }
		  #endif
		  return (json_bool_t)JSONValidator::isValidRoot(json);
	   }
    #endif

    #if defined JSON_DEBUG && !defined JSON_STDERROR
	   //When libjson errors, a callback allows the user to know what went wrong
	   // 0032d73c
	   void json_register_debug_callback(json_error_callback_t callback){
		  JSONDebug::register_callback(callback);
	   }
    #endif

    #ifdef JSON_MUTEX_CALLBACKS
	   #ifdef JSON_MUTEX_MANAGE
		  // 0032d750
		  void json_register_mutex_callbacks(json_mutex_callback_t lock, json_mutex_callback_t unlock, json_mutex_callback_t destroy, void * manager_lock){
			 JSONNode::register_mutex_callbacks(lock, unlock, manager_lock);
			 JSONNode::register_mutex_destructor(destroy);
		  }

	   #else
		  void json_register_mutex_callbacks(json_mutex_callback_t lock, json_mutex_callback_t unlock, void * manager_lock){
			 JSONNode::register_mutex_callbacks(lock, unlock, manager_lock);
		  }
	   #endif

	   // 0032d770
	   void json_set_global_mutex(void * mutex){
		  JSONNode::set_global_mutex(mutex);
	   }

	   // 0032d784
	   void json_set_mutex(JSONNODE * node, void * mutex){
		  JSON_ASSERT_SAFE(node, JSON_TEXT("null node to json_set_mutex"), return;);
		  ((JSONNode*)node) -> set_mutex(mutex);
	   }

	   // 0032d7f0
	   void json_lock(JSONNODE * node, int threadid){
		  JSON_ASSERT_SAFE(node, JSON_TEXT("null node to json_lock"), return;);
		  ((JSONNode*)node) -> lock(threadid);
	   }

	   // 0032d85c
	   void json_unlock(JSONNODE * node, int threadid){
		  JSON_ASSERT_SAFE(node, JSON_TEXT("null node to json_unlock"), return;);
		  ((JSONNode*)node) -> unlock(threadid);
	   }
    #endif

    #ifdef JSON_MEMORY_CALLBACKS
	   // 0032d8c8
	   void json_register_memory_callbacks(json_malloc_t mal, json_realloc_t real, json_free_t fre){
		  JSONMemory::registerMemoryCallbacks(mal, real, fre);
	   }
    #endif

    #ifdef JSON_STREAM
	   // 0032d8e8
	   void json_stream_push(JSONSTREAM * stream, json_const json_char * addendum){
		  (*((JSONStream*)stream)) << addendum;
	   }

	   // 0032d900
	   void json_delete_stream(JSONSTREAM * stream){
		  JSON_ASSERT_SAFE(stream, JSON_TEXT("deleting null ptr"), return;);
		  #ifdef JSON_MEMORY_MANAGE
			 json_global(STREAM_HANDLER).remove(stream);
		  #endif
		  JSONStream::deleteJSONStream((JSONStream *)stream);
	   }

	   // 0032d964
	   JSONSTREAM * json_new_stream(json_stream_callback_t callback, json_stream_e_callback_t e_callback, void * identifier){
		  return MANAGER_STREAM_INSERT(JSONStream::newJSONStream(callback, e_callback, identifier));
	   }

		// 0032d988
		void json_stream_reset(JSONSTREAM * stream){
			JSON_ASSERT_SAFE(stream, JSON_TEXT("resetting null ptr"), return;);
			((JSONStream*)stream) -> reset();
		}
    #endif


    /*
	stuff that's in class JSONNode
	*/
    //ctors
    // 0032d9ec
    JSONNODE * json_new_a(json_const json_char * name, json_const json_char * value){
	   if (!name) name = EMPTY_CSTRING;
	   JSON_ASSERT_SAFE(value, JSON_TEXT("null value to json_new_a"), value = EMPTY_CSTRING;);
		#ifdef JSON_MEMORY_POOL
			return MANAGER_INSERT(new((JSONNode*)json_node_pool_allocate()) JSONNode(TOCONST_CSTR(name), json_string(TOCONST_CSTR(value))));
		#elif defined(JSON_MEMORY_CALLBACKS)
		  return MANAGER_INSERT(new(json_malloc<JSONNode>(1)) JSONNode(TOCONST_CSTR(name), json_string(TOCONST_CSTR(value))));
	   #else
		  return MANAGER_INSERT(new JSONNode(TOCONST_CSTR(name), json_string(TOCONST_CSTR(value))));
	   #endif
    }

    // 0032db10
    JSONNODE * json_new_i(json_const json_char * name, json_int_t value){
	   if (!name) name = EMPTY_CSTRING;
		#ifdef JSON_MEMORY_POOL
			return MANAGER_INSERT(new((JSONNode*)json_node_pool_allocate()) JSONNode(TOCONST_CSTR(name), value));
		#elif defined(JSON_MEMORY_CALLBACKS)
		  return MANAGER_INSERT(new(json_malloc<JSONNode>(1)) JSONNode(TOCONST_CSTR(name), value));
	   #else
		  return MANAGER_INSERT(new JSONNode(TOCONST_CSTR(name), value));
	   #endif
    }

    // 0032dba0
    JSONNODE * json_new_f(json_const json_char * name, json_number value){
	   if (!name) name = EMPTY_CSTRING;
		#ifdef JSON_MEMORY_POOL
			return MANAGER_INSERT(new((JSONNode*)json_node_pool_allocate()) JSONNode(TOCONST_CSTR(name), value));
		#elif defined(JSON_MEMORY_CALLBACKS)
		  return MANAGER_INSERT(new(json_malloc<JSONNode>(1)) JSONNode(TOCONST_CSTR(name), value));
	   #else
		  return MANAGER_INSERT(new JSONNode(TOCONST_CSTR(name), value));
	   #endif
    }

    // 0032dc38
    JSONNODE * json_new_b(json_const json_char * name, json_bool_t value){
	   if (!name) name = EMPTY_CSTRING;
		#ifdef JSON_MEMORY_POOL
			return MANAGER_INSERT(new((JSONNode*)json_node_pool_allocate()) JSONNode(TOCONST_CSTR(name), static_cast<bool>(value)));
		#elif defined(JSON_MEMORY_CALLBACKS)
		  return MANAGER_INSERT(new(json_malloc<JSONNode>(1)) JSONNode(TOCONST_CSTR(name), static_cast<bool>(value)));
	   #else
		  return MANAGER_INSERT(new JSONNode(TOCONST_CSTR(name), static_cast<bool>(value)));
	   #endif
    }

    // 0032dcd0
    JSONNODE * json_new(char type){
		#ifdef JSON_MEMORY_POOL
			return MANAGER_INSERT(new((JSONNode*)json_node_pool_allocate()) JSONNode(type));
	    #elif defined(JSON_MEMORY_CALLBACKS)
		  return MANAGER_INSERT(new(json_malloc<JSONNode>(1)) JSONNode(type));
	   #else
		  return MANAGER_INSERT(new JSONNode(type));
	   #endif
    }

	// 0032dd1c
	JSONNODE * json_copy(json_const JSONNODE * orig){
		JSON_ASSERT_SAFE(orig, JSON_TEXT("null orig to json_copy"), return 0;);
		#ifdef JSON_MEMORY_POOL
			return MANAGER_INSERT(new((JSONNode*)json_node_pool_allocate()) JSONNode(*((JSONNode*)orig)));
		#elif defined(JSON_MEMORY_CALLBACKS)
			return MANAGER_INSERT(new(json_malloc<JSONNode>(1)) JSONNode(*((JSONNode*)orig)));
		#else
			return MANAGER_INSERT(new JSONNode(*((JSONNode*)orig)));
		#endif
	}

    // 0032ddb0
    JSONNODE * json_duplicate(json_const JSONNODE * orig){
	   JSON_ASSERT_SAFE(orig, JSON_TEXT("null orig to json_duplicate"), return 0;);
	   return MANAGER_INSERT(JSONNode::newJSONNode_Shallow(((JSONNode*)orig) -> duplicate()));
    }

    //assignment
    // 0032de3c
    void json_set_a(JSONNODE * node, json_const json_char * value){
	   JSON_ASSERT_SAFE(node, JSON_TEXT("null node to json_set_a"), return;);
	   JSON_ASSERT_SAFE(value, JSON_TEXT("null value to json_set_a"), value = EMPTY_CSTRING;);
	   *((JSONNode*)node) = json_string(TOCONST_CSTR(value));
    }

    // 0032df34
    void json_set_i(JSONNODE * node, json_int_t value){
	   JSON_ASSERT_SAFE(node, JSON_TEXT("null node to json_set_i"), return;);
	   *((JSONNode*)node) = value;
    }

    // 0032dfa0
    void json_set_f(JSONNODE * node, json_number value){
	   JSON_ASSERT_SAFE(node, JSON_TEXT("null node to json_set_f"), return;);
	   *((JSONNode*)node) = value;
    }

    // 0032e010
    void json_set_b(JSONNODE * node, json_bool_t value){
	   JSON_ASSERT_SAFE(node, JSON_TEXT("null node to json_set_b"), return;);
	   *((JSONNode*)node) = static_cast<bool>(value);
    }

    // 0032e084
    void json_set_n(JSONNODE * node, json_const JSONNODE * orig){
	   JSON_ASSERT_SAFE(node, JSON_TEXT("null node to json_set_n"), return;);
	   JSON_ASSERT_SAFE(orig, JSON_TEXT("null node to json_set_n"), return;);
	   *((JSONNode*)node) = *((JSONNode*)orig);
    }


    //inspectors
    // 0032e140
    char json_type(json_const JSONNODE * node){
	   JSON_ASSERT_SAFE(node, JSON_TEXT("null node to json_type"), return JSON_NULL;);
	   return ((JSONNode*)node) -> type();
    }

    // 0032e1a8
    json_index_t json_size(json_const JSONNODE * node){
	   JSON_ASSERT_SAFE(node, JSON_TEXT("null node to json_size"), return 0;);
	   return ((JSONNode*)node) -> size();
    }

    // 0032e210
    json_bool_t json_empty(json_const JSONNODE * node){
	   JSON_ASSERT_SAFE(node, JSON_TEXT("null node to json_empty"), return true;);
	   return (json_bool_t)(((JSONNode*)node) -> empty());
    }

    // 0032e278
    json_char * json_name(json_const JSONNODE * node){
	   JSON_ASSERT_SAFE(node, JSON_TEXT("null node to json_name"), return toCString(EMPTY_CSTRING););
	   return toCString(((JSONNode*)node) -> name());
    }

    #ifdef JSON_COMMENTS
	   // 0032e33c
	   json_char * json_get_comment(json_const JSONNODE * node){
		  JSON_ASSERT_SAFE(node, JSON_TEXT("null node to json_get_comment"), return toCString(EMPTY_CSTRING););
		  return toCString(((JSONNode*)node) -> get_comment());
	   }
    #endif

    // 0032e400
    json_char * json_as_string(json_const JSONNODE * node){
	   JSON_ASSERT_SAFE(node, JSON_TEXT("null node to json_as_string"), return toCString(EMPTY_CSTRING););
	   return toCString(((JSONNode*)node) -> as_string());
	   //return toCString(static_cast<json_string>(*((JSONNode*)node)));
    }

    // 0032e4c4
    json_int_t json_as_int(json_const JSONNODE * node){
	   JSON_ASSERT_SAFE(node, JSON_TEXT("null node to json_as_int"), return 0;);
	   return ((JSONNode*)node) -> as_int();
	   //return static_cast<json_int_t>(*((JSONNode*)node));
    }

    // 0032e530
    json_number json_as_float(json_const JSONNODE * node){
	   JSON_ASSERT_SAFE(node, JSON_TEXT("null node to json_as_float"), return 0.0f;);
	   return ((JSONNode*)node) -> as_float();
	   //return static_cast<json_number>(*((JSONNode*)node));
    }

    // 0032e5b0
    json_bool_t json_as_bool(json_const JSONNODE * node){
	   JSON_ASSERT_SAFE(node, JSON_TEXT("null node to json_as_bool"), return false;);
	   return ((JSONNode*)node) -> as_bool();
	   //return (json_bool_t)static_cast<bool>(*((JSONNode*)node));
    }

	#ifdef JSON_CASTABLE
		// 0032e618
		JSONNODE * json_as_node(json_const JSONNODE * node){
		   JSON_ASSERT_SAFE(node, JSON_TEXT("null node to json_as_node"), return 0;);
		   return MANAGER_INSERT(JSONNode::newJSONNode_Shallow(((JSONNode*)node) -> as_node()));
		}

		// 0032e6a4
		JSONNODE * json_as_array(json_const JSONNODE * node){
		   JSON_ASSERT_SAFE(node, JSON_TEXT("null node to json_as_array"), return 0;);
		   return MANAGER_INSERT(JSONNode::newJSONNode_Shallow(((JSONNode*)node) -> as_array()));
		}
	#endif

    #if defined(JSON_BINARY) || defined(JSON_EXPOSE_BASE64)
	   static void * returnDecode64(const std::string & result, unsigned long * size) json_nothrow json_cold;
	   // 0032e730
	   static void * returnDecode64(const std::string & result, unsigned long * size) json_nothrow {
		  const size_t len = result.length();
		  if (json_likely(size)) *size = (json_index_t)len;
		  #ifdef JSON_SAFE
			 if (json_unlikely(result.empty())) return 0;
		  #endif
		  #ifdef JSON_MEMORY_MANAGE
			 return json_global(STRING_HANDLER).insert(std::memcpy(json_malloc<char>(len), result.data(), len));
		  #else
			 return std::memcpy(json_malloc<char>(len), result.data(), len);
		  #endif
	   }
    #endif

    #ifdef JSON_BINARY
	   // 0032e7ac
	   void * json_as_binary(json_const JSONNODE * node, unsigned long * size){
		  JSON_ASSERT_SAFE(node, JSON_TEXT("null node to json_as_binary"), if (size){*size = 0;} return 0;);
		  return returnDecode64(((JSONNode*)node) -> as_binary(), size);

	   }
    #endif

    #ifdef JSON_EXPOSE_BASE64
	   #include "JSON_Base64.h"
	   // 0032e83c
	   json_char * json_encode64(json_const void * binary, json_index_t bytes){
		  const json_string result(JSONBase64::json_encode64((const unsigned char *)binary, (size_t)bytes));
		  #ifdef JSON_MEMORY_MANAGE
			 return json_global(STRING_HANDLER).insert((json_char*)std::memcpy(json_malloc<json_char>(result.length() + 1), result.c_str(), (result.length() + 1) * sizeof(json_char)));
		  #else
			 return (json_char*)std::memcpy(json_malloc<json_char>(result.length() + 1), result.c_str(), (result.length() + 1) * sizeof(json_char));
		  #endif
	   }

	   // 0032e8ac
	   void * json_decode64(const json_char * text, unsigned long * size){
		  return returnDecode64(JSONBase64::json_decode64(text), size);
	   }
    #endif

    #ifdef JSON_WRITE_PRIORITY
	   // 0032e91c
	   json_char * json_write(json_const JSONNODE * node){
		  JSON_ASSERT_SAFE(node, JSON_TEXT("null node to json_write"), return toCString(EMPTY_CSTRING););
		  return toCString(((JSONNode*)node) -> write());
	   }

	   // 0032e9e0
	   json_char * json_write_formatted(json_const JSONNODE * node){
		  JSON_ASSERT_SAFE(node, JSON_TEXT("null node to json_write_formatted"), return toCString(EMPTY_CSTRING););
		  return toCString(((JSONNode*)node) -> write_formatted());
	   }
    #endif

    //modifiers
    // 0032eaa4
    void json_set_name(JSONNODE * node, json_const json_char * name){
	   JSON_ASSERT_SAFE(node, JSON_TEXT("null node to json_set_name"), return;);
	   JSON_ASSERT_SAFE(name, JSON_TEXT("null name to json_set_name"), name = EMPTY_CSTRING;);
	   ((JSONNode*)node) -> set_name(TOCONST_CSTR(name));
    }

    #ifdef JSON_COMMENTS
	   // 0032eb9c
	   void json_set_comment(JSONNODE * node, json_const json_char * comment){
		  JSON_ASSERT_SAFE(node, JSON_TEXT("null node to json_set_comment"), return;);
		  JSON_ASSERT_SAFE(comment, JSON_TEXT("null name to json_set_comment"), comment = EMPTY_CSTRING;);
		  ((JSONNode*)node) -> set_comment(TOCONST_CSTR(comment));
	   }
    #endif

    // 0032ec94
    void json_clear(JSONNODE * node){
	   JSON_ASSERT_SAFE(node, JSON_TEXT("null node to json_clear"), return;);
	   ((JSONNode*)node) -> clear();
    }

    // 0032ecf8
    void json_nullify(JSONNODE * node){
	   JSON_ASSERT_SAFE(node, JSON_TEXT("null node to json_nullify"), return;);
	   ((JSONNode*)node) -> nullify();
    }

    // 0032ed5c
    void json_swap(JSONNODE * node, JSONNODE * node2){
	   JSON_ASSERT_SAFE(node, JSON_TEXT("null node to json_swap"), return;);
	   JSON_ASSERT_SAFE(node2, JSON_TEXT("null node to json_swap"), return;);
	   ((JSONNode*)node) -> swap(*(JSONNode*)node2);
    }

    // 0032ee18
    void json_merge(JSONNODE * node, JSONNODE * node2){
	   JSON_ASSERT_SAFE(node, JSON_TEXT("null node to json_merge"), return;);
	   JSON_ASSERT_SAFE(node2, JSON_TEXT("null node to json_merge"), return;);
	   ((JSONNode*)node) -> merge(*(JSONNode*)node2);
    }

    #if !defined(JSON_PREPARSE) && defined(JSON_READ_PRIORITY)
	   // 0032eed4
	   void json_preparse(JSONNODE * node){
		  JSON_ASSERT_SAFE(node, JSON_TEXT("null node to json_preparse"), return;);
		  ((JSONNode*)node) -> preparse();
	   }
    #endif

    #ifdef JSON_BINARY
	   // 0032ef38
	   void json_set_binary(JSONNODE * node, json_const void * data, unsigned long length){
		  JSON_ASSERT_SAFE(node, JSON_TEXT("null node to json_swap"), return;);
		  JSON_ASSERT_SAFE(data, JSON_TEXT("null data to json_set_binary"), *((JSONNode*)node) = EMPTY_CSTRING; return;);
		  ((JSONNode*)node) -> set_binary((unsigned char *)data, (size_t)length);
	   }
    #endif

    #ifdef JSON_CASTABLE
	   // 0032f014
	   void json_cast(JSONNODE * node, char type){
		  JSON_ASSERT_SAFE(node, JSON_TEXT("null node to json_cast"), return;);
		  ((JSONNode*)node) -> cast(type);
	   }
    #endif

    //children access
    // 0032f088
    void json_reserve(JSONNODE * node, json_index_t siz){
	   JSON_ASSERT_SAFE(node, JSON_TEXT("null node to json_reserve"), return;);
	   ((JSONNode*)node) -> reserve(siz);
    }

    // 0032f128
    JSONNODE * json_at(JSONNODE * node, unsigned int pos){
	   JSON_ASSERT_SAFE(node, JSON_TEXT("null node to json_at"), return 0;);
	   json_try {
		  return &((JSONNode*)node) -> at(pos);
	   } json_catch (std::out_of_range, (void)0; )
	   #ifndef JSON_NO_EXCEPTIONS
		  return 0;
	   #endif
    }

    // 0032f1d0
    JSONNODE * json_get(JSONNODE * node, json_const json_char * name){
	   JSON_ASSERT_SAFE(node, JSON_TEXT("null node to json_get"), return 0;);
	   JSON_ASSERT_SAFE(name, JSON_TEXT("null node to json_get.  Did you mean to use json_at?"), return 0;);
	   json_try {
		  return &((JSONNode*)node) -> at(TOCONST_CSTR(name));
	   } json_catch (std::out_of_range, (void)0; )
	   #ifndef JSON_NO_EXCEPTIONS
		  return 0;
	   #endif
    }


	#ifdef JSON_CASE_INSENSITIVE_FUNCTIONS
	   // 0032f30c
	   JSONNODE * json_get_nocase(JSONNODE * node, json_const json_char * name){
		  JSON_ASSERT_SAFE(node, JSON_TEXT("null node to json_at_nocase"), return 0;);
		  JSON_ASSERT_SAFE(name, JSON_TEXT("null name to json_at_nocase"), return 0;);
		  json_try {
			 return &((JSONNode*)node) -> at_nocase(TOCONST_CSTR(name));
		  } json_catch (std::out_of_range, (void)0; )
		  #ifndef JSON_NO_EXCEPTIONS
			 return 0;
		  #endif
	   }

	   // 0032f448
	   JSONNODE * json_pop_back_nocase(JSONNODE * node, json_const json_char * name){
		  JSON_ASSERT_SAFE(node, JSON_TEXT("null node to json_pop_back_nocase"), return 0;);
		  JSON_ASSERT_SAFE(name, JSON_TEXT("null name to json_pop_back_nocase"), return 0;);
		  return MANAGER_INSERT(((JSONNode*)node) -> pop_back_nocase(TOCONST_CSTR(name)));
	   }
    #endif

    // 0032f54c
    void json_push_back(JSONNODE * node, JSONNODE * node2){
	   JSON_ASSERT_SAFE(node, JSON_TEXT("null node to json_push_back"), return;);
	   JSON_ASSERT_SAFE(node2, JSON_TEXT("null node2 to json_push_back"), return;);
	   #ifdef JSON_MEMORY_MANAGE
		  json_global(NODE_HANDLER).remove(node2);
	   #endif
	   ((JSONNode*)node) -> push_back((JSONNode*)node2);
    }

    // 0032f608
    JSONNODE * json_pop_back_at(JSONNODE * node, unsigned int pos){
	   JSON_ASSERT_SAFE(node, JSON_TEXT("null node to json_pop_back_i"), return 0;);
	   return MANAGER_INSERT(((JSONNode*)node) -> pop_back(pos));
    }

    // 0032f678
    JSONNODE * json_pop_back(JSONNODE * node, json_const json_char * name){
	   JSON_ASSERT_SAFE(node, JSON_TEXT("null node to json_pop_back"), return 0;);
	   JSON_ASSERT_SAFE(name, JSON_TEXT("null name to json_pop_back.  Did you mean to use json_pop_back_at?"), return 0;);
	   return MANAGER_INSERT(((JSONNode*)node) -> pop_back(TOCONST_CSTR(name)));
    }

    #ifdef JSON_ITERATORS
	   // 0032f77c
	   JSONNODE_ITERATOR json_find(JSONNODE * node, json_const json_char * name){
		  return (JSONNODE_ITERATOR)(((JSONNode*)node) -> find(TOCONST_CSTR(name)));
	   }

	   #ifdef JSON_CASE_INSENSITIVE_FUNCTIONS
		  // 0032f7d0
		  JSONNODE_ITERATOR json_find_nocase(JSONNODE * node, json_const json_char * name){
			 return (JSONNODE_ITERATOR)(((JSONNode*)node) -> find_nocase(TOCONST_CSTR(name)));
		  }
	   #endif

	   // 0032f824
	   JSONNODE_ITERATOR json_erase(JSONNODE * node, JSONNODE_ITERATOR it){
		  return (JSONNODE_ITERATOR)(((JSONNode*)node) -> erase((JSONNode**)it));
	   }

	   // 0032f840
	   JSONNODE_ITERATOR json_erase_multi(JSONNODE * node, JSONNODE_ITERATOR start, JSONNODE_ITERATOR end){
		  return (JSONNODE_ITERATOR)(((JSONNode*)node) -> erase((JSONNode**)start, (JSONNode**)end));
	   }

	   // 0032f868
	   JSONNODE_ITERATOR json_insert(JSONNODE * node, JSONNODE_ITERATOR it, JSONNODE * node2){
		  #ifdef JSON_MEMORY_MANAGE
			 json_global(NODE_HANDLER).remove(node2);
		  #endif
		  return (JSONNODE_ITERATOR)(((JSONNode*)node) -> insert((JSONNode**)it, (JSONNode*)node2));
	   }

	   // 0032f88c
	   JSONNODE_ITERATOR json_insert_multi(JSONNODE * node, JSONNODE_ITERATOR it, JSONNODE_ITERATOR start, JSONNODE_ITERATOR end){
		  return (JSONNODE_ITERATOR)(((JSONNode*)node) -> insert((JSONNode**)it, (JSONNode**)start, (JSONNode**)end));
	   }

	   //iterator functions
	   // 0032f8b4
	   JSONNODE_ITERATOR json_begin(JSONNODE * node){
		  return (JSONNODE_ITERATOR)(((JSONNode*)node) -> begin());
	   }

	   // 0032f8cc
	   JSONNODE_ITERATOR json_end(JSONNODE * node){
		  return (JSONNODE_ITERATOR)(((JSONNode*)node) -> end());
	   }
    #endif

    //comparison
    // 0032f8e4
    json_bool_t json_equal(JSONNODE * node, JSONNODE * node2){
	   JSON_ASSERT_SAFE(node, JSON_TEXT("null node to json_equal"), return false;);
	   JSON_ASSERT_SAFE(node2, JSON_TEXT("null node2 to json_equal"), return false;);
	   return (json_bool_t)(*((JSONNode*)node) == *((JSONNode*)node2));
    }

#endif //JSON_LIBRARY
