// libiberty cp-demangle.c (gcc 4.6): the parser, from the mangled name to a tree of components. built -O2 in arm
// mode, so many helpers are inlined. out of line: d_make_comp 00374248, d_make_name 003743e4, d_number 0037444c,
// d_cv_qualifiers 003744c8, d_compact_number 003745cc, d_template_param 00374620, d_substitution 003746a0,
// d_source_name 00374b58, d_call_offset 00374c48, cplus_demangle_type 00374de0, d_parmlist 003758d8,
// d_bare_function_type 003759cc, d_operator_name 00375a3c, d_unqualified_name 00375bb0, d_encoding 00375f00
// (d_special_name inlined), cplus_demangle_mangled_name 00376604, d_expr_primary 0037676c, d_expression 00376888,
// d_template_args 00376cc8, d_exprlist 00376e00, d_nested_name 00376ea4 (d_prefix inlined).
#include "rt_demangle.h"

#include <string.h>

namespace zamf_rt {

namespace cp_demangle {

#define IS_DIGIT(c) ((c) >= '0' && (c) <= '9')
#define IS_UPPER(c) ((c) >= 'A' && (c) <= 'Z')
#define IS_LOWER(c) ((c) >= 'a' && (c) <= 'z')

#define d_peek_char(di) (*((di)->n))
#define d_peek_next_char(di) ((di)->n[1])
#define d_advance(di, i) ((di)->n += (i))
#define d_check_char(di, c) (d_peek_char(di) == c ? ((di)->n++, 1) : 0)
#define d_next_char(di) (d_peek_char(di) == '\0' ? '\0' : *((di)->n++))
#define d_str(di) ((di)->n)

#define d_left(dc) ((dc)->u.s_binary.left)
#define d_right(dc) ((dc)->u.s_binary.right)

#define NL(s) s, (sizeof s) - 1

struct d_standard_sub_info {
    char code;
    const char* simple_expansion;
    int simple_len;
    const char* full_expansion;
    int full_len;
    const char* set_last_name;
    int set_last_name_len;
};

static const struct d_standard_sub_info standard_subs[] = {
    {'t', NL("std"), NL("std"), nullptr, 0},
    {'a', NL("std::allocator"), NL("std::allocator"), NL("allocator")},
    {'b', NL("std::basic_string"), NL("std::basic_string"), NL("basic_string")},
    {'s', NL("std::string"), NL("std::basic_string<char, std::char_traits<char>, std::allocator<char> >"),
        NL("basic_string")},
    {'i', NL("std::istream"), NL("std::basic_istream<char, std::char_traits<char> >"), NL("basic_istream")},
    {'o', NL("std::ostream"), NL("std::basic_ostream<char, std::char_traits<char> >"), NL("basic_ostream")},
    {'d', NL("std::iostream"), NL("std::basic_iostream<char, std::char_traits<char> >"), NL("basic_iostream")}};

// 0x3a.. on arm (cplus_demangle_operators).
const struct demangle_operator_info cplus_demangle_operators[] = {
    {"aN", NL("&="), 2},
    {"aS", NL("="), 2},
    {"aa", NL("&&"), 2},
    {"ad", NL("&"), 1},
    {"an", NL("&"), 2},
    {"at", NL("alignof "), 1},
    {"az", NL("alignof "), 1},
    {"cl", NL("()"), 2},
    {"cm", NL(","), 2},
    {"co", NL("~"), 1},
    {"dV", NL("/="), 2},
    {"da", NL("delete[]"), 1},
    {"de", NL("*"), 1},
    {"dl", NL("delete"), 1},
    {"ds", NL(".*"), 2},
    {"dt", NL("."), 2},
    {"dv", NL("/"), 2},
    {"eO", NL("^="), 2},
    {"eo", NL("^"), 2},
    {"eq", NL("=="), 2},
    {"ge", NL(">="), 2},
    {"gs", NL("::"), 1},
    {"gt", NL(">"), 2},
    {"ix", NL("[]"), 2},
    {"lS", NL("<<="), 2},
    {"le", NL("<="), 2},
    {"ls", NL("<<"), 2},
    {"lt", NL("<"), 2},
    {"mI", NL("-="), 2},
    {"mL", NL("*="), 2},
    {"mi", NL("-"), 2},
    {"ml", NL("*"), 2},
    {"mm", NL("--"), 1},
    {"na", NL("new[]"), 3},
    {"ne", NL("!="), 2},
    {"ng", NL("-"), 1},
    {"nt", NL("!"), 1},
    {"nw", NL("new"), 3},
    {"oR", NL("|="), 2},
    {"oo", NL("||"), 2},
    {"or", NL("|"), 2},
    {"pL", NL("+="), 2},
    {"pl", NL("+"), 2},
    {"pm", NL("->*"), 2},
    {"pp", NL("++"), 1},
    {"ps", NL("+"), 1},
    {"pt", NL("->"), 2},
    {"qu", NL("?"), 3},
    {"rM", NL("%="), 2},
    {"rS", NL(">>="), 2},
    {"rm", NL("%"), 2},
    {"rs", NL(">>"), 2},
    {"st", NL("sizeof "), 1},
    {"sz", NL("sizeof "), 1},
    {nullptr, nullptr, 0, 0}};

extern const struct demangle_builtin_type_info cplus_demangle_builtin_types[26];
const struct demangle_builtin_type_info cplus_demangle_builtin_types[26] = {
    /* a */ {NL("signed char"), NL("signed char"), D_PRINT_DEFAULT},
    /* b */ {NL("bool"), NL("boolean"), D_PRINT_BOOL},
    /* c */ {NL("char"), NL("byte"), D_PRINT_DEFAULT},
    /* d */ {NL("double"), NL("double"), D_PRINT_FLOAT},
    /* e */ {NL("long double"), NL("long double"), D_PRINT_FLOAT},
    /* f */ {NL("float"), NL("float"), D_PRINT_FLOAT},
    /* g */ {NL("__float128"), NL("__float128"), D_PRINT_FLOAT},
    /* h */ {NL("unsigned char"), NL("unsigned char"), D_PRINT_DEFAULT},
    /* i */ {NL("int"), NL("int"), D_PRINT_INT},
    /* j */ {NL("unsigned int"), NL("unsigned"), D_PRINT_UNSIGNED},
    /* k */ {nullptr, 0, nullptr, 0, D_PRINT_DEFAULT},
    /* l */ {NL("long"), NL("long"), D_PRINT_LONG},
    /* m */ {NL("unsigned long"), NL("unsigned long"), D_PRINT_UNSIGNED_LONG},
    /* n */ {NL("__int128"), NL("__int128"), D_PRINT_DEFAULT},
    /* o */ {NL("unsigned __int128"), NL("unsigned __int128"), D_PRINT_DEFAULT},
    /* p */ {nullptr, 0, nullptr, 0, D_PRINT_DEFAULT},
    /* q */ {nullptr, 0, nullptr, 0, D_PRINT_DEFAULT},
    /* r */ {nullptr, 0, nullptr, 0, D_PRINT_DEFAULT},
    /* s */ {NL("short"), NL("short"), D_PRINT_DEFAULT},
    /* t */ {NL("unsigned short"), NL("unsigned short"), D_PRINT_DEFAULT},
    /* u */ {nullptr, 0, nullptr, 0, D_PRINT_DEFAULT},
    /* v */ {NL("void"), NL("void"), D_PRINT_VOID},
    /* w */ {NL("wchar_t"), NL("char"), D_PRINT_DEFAULT},
    /* x */ {NL("long long"), NL("long"), D_PRINT_LONG_LONG},
    /* y */ {NL("unsigned long long"), NL("unsigned long long"), D_PRINT_UNSIGNED_LONG_LONG},
    /* z */ {NL("..."), NL("..."), D_PRINT_DEFAULT}};

// the extra builtins after the 26 letters: decimal floats, half, char16/32, decltype(nullptr).
static const struct demangle_builtin_type_info d_builtin_types_ext[] = {
    /* 26 */ {NL("decimal32"), NL("decimal32"), D_PRINT_DEFAULT},
    /* 27 */ {NL("decimal64"), NL("decimal64"), D_PRINT_DEFAULT},
    /* 28 */ {NL("decimal128"), NL("decimal128"), D_PRINT_DEFAULT},
    /* 29 */ {NL("half"), NL("half"), D_PRINT_FLOAT},
    /* 30 */ {NL("char16_t"), NL("char16_t"), D_PRINT_DEFAULT},
    /* 31 */ {NL("char32_t"), NL("char32_t"), D_PRINT_DEFAULT},
    /* 32 */ {NL("decltype(nullptr)"), NL("decltype(nullptr)"), D_PRINT_DEFAULT}};

static const struct demangle_builtin_type_info* builtin_type(int i)
{
    return i < 26 ? &cplus_demangle_builtin_types[i] : &d_builtin_types_ext[i - 26];
}

struct demangle_component* cplus_demangle_type(struct d_info* di);
static struct demangle_component* d_name(struct d_info*);
static struct demangle_component* d_nested_name(struct d_info*);
static struct demangle_component* d_prefix(struct d_info*);
static struct demangle_component* d_unqualified_name(struct d_info*);
static struct demangle_component* d_source_name(struct d_info*);
static long d_number(struct d_info*);
static struct demangle_component* d_identifier(struct d_info*, int);
static struct demangle_component* d_operator_name(struct d_info*);
static struct demangle_component* d_special_name(struct d_info*);
static int d_call_offset(struct d_info*, int);
static struct demangle_component* d_ctor_dtor_name(struct d_info*);
static struct demangle_component** d_cv_qualifiers(struct d_info*, struct demangle_component**, int);
static struct demangle_component* d_function_type(struct d_info*);
static struct demangle_component* d_bare_function_type(struct d_info*, int);
static struct demangle_component* d_class_enum_type(struct d_info*);
static struct demangle_component* d_array_type(struct d_info*);
static struct demangle_component* d_vector_type(struct d_info*);
static struct demangle_component* d_pointer_to_member_type(struct d_info*);
static struct demangle_component* d_template_param(struct d_info*);
static struct demangle_component* d_template_args(struct d_info*);
static struct demangle_component* d_template_arg(struct d_info*);
static struct demangle_component* d_expression(struct d_info*);
static struct demangle_component* d_expr_primary(struct d_info*);
static struct demangle_component* d_local_name(struct d_info*);
static int d_discriminator(struct d_info*);
static struct demangle_component* d_lambda(struct d_info*);
static struct demangle_component* d_unnamed_type(struct d_info*);
static struct demangle_component* d_clone_suffix(struct d_info*, struct demangle_component*);
static int d_add_substitution(struct d_info*, struct demangle_component*);
static struct demangle_component* d_substitution(struct d_info*, int);
static struct demangle_component* d_encoding(struct d_info*, int);
int is_ctor_dtor_or_conversion(struct demangle_component*);

static struct demangle_component* d_make_empty(struct d_info* di)
{
    struct demangle_component* p;
    if (di->next_comp >= di->num_comps)
        return nullptr;
    p = &di->comps[di->next_comp];
    ++di->next_comp;
    return p;
}

// 00374248
struct demangle_component* d_make_comp(struct d_info* di, enum demangle_component_type type,
    struct demangle_component* left, struct demangle_component* right)
{
    struct demangle_component* p;

    switch (type) {
    // two parameters
    case DEMANGLE_COMPONENT_QUAL_NAME:
    case DEMANGLE_COMPONENT_LOCAL_NAME:
    case DEMANGLE_COMPONENT_TYPED_NAME:
    case DEMANGLE_COMPONENT_TEMPLATE:
    case DEMANGLE_COMPONENT_CONSTRUCTION_VTABLE:
    case DEMANGLE_COMPONENT_VENDOR_TYPE_QUAL:
    case DEMANGLE_COMPONENT_PTRMEM_TYPE:
    case DEMANGLE_COMPONENT_UNARY:
    case DEMANGLE_COMPONENT_BINARY:
    case DEMANGLE_COMPONENT_BINARY_ARGS:
    case DEMANGLE_COMPONENT_TRINARY:
    case DEMANGLE_COMPONENT_TRINARY_ARG1:
    case DEMANGLE_COMPONENT_TRINARY_ARG2:
    case DEMANGLE_COMPONENT_LITERAL:
    case DEMANGLE_COMPONENT_LITERAL_NEG:
    case DEMANGLE_COMPONENT_COMPOUND_NAME:
    case DEMANGLE_COMPONENT_VECTOR_TYPE:
    case DEMANGLE_COMPONENT_CLONE:
        if (left == nullptr || right == nullptr)
            return nullptr;
        break;

    // one parameter
    case DEMANGLE_COMPONENT_VTABLE:
    case DEMANGLE_COMPONENT_VTT:
    case DEMANGLE_COMPONENT_TYPEINFO:
    case DEMANGLE_COMPONENT_TYPEINFO_NAME:
    case DEMANGLE_COMPONENT_TYPEINFO_FN:
    case DEMANGLE_COMPONENT_THUNK:
    case DEMANGLE_COMPONENT_VIRTUAL_THUNK:
    case DEMANGLE_COMPONENT_COVARIANT_THUNK:
    case DEMANGLE_COMPONENT_JAVA_CLASS:
    case DEMANGLE_COMPONENT_GUARD:
    case DEMANGLE_COMPONENT_REFTEMP:
    case DEMANGLE_COMPONENT_HIDDEN_ALIAS:
    case DEMANGLE_COMPONENT_POINTER:
    case DEMANGLE_COMPONENT_REFERENCE:
    case DEMANGLE_COMPONENT_RVALUE_REFERENCE:
    case DEMANGLE_COMPONENT_COMPLEX:
    case DEMANGLE_COMPONENT_IMAGINARY:
    case DEMANGLE_COMPONENT_VENDOR_TYPE:
    case DEMANGLE_COMPONENT_CAST:
    case DEMANGLE_COMPONENT_JAVA_RESOURCE:
    case DEMANGLE_COMPONENT_DECLTYPE:
    case DEMANGLE_COMPONENT_PACK_EXPANSION:
    case DEMANGLE_COMPONENT_GLOBAL_CONSTRUCTORS:
    case DEMANGLE_COMPONENT_GLOBAL_DESTRUCTORS:
        if (left == nullptr)
            return nullptr;
        break;

    // a right parameter; the left may be empty
    case DEMANGLE_COMPONENT_ARRAY_TYPE:
        if (right == nullptr)
            return nullptr;
        break;

    // may be filled in later
    case DEMANGLE_COMPONENT_FUNCTION_TYPE:
    case DEMANGLE_COMPONENT_RESTRICT:
    case DEMANGLE_COMPONENT_VOLATILE:
    case DEMANGLE_COMPONENT_CONST:
    case DEMANGLE_COMPONENT_RESTRICT_THIS:
    case DEMANGLE_COMPONENT_VOLATILE_THIS:
    case DEMANGLE_COMPONENT_CONST_THIS:
    case DEMANGLE_COMPONENT_ARGLIST:
    case DEMANGLE_COMPONENT_TEMPLATE_ARGLIST:
        break;

    default:
        return nullptr;
    }

    p = d_make_empty(di);
    if (p != nullptr) {
        p->type = type;
        p->u.s_binary.left = left;
        p->u.s_binary.right = right;
    }
    return p;
}

// 003743e4
struct demangle_component* d_make_name(struct d_info* di, const char* s, int len)
{
    struct demangle_component* p = d_make_empty(di);
    if (p == nullptr || s == nullptr || len == 0)
        return nullptr;
    p->type = DEMANGLE_COMPONENT_NAME;
    p->u.s_name.s = s;
    p->u.s_name.len = len;
    return p;
}

static struct demangle_component* d_make_builtin_type(struct d_info* di, const struct demangle_builtin_type_info* type)
{
    struct demangle_component* p;
    if (type == nullptr)
        return nullptr;
    p = d_make_empty(di);
    if (p != nullptr) {
        p->type = DEMANGLE_COMPONENT_BUILTIN_TYPE;
        p->u.s_builtin.type = type;
    }
    return p;
}

static struct demangle_component* d_make_operator(struct d_info* di, const struct demangle_operator_info* op)
{
    struct demangle_component* p = d_make_empty(di);
    if (p != nullptr) {
        p->type = DEMANGLE_COMPONENT_OPERATOR;
        p->u.s_operator.op = op;
    }
    return p;
}

static struct demangle_component* d_make_extended_operator(struct d_info* di, int args,
    struct demangle_component* name)
{
    struct demangle_component* p = d_make_empty(di);
    if (p == nullptr || args < 0 || name == nullptr)
        return nullptr;
    p->type = DEMANGLE_COMPONENT_EXTENDED_OPERATOR;
    p->u.s_extended_operator.args = args;
    p->u.s_extended_operator.name = name;
    return p;
}

static struct demangle_component* d_make_default_arg(struct d_info* di, int num, struct demangle_component* sub)
{
    struct demangle_component* p = d_make_empty(di);
    if (p) {
        p->type = DEMANGLE_COMPONENT_DEFAULT_ARG;
        p->u.s_unary_num.num = num;
        p->u.s_unary_num.sub = sub;
    }
    return p;
}

static struct demangle_component* d_make_ctor(struct d_info* di, enum gnu_v3_ctor_kinds kind,
    struct demangle_component* name)
{
    struct demangle_component* p = d_make_empty(di);
    if (p == nullptr || name == nullptr || (int)kind < gnu_v3_complete_object_ctor ||
        (int)kind > gnu_v3_object_ctor_group)
        return nullptr;
    p->type = DEMANGLE_COMPONENT_CTOR;
    p->u.s_ctor.kind = kind;
    p->u.s_ctor.name = name;
    return p;
}

static struct demangle_component* d_make_dtor(struct d_info* di, enum gnu_v3_dtor_kinds kind,
    struct demangle_component* name)
{
    struct demangle_component* p = d_make_empty(di);
    if (p == nullptr || name == nullptr || (int)kind < gnu_v3_deleting_dtor || (int)kind > gnu_v3_object_dtor_group)
        return nullptr;
    p->type = DEMANGLE_COMPONENT_DTOR;
    p->u.s_dtor.kind = kind;
    p->u.s_dtor.name = name;
    return p;
}

static struct demangle_component* d_make_template_param(struct d_info* di, long i)
{
    struct demangle_component* p = d_make_empty(di);
    if (p != nullptr) {
        p->type = DEMANGLE_COMPONENT_TEMPLATE_PARAM;
        p->u.s_number.number = i;
    }
    return p;
}

static struct demangle_component* d_make_function_param(struct d_info* di, long i)
{
    struct demangle_component* p = d_make_empty(di);
    if (p != nullptr) {
        p->type = DEMANGLE_COMPONENT_FUNCTION_PARAM;
        p->u.s_number.number = i;
    }
    return p;
}

static struct demangle_component* d_make_sub(struct d_info* di, const char* name, int len)
{
    struct demangle_component* p = d_make_empty(di);
    if (p != nullptr) {
        p->type = DEMANGLE_COMPONENT_SUB_STD;
        p->u.s_string.string = name;
        p->u.s_string.len = len;
    }
    return p;
}

// <mangled-name> ::= _Z <encoding> [<clone-suffix>]*
struct demangle_component* cplus_demangle_mangled_name(struct d_info* di, int top_level)
{
    struct demangle_component* p;

    if (!d_check_char(di, '_') && top_level)
        return nullptr;
    if (!d_check_char(di, 'Z'))
        return nullptr;
    p = d_encoding(di, top_level);

    // a clone suffix only at the top level
    if (top_level && (di->options & DMGL_PARAMS) != 0)
        while (d_peek_char(di) == '.' && (IS_LOWER(d_peek_next_char(di)) || d_peek_next_char(di) == '_' ||
                                             IS_DIGIT(d_peek_next_char(di))))
            p = d_clone_suffix(di, p);

    return p;
}

// a template whose name is not a constructor, destructor or conversion operator has its return type mangled.
static int has_return_type(struct demangle_component* dc)
{
    if (dc == nullptr)
        return 0;
    switch (dc->type) {
    default:
        return 0;
    case DEMANGLE_COMPONENT_TEMPLATE:
        return !is_ctor_dtor_or_conversion(d_left(dc));
    case DEMANGLE_COMPONENT_RESTRICT_THIS:
    case DEMANGLE_COMPONENT_VOLATILE_THIS:
    case DEMANGLE_COMPONENT_CONST_THIS:
        return has_return_type(d_left(dc));
    }
}

int is_ctor_dtor_or_conversion(struct demangle_component* dc)
{
    if (dc == nullptr)
        return 0;
    switch (dc->type) {
    default:
        return 0;
    case DEMANGLE_COMPONENT_QUAL_NAME:
    case DEMANGLE_COMPONENT_LOCAL_NAME:
        return is_ctor_dtor_or_conversion(d_right(dc));
    case DEMANGLE_COMPONENT_CTOR:
    case DEMANGLE_COMPONENT_DTOR:
    case DEMANGLE_COMPONENT_CAST:
        return 1;
    }
}

// <encoding> ::= <(function) name> <bare-function-type> | <(data) name> | <special-name>
static struct demangle_component* d_encoding(struct d_info* di, int top_level)
{
    char peek = d_peek_char(di);

    if (peek == 'G' || peek == 'T')
        return d_special_name(di);
    else {
        struct demangle_component* dc;

        dc = d_name(di);

        if (dc != nullptr && top_level && (di->options & DMGL_PARAMS) == 0) {
            // only the name when the parameters are not wanted
            while (dc->type == DEMANGLE_COMPONENT_RESTRICT_THIS || dc->type == DEMANGLE_COMPONENT_VOLATILE_THIS ||
                dc->type == DEMANGLE_COMPONENT_CONST_THIS)
                dc = d_left(dc);

            // a local name's own qualifiers are stripped too
            if (dc->type == DEMANGLE_COMPONENT_LOCAL_NAME) {
                struct demangle_component* dcr;

                dcr = d_right(dc);
                while (dcr->type == DEMANGLE_COMPONENT_RESTRICT_THIS || dcr->type == DEMANGLE_COMPONENT_VOLATILE_THIS ||
                    dcr->type == DEMANGLE_COMPONENT_CONST_THIS)
                    dcr = d_left(dcr);
                dc->u.s_binary.right = dcr;
            }

            return dc;
        }

        peek = d_peek_char(di);
        if (dc == nullptr || peek == '\0' || peek == 'E')
            return dc;
        return d_make_comp(di, DEMANGLE_COMPONENT_TYPED_NAME, dc, d_bare_function_type(di, has_return_type(dc)));
    }
}

// <name> ::= <nested-name> | <unscoped-name> | <unscoped-template-name> <template-args> | <local-name>
static struct demangle_component* d_name(struct d_info* di)
{
    char peek = d_peek_char(di);
    struct demangle_component* dc;

    switch (peek) {
    case 'N':
        return d_nested_name(di);

    case 'Z':
        return d_local_name(di);

    case 'L':
    case 'U':
        return d_unqualified_name(di);

    case 'S': {
        int subst;

        if (d_peek_next_char(di) != 't') {
            dc = d_substitution(di, 0);
            subst = 1;
        } else {
            d_advance(di, 2);
            dc = d_make_comp(di, DEMANGLE_COMPONENT_QUAL_NAME, d_make_name(di, "std", 3), d_unqualified_name(di));
            di->expansion += 3;
            subst = 0;
        }

        if (d_peek_char(di) != 'I') {
            // the name was a template name only if template args follow
        } else {
            // a standard substitution is not a candidate itself, but the template made from it is
            if (!subst) {
                if (!d_add_substitution(di, dc))
                    return nullptr;
            }
            dc = d_make_comp(di, DEMANGLE_COMPONENT_TEMPLATE, dc, d_template_args(di));
        }

        return dc;
    }

    default:
        dc = d_unqualified_name(di);
        if (d_peek_char(di) == 'I') {
            // an unscoped template name is a substitution candidate
            if (!d_add_substitution(di, dc))
                return nullptr;
            dc = d_make_comp(di, DEMANGLE_COMPONENT_TEMPLATE, dc, d_template_args(di));
        }
        return dc;
    }
}

// <nested-name> ::= N [<CV-qualifiers>] <prefix> <unqualified-name> E
static struct demangle_component* d_nested_name(struct d_info* di)
{
    struct demangle_component* ret;
    struct demangle_component** pret;

    if (!d_check_char(di, 'N'))
        return nullptr;

    pret = d_cv_qualifiers(di, &ret, 1);
    if (pret == nullptr)
        return nullptr;

    *pret = d_prefix(di);
    if (*pret == nullptr)
        return nullptr;

    if (!d_check_char(di, 'E'))
        return nullptr;

    return ret;
}

// <prefix> ::= <prefix> <unqualified-name> | <template-prefix> <template-args> | <template-param> | <substitution>
static struct demangle_component* d_prefix(struct d_info* di)
{
    struct demangle_component* ret = nullptr;

    while (1) {
        char peek;
        enum demangle_component_type comb_type;
        struct demangle_component* dc;

        peek = d_peek_char(di);
        if (peek == '\0')
            return nullptr;

        // a template prefix and its args make one template component
        comb_type = DEMANGLE_COMPONENT_QUAL_NAME;
        if (peek == 'D') {
            char peek2 = d_peek_next_char(di);
            if (peek2 == 'T' || peek2 == 't')
                // decltype
                dc = cplus_demangle_type(di);
            else
                // destructor name
                dc = d_unqualified_name(di);
        } else if (IS_DIGIT(peek) || IS_LOWER(peek) || peek == 'C' || peek == 'U' || peek == 'L')
            dc = d_unqualified_name(di);
        else if (peek == 'S')
            dc = d_substitution(di, 1);
        else if (peek == 'I') {
            if (ret == nullptr)
                return nullptr;
            comb_type = DEMANGLE_COMPONENT_TEMPLATE;
            dc = d_template_args(di);
        } else if (peek == 'T')
            dc = d_template_param(di);
        else if (peek == 'E')
            return ret;
        else if (peek == 'M') {
            // the initializer scope of a lambda or local class
            if (ret == nullptr)
                return nullptr;
            d_advance(di, 1);
            continue;
        } else
            return nullptr;

        if (ret == nullptr)
            ret = dc;
        else
            ret = d_make_comp(di, comb_type, ret, dc);

        if (peek != 'S' && d_peek_char(di) != 'E') {
            if (!d_add_substitution(di, ret))
                return nullptr;
        }
    }
}

// <unqualified-name> ::= <operator-name> | <ctor-dtor-name> | <source-name> | <local-source-name>
static struct demangle_component* d_unqualified_name(struct d_info* di)
{
    char peek;

    peek = d_peek_char(di);
    if (IS_DIGIT(peek))
        return d_source_name(di);
    else if (IS_LOWER(peek)) {
        struct demangle_component* ret;

        ret = d_operator_name(di);
        if (ret != nullptr && ret->type == DEMANGLE_COMPONENT_OPERATOR)
            di->expansion += sizeof "operator" + ret->u.s_operator.op->len - 2;
        return ret;
    } else if (peek == 'C' || peek == 'D')
        return d_ctor_dtor_name(di);
    else if (peek == 'L') {
        struct demangle_component* ret;

        d_advance(di, 1);

        ret = d_source_name(di);
        if (ret == nullptr)
            return nullptr;
        if (!d_discriminator(di))
            return nullptr;
        return ret;
    } else if (peek == 'U') {
        switch (d_peek_next_char(di)) {
        case 'l':
            return d_lambda(di);
        case 't':
            return d_unnamed_type(di);
        default:
            return nullptr;
        }
    } else
        return nullptr;
}

// 00374b58 (d_identifier inlined): <source-name> ::= <(positive length) number> <identifier>
static struct demangle_component* d_source_name(struct d_info* di)
{
    long len;
    struct demangle_component* ret;

    len = d_number(di);
    if (len <= 0)
        return nullptr;
    ret = d_identifier(di, len);
    di->last_name = ret;
    return ret;
}

// 0037444c: <number> ::= [n] <(non-negative decimal integer)>
static long d_number(struct d_info* di)
{
    int negative;
    char peek;
    long ret;

    negative = 0;
    peek = d_peek_char(di);
    if (peek == 'n') {
        negative = 1;
        d_advance(di, 1);
        peek = d_peek_char(di);
    }

    ret = 0;
    while (1) {
        if (!IS_DIGIT(peek)) {
            if (negative)
                ret = -ret;
            return ret;
        }
        ret = ret * 10 + peek - '0';
        d_advance(di, 1);
        peek = d_peek_char(di);
    }
}

// like d_number, but returns a demangle_component.
static struct demangle_component* d_number_component(struct d_info* di)
{
    struct demangle_component* ret = d_make_empty(di);
    if (ret) {
        ret->type = DEMANGLE_COMPONENT_NUMBER;
        ret->u.s_number.number = d_number(di);
    }
    return ret;
}

// identifier ::= <(unqualified source code identifier)>
static struct demangle_component* d_identifier(struct d_info* di, int len)
{
    const char* name;

    name = d_str(di);

    if (di->send - name < len)
        return nullptr;

    d_advance(di, len);

    // a java identifier may be followed by "$"
    if ((di->options & DMGL_JAVA) != 0 && d_peek_char(di) == '$')
        d_advance(di, 1);

    // gcc names anonymous namespaces _GLOBAL_ followed by one of . _ $ and N
    if (len >= (int)10 && memcmp(name, "_GLOBAL_", 8) == 0) {
        const char* s;

        s = name + 8;
        if ((*s == '.' || *s == '_' || *s == '$') && s[1] == 'N') {
            di->expansion -= len - sizeof "(anonymous namespace)";
            return d_make_name(di, "(anonymous namespace)", sizeof "(anonymous namespace)" - 1);
        }
    }

    return d_make_name(di, name, len);
}

// operator_name ::= many different two character encodings | cv <type> | v <digit> <source-name>
static struct demangle_component* d_operator_name(struct d_info* di)
{
    char c1;
    char c2;

    c1 = d_next_char(di);
    c2 = d_next_char(di);
    if (c1 == 'v' && IS_DIGIT(c2))
        return d_make_extended_operator(di, c2 - '0', d_source_name(di));
    else if (c1 == 'c' && c2 == 'v')
        return d_make_comp(di, DEMANGLE_COMPONENT_CAST, cplus_demangle_type(di), nullptr);
    else {
        // binary search the sorted table
        int low = 0;
        int high = ((sizeof(cplus_demangle_operators) / sizeof(cplus_demangle_operators[0])) - 1);

        while (1) {
            int i;
            const struct demangle_operator_info* p;

            i = low + (high - low) / 2;
            p = cplus_demangle_operators + i;

            if (c1 == p->code[0] && c2 == p->code[1])
                return d_make_operator(di, p);

            if (c1 < p->code[0] || (c1 == p->code[0] && c2 < p->code[1]))
                high = i;
            else
                low = i + 1;
            if (low == high)
                return nullptr;
        }
    }
}

static struct demangle_component* d_make_character(struct d_info* di, int c)
{
    struct demangle_component* p = d_make_empty(di);
    if (p != nullptr) {
        p->type = DEMANGLE_COMPONENT_CHARACTER;
        p->u.s_character.character = c;
    }
    return p;
}

static struct demangle_component* d_java_resource(struct d_info* di)
{
    struct demangle_component* p = nullptr;
    struct demangle_component* next = nullptr;
    long len, i;
    char c;
    const char* str;

    len = d_number(di);
    if (len <= 1)
        return nullptr;

    // eat the leading '_'
    if (d_next_char(di) != '_')
        return nullptr;
    len--;

    str = d_str(di);
    i = 0;

    while (len > 0) {
        c = str[i];
        if (!c)
            return nullptr;

        // each chunk is either a '$' escape or a run of literal characters
        if (c == '$') {
            i++;
            switch (str[i++]) {
            case 'S':
                c = '/';
                break;
            case '_':
                c = '.';
                break;
            case '$':
                c = '$';
                break;
            default:
                return nullptr;
            }
            next = d_make_character(di, c);
            d_advance(di, i);
            str = d_str(di);
            len -= i;
            i = 0;
            if (next == nullptr)
                return nullptr;
        } else {
            while (i < len && str[i] && str[i] != '$')
                i++;

            next = d_make_name(di, str, i);
            d_advance(di, i);
            str = d_str(di);
            len -= i;
            i = 0;
            if (next == nullptr)
                return nullptr;
        }

        if (p == nullptr)
            p = next;
        else {
            p = d_make_comp(di, DEMANGLE_COMPONENT_COMPOUND_NAME, p, next);
            if (p == nullptr)
                return nullptr;
        }
    }

    p = d_make_comp(di, DEMANGLE_COMPONENT_JAVA_RESOURCE, p, nullptr);

    return p;
}

// <special-name> ::= TV <type> | TT <type> | TI <type> | TS <type> | GV <(object) name> | T <call-offset> <(base)
// encoding> | Tc <call-offset> <call-offset> <(base) encoding> | TC/TF/TJ (g++ extensions) | GR | GA | Gr
static struct demangle_component* d_special_name(struct d_info* di)
{
    di->expansion += 20;
    if (d_check_char(di, 'T')) {
        switch (d_next_char(di)) {
        case 'V':
            di->expansion -= 5;
            return d_make_comp(di, DEMANGLE_COMPONENT_VTABLE, cplus_demangle_type(di), nullptr);
        case 'T':
            di->expansion -= 10;
            return d_make_comp(di, DEMANGLE_COMPONENT_VTT, cplus_demangle_type(di), nullptr);
        case 'I':
            return d_make_comp(di, DEMANGLE_COMPONENT_TYPEINFO, cplus_demangle_type(di), nullptr);
        case 'S':
            return d_make_comp(di, DEMANGLE_COMPONENT_TYPEINFO_NAME, cplus_demangle_type(di), nullptr);

        case 'h':
            if (!d_call_offset(di, 'h'))
                return nullptr;
            return d_make_comp(di, DEMANGLE_COMPONENT_THUNK, d_encoding(di, 0), nullptr);

        case 'v':
            if (!d_call_offset(di, 'v'))
                return nullptr;
            return d_make_comp(di, DEMANGLE_COMPONENT_VIRTUAL_THUNK, d_encoding(di, 0), nullptr);

        case 'c':
            if (!d_call_offset(di, '\0'))
                return nullptr;
            if (!d_call_offset(di, '\0'))
                return nullptr;
            return d_make_comp(di, DEMANGLE_COMPONENT_COVARIANT_THUNK, d_encoding(di, 0), nullptr);

        case 'C': {
            struct demangle_component* derived_type;
            long offset;
            struct demangle_component* base_type;

            derived_type = cplus_demangle_type(di);
            offset = d_number(di);
            if (offset < 0)
                return nullptr;
            if (!d_check_char(di, '_'))
                return nullptr;
            base_type = cplus_demangle_type(di);
            // the base type comes first in the output
            di->expansion += 5;
            return d_make_comp(di, DEMANGLE_COMPONENT_CONSTRUCTION_VTABLE, base_type, derived_type);
        }

        case 'F':
            return d_make_comp(di, DEMANGLE_COMPONENT_TYPEINFO_FN, cplus_demangle_type(di), nullptr);
        case 'J':
            return d_make_comp(di, DEMANGLE_COMPONENT_JAVA_CLASS, cplus_demangle_type(di), nullptr);

        default:
            return nullptr;
        }
    } else if (d_check_char(di, 'G')) {
        switch (d_next_char(di)) {
        case 'V':
            return d_make_comp(di, DEMANGLE_COMPONENT_GUARD, d_name(di), nullptr);

        case 'R':
            return d_make_comp(di, DEMANGLE_COMPONENT_REFTEMP, d_name(di), nullptr);

        case 'A':
            return d_make_comp(di, DEMANGLE_COMPONENT_HIDDEN_ALIAS, d_encoding(di, 0), nullptr);

        case 'r':
            return d_java_resource(di);

        default:
            return nullptr;
        }
    } else
        return nullptr;
}

// <call-offset> ::= h <nv-offset> _ | v <v-offset> _
static int d_call_offset(struct d_info* di, int c)
{
    if (c == '\0')
        c = d_next_char(di);

    if (c == 'h')
        d_number(di);
    else if (c == 'v') {
        d_number(di);
        if (!d_check_char(di, '_'))
            return 0;
        d_number(di);
    } else
        return 0;

    if (!d_check_char(di, '_'))
        return 0;

    return 1;
}

// <ctor-dtor-name> ::= C1 | C2 | C3 | D0 | D1 | D2
static struct demangle_component* d_ctor_dtor_name(struct d_info* di)
{
    if (di->last_name != nullptr) {
        if (di->last_name->type == DEMANGLE_COMPONENT_NAME)
            di->expansion += di->last_name->u.s_name.len;
        else if (di->last_name->type == DEMANGLE_COMPONENT_SUB_STD)
            di->expansion += di->last_name->u.s_string.len;
    }
    switch (d_peek_char(di)) {
    case 'C': {
        enum gnu_v3_ctor_kinds kind;

        switch (d_peek_next_char(di)) {
        case '1':
            kind = gnu_v3_complete_object_ctor;
            break;
        case '2':
            kind = gnu_v3_base_object_ctor;
            break;
        case '3':
            kind = gnu_v3_complete_object_allocating_ctor;
            break;
        case '5':
            kind = gnu_v3_object_ctor_group;
            break;
        default:
            return nullptr;
        }
        d_advance(di, 2);
        return d_make_ctor(di, kind, di->last_name);
    }

    case 'D': {
        enum gnu_v3_dtor_kinds kind;

        switch (d_peek_next_char(di)) {
        case '0':
            kind = gnu_v3_deleting_dtor;
            break;
        case '1':
            kind = gnu_v3_complete_object_dtor;
            break;
        case '2':
            kind = gnu_v3_base_object_dtor;
            break;
        case '5':
            kind = gnu_v3_object_dtor_group;
            break;
        default:
            return nullptr;
        }
        d_advance(di, 2);
        return d_make_dtor(di, kind, di->last_name);
    }

    default:
        return nullptr;
    }
}

// <type> ::= <builtin-type> | <qualified-type> | <function-type> | <class-enum-type> | <array-type> |
// <pointer-to-member-type> | <template-param> | <template-template-param> <template-args> | <substitution> |
// <CV-qualifiers> <type> | P <type> | R <type> | O <type> | C <type> | G <type> | U <source-name> <type>
struct demangle_component* cplus_demangle_type(struct d_info* di)
{
    char peek;
    struct demangle_component* ret;
    int can_subst;

    // qualifiers apply to the whole type: they are parsed first and attached afterwards
    peek = d_peek_char(di);
    if (peek == 'r' || peek == 'V' || peek == 'K') {
        struct demangle_component** pret;

        pret = d_cv_qualifiers(di, &ret, 0);
        if (pret == nullptr)
            return nullptr;
        *pret = cplus_demangle_type(di);
        if (!*pret || !d_add_substitution(di, ret))
            return nullptr;
        return ret;
    }

    can_subst = 1;

    switch (peek) {
    case 'a':
    case 'b':
    case 'c':
    case 'd':
    case 'e':
    case 'f':
    case 'g':
    case 'h':
    case 'i':
    case 'j':
    case 'l':
    case 'm':
    case 'n':
    case 'o':
    case 's':
    case 't':
    case 'v':
    case 'w':
    case 'x':
    case 'y':
    case 'z':
        ret = d_make_builtin_type(di, &cplus_demangle_builtin_types[peek - 'a']);
        di->expansion += ret->u.s_builtin.type->len;
        can_subst = 0;
        d_advance(di, 1);
        break;

    case 'u':
        d_advance(di, 1);
        ret = d_make_comp(di, DEMANGLE_COMPONENT_VENDOR_TYPE, d_source_name(di), nullptr);
        break;

    case 'F':
        ret = d_function_type(di);
        break;

    case '0':
    case '1':
    case '2':
    case '3':
    case '4':
    case '5':
    case '6':
    case '7':
    case '8':
    case '9':
    case 'N':
    case 'Z':
        ret = d_class_enum_type(di);
        break;

    case 'A':
        ret = d_array_type(di);
        break;

    case 'M':
        ret = d_pointer_to_member_type(di);
        break;

    case 'T':
        ret = d_template_param(di);
        if (d_peek_char(di) == 'I') {
            // a template template parameter: the param alone is a candidate
            if (!d_add_substitution(di, ret))
                return nullptr;
            ret = d_make_comp(di, DEMANGLE_COMPONENT_TEMPLATE, ret, d_template_args(di));
        }
        break;

    case 'S':
        // a standard abbreviation is not a substitution candidate, a template from one is
        {
            char peek_next;

            peek_next = d_peek_next_char(di);
            if (IS_DIGIT(peek_next) || peek_next == '_' || IS_UPPER(peek_next)) {
                ret = d_substitution(di, 0);
                // the substituted name may be a template
                if (d_peek_char(di) == 'I')
                    ret = d_make_comp(di, DEMANGLE_COMPONENT_TEMPLATE, ret, d_template_args(di));
                else
                    can_subst = 0;
            } else {
                ret = d_class_enum_type(di);
                // a standard name that is a template is its own substitution candidate
                if (ret != nullptr && ret->type == DEMANGLE_COMPONENT_SUB_STD)
                    can_subst = 0;
            }
        }
        break;

    case 'O':
        d_advance(di, 1);
        ret = d_make_comp(di, DEMANGLE_COMPONENT_RVALUE_REFERENCE, cplus_demangle_type(di), nullptr);
        break;

    case 'P':
        d_advance(di, 1);
        ret = d_make_comp(di, DEMANGLE_COMPONENT_POINTER, cplus_demangle_type(di), nullptr);
        break;

    case 'R':
        d_advance(di, 1);
        ret = d_make_comp(di, DEMANGLE_COMPONENT_REFERENCE, cplus_demangle_type(di), nullptr);
        break;

    case 'C':
        d_advance(di, 1);
        ret = d_make_comp(di, DEMANGLE_COMPONENT_COMPLEX, cplus_demangle_type(di), nullptr);
        break;

    case 'G':
        d_advance(di, 1);
        ret = d_make_comp(di, DEMANGLE_COMPONENT_IMAGINARY, cplus_demangle_type(di), nullptr);
        break;

    case 'U':
        d_advance(di, 1);
        ret = d_source_name(di);
        ret = d_make_comp(di, DEMANGLE_COMPONENT_VENDOR_TYPE_QUAL, cplus_demangle_type(di), ret);
        break;

    case 'D':
        can_subst = 0;
        d_advance(di, 1);
        peek = d_next_char(di);
        switch (peek) {
        case 'T':
        case 't':
            // decltype (expression)
            ret = d_make_comp(di, DEMANGLE_COMPONENT_DECLTYPE, d_expression(di), nullptr);
            if (ret && d_next_char(di) != 'E')
                ret = nullptr;
            can_subst = 1;
            break;

        case 'p':
            // pack expansion
            ret = d_make_comp(di, DEMANGLE_COMPONENT_PACK_EXPANSION, cplus_demangle_type(di), nullptr);
            can_subst = 1;
            break;

        case 'f':
            // 32-bit decimal floating point
            ret = d_make_builtin_type(di, builtin_type(26));
            di->expansion += ret->u.s_builtin.type->len;
            break;
        case 'd':
            // 64-bit DFP
            ret = d_make_builtin_type(di, builtin_type(27));
            di->expansion += ret->u.s_builtin.type->len;
            break;
        case 'e':
            // 128-bit DFP
            ret = d_make_builtin_type(di, builtin_type(28));
            di->expansion += ret->u.s_builtin.type->len;
            break;
        case 'h':
            // 16-bit half-precision FP
            ret = d_make_builtin_type(di, builtin_type(29));
            di->expansion += ret->u.s_builtin.type->len;
            break;
        case 's':
            // char16_t
            ret = d_make_builtin_type(di, builtin_type(30));
            di->expansion += ret->u.s_builtin.type->len;
            break;
        case 'i':
            // char32_t
            ret = d_make_builtin_type(di, builtin_type(31));
            di->expansion += ret->u.s_builtin.type->len;
            break;

        case 'F':
            // fixed point types: DF<int bits><length><fract bits><sat>
            ret = d_make_empty(di);
            ret->type = DEMANGLE_COMPONENT_FIXED_TYPE;
            if ((ret->u.s_fixed.accum = IS_DIGIT(d_peek_char(di))))
                // for demangling we don't care about the bits
                d_number(di);
            ret->u.s_fixed.length = cplus_demangle_type(di);
            if (ret->u.s_fixed.length == nullptr)
                return nullptr;
            d_number(di);
            peek = d_next_char(di);
            ret->u.s_fixed.sat = (peek == 's');
            break;

        case 'v':
            ret = d_vector_type(di);
            can_subst = 1;
            break;

        case 'n':
            // decltype(nullptr)
            ret = d_make_builtin_type(di, builtin_type(32));
            di->expansion += ret->u.s_builtin.type->len;
            break;

        default:
            return nullptr;
        }
        break;

    default:
        return nullptr;
    }

    if (can_subst) {
        if (!d_add_substitution(di, ret))
            return nullptr;
    }

    return ret;
}

// 003744c8: <CV-qualifiers> ::= [r] [V] [K]
static struct demangle_component** d_cv_qualifiers(struct d_info* di, struct demangle_component** pret,
    int member_fn)
{
    char peek;

    peek = d_peek_char(di);
    while (peek == 'r' || peek == 'V' || peek == 'K') {
        enum demangle_component_type t;

        d_advance(di, 1);
        if (peek == 'r') {
            t = (member_fn ? DEMANGLE_COMPONENT_RESTRICT_THIS : DEMANGLE_COMPONENT_RESTRICT);
            di->expansion += sizeof "restrict";
        } else if (peek == 'V') {
            t = (member_fn ? DEMANGLE_COMPONENT_VOLATILE_THIS : DEMANGLE_COMPONENT_VOLATILE);
            di->expansion += sizeof "volatile";
        } else {
            t = (member_fn ? DEMANGLE_COMPONENT_CONST_THIS : DEMANGLE_COMPONENT_CONST);
            di->expansion += sizeof "const";
        }

        *pret = d_make_comp(di, t, nullptr, nullptr);
        if (*pret == nullptr)
            return nullptr;
        pret = &d_left(*pret);

        peek = d_peek_char(di);
    }

    return pret;
}

// <function-type> ::= F [Y] <bare-function-type> E
static struct demangle_component* d_function_type(struct d_info* di)
{
    struct demangle_component* ret;

    if (!d_check_char(di, 'F'))
        return nullptr;
    if (d_peek_char(di) == 'Y') {
        // extern "C" is not printed
        d_advance(di, 1);
    }
    ret = d_bare_function_type(di, 1);
    if (!d_check_char(di, 'E'))
        return nullptr;
    return ret;
}

// <type>+
static struct demangle_component* d_parmlist(struct d_info* di)
{
    struct demangle_component* tl;
    struct demangle_component** ptl;

    tl = nullptr;
    ptl = &tl;
    while (1) {
        struct demangle_component* type;

        char peek = d_peek_char(di);
        if (peek == '\0' || peek == 'E' || peek == '.')
            break;
        type = cplus_demangle_type(di);
        if (type == nullptr)
            return nullptr;
        *ptl = d_make_comp(di, DEMANGLE_COMPONENT_ARGLIST, type, nullptr);
        if (*ptl == nullptr)
            return nullptr;
        ptl = &d_right(*ptl);
    }

    // no parameters at all is an error
    if (tl == nullptr)
        return nullptr;

    // a single void parameter means none
    if (d_right(tl) == nullptr && d_left(tl)->type == DEMANGLE_COMPONENT_BUILTIN_TYPE &&
        d_left(tl)->u.s_builtin.type->print == D_PRINT_VOID) {
        di->expansion -= d_left(tl)->u.s_builtin.type->len;
        d_left(tl) = nullptr;
    }

    return tl;
}

// <bare-function-type> ::= [J]<type>+
static struct demangle_component* d_bare_function_type(struct d_info* di, int has_return_type)
{
    struct demangle_component* return_type;
    struct demangle_component* tl;
    char peek;

    // J means the return type follows (java)
    peek = d_peek_char(di);
    if (peek == 'J') {
        d_advance(di, 1);
        has_return_type = 1;
    }

    if (has_return_type) {
        return_type = cplus_demangle_type(di);
        if (return_type == nullptr)
            return nullptr;
    } else
        return_type = nullptr;

    tl = d_parmlist(di);
    if (tl == nullptr)
        return nullptr;

    return d_make_comp(di, DEMANGLE_COMPONENT_FUNCTION_TYPE, return_type, tl);
}

// <class-enum-type> ::= <name>
static struct demangle_component* d_class_enum_type(struct d_info* di)
{
    return d_name(di);
}

// <array-type> ::= A <(positive dimension) number> _ <(element) type> | A [<(dimension) expression>] _ <type>
static struct demangle_component* d_array_type(struct d_info* di)
{
    char peek;
    struct demangle_component* dim;

    if (!d_check_char(di, 'A'))
        return nullptr;

    peek = d_peek_char(di);
    if (peek == '_')
        dim = nullptr;
    else if (IS_DIGIT(peek)) {
        const char* s;

        s = d_str(di);
        do {
            d_advance(di, 1);
            peek = d_peek_char(di);
        } while (IS_DIGIT(peek));
        dim = d_make_name(di, s, d_str(di) - s);
        if (dim == nullptr)
            return nullptr;
    } else {
        dim = d_expression(di);
        if (dim == nullptr)
            return nullptr;
    }

    if (!d_check_char(di, '_'))
        return nullptr;

    return d_make_comp(di, DEMANGLE_COMPONENT_ARRAY_TYPE, dim, cplus_demangle_type(di));
}

// <vector-type> ::= Dv <number> _ <type> | Dv _ <expression> _ <type>
static struct demangle_component* d_vector_type(struct d_info* di)
{
    char peek;
    struct demangle_component* dim;

    peek = d_peek_char(di);
    if (peek == '_') {
        d_advance(di, 1);
        dim = d_expression(di);
    } else
        dim = d_number_component(di);

    if (dim == nullptr)
        return nullptr;

    if (!d_check_char(di, '_'))
        return nullptr;

    return d_make_comp(di, DEMANGLE_COMPONENT_VECTOR_TYPE, dim, cplus_demangle_type(di));
}

// <pointer-to-member-type> ::= M <(class) type> <(member) type>
static struct demangle_component* d_pointer_to_member_type(struct d_info* di)
{
    struct demangle_component* cl;
    struct demangle_component* mem;
    struct demangle_component** pmem;

    if (!d_check_char(di, 'M'))
        return nullptr;

    cl = cplus_demangle_type(di);

    // a member function's cv qualifiers belong to the function: parse them as member qualifiers
    pmem = d_cv_qualifiers(di, &mem, 1);
    if (pmem == nullptr)
        return nullptr;
    *pmem = cplus_demangle_type(di);
    if (*pmem == nullptr)
        return nullptr;

    if (pmem != &mem && (*pmem)->type != DEMANGLE_COMPONENT_FUNCTION_TYPE) {
        if (!d_add_substitution(di, mem))
            return nullptr;
    }

    return d_make_comp(di, DEMANGLE_COMPONENT_PTRMEM_TYPE, cl, mem);
}

// <non-negative number> _
static long d_compact_number(struct d_info* di)
{
    long num;
    if (d_peek_char(di) == '_')
        num = 0;
    else if (d_peek_char(di) == 'n')
        return -1;
    else
        num = d_number(di) + 1;

    if (!d_check_char(di, '_'))
        return -1;
    return num;
}

// <template-param> ::= T_ | T <(parameter-2 non-negative) number> _
static struct demangle_component* d_template_param(struct d_info* di)
{
    long param;

    if (!d_check_char(di, 'T'))
        return nullptr;

    param = d_compact_number(di);
    if (param < 0)
        return nullptr;

    ++di->did_subs;

    return d_make_template_param(di, param);
}

// <template-args> ::= I <template-arg>+ E
static struct demangle_component* d_template_args(struct d_info* di)
{
    struct demangle_component* hold_last_name;
    struct demangle_component* al;
    struct demangle_component** pal;

    // a constructor or destructor in the args must not see the template's name
    hold_last_name = di->last_name;

    if (!d_check_char(di, 'I'))
        return nullptr;

    if (d_peek_char(di) == 'E') {
        // an argument pack can be empty
        d_advance(di, 1);
        return d_make_comp(di, DEMANGLE_COMPONENT_TEMPLATE_ARGLIST, nullptr, nullptr);
    }

    al = nullptr;
    pal = &al;
    while (1) {
        struct demangle_component* a;

        a = d_template_arg(di);
        if (a == nullptr)
            return nullptr;

        *pal = d_make_comp(di, DEMANGLE_COMPONENT_TEMPLATE_ARGLIST, a, nullptr);
        if (*pal == nullptr)
            return nullptr;
        pal = &d_right(*pal);

        if (d_peek_char(di) == 'E') {
            d_advance(di, 1);
            break;
        }
    }

    di->last_name = hold_last_name;

    return al;
}

// <template-arg> ::= <type> | X <expression> E | <expr-primary>
static struct demangle_component* d_template_arg(struct d_info* di)
{
    struct demangle_component* ret;

    switch (d_peek_char(di)) {
    case 'X':
        d_advance(di, 1);
        ret = d_expression(di);
        if (!d_check_char(di, 'E'))
            return nullptr;
        return ret;

    case 'L':
        return d_expr_primary(di);

    case 'I':
        // an argument pack
        return d_template_args(di);

    default:
        return cplus_demangle_type(di);
    }
}

// subexpressions until the terminator, as a list.
static struct demangle_component* d_exprlist(struct d_info* di)
{
    struct demangle_component* list = nullptr;
    struct demangle_component** p = &list;

    if (d_peek_char(di) == 'E') {
        d_advance(di, 1);
        return d_make_comp(di, DEMANGLE_COMPONENT_ARGLIST, nullptr, nullptr);
    }

    while (1) {
        struct demangle_component* arg = d_expression(di);
        if (arg == nullptr)
            return nullptr;

        *p = d_make_comp(di, DEMANGLE_COMPONENT_ARGLIST, arg, nullptr);
        if (*p == nullptr)
            return nullptr;
        p = &d_right(*p);

        if (d_peek_char(di) == 'E') {
            d_advance(di, 1);
            break;
        }
    }

    return list;
}

// 00376888: <expression>
static struct demangle_component* d_expression(struct d_info* di)
{
    char peek;

    peek = d_peek_char(di);
    if (peek == 'L')
        return d_expr_primary(di);
    else if (peek == 'T')
        return d_template_param(di);
    else if (peek == 's' && d_peek_next_char(di) == 'r') {
        struct demangle_component* type;
        struct demangle_component* name;

        d_advance(di, 2);
        type = cplus_demangle_type(di);
        name = d_unqualified_name(di);
        if (d_peek_char(di) != 'I')
            return d_make_comp(di, DEMANGLE_COMPONENT_QUAL_NAME, type, name);
        else
            return d_make_comp(di, DEMANGLE_COMPONENT_QUAL_NAME, type,
                d_make_comp(di, DEMANGLE_COMPONENT_TEMPLATE, name, d_template_args(di)));
    } else if (peek == 's' && d_peek_next_char(di) == 'p') {
        d_advance(di, 2);
        return d_make_comp(di, DEMANGLE_COMPONENT_PACK_EXPANSION, d_expression(di), nullptr);
    } else if (peek == 'f' && d_peek_next_char(di) == 'p') {
        // function parameter used in a late-specified return type
        int index;
        d_advance(di, 2);
        index = d_compact_number(di);
        if (index < 0)
            return nullptr;
        return d_make_function_param(di, index);
    } else if (IS_DIGIT(peek) || (peek == 'o' && d_peek_next_char(di) == 'n')) {
        // a name of a template parameter, or of an operator
        struct demangle_component* name;

        if (peek == 'o')
            // operator-function-id, i.e. operator+(t)
            d_advance(di, 2);

        name = d_unqualified_name(di);
        if (name == nullptr)
            return nullptr;
        if (d_peek_char(di) == 'I')
            return d_make_comp(di, DEMANGLE_COMPONENT_TEMPLATE, name, d_template_args(di));
        else
            return name;
    } else {
        struct demangle_component* op;
        int args;

        op = d_operator_name(di);
        if (op == nullptr)
            return nullptr;

        if (op->type == DEMANGLE_COMPONENT_OPERATOR)
            di->expansion += op->u.s_operator.op->len - 2;

        if (op->type == DEMANGLE_COMPONENT_OPERATOR && strcmp(op->u.s_operator.op->code, "st") == 0)
            return d_make_comp(di, DEMANGLE_COMPONENT_UNARY, op, cplus_demangle_type(di));

        switch (op->type) {
        default:
            return nullptr;
        case DEMANGLE_COMPONENT_OPERATOR:
            args = op->u.s_operator.op->args;
            break;
        case DEMANGLE_COMPONENT_EXTENDED_OPERATOR:
            args = op->u.s_extended_operator.args;
            break;
        case DEMANGLE_COMPONENT_CAST:
            args = 1;
            break;
        }

        switch (args) {
        case 1: {
            struct demangle_component* operand;
            if (op->type == DEMANGLE_COMPONENT_CAST && d_check_char(di, '_'))
                operand = d_exprlist(di);
            else
                operand = d_expression(di);
            return d_make_comp(di, DEMANGLE_COMPONENT_UNARY, op, operand);
        }
        case 2: {
            struct demangle_component* left;
            struct demangle_component* right;
            const char* code = op->u.s_operator.op->code;

            left = d_expression(di);
            if (!strcmp(code, "cl"))
                right = d_exprlist(di);
            else if (!strcmp(code, "dt") || !strcmp(code, "pt")) {
                right = d_unqualified_name(di);
                if (d_peek_char(di) == 'I')
                    right = d_make_comp(di, DEMANGLE_COMPONENT_TEMPLATE, right, d_template_args(di));
            } else
                right = d_expression(di);

            return d_make_comp(di, DEMANGLE_COMPONENT_BINARY, op,
                d_make_comp(di, DEMANGLE_COMPONENT_BINARY_ARGS, left, right));
        }
        case 3: {
            struct demangle_component* first;
            struct demangle_component* second;

            first = d_expression(di);
            second = d_expression(di);
            return d_make_comp(di, DEMANGLE_COMPONENT_TRINARY, op,
                d_make_comp(di, DEMANGLE_COMPONENT_TRINARY_ARG1, first,
                    d_make_comp(di, DEMANGLE_COMPONENT_TRINARY_ARG2, second, d_expression(di))));
        }
        default:
            return nullptr;
        }
    }
}

// <expr-primary> ::= L <type> <(value) number> E | L <type> <(value) float> E | L <mangled-name> E
static struct demangle_component* d_expr_primary(struct d_info* di)
{
    struct demangle_component* ret;

    if (!d_check_char(di, 'L'))
        return nullptr;
    if (d_peek_char(di) == '_'
        // workaround for g++ bug: an extra Z
        || d_peek_char(di) == 'Z')
        ret = cplus_demangle_mangled_name(di, 0);
    else {
        struct demangle_component* type;
        enum demangle_component_type t;
        const char* s;

        type = cplus_demangle_type(di);
        if (type == nullptr)
            return nullptr;

        // a builtin type literal is printed with a suffix, so the type is not counted
        if (type->type == DEMANGLE_COMPONENT_BUILTIN_TYPE && type->u.s_builtin.type->print != D_PRINT_DEFAULT)
            di->expansion -= type->u.s_builtin.type->len;

        // the value is a number or a float written as hex digits; it runs to the next 'E'
        t = DEMANGLE_COMPONENT_LITERAL;
        if (d_peek_char(di) == 'n') {
            t = DEMANGLE_COMPONENT_LITERAL_NEG;
            d_advance(di, 1);
        }
        s = d_str(di);
        while (d_peek_char(di) != 'E') {
            if (d_peek_char(di) == '\0')
                return nullptr;
            d_advance(di, 1);
        }
        ret = d_make_comp(di, t, type, d_make_name(di, s, d_str(di) - s));
    }
    if (!d_check_char(di, 'E'))
        return nullptr;
    return ret;
}

// <local-name> ::= Z <(function) encoding> E <(entity) name> [<discriminator>] | Z <(function) encoding> E s
// [<discriminator>]
static struct demangle_component* d_local_name(struct d_info* di)
{
    struct demangle_component* function;

    if (!d_check_char(di, 'Z'))
        return nullptr;

    function = d_encoding(di, 0);

    if (!d_check_char(di, 'E'))
        return nullptr;

    if (d_peek_char(di) == 's') {
        d_advance(di, 1);
        if (!d_discriminator(di))
            return nullptr;
        return d_make_comp(di, DEMANGLE_COMPONENT_LOCAL_NAME, function, d_make_name(di, "string literal",
            sizeof "string literal" - 1));
    } else {
        struct demangle_component* name;
        int num = -1;

        if (d_peek_char(di) == 'd') {
            // default argument scope: d <number> _
            d_advance(di, 1);
            num = d_compact_number(di);
            if (num < 0)
                return nullptr;
        }

        name = d_name(di);
        if (name) {
            switch (name->type) {
            // lambdas and unnamed types have their discriminator built in
            case DEMANGLE_COMPONENT_LAMBDA:
            case DEMANGLE_COMPONENT_UNNAMED_TYPE:
                break;
            default:
                if (!d_discriminator(di))
                    return nullptr;
            }
        }
        if (num >= 0)
            name = d_make_default_arg(di, num, name);
        return d_make_comp(di, DEMANGLE_COMPONENT_LOCAL_NAME, function, name);
    }
}

// <discriminator> ::= _ <(non-negative) number>; not printed
static int d_discriminator(struct d_info* di)
{
    long discrim;

    if (d_peek_char(di) != '_')
        return 1;
    d_advance(di, 1);
    discrim = d_number(di);
    if (discrim < 0)
        return 0;
    return 1;
}

// <closure-type-name> ::= Ul <lambda-sig> E [ <nonnegative number> ] _
static struct demangle_component* d_lambda(struct d_info* di)
{
    struct demangle_component* tl;
    struct demangle_component* ret;
    int num;

    if (!d_check_char(di, 'U'))
        return nullptr;
    if (!d_check_char(di, 'l'))
        return nullptr;

    tl = d_parmlist(di);
    if (tl == nullptr)
        return nullptr;

    if (!d_check_char(di, 'E'))
        return nullptr;

    num = d_compact_number(di);
    if (num < 0)
        return nullptr;

    ret = d_make_empty(di);
    if (ret) {
        ret->type = DEMANGLE_COMPONENT_LAMBDA;
        ret->u.s_unary_num.sub = tl;
        ret->u.s_unary_num.num = num;
    }

    if (!d_add_substitution(di, ret))
        return nullptr;

    return ret;
}

// <unnamed-type-name> ::= Ut [ <nonnegative number> ] _
static struct demangle_component* d_unnamed_type(struct d_info* di)
{
    struct demangle_component* ret;
    long num;

    if (!d_check_char(di, 'U'))
        return nullptr;
    if (!d_check_char(di, 't'))
        return nullptr;

    num = d_compact_number(di);
    if (num < 0)
        return nullptr;

    ret = d_make_empty(di);
    if (ret) {
        ret->type = DEMANGLE_COMPONENT_UNNAMED_TYPE;
        ret->u.s_number.number = num;
    }

    if (!d_add_substitution(di, ret))
        return nullptr;

    return ret;
}

// <clone-suffix> ::= [ . <clone-type-identifier> ] [ . <nonnegative number> ]*
static struct demangle_component* d_clone_suffix(struct d_info* di, struct demangle_component* encoding)
{
    const char* suffix = d_str(di);
    const char* pend = suffix;
    struct demangle_component* n;

    if (*pend == '.' && (IS_LOWER(pend[1]) || pend[1] == '_')) {
        pend += 2;
        while (IS_LOWER(*pend) || *pend == '_')
            ++pend;
    }
    while (*pend == '.' && IS_DIGIT(pend[1])) {
        pend += 2;
        while (IS_DIGIT(*pend))
            ++pend;
    }
    d_advance(di, pend - suffix);
    n = d_make_name(di, suffix, pend - suffix);
    return d_make_comp(di, DEMANGLE_COMPONENT_CLONE, encoding, n);
}

static int d_add_substitution(struct d_info* di, struct demangle_component* dc)
{
    if (dc == nullptr)
        return 0;
    if (di->next_sub >= di->num_subs)
        return 0;
    di->subs[di->next_sub] = dc;
    ++di->next_sub;
    return 1;
}

// <substitution> ::= S <seq-id> _ | S_ | St | Sa | Sb | Ss | Si | So | Sd. prefix tells whether the next name may
// be a constructor or destructor (then the full expansion is used).
static struct demangle_component* d_substitution(struct d_info* di, int prefix)
{
    char c;

    if (!d_check_char(di, 'S'))
        return nullptr;

    c = d_next_char(di);
    if (c == '_' || IS_DIGIT(c) || IS_UPPER(c)) {
        unsigned int id;

        id = 0;
        if (c != '_') {
            do {
                unsigned int new_id;

                if (IS_DIGIT(c))
                    new_id = id * 36 + c - '0';
                else if (IS_UPPER(c))
                    new_id = id * 36 + c - 'A' + 10;
                else
                    return nullptr;
                if (new_id < id)
                    return nullptr;
                id = new_id;
                c = d_next_char(di);
            } while (c != '_');

            ++id;
        }

        if (id >= (unsigned int)di->next_sub)
            return nullptr;

        ++di->did_subs;

        return di->subs[id];
    } else {
        int verbose;
        const struct d_standard_sub_info* p;
        const struct d_standard_sub_info* pend;

        verbose = (di->options & DMGL_VERBOSE) != 0;
        if (!verbose && prefix) {
            char peek;

            peek = d_peek_char(di);
            if (peek == 'C' || peek == 'D')
                verbose = 1;
        }

        pend = (&standard_subs[0] + sizeof standard_subs / sizeof standard_subs[0]);
        for (p = &standard_subs[0]; p < pend; ++p) {
            if (c == p->code) {
                const char* s;
                int len;

                if (p->set_last_name != nullptr)
                    di->last_name = d_make_sub(di, p->set_last_name, p->set_last_name_len);
                if (verbose) {
                    s = p->full_expansion;
                    len = p->full_len;
                } else {
                    s = p->simple_expansion;
                    len = p->simple_len;
                }
                di->expansion += len;
                return d_make_sub(di, s, len);
            }
        }

        return nullptr;
    }
}

// inlined into d_demangle_callback
void cplus_demangle_init_info(const char* mangled, int options, size_t len, struct d_info* di)
{
    di->s = mangled;
    di->send = mangled + len;
    di->options = options;

    di->n = mangled;

    // a component for at most every character
    di->num_comps = 2 * len;
    di->next_comp = 0;

    // at most one substitution per two characters
    di->num_subs = len;
    di->next_sub = 0;
    di->did_subs = 0;

    di->last_name = nullptr;

    di->expansion = 0;
}

} // namespace cp_demangle

} // namespace zamf_rt
