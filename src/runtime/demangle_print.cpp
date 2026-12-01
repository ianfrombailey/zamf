// libiberty cp-demangle.c (gcc 4.6): the printer, and __cxa_demangle / __gcclibcxx_demangle_callback. out of line
// in the binary: d_append_char 003748e4, d_find_pack 00374958, d_growable_string_resize 00374cdc, the callback
// adapter 00374d14, d_append_string 00377314, d_print_comp 00379de4, d_print_subexpr 00379e04, d_print_mod 00379ec0,
// d_print_function_type 0037a558, d_print_mod_list 0037a810, d_print_array_type 0037aba0, d_print_cast 0037ae34,
// d_print_expr_op 0037b008 (weak), d_demangle_callback 0037b0e8. checked on the binary's 7848 mangled names
// against the host demangler: same output apart from gcc's "> >".
#include "rt_demangle.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <alloca.h>

namespace zamf_rt {

namespace cp_demangle {

struct demangle_component* cplus_demangle_mangled_name(struct d_info* di, int top_level);
struct demangle_component* cplus_demangle_type(struct d_info* di);
void cplus_demangle_init_info(const char* mangled, int options, size_t len, struct d_info* di);
struct demangle_component* d_make_comp(struct d_info* di, enum demangle_component_type type,
    struct demangle_component* left, struct demangle_component* right);
struct demangle_component* d_make_name(struct d_info* di, const char* s, int len);
extern const struct demangle_builtin_type_info cplus_demangle_builtin_types[26];

#define IS_DIGIT_CHAR(c) ((c) >= '0' && (c) <= '9')
#define IS_LOWER_CHAR(c) ((c) >= 'a' && (c) <= 'z')

#define d_left(dc) ((dc)->u.s_binary.left)
#define d_right(dc) ((dc)->u.s_binary.right)
#define d_peek_char(di) (*((di)->n))

struct d_growable_string {
    char* buf;
    size_t len;
    size_t alc;
    int allocation_failure;
};

enum { D_PRINT_BUFFER_LENGTH = 256 };

struct d_print_template {
    struct d_print_template* next;
    const struct demangle_component* template_decl;
};

struct d_print_mod {
    struct d_print_mod* next;
    const struct demangle_component* mod;
    int printed;
    struct d_print_template* templates;
};

// ARM size 0x128.
struct d_print_info {
    int options;                         // 0x000
    char buf[D_PRINT_BUFFER_LENGTH];     // 0x004
    size_t len;                          // 0x104
    char last_char;                      // 0x108
    demangle_callbackref callback;       // 0x10c
    void* opaque;                        // 0x110
    struct d_print_template* templates;  // 0x114
    struct d_print_mod* modifiers;       // 0x118
    int demangle_failure;                // 0x11c
    int pack_index;                      // 0x120
    unsigned long int flush_count;       // 0x124
};

static void d_print_comp(struct d_print_info*, const struct demangle_component*);
static void d_print_java_identifier(struct d_print_info*, const char*, int);
static void d_print_mod_list(struct d_print_info*, struct d_print_mod*, int);
static void d_print_mod(struct d_print_info*, const struct demangle_component*);
static void d_print_function_type(struct d_print_info*, const struct demangle_component*, struct d_print_mod*);
static void d_print_array_type(struct d_print_info*, const struct demangle_component*, struct d_print_mod*);
static void d_print_expr_op(struct d_print_info*, const struct demangle_component*);
static void d_print_cast(struct d_print_info*, const struct demangle_component*);

// growable strings for d_demangle

static inline void d_growable_string_resize(struct d_growable_string* dgs, size_t need);

static inline void d_growable_string_init(struct d_growable_string* dgs, size_t estimate)
{
    dgs->buf = nullptr;
    dgs->len = 0;
    dgs->alc = 0;
    dgs->allocation_failure = 0;

    if (estimate > 0)
        d_growable_string_resize(dgs, estimate);
}

// 00374cdc: grows to at least need bytes (doubling from 2), or frees and flags failure.
static inline void d_growable_string_resize(struct d_growable_string* dgs, size_t need)
{
    size_t newalc;
    char* newbuf;

    if (dgs->allocation_failure)
        return;

    newalc = dgs->alc > 0 ? dgs->alc : 2;
    while (newalc < need)
        newalc <<= 1;

    newbuf = static_cast<char*>(realloc(dgs->buf, newalc));
    if (newbuf == nullptr) {
        free(dgs->buf);
        dgs->buf = nullptr;
        dgs->len = 0;
        dgs->alc = 0;
        dgs->allocation_failure = 1;
        return;
    }
    dgs->buf = newbuf;
    dgs->alc = newalc;
}

static inline void d_growable_string_append_buffer(struct d_growable_string* dgs, const char* s, size_t l)
{
    size_t need;

    need = dgs->len + l + 1;
    if (need > dgs->alc)
        d_growable_string_resize(dgs, need);

    if (dgs->allocation_failure)
        return;

    memcpy(dgs->buf + dgs->len, s, l);
    dgs->buf[dgs->len + l] = '\0';
    dgs->len += l;
}

// 00374d14
static void d_growable_string_callback_adapter(const char* s, size_t l, void* opaque)
{
    struct d_growable_string* dgs = static_cast<struct d_growable_string*>(opaque);
    d_growable_string_append_buffer(dgs, s, l);
}

// printing

static void d_print_init(struct d_print_info* dpi, int options, demangle_callbackref callback, void* opaque)
{
    dpi->options = options;
    dpi->len = 0;
    dpi->last_char = '\0';
    dpi->templates = nullptr;
    dpi->modifiers = nullptr;
    dpi->pack_index = 0;
    dpi->flush_count = 0;

    dpi->callback = callback;
    dpi->opaque = opaque;

    dpi->demangle_failure = 0;
}

static inline void d_print_error(struct d_print_info* dpi)
{
    dpi->demangle_failure = 1;
}

static inline int d_print_saw_error(struct d_print_info* dpi)
{
    return dpi->demangle_failure != 0;
}

static inline void d_print_flush(struct d_print_info* dpi)
{
    dpi->buf[dpi->len] = '\0';
    dpi->callback(dpi->buf, dpi->len, dpi->opaque);
    dpi->len = 0;
    dpi->flush_count++;
}

static inline void d_append_char(struct d_print_info* dpi, char c)
{
    if (dpi->len == sizeof(dpi->buf) - 1)
        d_print_flush(dpi);

    dpi->buf[dpi->len++] = c;
    dpi->last_char = c;
}

static inline void d_append_buffer(struct d_print_info* dpi, const char* s, size_t l)
{
    size_t i;

    for (i = 0; i < l; i++)
        d_append_char(dpi, s[i]);
}

// 00377314
static inline void d_append_string(struct d_print_info* dpi, const char* s)
{
    d_append_buffer(dpi, s, strlen(s));
}

static inline void d_append_num(struct d_print_info* dpi, long l)
{
    char buf[25];
    sprintf(buf, "%ld", l);
    d_append_string(dpi, buf);
}

static inline char d_last_char(struct d_print_info* dpi)
{
    return dpi->last_char;
}

// turns a component tree into text through the callback; 1 on success.
int cplus_demangle_print_callback(int options, const struct demangle_component* dc,
    demangle_callbackref callback, void* opaque)
{
    struct d_print_info dpi;

    d_print_init(&dpi, options, callback, opaque);

    d_print_comp(&dpi, dc);

    d_print_flush(&dpi);

    return !d_print_saw_error(&dpi);
}

static struct demangle_component* d_index_template_argument(struct demangle_component* args, int i)
{
    struct demangle_component* a;

    for (a = args; a != nullptr; a = d_right(a)) {
        if (a->type != DEMANGLE_COMPONENT_TEMPLATE_ARGLIST)
            return nullptr;
        if (i <= 0)
            break;
        --i;
    }
    if (i != 0 || a == nullptr)
        return nullptr;

    return d_left(a);
}

static struct demangle_component* d_lookup_template_argument(struct d_print_info* dpi,
    const struct demangle_component* dc)
{
    if (dpi->templates == nullptr) {
        d_print_error(dpi);
        return nullptr;
    }

    return d_index_template_argument(d_right(dpi->templates->template_decl), dc->u.s_number.number);
}

// the argument pack a pack expansion refers to.
static struct demangle_component* d_find_pack(struct d_print_info* dpi, const struct demangle_component* dc)
{
    struct demangle_component* a;
    if (dc == nullptr)
        return nullptr;

    switch (dc->type) {
    case DEMANGLE_COMPONENT_TEMPLATE_PARAM:
        a = d_lookup_template_argument(dpi, dc);
        if (a && a->type == DEMANGLE_COMPONENT_TEMPLATE_ARGLIST)
            return a;
        return nullptr;

    case DEMANGLE_COMPONENT_PACK_EXPANSION:
        return nullptr;

    case DEMANGLE_COMPONENT_LAMBDA:
    case DEMANGLE_COMPONENT_NAME:
    case DEMANGLE_COMPONENT_OPERATOR:
    case DEMANGLE_COMPONENT_BUILTIN_TYPE:
    case DEMANGLE_COMPONENT_SUB_STD:
    case DEMANGLE_COMPONENT_CHARACTER:
    case DEMANGLE_COMPONENT_FUNCTION_PARAM:
    case DEMANGLE_COMPONENT_UNNAMED_TYPE:
        return nullptr;

    case DEMANGLE_COMPONENT_EXTENDED_OPERATOR:
        return d_find_pack(dpi, dc->u.s_extended_operator.name);
    case DEMANGLE_COMPONENT_CTOR:
        return d_find_pack(dpi, dc->u.s_ctor.name);
    case DEMANGLE_COMPONENT_DTOR:
        return d_find_pack(dpi, dc->u.s_dtor.name);

    default:
        a = d_find_pack(dpi, d_left(dc));
        if (a)
            return a;
        return d_find_pack(dpi, d_right(dc));
    }
}

// the number of arguments in an argument pack.
static int d_pack_length(const struct demangle_component* dc)
{
    int count = 0;
    while (dc && dc->type == DEMANGLE_COMPONENT_TEMPLATE_ARGLIST && d_left(dc) != nullptr) {
        ++count;
        dc = d_right(dc);
    }
    return count;
}

// a subexpression, parenthesized unless it is a plain name or number.
static void d_print_subexpr(struct d_print_info* dpi, const struct demangle_component* dc)
{
    int simple = 0;
    if (dc->type == DEMANGLE_COMPONENT_NAME || dc->type == DEMANGLE_COMPONENT_FUNCTION_PARAM)
        simple = 1;
    if (!simple)
        d_append_char(dpi, '(');
    d_print_comp(dpi, dc);
    if (!simple)
        d_append_char(dpi, ')');
}

// 00379de4 (the entry; the body sits ahead of it from 003773bc)
static void d_print_comp(struct d_print_info* dpi, const struct demangle_component* dc)
{
    if (dc == nullptr) {
        d_print_error(dpi);
        return;
    }
    if (d_print_saw_error(dpi))
        return;

    switch (dc->type) {
    case DEMANGLE_COMPONENT_NAME:
        if ((dpi->options & DMGL_JAVA) == 0)
            d_append_buffer(dpi, dc->u.s_name.s, dc->u.s_name.len);
        else
            d_print_java_identifier(dpi, dc->u.s_name.s, dc->u.s_name.len);
        return;

    case DEMANGLE_COMPONENT_QUAL_NAME:
    case DEMANGLE_COMPONENT_LOCAL_NAME:
        d_print_comp(dpi, d_left(dc));
        if ((dpi->options & DMGL_JAVA) == 0)
            d_append_string(dpi, "::");
        else
            d_append_char(dpi, '.');
        d_print_comp(dpi, d_right(dc));
        return;

    case DEMANGLE_COMPONENT_TYPED_NAME: {
        struct d_print_mod* hold_modifiers;
        struct demangle_component* typed_name;
        struct d_print_mod adpm[4];
        unsigned int i;
        struct d_print_template dpt;

        // the type modifiers on the name are printed after it
        hold_modifiers = dpi->modifiers;
        dpi->modifiers = 0;
        i = 0;
        typed_name = d_left(dc);
        while (typed_name != nullptr) {
            if (i >= sizeof adpm / sizeof adpm[0]) {
                d_print_error(dpi);
                return;
            }

            adpm[i].next = dpi->modifiers;
            dpi->modifiers = &adpm[i];
            adpm[i].mod = typed_name;
            adpm[i].printed = 0;
            adpm[i].templates = dpi->templates;
            ++i;

            if (typed_name->type != DEMANGLE_COMPONENT_RESTRICT_THIS &&
                typed_name->type != DEMANGLE_COMPONENT_VOLATILE_THIS &&
                typed_name->type != DEMANGLE_COMPONENT_CONST_THIS)
                break;

            typed_name = d_left(typed_name);
        }

        if (typed_name == nullptr) {
            d_print_error(dpi);
            return;
        }

        // a template's arguments must be visible to the function type
        if (typed_name->type == DEMANGLE_COMPONENT_TEMPLATE) {
            dpt.next = dpi->templates;
            dpi->templates = &dpt;
            dpt.template_decl = typed_name;
        }

        // a local name's own qualifiers follow the local name
        if (typed_name->type == DEMANGLE_COMPONENT_LOCAL_NAME) {
            struct demangle_component* local_name;

            local_name = d_right(typed_name);
            if (local_name->type == DEMANGLE_COMPONENT_DEFAULT_ARG)
                local_name = local_name->u.s_unary_num.sub;
            while (local_name->type == DEMANGLE_COMPONENT_RESTRICT_THIS ||
                local_name->type == DEMANGLE_COMPONENT_VOLATILE_THIS ||
                local_name->type == DEMANGLE_COMPONENT_CONST_THIS) {
                if (i >= sizeof adpm / sizeof adpm[0]) {
                    d_print_error(dpi);
                    return;
                }

                adpm[i] = adpm[i - 1];
                adpm[i].next = &adpm[i - 1];
                dpi->modifiers = &adpm[i];

                adpm[i - 1].mod = local_name;
                adpm[i - 1].printed = 0;
                adpm[i - 1].templates = dpi->templates;
                ++i;

                local_name = d_left(local_name);
            }
        }

        d_print_comp(dpi, d_right(dc));

        if (typed_name->type == DEMANGLE_COMPONENT_TEMPLATE)
            dpi->templates = dpt.next;

        // any modifiers the type did not print
        while (i > 0) {
            --i;
            if (!adpm[i].printed) {
                d_append_char(dpi, ' ');
                d_print_mod(dpi, adpm[i].mod);
            }
        }

        dpi->modifiers = hold_modifiers;

        return;
    }

    case DEMANGLE_COMPONENT_TEMPLATE: {
        struct d_print_mod* hold_dpm;
        struct demangle_component* dcl;

        // the template's modifiers do not apply to the arguments
        hold_dpm = dpi->modifiers;
        dpi->modifiers = nullptr;

        dcl = d_left(dc);

        if ((dpi->options & DMGL_JAVA) != 0 && dcl->type == DEMANGLE_COMPONENT_NAME && dcl->u.s_name.len == 6 &&
            strncmp(dcl->u.s_name.s, "JArray", 6) == 0) {
            // java arrays are written as T[]
            d_print_comp(dpi, d_right(dc));
            d_append_string(dpi, "[]");
        } else {
            d_print_comp(dpi, dcl);
            if (d_last_char(dpi) == '<')
                d_append_char(dpi, ' ');
            d_append_char(dpi, '<');
            d_print_comp(dpi, d_right(dc));
            // no >> with a template argument ending in >
            if (d_last_char(dpi) == '>')
                d_append_char(dpi, ' ');
            d_append_char(dpi, '>');
        }

        dpi->modifiers = hold_dpm;

        return;
    }

    case DEMANGLE_COMPONENT_TEMPLATE_PARAM: {
        struct d_print_template* hold_dpt;
        struct demangle_component* a = d_lookup_template_argument(dpi, dc);

        if (a && a->type == DEMANGLE_COMPONENT_TEMPLATE_ARGLIST)
            a = d_index_template_argument(a, dpi->pack_index);

        if (a == nullptr) {
            d_print_error(dpi);
            return;
        }

        // the argument is printed in the scope of the enclosing template
        hold_dpt = dpi->templates;
        dpi->templates = hold_dpt->next;

        d_print_comp(dpi, a);

        dpi->templates = hold_dpt;

        return;
    }

    case DEMANGLE_COMPONENT_CTOR:
        d_print_comp(dpi, dc->u.s_ctor.name);
        return;

    case DEMANGLE_COMPONENT_DTOR:
        d_append_char(dpi, '~');
        d_print_comp(dpi, dc->u.s_dtor.name);
        return;

    case DEMANGLE_COMPONENT_VTABLE:
        d_append_string(dpi, "vtable for ");
        d_print_comp(dpi, d_left(dc));
        return;

    case DEMANGLE_COMPONENT_VTT:
        d_append_string(dpi, "VTT for ");
        d_print_comp(dpi, d_left(dc));
        return;

    case DEMANGLE_COMPONENT_CONSTRUCTION_VTABLE:
        d_append_string(dpi, "construction vtable for ");
        d_print_comp(dpi, d_left(dc));
        d_append_string(dpi, "-in-");
        d_print_comp(dpi, d_right(dc));
        return;

    case DEMANGLE_COMPONENT_TYPEINFO:
        d_append_string(dpi, "typeinfo for ");
        d_print_comp(dpi, d_left(dc));
        return;

    case DEMANGLE_COMPONENT_TYPEINFO_NAME:
        d_append_string(dpi, "typeinfo name for ");
        d_print_comp(dpi, d_left(dc));
        return;

    case DEMANGLE_COMPONENT_TYPEINFO_FN:
        d_append_string(dpi, "typeinfo fn for ");
        d_print_comp(dpi, d_left(dc));
        return;

    case DEMANGLE_COMPONENT_THUNK:
        d_append_string(dpi, "non-virtual thunk to ");
        d_print_comp(dpi, d_left(dc));
        return;

    case DEMANGLE_COMPONENT_VIRTUAL_THUNK:
        d_append_string(dpi, "virtual thunk to ");
        d_print_comp(dpi, d_left(dc));
        return;

    case DEMANGLE_COMPONENT_COVARIANT_THUNK:
        d_append_string(dpi, "covariant return thunk to ");
        d_print_comp(dpi, d_left(dc));
        return;

    case DEMANGLE_COMPONENT_JAVA_CLASS:
        d_append_string(dpi, "java Class for ");
        d_print_comp(dpi, d_left(dc));
        return;

    case DEMANGLE_COMPONENT_GUARD:
        d_append_string(dpi, "guard variable for ");
        d_print_comp(dpi, d_left(dc));
        return;

    case DEMANGLE_COMPONENT_REFTEMP:
        d_append_string(dpi, "reference temporary for ");
        d_print_comp(dpi, d_left(dc));
        return;

    case DEMANGLE_COMPONENT_HIDDEN_ALIAS:
        d_append_string(dpi, "hidden alias for ");
        d_print_comp(dpi, d_left(dc));
        return;

    case DEMANGLE_COMPONENT_SUB_STD:
        d_append_buffer(dpi, dc->u.s_string.string, dc->u.s_string.len);
        return;

    case DEMANGLE_COMPONENT_RESTRICT:
    case DEMANGLE_COMPONENT_VOLATILE:
    case DEMANGLE_COMPONENT_CONST: {
        struct d_print_mod* pdpm;

        // a qualifier already printed by a typed name or a pointer is not printed again
        for (pdpm = dpi->modifiers; pdpm != nullptr; pdpm = pdpm->next) {
            if (!pdpm->printed) {
                if (pdpm->mod->type != DEMANGLE_COMPONENT_RESTRICT &&
                    pdpm->mod->type != DEMANGLE_COMPONENT_VOLATILE && pdpm->mod->type != DEMANGLE_COMPONENT_CONST)
                    break;
                if (pdpm->mod == dc) {
                    d_print_comp(dpi, d_left(dc));
                    return;
                }
            }
        }
    }
        // fall through
    case DEMANGLE_COMPONENT_RESTRICT_THIS:
    case DEMANGLE_COMPONENT_VOLATILE_THIS:
    case DEMANGLE_COMPONENT_CONST_THIS:
    case DEMANGLE_COMPONENT_VENDOR_TYPE_QUAL:
    case DEMANGLE_COMPONENT_POINTER:
    case DEMANGLE_COMPONENT_REFERENCE:
    case DEMANGLE_COMPONENT_RVALUE_REFERENCE:
    case DEMANGLE_COMPONENT_COMPLEX:
    case DEMANGLE_COMPONENT_IMAGINARY: {
        // the modifier goes on the list and is printed after the type unless the type prints it
        struct d_print_mod dpm;

        dpm.next = dpi->modifiers;
        dpi->modifiers = &dpm;
        dpm.mod = dc;
        dpm.printed = 0;
        dpm.templates = dpi->templates;

        d_print_comp(dpi, d_left(dc));

        if (!dpm.printed)
            d_print_mod(dpi, dc);

        dpi->modifiers = dpm.next;

        return;
    }

    case DEMANGLE_COMPONENT_BUILTIN_TYPE:
        if ((dpi->options & DMGL_JAVA) == 0)
            d_append_buffer(dpi, dc->u.s_builtin.type->name, dc->u.s_builtin.type->len);
        else
            d_append_buffer(dpi, dc->u.s_builtin.type->java_name, dc->u.s_builtin.type->java_len);
        return;

    case DEMANGLE_COMPONENT_VENDOR_TYPE:
        d_print_comp(dpi, d_left(dc));
        return;

    case DEMANGLE_COMPONENT_FUNCTION_TYPE: {
        if ((dpi->options & DMGL_RET_POSTFIX) != 0)
            d_print_function_type(dpi, dc, dpi->modifiers);

        // the return type first
        if (d_left(dc) != nullptr) {
            struct d_print_mod dpm;

            // the return type's modifiers are its own
            dpm.next = dpi->modifiers;
            dpi->modifiers = &dpm;
            dpm.mod = dc;
            dpm.printed = 0;
            dpm.templates = dpi->templates;

            d_print_comp(dpi, d_left(dc));

            dpi->modifiers = dpm.next;

            if (dpm.printed)
                return;

            // the function type goes after the return type with a space
            if ((dpi->options & DMGL_RET_POSTFIX) == 0)
                d_append_char(dpi, ' ');
        }

        if ((dpi->options & DMGL_RET_POSTFIX) == 0)
            d_print_function_type(dpi, dc, dpi->modifiers);

        return;
    }

    case DEMANGLE_COMPONENT_ARRAY_TYPE: {
        struct d_print_mod* hold_modifiers;
        struct d_print_mod adpm[4];
        unsigned int i;
        struct d_print_mod* pdpm;

        // qualifiers on the element type belong in front of the array
        hold_modifiers = dpi->modifiers;

        adpm[0].next = hold_modifiers;
        dpi->modifiers = &adpm[0];
        adpm[0].mod = dc;
        adpm[0].printed = 0;
        adpm[0].templates = dpi->templates;

        i = 1;
        pdpm = hold_modifiers;
        while (pdpm != nullptr && (pdpm->mod->type == DEMANGLE_COMPONENT_RESTRICT ||
                                      pdpm->mod->type == DEMANGLE_COMPONENT_VOLATILE ||
                                      pdpm->mod->type == DEMANGLE_COMPONENT_CONST)) {
            if (!pdpm->printed) {
                if (i >= sizeof adpm / sizeof adpm[0]) {
                    d_print_error(dpi);
                    return;
                }

                adpm[i] = *pdpm;
                adpm[i].next = dpi->modifiers;
                dpi->modifiers = &adpm[i];
                pdpm->printed = 1;
                ++i;
            }

            pdpm = pdpm->next;
        }

        d_print_comp(dpi, d_right(dc));

        dpi->modifiers = hold_modifiers;

        if (adpm[0].printed)
            return;

        while (i > 1) {
            --i;
            d_print_mod(dpi, adpm[i].mod);
        }

        d_print_array_type(dpi, dc, dpi->modifiers);

        return;
    }

    case DEMANGLE_COMPONENT_PTRMEM_TYPE:
    case DEMANGLE_COMPONENT_VECTOR_TYPE: {
        struct d_print_mod dpm;

        dpm.next = dpi->modifiers;
        dpi->modifiers = &dpm;
        dpm.mod = dc;
        dpm.printed = 0;
        dpm.templates = dpi->templates;

        d_print_comp(dpi, d_right(dc));

        // a pointer to member function printed itself
        if (!dpm.printed)
            d_print_mod(dpi, dc);

        dpi->modifiers = dpm.next;

        return;
    }

    case DEMANGLE_COMPONENT_FIXED_TYPE:
        if (dc->u.s_fixed.sat)
            d_append_string(dpi, "_Sat ");
        // don't print "int _Accum"
        if (dc->u.s_fixed.length->u.s_builtin.type != &cplus_demangle_builtin_types['i' - 'a']) {
            d_print_comp(dpi, dc->u.s_fixed.length);
            d_append_char(dpi, ' ');
        }
        if (dc->u.s_fixed.accum)
            d_append_string(dpi, "_Accum");
        else
            d_append_string(dpi, "_Fract");
        return;

    case DEMANGLE_COMPONENT_ARGLIST:
    case DEMANGLE_COMPONENT_TEMPLATE_ARGLIST:
        if (d_left(dc) != nullptr)
            d_print_comp(dpi, d_left(dc));
        if (d_right(dc) != nullptr) {
            size_t len;
            unsigned long int flush_count;
            // ", " must not be flushed, or taking it back below would not work
            if (dpi->len >= sizeof(dpi->buf) - 2)
                d_print_flush(dpi);
            d_append_string(dpi, ", ");
            len = dpi->len;
            flush_count = dpi->flush_count;
            d_print_comp(dpi, d_right(dc));
            // an empty argument pack printed nothing: the comma goes again
            if (dpi->flush_count == flush_count && dpi->len == len)
                dpi->len -= 2;
        }
        return;

    case DEMANGLE_COMPONENT_OPERATOR: {
        char c;

        d_append_string(dpi, "operator");
        c = dc->u.s_operator.op->name[0];
        if (IS_LOWER_CHAR(c))
            d_append_char(dpi, ' ');
        d_append_buffer(dpi, dc->u.s_operator.op->name, dc->u.s_operator.op->len);
        return;
    }

    case DEMANGLE_COMPONENT_EXTENDED_OPERATOR:
        d_append_string(dpi, "operator ");
        d_print_comp(dpi, dc->u.s_extended_operator.name);
        return;

    case DEMANGLE_COMPONENT_CAST:
        d_append_string(dpi, "operator ");
        d_print_cast(dpi, dc);
        return;

    case DEMANGLE_COMPONENT_UNARY:
        if (d_left(dc)->type != DEMANGLE_COMPONENT_CAST)
            d_print_expr_op(dpi, d_left(dc));
        else {
            d_append_char(dpi, '(');
            d_print_cast(dpi, d_left(dc));
            d_append_char(dpi, ')');
        }
        d_print_subexpr(dpi, d_right(dc));
        return;

    case DEMANGLE_COMPONENT_BINARY:
        if (d_right(dc)->type != DEMANGLE_COMPONENT_BINARY_ARGS) {
            d_print_error(dpi);
            return;
        }

        // a > operator gets extra parentheses so it is not taken for a template close
        if (d_left(dc)->type == DEMANGLE_COMPONENT_OPERATOR && d_left(dc)->u.s_operator.op->len == 1 &&
            d_left(dc)->u.s_operator.op->name[0] == '>')
            d_append_char(dpi, '(');

        d_print_subexpr(dpi, d_left(d_right(dc)));
        if (strcmp(d_left(dc)->u.s_operator.op->code, "ix") == 0) {
            d_append_char(dpi, '[');
            d_print_comp(dpi, d_right(d_right(dc)));
            d_append_char(dpi, ']');
        } else {
            if (strcmp(d_left(dc)->u.s_operator.op->code, "cl") != 0)
                d_print_expr_op(dpi, d_left(dc));
            d_print_subexpr(dpi, d_right(d_right(dc)));
        }

        if (d_left(dc)->type == DEMANGLE_COMPONENT_OPERATOR && d_left(dc)->u.s_operator.op->len == 1 &&
            d_left(dc)->u.s_operator.op->name[0] == '>')
            d_append_char(dpi, ')');

        return;

    case DEMANGLE_COMPONENT_BINARY_ARGS:
        // reached only through BINARY
        d_print_error(dpi);
        return;

    case DEMANGLE_COMPONENT_TRINARY:
        if (d_right(dc)->type != DEMANGLE_COMPONENT_TRINARY_ARG1 ||
            d_right(d_right(dc))->type != DEMANGLE_COMPONENT_TRINARY_ARG2) {
            d_print_error(dpi);
            return;
        }
        d_print_subexpr(dpi, d_left(d_right(dc)));
        d_print_expr_op(dpi, d_left(dc));
        d_print_subexpr(dpi, d_left(d_right(d_right(dc))));
        d_append_string(dpi, " : ");
        d_print_subexpr(dpi, d_right(d_right(d_right(dc))));
        return;

    case DEMANGLE_COMPONENT_TRINARY_ARG1:
    case DEMANGLE_COMPONENT_TRINARY_ARG2:
        // reached only through TRINARY
        d_print_error(dpi);
        return;

    case DEMANGLE_COMPONENT_LITERAL:
    case DEMANGLE_COMPONENT_LITERAL_NEG: {
        enum d_builtin_type_print tp;

        // a builtin type gets a suffix instead of a cast
        tp = D_PRINT_DEFAULT;
        if (d_left(dc)->type == DEMANGLE_COMPONENT_BUILTIN_TYPE) {
            tp = d_left(dc)->u.s_builtin.type->print;
            switch (tp) {
            case D_PRINT_INT:
            case D_PRINT_UNSIGNED:
            case D_PRINT_LONG:
            case D_PRINT_UNSIGNED_LONG:
            case D_PRINT_LONG_LONG:
            case D_PRINT_UNSIGNED_LONG_LONG:
                if (d_right(dc)->type == DEMANGLE_COMPONENT_NAME) {
                    if (dc->type == DEMANGLE_COMPONENT_LITERAL_NEG)
                        d_append_char(dpi, '-');
                    d_print_comp(dpi, d_right(dc));
                    switch (tp) {
                    default:
                        break;
                    case D_PRINT_UNSIGNED:
                        d_append_char(dpi, 'u');
                        break;
                    case D_PRINT_LONG:
                        d_append_char(dpi, 'l');
                        break;
                    case D_PRINT_UNSIGNED_LONG:
                        d_append_string(dpi, "ul");
                        break;
                    case D_PRINT_LONG_LONG:
                        d_append_string(dpi, "ll");
                        break;
                    case D_PRINT_UNSIGNED_LONG_LONG:
                        d_append_string(dpi, "ull");
                        break;
                    }
                    return;
                }
                break;

            case D_PRINT_BOOL:
                if (d_right(dc)->type == DEMANGLE_COMPONENT_NAME && d_right(dc)->u.s_name.len == 1 &&
                    dc->type == DEMANGLE_COMPONENT_LITERAL) {
                    switch (d_right(dc)->u.s_name.s[0]) {
                    case '0':
                        d_append_string(dpi, "false");
                        return;
                    case '1':
                        d_append_string(dpi, "true");
                        return;
                    default:
                        break;
                    }
                }
                break;

            default:
                break;
            }
        }

        d_append_char(dpi, '(');
        d_print_comp(dpi, d_left(dc));
        d_append_char(dpi, ')');
        if (dc->type == DEMANGLE_COMPONENT_LITERAL_NEG)
            d_append_char(dpi, '-');
        if (tp == D_PRINT_FLOAT)
            d_append_char(dpi, '[');
        d_print_comp(dpi, d_right(dc));
        if (tp == D_PRINT_FLOAT)
            d_append_char(dpi, ']');
        return;
    }

    case DEMANGLE_COMPONENT_NUMBER:
        d_append_num(dpi, dc->u.s_number.number);
        return;

    case DEMANGLE_COMPONENT_JAVA_RESOURCE:
        d_append_string(dpi, "java resource ");
        d_print_comp(dpi, d_left(dc));
        return;

    case DEMANGLE_COMPONENT_COMPOUND_NAME:
        d_print_comp(dpi, d_left(dc));
        d_print_comp(dpi, d_right(dc));
        return;

    case DEMANGLE_COMPONENT_CHARACTER:
        d_append_char(dpi, dc->u.s_character.character);
        return;

    case DEMANGLE_COMPONENT_DECLTYPE:
        d_append_string(dpi, "decltype (");
        d_print_comp(dpi, d_left(dc));
        d_append_char(dpi, ')');
        return;

    case DEMANGLE_COMPONENT_PACK_EXPANSION: {
        int len;
        int i;
        struct demangle_component* a = d_find_pack(dpi, d_left(dc));
        if (a == nullptr) {
            // no pack: print the pattern with "..." after it
            d_print_subexpr(dpi, d_left(dc));
            d_append_string(dpi, "...");
            return;
        }

        len = d_pack_length(a);
        dc = d_left(dc);
        for (i = 0; i < len; ++i) {
            dpi->pack_index = i;
            d_print_comp(dpi, dc);
            if (i < len - 1)
                d_append_string(dpi, ", ");
        }
        return;
    }

    case DEMANGLE_COMPONENT_FUNCTION_PARAM:
        d_append_string(dpi, "{parm#");
        d_append_num(dpi, dc->u.s_number.number + 1);
        d_append_char(dpi, '}');
        return;

    case DEMANGLE_COMPONENT_GLOBAL_CONSTRUCTORS:
        d_append_string(dpi, "global constructors keyed to ");
        d_print_comp(dpi, dc->u.s_binary.left);
        return;

    case DEMANGLE_COMPONENT_GLOBAL_DESTRUCTORS:
        d_append_string(dpi, "global destructors keyed to ");
        d_print_comp(dpi, dc->u.s_binary.left);
        return;

    case DEMANGLE_COMPONENT_LAMBDA:
        d_append_string(dpi, "{lambda(");
        d_print_comp(dpi, dc->u.s_unary_num.sub);
        d_append_string(dpi, ")#");
        d_append_num(dpi, dc->u.s_unary_num.num + 1);
        d_append_char(dpi, '}');
        return;

    case DEMANGLE_COMPONENT_UNNAMED_TYPE:
        d_append_string(dpi, "{unnamed type#");
        d_append_num(dpi, dc->u.s_number.number + 1);
        d_append_char(dpi, '}');
        return;

    case DEMANGLE_COMPONENT_CLONE:
        d_print_comp(dpi, d_left(dc));
        d_append_string(dpi, " [clone ");
        d_print_comp(dpi, d_right(dc));
        d_append_char(dpi, ']');
        return;

    default:
        d_print_error(dpi);
        return;
    }
}

// java identifiers may hold __U<hex>_ escapes.
static void d_print_java_identifier(struct d_print_info* dpi, const char* name, int len)
{
    const char* p;
    const char* end;

    end = name + len;
    for (p = name; p < end; ++p) {
        if (end - p > 3 && p[0] == '_' && p[1] == '_' && p[2] == 'U') {
            unsigned long c;
            const char* q;

            c = 0;
            for (q = p + 3; q < end; ++q) {
                int dig;

                if (IS_DIGIT_CHAR(*q))
                    dig = *q - '0';
                else if (*q >= 'A' && *q <= 'F')
                    dig = *q - 'A' + 10;
                else if (*q >= 'a' && *q <= 'f')
                    dig = *q - 'a' + 10;
                else
                    break;

                c = c * 16 + dig;
            }
            // only ascii; the rest is printed as is
            if (q < end && *q == '_' && c < 256) {
                d_append_char(dpi, c);
                p = q;
                continue;
            }
        }

        d_append_char(dpi, *p);
    }
}

// the modifiers on the list, innermost first; suffix selects the this-qualifiers only.
static void d_print_mod_list(struct d_print_info* dpi, struct d_print_mod* mods, int suffix)
{
    struct d_print_template* hold_dpt;

    if (mods == nullptr || d_print_saw_error(dpi))
        return;

    if (mods->printed || (!suffix && (mods->mod->type == DEMANGLE_COMPONENT_RESTRICT_THIS ||
                                         mods->mod->type == DEMANGLE_COMPONENT_VOLATILE_THIS ||
                                         mods->mod->type == DEMANGLE_COMPONENT_CONST_THIS))) {
        d_print_mod_list(dpi, mods->next, suffix);
        return;
    }

    mods->printed = 1;

    hold_dpt = dpi->templates;
    dpi->templates = mods->templates;

    if (mods->mod->type == DEMANGLE_COMPONENT_FUNCTION_TYPE) {
        d_print_function_type(dpi, mods->mod, mods->next);
        dpi->templates = hold_dpt;
        return;
    } else if (mods->mod->type == DEMANGLE_COMPONENT_ARRAY_TYPE) {
        d_print_array_type(dpi, mods->mod, mods->next);
        dpi->templates = hold_dpt;
        return;
    } else if (mods->mod->type == DEMANGLE_COMPONENT_LOCAL_NAME) {
        struct d_print_mod* hold_modifiers;
        struct demangle_component* dc;

        // the local name's qualifiers come after the function's arguments
        hold_modifiers = dpi->modifiers;
        dpi->modifiers = nullptr;
        d_print_comp(dpi, d_left(mods->mod));
        dpi->modifiers = hold_modifiers;

        if ((dpi->options & DMGL_JAVA) == 0)
            d_append_string(dpi, "::");
        else
            d_append_char(dpi, '.');

        dc = d_right(mods->mod);

        if (dc->type == DEMANGLE_COMPONENT_DEFAULT_ARG) {
            d_append_string(dpi, "{default arg#");
            d_append_num(dpi, dc->u.s_unary_num.num + 1);
            d_append_string(dpi, "}::");
            dc = dc->u.s_unary_num.sub;
        }

        while (dc->type == DEMANGLE_COMPONENT_RESTRICT_THIS || dc->type == DEMANGLE_COMPONENT_VOLATILE_THIS ||
            dc->type == DEMANGLE_COMPONENT_CONST_THIS)
            dc = d_left(dc);

        d_print_comp(dpi, dc);

        dpi->templates = hold_dpt;
        return;
    }

    d_print_mod(dpi, mods->mod);

    dpi->templates = hold_dpt;

    d_print_mod_list(dpi, mods->next, suffix);
}

// one modifier
static void d_print_mod(struct d_print_info* dpi, const struct demangle_component* mod)
{
    switch (mod->type) {
    case DEMANGLE_COMPONENT_RESTRICT:
    case DEMANGLE_COMPONENT_RESTRICT_THIS:
        d_append_string(dpi, " restrict");
        return;
    case DEMANGLE_COMPONENT_VOLATILE:
    case DEMANGLE_COMPONENT_VOLATILE_THIS:
        d_append_string(dpi, " volatile");
        return;
    case DEMANGLE_COMPONENT_CONST:
    case DEMANGLE_COMPONENT_CONST_THIS:
        d_append_string(dpi, " const");
        return;
    case DEMANGLE_COMPONENT_VENDOR_TYPE_QUAL:
        d_append_char(dpi, ' ');
        d_print_comp(dpi, d_right(mod));
        return;
    case DEMANGLE_COMPONENT_POINTER:
        // no space before *, but java has no pointers
        if ((dpi->options & DMGL_JAVA) == 0)
            d_append_char(dpi, '*');
        return;
    case DEMANGLE_COMPONENT_REFERENCE:
        d_append_char(dpi, '&');
        return;
    case DEMANGLE_COMPONENT_RVALUE_REFERENCE:
        d_append_string(dpi, "&&");
        return;
    case DEMANGLE_COMPONENT_COMPLEX:
        d_append_string(dpi, "complex ");
        return;
    case DEMANGLE_COMPONENT_IMAGINARY:
        d_append_string(dpi, "imaginary ");
        return;
    case DEMANGLE_COMPONENT_PTRMEM_TYPE:
        if (d_last_char(dpi) != '(')
            d_append_char(dpi, ' ');
        d_print_comp(dpi, d_left(mod));
        d_append_string(dpi, "::*");
        return;
    case DEMANGLE_COMPONENT_TYPED_NAME:
        d_print_comp(dpi, d_left(mod));
        return;
    case DEMANGLE_COMPONENT_VECTOR_TYPE:
        d_append_string(dpi, " __vector(");
        d_print_comp(dpi, d_left(mod));
        d_append_char(dpi, ')');
        return;

    default:
        // a type with modifiers of its own
        d_print_comp(dpi, mod);
        return;
    }
}

// a function type, with its modifiers in the middle: ret (*)(args)
static void d_print_function_type(struct d_print_info* dpi, const struct demangle_component* dc,
    struct d_print_mod* mods)
{
    int need_paren;
    int need_space;
    struct d_print_mod* p;
    struct d_print_mod* hold_modifiers;

    need_paren = 0;
    need_space = 0;
    for (p = mods; p != nullptr; p = p->next) {
        if (p->printed)
            break;

        switch (p->mod->type) {
        case DEMANGLE_COMPONENT_POINTER:
        case DEMANGLE_COMPONENT_REFERENCE:
        case DEMANGLE_COMPONENT_RVALUE_REFERENCE:
            need_paren = 1;
            break;
        case DEMANGLE_COMPONENT_RESTRICT:
        case DEMANGLE_COMPONENT_VOLATILE:
        case DEMANGLE_COMPONENT_CONST:
        case DEMANGLE_COMPONENT_VENDOR_TYPE_QUAL:
        case DEMANGLE_COMPONENT_COMPLEX:
        case DEMANGLE_COMPONENT_IMAGINARY:
        case DEMANGLE_COMPONENT_PTRMEM_TYPE:
            need_space = 1;
            need_paren = 1;
            break;
        case DEMANGLE_COMPONENT_RESTRICT_THIS:
        case DEMANGLE_COMPONENT_VOLATILE_THIS:
        case DEMANGLE_COMPONENT_CONST_THIS:
            break;
        default:
            break;
        }
        if (need_paren)
            break;
    }

    if (need_paren) {
        if (!need_space) {
            if (d_last_char(dpi) != '(' && d_last_char(dpi) != '*')
                need_space = 1;
        }
        if (need_space && d_last_char(dpi) != ' ')
            d_append_char(dpi, ' ');
        d_append_char(dpi, '(');
    }

    hold_modifiers = dpi->modifiers;
    dpi->modifiers = nullptr;

    d_print_mod_list(dpi, mods, 0);

    if (need_paren)
        d_append_char(dpi, ')');

    d_append_char(dpi, '(');

    if (d_right(dc) != nullptr)
        d_print_comp(dpi, d_right(dc));

    d_append_char(dpi, ')');

    d_print_mod_list(dpi, mods, 1);

    dpi->modifiers = hold_modifiers;
}

// an array type, with its modifiers in the middle: type (*)[n]
static void d_print_array_type(struct d_print_info* dpi, const struct demangle_component* dc,
    struct d_print_mod* mods)
{
    int need_space;

    need_space = 1;
    if (mods != nullptr) {
        int need_paren;
        struct d_print_mod* p;

        need_paren = 0;
        for (p = mods; p != nullptr; p = p->next) {
            if (!p->printed) {
                if (p->mod->type == DEMANGLE_COMPONENT_ARRAY_TYPE) {
                    need_space = 0;
                    break;
                } else {
                    need_paren = 1;
                    need_space = 1;
                    break;
                }
            }
        }

        if (need_paren)
            d_append_string(dpi, " (");

        d_print_mod_list(dpi, mods, 0);

        if (need_paren)
            d_append_char(dpi, ')');
    }

    if (need_space)
        d_append_char(dpi, ' ');

    d_append_char(dpi, '[');

    if (d_left(dc) != nullptr)
        d_print_comp(dpi, d_left(dc));

    d_append_char(dpi, ']');
}

// an operator in an expression
static void d_print_expr_op(struct d_print_info* dpi, const struct demangle_component* dc)
{
    if (dc->type == DEMANGLE_COMPONENT_OPERATOR)
        d_append_buffer(dpi, dc->u.s_operator.op->name, dc->u.s_operator.op->len);
    else
        d_print_comp(dpi, dc);
}

// a cast: the template args of a cast to a template type go at the end
static void d_print_cast(struct d_print_info* dpi, const struct demangle_component* dc)
{
    if (d_left(dc)->type != DEMANGLE_COMPONENT_TEMPLATE)
        d_print_comp(dpi, d_left(dc));
    else {
        struct d_print_mod* hold_dpm;
        struct d_print_template dpt;

        // the template is in scope for its own arguments
        hold_dpm = dpi->modifiers;
        dpi->modifiers = nullptr;

        dpt.next = dpi->templates;
        dpi->templates = &dpt;
        dpt.template_decl = d_left(dc);

        d_print_comp(dpi, d_left(d_left(dc)));

        dpi->templates = dpt.next;

        if (d_last_char(dpi) == '<')
            d_append_char(dpi, ' ');
        d_append_char(dpi, '<');
        d_print_comp(dpi, d_right(d_left(dc)));
        // no >> with a template argument ending in >
        if (d_last_char(dpi) == '>')
            d_append_char(dpi, ' ');
        d_append_char(dpi, '>');

        dpi->modifiers = hold_dpm;
    }
}

// 0037b0e8: demangles a symbol name or a type (or a _GLOBAL_ ctor/dtor name) through the callback.
static int d_demangle_callback(const char* mangled, int options, demangle_callbackref callback, void* opaque)
{
    enum { DCT_TYPE, DCT_MANGLED, DCT_GLOBAL_CTORS, DCT_GLOBAL_DTORS } type;
    struct d_info di;
    struct demangle_component* dc;
    int status;

    if (mangled[0] == '_' && mangled[1] == 'Z')
        type = DCT_MANGLED;
    else if (strncmp(mangled, "_GLOBAL_", 8) == 0 && (mangled[8] == '.' || mangled[8] == '_' || mangled[8] == '$') &&
        (mangled[9] == 'D' || mangled[9] == 'I') && mangled[10] == '_')
        type = mangled[9] == 'I' ? DCT_GLOBAL_CTORS : DCT_GLOBAL_DTORS;
    else {
        if ((options & DMGL_TYPES) == 0)
            return 0;
        type = DCT_TYPE;
    }

    cplus_demangle_init_info(mangled, options, strlen(mangled), &di);

    {
        // the arrays live on the stack, as in the original's variable length arrays
        struct demangle_component* comps = static_cast<struct demangle_component*>(
            alloca(di.num_comps * sizeof(*comps)));
        struct demangle_component** subs = static_cast<struct demangle_component**>(
            alloca(di.num_subs * sizeof(*subs)));

        di.comps = comps;
        di.subs = subs;

        switch (type) {
        case DCT_TYPE:
            dc = cplus_demangle_type(&di);
            break;
        case DCT_MANGLED:
            dc = cplus_demangle_mangled_name(&di, 1);
            break;
        case DCT_GLOBAL_CTORS:
        case DCT_GLOBAL_DTORS:
            di.n += 11;
            dc = d_make_comp(&di,
                (type == DCT_GLOBAL_CTORS ? DEMANGLE_COMPONENT_GLOBAL_CONSTRUCTORS :
                                            DEMANGLE_COMPONENT_GLOBAL_DESTRUCTORS),
                d_make_name(&di, di.n, strlen(di.n)), nullptr);
            di.n += strlen(di.n);
            break;
        }

        // the whole string must have been used when parameters are wanted
        if (((options & DMGL_PARAMS) != 0) && d_peek_char(&di) != '\0')
            dc = nullptr;

        status = (dc != nullptr) ? cplus_demangle_print_callback(options, dc, callback, opaque) : 0;
    }

    return status;
}

// the demangled string in a new allocation; *palc is its size, or 1 for an allocation failure.
static char* d_demangle(const char* mangled, int options, size_t* palc)
{
    struct d_growable_string dgs;
    int status;

    d_growable_string_init(&dgs, 0);

    status = d_demangle_callback(mangled, options, d_growable_string_callback_adapter, &dgs);
    if (status == 0) {
        free(dgs.buf);
        *palc = 0;
        return nullptr;
    }

    *palc = dgs.allocation_failure ? 1 : dgs.alc;
    return dgs.buf;
}

} // namespace cp_demangle

namespace __cxxabiv1 {

using namespace cp_demangle;

// 0037b36c: status 0 success, -1 memory, -2 not a valid name, -3 bad argument.
char* __cxa_demangle(const char* mangled_name, char* output_buffer, size_t* length, int* status)
{
    char* demangled;
    size_t alc;

    if (mangled_name == nullptr) {
        if (status != nullptr)
            *status = -3;
        return nullptr;
    }

    if (output_buffer != nullptr && length == nullptr) {
        if (status != nullptr)
            *status = -3;
        return nullptr;
    }

    demangled = d_demangle(mangled_name, DMGL_PARAMS | DMGL_TYPES, &alc);

    if (demangled == nullptr) {
        if (status != nullptr) {
            if (alc == 1)
                *status = -1;
            else
                *status = -2;
        }
        return nullptr;
    }

    if (output_buffer == nullptr) {
        if (length != nullptr)
            *length = alc;
    } else {
        if (strlen(demangled) < *length) {
            strcpy(output_buffer, demangled);
            free(demangled);
            demangled = output_buffer;
        } else {
            free(output_buffer);
            *length = alc;
        }
    }

    if (status != nullptr)
        *status = 0;

    return demangled;
}

// 0037b4ac: 0 success, -2 not a valid name, -3 bad argument.
int __gcclibcxx_demangle_callback(const char* mangled_name, void (*callback)(const char*, size_t, void*),
    void* opaque)
{
    int status;

    if (mangled_name == nullptr || callback == nullptr)
        return -3;

    status = d_demangle_callback(mangled_name, DMGL_PARAMS | DMGL_TYPES, callback, opaque);
    if (status == 0)
        return -2;

    return 0;
}

} // namespace __cxxabiv1

} // namespace zamf_rt
