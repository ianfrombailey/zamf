#ifndef JSON_OPTIONS_H
#define JSON_OPTIONS_H

// libjson 7.4.1 build options as found in libzamf1.so. see the upstream JSONOptions.h for what each one does.
#define JSON_LIBRARY
#define JSON_DEBUG
#define JSON_SAFE
#define JSON_REF_COUNT
#define JSON_BINARY
#define JSON_EXPOSE_BASE64
#define JSON_ITERATORS
#define JSON_STREAM
#define JSON_MEMORY_CALLBACKS
// pool sizes in the binary (8x1024 ... 4096x16, 56x1024 internal nodes) give 256 KB.
#define JSON_MEMORY_POOL 262144
#define JSON_MUTEX_CALLBACKS
#define JSON_OCTAL
#define JSON_WRITE_PRIORITY MED
#define JSON_READ_PRIORITY HIGH
#define JSON_ESCAPE_WRITES
#define JSON_COMMENTS
#define JSON_VALIDATE
#define JSON_CASE_INSENSITIVE_FUNCTIONS
#define JSON_DEPRECATED_FUNCTIONS
#define JSON_CASTABLE
#define JSON_SECURITY_MAX_NEST_LEVEL 128
#define JSON_SECURITY_MAX_STRING_LENGTH 33554432

#endif
