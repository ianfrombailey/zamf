#include "JSONMemory.h"

#ifdef JSON_MEMORY_MANAGE
    #include "JSONNode.h"
    void auto_expand::purge(void) json_nothrow {
	   for(JSON_MAP(void *, void *)::iterator i = mymap.begin(), en = mymap.end(); i != en; ++i){
		  #if defined(JSON_DEBUG) || defined(JSON_SAFE)
			 void * temp = (void*)i -> first;  //because its pass by reference
			 libjson_free<void>(temp);
		  #else
			 libjson_free<void>((void*)i -> first);
		  #endif
	   }
    }

    void auto_expand_node::purge(void) json_nothrow {
	   for(JSON_MAP(void *, JSONNode *)::iterator i = mymap.begin(), en = mymap.end(); i != en; ++i){
		  JSONNode::deleteJSONNode((JSONNode *)i -> second);
	   }
    }

    #ifdef JSON_STREAM
	   #include "JSONStream.h"
	   void auto_expand_stream::purge(void) json_nothrow {
		  for(JSON_MAP(void *, JSONStream *)::iterator i = mymap.begin(), en = mymap.end(); i != en; ++i){
			 JSONStream::deleteJSONStream((JSONStream *)i -> second);
		  }
	   }
    #endif
#endif

#if defined(JSON_MEMORY_CALLBACKS) || defined(JSON_MEMORY_POOL)

#ifdef JSON_MEMORY_POOL
	#include "JSONMemoryPool.h"
    // static init of this file: 0031d088, _GLOBAL__sub_I 0031d0f0
    static bucket_pool_8<MEMPOOL_1, MEMPOOL_2, MEMPOOL_3, MEMPOOL_4, MEMPOOL_5, MEMPOOL_6, MEMPOOL_7, MEMPOOL_8> json_generic_mempool;
    class mempool_callback_setter {
    public:
        // 0031abb8
        inline mempool_callback_setter(void) json_nothrow {
            mempool_callbacks::set(std::malloc, std::realloc, std::free);
        }
    private:
        mempool_callback_setter(const mempool_callback_setter & o) = delete;
        mempool_callback_setter & operator = (const mempool_callback_setter & o) = delete;
    };
    static mempool_callback_setter __mempoolcallbacksetter;
#endif

#include "JSONSingleton.h"

#ifdef JSON_MEMORY_POOL
std::mutex & json_pool_mutex(void) json_nothrow {
    static std::mutex mutex;
    return mutex;
}
#endif

// 0031abf4
void * JSONMemory::json_malloc(size_t siz) json_nothrow {
    #ifdef JSON_MEMORY_POOL
		std::lock_guard<std::mutex> lock(json_pool_mutex()); // port
		return json_generic_mempool.allocate(siz);
	#else
        if (json_malloc_t callback = JSONSingleton<json_malloc_t>::get()){
	       #if(defined(JSON_DEBUG) && (!defined(JSON_MEMORY_CALLBACKS))) //in debug mode without mem callback, see if the malloc was successful
		      void * result = callback(siz);
		      JSON_ASSERT(result, JSON_TEXT("Out of memory"));
		      return result;
	       #else
		      return callback(siz);
	       #endif
        }
        #if(defined(JSON_DEBUG) && (!defined(JSON_MEMORY_CALLBACKS))) //in debug mode without mem callback, see if the malloc was successful
	       void * result = std::malloc(siz);
	       JSON_ASSERT(result, JSON_TEXT("Out of memory"));
	       return result;
        #else
	       return std::malloc(siz);
        #endif
    #endif
}

// 0031ac18
void JSONMemory::json_free(void * ptr) json_nothrow {
    #ifdef JSON_MEMORY_POOL
		std::lock_guard<std::mutex> lock(json_pool_mutex()); // port
		json_generic_mempool.deallocate(ptr);
	#else
        if (json_free_t callback = JSONSingleton<json_free_t>::get()){
	       callback(ptr);
        } else {
	       std::free(ptr);
        }
    #endif
}

// 0031ac38
void * JSONMemory::json_realloc(void * ptr, size_t siz) json_nothrow {
    #ifdef JSON_MEMORY_POOL
	    std::lock_guard<std::mutex> lock(json_pool_mutex()); // port
	    return json_generic_mempool.reallocate(ptr, siz);
    #else
        if (json_realloc_t callback = JSONSingleton<json_realloc_t>::get()){
        #if(defined(JSON_DEBUG) && (!defined(JSON_MEMORY_CALLBACKS))) //in debug mode without mem callback, see if the malloc was successful
	          void * result = callback(ptr, siz);
	          JSON_ASSERT(result, JSON_TEXT("Out of memory"));
	          return result;
           #else
	          return callback(ptr, siz);
           #endif
        }
        #if(defined(JSON_DEBUG) && (!defined(JSON_MEMORY_CALLBACKS))) //in debug mode without mem callback, see if the malloc was successful
           void * result = std::realloc(ptr, siz);
           JSON_ASSERT(result, JSON_TEXT("Out of memory"));
           return result;
        #else
           return std::realloc(ptr, siz);
        #endif
    #endif
}

#ifdef JSON_MEMORY_POOL
    //it is okay to pass null to these callbacks, no make sure they function exists
    // 0031ac74
    static void * malloc_proxy(size_t siz) json_nothrow {
       if (json_malloc_t callback = JSONSingleton<json_malloc_t>::get()){
	       return callback(siz);
       }
       return std::malloc(siz);
    }

    // 0031acb8
    static void * realloc_proxy(void * ptr, size_t siz) json_nothrow {
       if (json_realloc_t callback = JSONSingleton<json_realloc_t>::get()){
          return callback(ptr, siz);
       }
       return std::realloc(ptr, siz);
    }

    // 0031ad04
    static void free_proxy(void * ptr){
        if (json_free_t callback = JSONSingleton<json_free_t>::get()){
	       callback(ptr);
        } else {
	       std::free(ptr);
        }
    }
#endif


// 0031ad30
void JSONMemory::registerMemoryCallbacks(json_malloc_t mal, json_realloc_t real, json_free_t fre) json_nothrow {
    JSONSingleton<json_malloc_t>::set(mal);
    JSONSingleton<json_realloc_t>::set(real);
    JSONSingleton<json_free_t>::set(fre);
    #ifdef JSON_MEMORY_POOL
        mempool_callbacks::set(malloc_proxy, realloc_proxy, free_proxy);
    #endif
}


#endif
