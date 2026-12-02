package com.google.common.collect;

import com.google.common.annotations.GwtCompatible;
import com.google.common.base.Preconditions;
import com.google.common.math.IntMath;
import java.util.AbstractList;
import java.util.Collection;
import java.util.Iterator;
import java.util.List;
import java.util.ListIterator;

@GwtCompatible
final class CartesianList<E> extends AbstractList<List<E>> {
    private final transient ImmutableList<List<E>> axes;
    private final transient int[] axesSizeProduct;

    static <E> List<List<E>> create(List<? extends List<? extends E>> lists) {
        ImmutableList.Builder<List<E>> axesBuilder = new ImmutableList.Builder<>(lists.size());
        for (List<? extends E> list : lists) {
            List<E> copy = ImmutableList.copyOf((Collection) list);
            if (copy.isEmpty()) {
                return ImmutableList.of();
            }
            axesBuilder.add(copy);
        }
        return new CartesianList(axesBuilder.build());
    }

    CartesianList(ImmutableList<List<E>> axes) {
        this.axes = axes;
        int[] axesSizeProduct = new int[axes.size() + 1];
        axesSizeProduct[axes.size()] = 1;
        try {
            for (int i = axes.size() - 1; i >= 0; i--) {
                axesSizeProduct[i] = IntMath.checkedMultiply(axesSizeProduct[i + 1], axes.get(i).size());
            }
            this.axesSizeProduct = axesSizeProduct;
        } catch (ArithmeticException e) {
            throw new IllegalArgumentException("Cartesian product too large; must have size at most Integer.MAX_VALUE");
        }
    }

    private int getAxisIndexForProductIndex(int index, int axis) {
        return (index / this.axesSizeProduct[axis + 1]) % this.axes.get(axis).size();
    }

    @Override
    public ImmutableList<E> get(final int index) {
        Preconditions.checkElementIndex(index, size());
        return new ImmutableList<E>() {
            @Override
            public int size() {
                return CartesianList.this.axes.size();
            }

            @Override
            public E get(int i) {
                Preconditions.checkElementIndex(i, size());
                return (E) ((List) CartesianList.this.axes.get(i)).get(CartesianList.this.getAxisIndexForProductIndex(index, i));
            }

            @Override
            boolean isPartialView() {
                return true;
            }
        };
    }

    @Override
    public int size() {
        return this.axesSizeProduct[0];
    }

    @Override
    public boolean contains(Object o) {
        if (!(o instanceof List)) {
            return false;
        }
        List<?> list = (List) o;
        if (list.size() != this.axes.size()) {
            return false;
        }
        ListIterator<E> listIterator = (ListIterator) list.listIterator();
        while (listIterator.hasNext()) {
            int index = listIterator.nextIndex();
            if (!this.axes.get(index).contains(listIterator.next())) {
                return false;
            }
        }
        return true;
    }

    @Override
    public int indexOf(Object o) {
        if (!(o instanceof List)) {
            return -1;
        }
        List<?> l = (List) o;
        if (l.size() != this.axes.size()) {
            return -1;
        }
        Iterator<E> it = (Iterator) l.iterator();
        int i = 0;
        for (List<E> axis : this.axes) {
            Object lElement = it.next();
            int axisIndex = axis.indexOf(lElement);
            if (axisIndex == -1) {
                return -1;
            }
            i = (axis.size() * i) + axisIndex;
        }
        return i;
    }

    @Override
    public int lastIndexOf(Object o) {
        if (!(o instanceof List)) {
            return -1;
        }
        List<?> l = (List) o;
        if (l.size() != this.axes.size()) {
            return -1;
        }
        Iterator<E> it = (Iterator) l.iterator();
        int i = 0;
        for (List<E> axis : this.axes) {
            Object lElement = it.next();
            int axisIndex = axis.lastIndexOf(lElement);
            if (axisIndex == -1) {
                return -1;
            }
            i = (axis.size() * i) + axisIndex;
        }
        return i;
    }
}
