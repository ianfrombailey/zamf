// gnustl (gcc 4.6) red-black tree base: bits/stl_tree.h, tree.cc.
#pragma once

#include "rt.h"

namespace zamf_rt {

enum _Rb_tree_color { _S_red = false, _S_black = true };

struct _Rb_tree_node_base {
    _Rb_tree_color _M_color;      // +0x00
    _Rb_tree_node_base* _M_parent; // +0x04
    _Rb_tree_node_base* _M_left;   // +0x08
    _Rb_tree_node_base* _M_right;  // +0x0c

    static _Rb_tree_node_base* _S_minimum(_Rb_tree_node_base* x)
    {
        while (x->_M_left != 0)
            x = x->_M_left;
        return x;
    }
    static _Rb_tree_node_base* _S_maximum(_Rb_tree_node_base* x)
    {
        while (x->_M_right != 0)
            x = x->_M_right;
        return x;
    }
};

_Rb_tree_node_base* _Rb_tree_increment(_Rb_tree_node_base* x) throw();
const _Rb_tree_node_base* _Rb_tree_increment(const _Rb_tree_node_base* x) throw();
_Rb_tree_node_base* _Rb_tree_decrement(_Rb_tree_node_base* x) throw();
const _Rb_tree_node_base* _Rb_tree_decrement(const _Rb_tree_node_base* x) throw();
void _Rb_tree_rotate_left(_Rb_tree_node_base* const x, _Rb_tree_node_base*& root);
void _Rb_tree_rotate_right(_Rb_tree_node_base* const x, _Rb_tree_node_base*& root);
void _Rb_tree_insert_and_rebalance(const bool insertLeft, _Rb_tree_node_base* x, _Rb_tree_node_base* p,
                                   _Rb_tree_node_base& header) throw();
_Rb_tree_node_base* _Rb_tree_rebalance_for_erase(_Rb_tree_node_base* const z, _Rb_tree_node_base& header) throw();
unsigned int _Rb_tree_black_count(const _Rb_tree_node_base* node, const _Rb_tree_node_base* root) throw();

} // namespace zamf_rt
