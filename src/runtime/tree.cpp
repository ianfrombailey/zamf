// gnustl (gcc 4.6) tree.cc: the red-black tree rebalancing shared by map and set.
#include "rt_tree.h"

namespace zamf_rt {

// 00333758
static _Rb_tree_node_base* L_RbTreeIncrement(_Rb_tree_node_base* x) throw()
{
    if (x->_M_right != 0) {
        x = x->_M_right;
        while (x->_M_left != 0)
            x = x->_M_left;
    } else {
        _Rb_tree_node_base* y = x->_M_parent;
        while (x == y->_M_right) {
            x = y;
            y = y->_M_parent;
        }
        if (x->_M_right != y)
            x = y;
    }
    return x;
}

_Rb_tree_node_base* _Rb_tree_increment(_Rb_tree_node_base* x) throw()
{
    return L_RbTreeIncrement(x);
}

const _Rb_tree_node_base* _Rb_tree_increment(const _Rb_tree_node_base* x) throw()
{
    return L_RbTreeIncrement(const_cast<_Rb_tree_node_base*>(x));
}

// 003337d0
static _Rb_tree_node_base* L_RbTreeDecrement(_Rb_tree_node_base* x) throw()
{
    if (x->_M_color == _S_red && x->_M_parent->_M_parent == x)
        x = x->_M_right;
    else if (x->_M_left != 0) {
        _Rb_tree_node_base* y = x->_M_left;
        while (y->_M_right != 0)
            y = y->_M_right;
        x = y;
    } else {
        _Rb_tree_node_base* y = x->_M_parent;
        while (x == y->_M_left) {
            x = y;
            y = y->_M_parent;
        }
        x = y;
    }
    return x;
}

_Rb_tree_node_base* _Rb_tree_decrement(_Rb_tree_node_base* x) throw()
{
    return L_RbTreeDecrement(x);
}

const _Rb_tree_node_base* _Rb_tree_decrement(const _Rb_tree_node_base* x) throw()
{
    return L_RbTreeDecrement(const_cast<_Rb_tree_node_base*>(x));
}

// 003336c0
static void L_RbTreeRotateLeft(_Rb_tree_node_base* const x, _Rb_tree_node_base*& root)
{
    _Rb_tree_node_base* const y = x->_M_right;

    x->_M_right = y->_M_left;
    if (y->_M_left != 0)
        y->_M_left->_M_parent = x;
    y->_M_parent = x->_M_parent;

    if (x == root)
        root = y;
    else if (x == x->_M_parent->_M_left)
        x->_M_parent->_M_left = y;
    else
        x->_M_parent->_M_right = y;
    y->_M_left = x;
    x->_M_parent = y;
}

void _Rb_tree_rotate_left(_Rb_tree_node_base* const x, _Rb_tree_node_base*& root)
{
    L_RbTreeRotateLeft(x, root);
}

// 0033370c
static void L_RbTreeRotateRight(_Rb_tree_node_base* const x, _Rb_tree_node_base*& root)
{
    _Rb_tree_node_base* const y = x->_M_left;

    x->_M_left = y->_M_right;
    if (y->_M_right != 0)
        y->_M_right->_M_parent = x;
    y->_M_parent = x->_M_parent;

    if (x == root)
        root = y;
    else if (x == x->_M_parent->_M_right)
        x->_M_parent->_M_right = y;
    else
        x->_M_parent->_M_left = y;
    y->_M_right = x;
    x->_M_parent = y;
}

void _Rb_tree_rotate_right(_Rb_tree_node_base* const x, _Rb_tree_node_base*& root)
{
    L_RbTreeRotateRight(x, root);
}

// 00333858
void _Rb_tree_insert_and_rebalance(const bool insertLeft, _Rb_tree_node_base* x, _Rb_tree_node_base* p,
                                   _Rb_tree_node_base& header) throw()
{
    _Rb_tree_node_base*& root = header._M_parent;

    x->_M_parent = p;
    x->_M_left = 0;
    x->_M_right = 0;
    x->_M_color = _S_red;

    // insert. the first node also sets leftmost and rightmost.
    if (insertLeft) {
        p->_M_left = x;
        if (p == &header) {
            header._M_parent = x;
            header._M_right = x;
        } else if (p == header._M_left)
            header._M_left = x;
    } else {
        p->_M_right = x;
        if (p == header._M_right)
            header._M_right = x;
    }

    // rebalance.
    while (x != root && x->_M_parent->_M_color == _S_red) {
        _Rb_tree_node_base* const xpp = x->_M_parent->_M_parent;

        if (x->_M_parent == xpp->_M_left) {
            _Rb_tree_node_base* const y = xpp->_M_right;
            if (y && y->_M_color == _S_red) {
                x->_M_parent->_M_color = _S_black;
                y->_M_color = _S_black;
                xpp->_M_color = _S_red;
                x = xpp;
            } else {
                if (x == x->_M_parent->_M_right) {
                    x = x->_M_parent;
                    L_RbTreeRotateLeft(x, root);
                }
                x->_M_parent->_M_color = _S_black;
                xpp->_M_color = _S_red;
                L_RbTreeRotateRight(xpp, root);
            }
        } else {
            _Rb_tree_node_base* const y = xpp->_M_left;
            if (y && y->_M_color == _S_red) {
                x->_M_parent->_M_color = _S_black;
                y->_M_color = _S_black;
                xpp->_M_color = _S_red;
                x = xpp;
            } else {
                if (x == x->_M_parent->_M_left) {
                    x = x->_M_parent;
                    L_RbTreeRotateRight(x, root);
                }
                x->_M_parent->_M_color = _S_black;
                xpp->_M_color = _S_red;
                L_RbTreeRotateLeft(xpp, root);
            }
        }
    }
    root->_M_color = _S_black;
}

// 003339b4
_Rb_tree_node_base* _Rb_tree_rebalance_for_erase(_Rb_tree_node_base* const z, _Rb_tree_node_base& header) throw()
{
    _Rb_tree_node_base*& root = header._M_parent;
    _Rb_tree_node_base*& leftmost = header._M_left;
    _Rb_tree_node_base*& rightmost = header._M_right;
    _Rb_tree_node_base* y = z;
    _Rb_tree_node_base* x = 0;
    _Rb_tree_node_base* xParent = 0;

    if (y->_M_left == 0)
        x = y->_M_right;
    else if (y->_M_right == 0)
        x = y->_M_left;
    else {
        // two children: y becomes z's successor.
        y = y->_M_right;
        while (y->_M_left != 0)
            y = y->_M_left;
        x = y->_M_right;
    }
    if (y != z) {
        // relink y in place of z.
        z->_M_left->_M_parent = y;
        y->_M_left = z->_M_left;
        if (y != z->_M_right) {
            xParent = y->_M_parent;
            if (x)
                x->_M_parent = y->_M_parent;
            y->_M_parent->_M_left = x;
            y->_M_right = z->_M_right;
            z->_M_right->_M_parent = y;
        } else
            xParent = y;
        if (root == z)
            root = y;
        else if (z->_M_parent->_M_left == z)
            z->_M_parent->_M_left = y;
        else
            z->_M_parent->_M_right = y;
        y->_M_parent = z->_M_parent;
        const _Rb_tree_color c = y->_M_color;
        y->_M_color = z->_M_color;
        z->_M_color = c;
        y = z;
        // y now points to the node to be deleted
    } else {
        xParent = y->_M_parent;
        if (x)
            x->_M_parent = y->_M_parent;
        if (root == z)
            root = x;
        else if (z->_M_parent->_M_left == z)
            z->_M_parent->_M_left = x;
        else
            z->_M_parent->_M_right = x;
        if (leftmost == z) {
            if (z->_M_right == 0)
                leftmost = z->_M_parent;
            else
                leftmost = _Rb_tree_node_base::_S_minimum(x);
        }
        if (rightmost == z) {
            if (z->_M_left == 0)
                rightmost = z->_M_parent;
            else
                rightmost = _Rb_tree_node_base::_S_maximum(x);
        }
    }
    if (y->_M_color != _S_red) {
        while (x != root && (x == 0 || x->_M_color == _S_black))
            if (x == xParent->_M_left) {
                _Rb_tree_node_base* w = xParent->_M_right;
                if (w->_M_color == _S_red) {
                    w->_M_color = _S_black;
                    xParent->_M_color = _S_red;
                    L_RbTreeRotateLeft(xParent, root);
                    w = xParent->_M_right;
                }
                if ((w->_M_left == 0 || w->_M_left->_M_color == _S_black) &&
                    (w->_M_right == 0 || w->_M_right->_M_color == _S_black)) {
                    w->_M_color = _S_red;
                    x = xParent;
                    xParent = xParent->_M_parent;
                } else {
                    if (w->_M_right == 0 || w->_M_right->_M_color == _S_black) {
                        w->_M_left->_M_color = _S_black;
                        w->_M_color = _S_red;
                        L_RbTreeRotateRight(w, root);
                        w = xParent->_M_right;
                    }
                    w->_M_color = xParent->_M_color;
                    xParent->_M_color = _S_black;
                    if (w->_M_right)
                        w->_M_right->_M_color = _S_black;
                    L_RbTreeRotateLeft(xParent, root);
                    break;
                }
            } else {
                // same as above, with left and right swapped.
                _Rb_tree_node_base* w = xParent->_M_left;
                if (w->_M_color == _S_red) {
                    w->_M_color = _S_black;
                    xParent->_M_color = _S_red;
                    L_RbTreeRotateRight(xParent, root);
                    w = xParent->_M_left;
                }
                if ((w->_M_right == 0 || w->_M_right->_M_color == _S_black) &&
                    (w->_M_left == 0 || w->_M_left->_M_color == _S_black)) {
                    w->_M_color = _S_red;
                    x = xParent;
                    xParent = xParent->_M_parent;
                } else {
                    if (w->_M_left == 0 || w->_M_left->_M_color == _S_black) {
                        w->_M_right->_M_color = _S_black;
                        w->_M_color = _S_red;
                        L_RbTreeRotateLeft(w, root);
                        w = xParent->_M_left;
                    }
                    w->_M_color = xParent->_M_color;
                    xParent->_M_color = _S_black;
                    if (w->_M_left)
                        w->_M_left->_M_color = _S_black;
                    L_RbTreeRotateRight(xParent, root);
                    break;
                }
            }
        if (x)
            x->_M_color = _S_black;
    }
    return y;
}

// 00333d38
unsigned int _Rb_tree_black_count(const _Rb_tree_node_base* node, const _Rb_tree_node_base* root) throw()
{
    if (node == 0)
        return 0;
    unsigned int sum = 0;
    do {
        if (node->_M_color == _S_black)
            ++sum;
        if (node == root)
            break;
        node = node->_M_parent;
    } while (1);
    return sum;
}

} // namespace zamf_rt
