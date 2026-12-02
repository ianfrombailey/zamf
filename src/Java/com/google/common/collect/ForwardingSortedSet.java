package com.google.common.collect;

import com.google.common.annotations.Beta;
import com.google.common.annotations.GwtCompatible;
import java.util.Comparator;
import java.util.Iterator;
import java.util.NoSuchElementException;
import java.util.SortedSet;

@GwtCompatible
public abstract class ForwardingSortedSet<E> extends ForwardingSet<E> implements SortedSet<E> {
    @Override
    protected abstract SortedSet<E> delegate();

    protected ForwardingSortedSet() {
    }

    @Override
    public Comparator<? super E> comparator() {
        return delegate().comparator();
    }

    @Override
    public E first() {
        return delegate().first();
    }

    public SortedSet<E> headSet(E toElement) {
        return delegate().headSet(toElement);
    }

    @Override
    public E last() {
        return delegate().last();
    }

    public SortedSet<E> subSet(E fromElement, E toElement) {
        return delegate().subSet(fromElement, toElement);
    }

    public SortedSet<E> tailSet(E fromElement) {
        return delegate().tailSet(fromElement);
    }

    private int unsafeCompare(Object o1, Object o2) {
        Comparator<? super E> comparator = comparator();
        return comparator == null ? ((Comparable) o1).compareTo(o2) : ((Comparator<Object>) comparator).compare(o1, o2);
    }

    @Override
    @Beta
    protected boolean standardContains(Object obj) {
        try {
            Object ceiling = ((SortedSet<Object>) this).tailSet(obj).first();
            return unsafeCompare(ceiling, obj) == 0;
        } catch (ClassCastException e) {
            return false;
        } catch (NullPointerException e2) {
            return false;
        } catch (NoSuchElementException e3) {
            return false;
        }
    }

    @Override
    @Beta
    protected boolean standardRemove(Object obj) {
        try {
            Iterator<Object> iterator = ((SortedSet<Object>) this).tailSet(obj).iterator();
            if (!iterator.hasNext()) {
                return false;
            }
            Object ceiling = iterator.next();
            if (unsafeCompare(ceiling, obj) != 0) {
                return false;
            }
            iterator.remove();
            return true;
        } catch (ClassCastException e) {
            return false;
        } catch (NullPointerException e2) {
            return false;
        }
    }

    @Beta
    protected SortedSet<E> standardSubSet(E fromElement, E toElement) {
        return tailSet(fromElement).headSet(toElement);
    }
}
