// libiberty demangle.h / cp-demangle.h of gcc 4.6: the v3 abi demangler used by __cxa_demangle.
#pragma once

#include "rt.h"

namespace zamf_rt {

namespace cp_demangle {

// the enum order is the arm build's (checked against d_make_comp's jump table).
enum demangle_component_type {
    DEMANGLE_COMPONENT_NAME,
    DEMANGLE_COMPONENT_QUAL_NAME,
    DEMANGLE_COMPONENT_LOCAL_NAME,
    DEMANGLE_COMPONENT_TYPED_NAME,
    DEMANGLE_COMPONENT_TEMPLATE,
    DEMANGLE_COMPONENT_TEMPLATE_PARAM,
    DEMANGLE_COMPONENT_FUNCTION_PARAM,
    DEMANGLE_COMPONENT_CTOR,
    DEMANGLE_COMPONENT_DTOR,
    DEMANGLE_COMPONENT_VTABLE,
    DEMANGLE_COMPONENT_VTT,
    DEMANGLE_COMPONENT_CONSTRUCTION_VTABLE,
    DEMANGLE_COMPONENT_TYPEINFO,
    DEMANGLE_COMPONENT_TYPEINFO_NAME,
    DEMANGLE_COMPONENT_TYPEINFO_FN,
    DEMANGLE_COMPONENT_THUNK,
    DEMANGLE_COMPONENT_VIRTUAL_THUNK,
    DEMANGLE_COMPONENT_COVARIANT_THUNK,
    DEMANGLE_COMPONENT_JAVA_CLASS,
    DEMANGLE_COMPONENT_GUARD,
    DEMANGLE_COMPONENT_REFTEMP,
    DEMANGLE_COMPONENT_HIDDEN_ALIAS,
    DEMANGLE_COMPONENT_SUB_STD,
    DEMANGLE_COMPONENT_RESTRICT,
    DEMANGLE_COMPONENT_VOLATILE,
    DEMANGLE_COMPONENT_CONST,
    DEMANGLE_COMPONENT_RESTRICT_THIS,
    DEMANGLE_COMPONENT_VOLATILE_THIS,
    DEMANGLE_COMPONENT_CONST_THIS,
    DEMANGLE_COMPONENT_VENDOR_TYPE_QUAL,
    DEMANGLE_COMPONENT_POINTER,
    DEMANGLE_COMPONENT_REFERENCE,
    DEMANGLE_COMPONENT_RVALUE_REFERENCE,
    DEMANGLE_COMPONENT_COMPLEX,
    DEMANGLE_COMPONENT_IMAGINARY,
    DEMANGLE_COMPONENT_BUILTIN_TYPE,
    DEMANGLE_COMPONENT_VENDOR_TYPE,
    DEMANGLE_COMPONENT_FUNCTION_TYPE,
    DEMANGLE_COMPONENT_ARRAY_TYPE,
    DEMANGLE_COMPONENT_PTRMEM_TYPE,
    DEMANGLE_COMPONENT_FIXED_TYPE,
    DEMANGLE_COMPONENT_VECTOR_TYPE,
    DEMANGLE_COMPONENT_ARGLIST,
    DEMANGLE_COMPONENT_TEMPLATE_ARGLIST,
    DEMANGLE_COMPONENT_OPERATOR,
    DEMANGLE_COMPONENT_EXTENDED_OPERATOR,
    DEMANGLE_COMPONENT_CAST,
    DEMANGLE_COMPONENT_UNARY,
    DEMANGLE_COMPONENT_BINARY,
    DEMANGLE_COMPONENT_BINARY_ARGS,
    DEMANGLE_COMPONENT_TRINARY,
    DEMANGLE_COMPONENT_TRINARY_ARG1,
    DEMANGLE_COMPONENT_TRINARY_ARG2,
    DEMANGLE_COMPONENT_LITERAL,
    DEMANGLE_COMPONENT_LITERAL_NEG,
    DEMANGLE_COMPONENT_JAVA_RESOURCE,
    DEMANGLE_COMPONENT_COMPOUND_NAME,
    DEMANGLE_COMPONENT_CHARACTER,
    DEMANGLE_COMPONENT_NUMBER,
    DEMANGLE_COMPONENT_DECLTYPE,
    DEMANGLE_COMPONENT_GLOBAL_CONSTRUCTORS,
    DEMANGLE_COMPONENT_GLOBAL_DESTRUCTORS,
    DEMANGLE_COMPONENT_LAMBDA,
    DEMANGLE_COMPONENT_DEFAULT_ARG,
    DEMANGLE_COMPONENT_UNNAMED_TYPE,
    DEMANGLE_COMPONENT_PACK_EXPANSION,
    DEMANGLE_COMPONENT_CLONE
};

enum gnu_v3_ctor_kinds { gnu_v3_complete_object_ctor = 1, gnu_v3_base_object_ctor, gnu_v3_complete_object_allocating_ctor, gnu_v3_object_ctor_group };
enum gnu_v3_dtor_kinds { gnu_v3_deleting_dtor = 1, gnu_v3_complete_object_dtor, gnu_v3_base_object_dtor, gnu_v3_object_dtor_group };

enum d_builtin_type_print { D_PRINT_DEFAULT, D_PRINT_INT, D_PRINT_UNSIGNED, D_PRINT_LONG, D_PRINT_UNSIGNED_LONG, D_PRINT_LONG_LONG, D_PRINT_UNSIGNED_LONG_LONG, D_PRINT_BOOL, D_PRINT_FLOAT, D_PRINT_VOID };

struct demangle_operator_info {
    const char* code;
    const char* name;
    int len;
    int args;
};

struct demangle_builtin_type_info {
    const char* name;
    int len;
    const char* java_name;
    int java_len;
    enum d_builtin_type_print print;
};

// ARM size 0xc.
struct demangle_component {
    enum demangle_component_type type;
    union {
        struct { const char* s; int len; } s_name;
        struct { const demangle_operator_info* op; } s_operator;
        struct { int args; struct demangle_component* name; } s_extended_operator;
        struct { struct demangle_component* length; short accum; short sat; } s_fixed;
        struct { enum gnu_v3_ctor_kinds kind; struct demangle_component* name; } s_ctor;
        struct { enum gnu_v3_dtor_kinds kind; struct demangle_component* name; } s_dtor;
        struct { const demangle_builtin_type_info* type; } s_builtin;
        struct { const char* string; int len; } s_string;
        struct { long number; } s_number;
        struct { int character; } s_character;
        struct { struct demangle_component* left; struct demangle_component* right; } s_binary;
        struct { struct demangle_component* sub; int num; } s_unary_num;
    } u;
};

typedef void (*demangle_callbackref)(const char*, size_t, void*);

// ARM size 0x34.
struct d_info {
    const char* s;                       // 0x00
    const char* send;                    // 0x04
    int options;                         // 0x08
    const char* n;                       // 0x0c
    struct demangle_component* comps;    // 0x10
    int next_comp;                       // 0x14
    int num_comps;                       // 0x18
    struct demangle_component** subs;    // 0x1c
    int next_sub;                        // 0x20
    int num_subs;                        // 0x24
    int did_subs;                        // 0x28
    struct demangle_component* last_name; // 0x2c
    int expansion;                       // 0x30
};

static const int DMGL_PARAMS = 1 << 0;
static const int DMGL_ANSI = 1 << 1;
static const int DMGL_JAVA = 1 << 2;
static const int DMGL_VERBOSE = 1 << 3;
static const int DMGL_TYPES = 1 << 4;
static const int DMGL_RET_POSTFIX = 1 << 5;
static const int DMGL_RET_DROP = 1 << 6;

} // namespace cp_demangle

namespace __cxxabiv1 {
char* __cxa_demangle(const char* mangled_name, char* output_buffer, size_t* length, int* status);
int __gcclibcxx_demangle_callback(const char* mangled_name, void (*callback)(const char*, size_t, void*),
    void* opaque);
} // namespace __cxxabiv1

} // namespace zamf_rt
