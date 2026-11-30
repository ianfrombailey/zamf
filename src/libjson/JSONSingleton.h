#ifndef JSONSINGLETON_H
#define JSONSINGLETON_H

template <typename T> class JSONSingleton {
public:
	// get: 00318744 (error callback), 0031b7d8 (malloc), 0031b7e8 (realloc), 0031b7f8 (free)
	static inline T get(void){ 
		return get_singleton() -> ptr; 
	}
	// set: 00318730, 0031b808, 0031b81c, 0031b830
	static inline void set(T p){ 
		get_singleton() -> ptr = p; 
	}
private:
	// ctor: 003187d0, 0031cf64, 0031cf78, 0031cf8c
	inline JSONSingleton() : ptr(NULL) { }
	JSONSingleton(const JSONSingleton<T> &);
	JSONSingleton<T> operator = (const JSONSingleton<T> &);
	// get_singleton: 0031876c, 0031cc38, 0031cc9c, 0031cd00
	static inline JSONSingleton<T> * get_singleton(void){
		static JSONSingleton<T> instance;
		return &instance;
	}
	T ptr;
};

#endif
