package com.google.common.collect;

import com.google.common.annotations.GwtCompatible;
import com.google.common.annotations.GwtIncompatible;
import com.google.common.base.Objects;
import com.google.common.base.Preconditions;
import java.io.IOException;
import java.io.ObjectInputStream;
import java.io.ObjectOutputStream;
import java.io.Serializable;
import java.util.AbstractSequentialList;
import java.util.Collection;
import java.util.Collections;
import java.util.ConcurrentModificationException;
import java.util.HashMap;
import java.util.Iterator;
import java.util.List;
import java.util.ListIterator;
import java.util.Map;
import java.util.NoSuchElementException;
import java.util.Set;

@GwtCompatible(emulated = true, serializable = true)
public class LinkedListMultimap<K, V> implements ListMultimap<K, V>, Serializable {

    @GwtIncompatible("java serialization not supported")
    private static final long serialVersionUID = 0;
    private transient List<Map.Entry<K, V>> entries;
    private transient Node<K, V> head;
    private transient Set<K> keySet;
    private transient Map<K, KeyList<K, V>> keyToKeyList;
    private transient Multiset<K> keys;
    private transient Map<K, Collection<V>> map;
    private transient int modCount;
    private transient int size;
    private transient Node<K, V> tail;
    private transient List<V> valuesList;

    private static final class Node<K, V> {
        final K key;
        Node<K, V> next;
        Node<K, V> nextSibling;
        Node<K, V> previous;
        Node<K, V> previousSibling;
        V value;

        Node(K key, V value) {
            this.key = key;
            this.value = value;
        }

        public String toString() {
            return this.key + "=" + this.value;
        }
    }

    private static class KeyList<K, V> {
        int count;
        Node<K, V> head;
        Node<K, V> tail;

        KeyList(Node<K, V> firstNode) {
            this.head = firstNode;
            this.tail = firstNode;
            firstNode.previousSibling = null;
            firstNode.nextSibling = null;
            this.count = 1;
        }
    }

    public static <K, V> LinkedListMultimap<K, V> create() {
        return new LinkedListMultimap<>();
    }

    public static <K, V> LinkedListMultimap<K, V> create(int expectedKeys) {
        return new LinkedListMultimap<>(expectedKeys);
    }

    public static <K, V> LinkedListMultimap<K, V> create(Multimap<? extends K, ? extends V> multimap) {
        return new LinkedListMultimap<>(multimap);
    }

    LinkedListMultimap() {
        this.keyToKeyList = Maps.newHashMap();
    }

    private LinkedListMultimap(int expectedKeys) {
        this.keyToKeyList = new HashMap(expectedKeys);
    }

    private LinkedListMultimap(Multimap<? extends K, ? extends V> multimap) {
        this(multimap.keySet().size());
        putAll(multimap);
    }

    private Node<K, V> addNode(K key, V value, Node<K, V> nextSibling) {
        Node<K, V> node = new Node<>(key, value);
        if (this.head == null) {
            this.tail = node;
            this.head = node;
            this.keyToKeyList.put(key, new KeyList<>(node));
            this.modCount++;
        } else if (nextSibling == null) {
            this.tail.next = node;
            node.previous = this.tail;
            this.tail = node;
            KeyList<K, V> keyList = this.keyToKeyList.get(key);
            if (keyList == null) {
                this.keyToKeyList.put(key, new KeyList<>(node));
                this.modCount++;
            } else {
                keyList.count++;
                Node<K, V> keyTail = keyList.tail;
                keyTail.nextSibling = node;
                node.previousSibling = keyTail;
                keyList.tail = node;
            }
        } else {
            this.keyToKeyList.get(key).count++;
            node.previous = nextSibling.previous;
            node.previousSibling = nextSibling.previousSibling;
            node.next = nextSibling;
            node.nextSibling = nextSibling;
            if (nextSibling.previousSibling == null) {
                this.keyToKeyList.get(key).head = node;
            } else {
                nextSibling.previousSibling.nextSibling = node;
            }
            if (nextSibling.previous == null) {
                this.head = node;
            } else {
                nextSibling.previous.next = node;
            }
            nextSibling.previous = node;
            nextSibling.previousSibling = node;
        }
        this.size++;
        return node;
    }

    private void removeNode(Node<K, V> node) {
        if (node.previous != null) {
            node.previous.next = node.next;
        } else {
            this.head = node.next;
        }
        if (node.next != null) {
            node.next.previous = node.previous;
        } else {
            this.tail = node.previous;
        }
        if (node.previousSibling == null && node.nextSibling == null) {
            this.keyToKeyList.remove(node.key).count = 0;
            this.modCount++;
        } else {
            KeyList<K, V> keyList = this.keyToKeyList.get(node.key);
            keyList.count--;
            if (node.previousSibling == null) {
                keyList.head = node.nextSibling;
            } else {
                node.previousSibling.nextSibling = node.nextSibling;
            }
            if (node.nextSibling == null) {
                keyList.tail = node.previousSibling;
            } else {
                node.nextSibling.previousSibling = node.previousSibling;
            }
        }
        this.size--;
    }

    private void removeAllNodes(Object key) {
        Iterator<V> i = new ValueForKeyIterator(key);
        while (i.hasNext()) {
            i.next();
            i.remove();
        }
    }

    private static void checkElement(Object node) {
        if (node == null) {
            throw new NoSuchElementException();
        }
    }

    private class NodeIterator implements ListIterator<Node<K, V>> {
        Node<K, V> current;
        int expectedModCount;
        Node<K, V> next;
        int nextIndex;
        Node<K, V> previous;

        NodeIterator() {
            this.expectedModCount = LinkedListMultimap.this.modCount;
            this.next = LinkedListMultimap.this.head;
        }

        NodeIterator(int index) {
            this.expectedModCount = LinkedListMultimap.this.modCount;
            int size = LinkedListMultimap.this.size();
            Preconditions.checkPositionIndex(index, size);
            if (index >= size / 2) {
                this.previous = LinkedListMultimap.this.tail;
                this.nextIndex = size;
                while (true) {
                    int index2 = index;
                    index = index2 + 1;
                    if (index2 >= size) {
                        break;
                    } else {
                        previous();
                    }
                }
            } else {
                this.next = LinkedListMultimap.this.head;
                while (true) {
                    int index3 = index;
                    index = index3 - 1;
                    if (index3 <= 0) {
                        break;
                    } else {
                        next();
                    }
                }
            }
            this.current = null;
        }

        private void checkForConcurrentModification() {
            if (LinkedListMultimap.this.modCount != this.expectedModCount) {
                throw new ConcurrentModificationException();
            }
        }

        @Override
        public boolean hasNext() {
            checkForConcurrentModification();
            return this.next != null;
        }

        @Override
        public Node<K, V> next() {
            checkForConcurrentModification();
            LinkedListMultimap.checkElement(this.next);
            Node<K, V> node = this.next;
            this.current = node;
            this.previous = node;
            this.next = this.next.next;
            this.nextIndex++;
            return this.current;
        }

        @Override
        public void remove() {
            checkForConcurrentModification();
            Preconditions.checkState(this.current != null);
            if (this.current != this.next) {
                this.previous = this.current.previous;
                this.nextIndex--;
            } else {
                this.next = this.current.next;
            }
            LinkedListMultimap.this.removeNode(this.current);
            this.current = null;
            this.expectedModCount = LinkedListMultimap.this.modCount;
        }

        @Override
        public boolean hasPrevious() {
            checkForConcurrentModification();
            return this.previous != null;
        }

        @Override
        public Node<K, V> previous() {
            checkForConcurrentModification();
            LinkedListMultimap.checkElement(this.previous);
            Node<K, V> node = this.previous;
            this.current = node;
            this.next = node;
            this.previous = this.previous.previous;
            this.nextIndex--;
            return this.current;
        }

        @Override
        public int nextIndex() {
            return this.nextIndex;
        }

        @Override
        public int previousIndex() {
            return this.nextIndex - 1;
        }

        @Override
        public void set(Node<K, V> e) {
            throw new UnsupportedOperationException();
        }

        @Override
        public void add(Node<K, V> e) {
            throw new UnsupportedOperationException();
        }

        void setValue(V value) {
            Preconditions.checkState(this.current != null);
            this.current.value = value;
        }
    }

    private class DistinctKeyIterator implements Iterator<K> {
        Node<K, V> current;
        int expectedModCount;
        Node<K, V> next;
        final Set<K> seenKeys;

        private DistinctKeyIterator() {
            this.seenKeys = Sets.newHashSetWithExpectedSize(LinkedListMultimap.this.keySet().size());
            this.next = LinkedListMultimap.this.head;
            this.expectedModCount = LinkedListMultimap.this.modCount;
        }

        private void checkForConcurrentModification() {
            if (LinkedListMultimap.this.modCount != this.expectedModCount) {
                throw new ConcurrentModificationException();
            }
        }

        @Override
        public boolean hasNext() {
            checkForConcurrentModification();
            return this.next != null;
        }

        @Override
        public K next() {
            checkForConcurrentModification();
            LinkedListMultimap.checkElement(this.next);
            this.current = this.next;
            this.seenKeys.add(this.current.key);
            do {
                this.next = this.next.next;
                if (this.next == null) {
                    break;
                }
            } while (!this.seenKeys.add(this.next.key));
            return this.current.key;
        }

        @Override
        public void remove() {
            checkForConcurrentModification();
            Preconditions.checkState(this.current != null);
            LinkedListMultimap.this.removeAllNodes(this.current.key);
            this.current = null;
            this.expectedModCount = LinkedListMultimap.this.modCount;
        }
    }

    private class ValueForKeyIterator implements ListIterator<V> {
        Node<K, V> current;
        final Object key;
        Node<K, V> next;
        int nextIndex;
        Node<K, V> previous;

        ValueForKeyIterator(Object key) {
            this.key = key;
            KeyList<K, V> keyList = (KeyList) LinkedListMultimap.this.keyToKeyList.get(key);
            this.next = keyList == null ? null : keyList.head;
        }

        public ValueForKeyIterator(Object key, int index) {
            KeyList<K, V> keyList = (KeyList) LinkedListMultimap.this.keyToKeyList.get(key);
            int size = keyList == null ? 0 : keyList.count;
            Preconditions.checkPositionIndex(index, size);
            if (index >= size / 2) {
                this.previous = keyList == null ? null : keyList.tail;
                this.nextIndex = size;
                while (true) {
                    int index2 = index;
                    index = index2 + 1;
                    if (index2 >= size) {
                        break;
                    } else {
                        previous();
                    }
                }
            } else {
                this.next = keyList == null ? null : keyList.head;
                while (true) {
                    int index3 = index;
                    index = index3 - 1;
                    if (index3 <= 0) {
                        break;
                    } else {
                        next();
                    }
                }
            }
            this.key = key;
            this.current = null;
        }

        @Override
        public boolean hasNext() {
            return this.next != null;
        }

        @Override
        public V next() {
            LinkedListMultimap.checkElement(this.next);
            Node<K, V> node = this.next;
            this.current = node;
            this.previous = node;
            this.next = this.next.nextSibling;
            this.nextIndex++;
            return this.current.value;
        }

        @Override
        public boolean hasPrevious() {
            return this.previous != null;
        }

        @Override
        public V previous() {
            LinkedListMultimap.checkElement(this.previous);
            Node<K, V> node = this.previous;
            this.current = node;
            this.next = node;
            this.previous = this.previous.previousSibling;
            this.nextIndex--;
            return this.current.value;
        }

        @Override
        public int nextIndex() {
            return this.nextIndex;
        }

        @Override
        public int previousIndex() {
            return this.nextIndex - 1;
        }

        @Override
        public void remove() {
            Preconditions.checkState(this.current != null);
            if (this.current != this.next) {
                this.previous = this.current.previousSibling;
                this.nextIndex--;
            } else {
                this.next = this.current.nextSibling;
            }
            LinkedListMultimap.this.removeNode(this.current);
            this.current = null;
        }

        @Override
        public void set(V value) {
            Preconditions.checkState(this.current != null);
            this.current.value = value;
        }

        @Override
        public void add(V value) {
            this.previous = LinkedListMultimap.this.addNode((K) this.key, value, this.next);
            this.nextIndex++;
            this.current = null;
        }
    }

    @Override
    public int size() {
        return this.size;
    }

    @Override
    public boolean isEmpty() {
        return this.head == null;
    }

    @Override
    public boolean containsKey(Object key) {
        return this.keyToKeyList.containsKey(key);
    }

    @Override
    public boolean containsValue(Object value) {
        Iterator<Node<K, V>> i = new NodeIterator();
        while (i.hasNext()) {
            if (Objects.equal(i.next().value, value)) {
                return true;
            }
        }
        return false;
    }

    @Override
    public boolean containsEntry(Object key, Object value) {
        Iterator<V> i = new ValueForKeyIterator(key);
        while (i.hasNext()) {
            if (Objects.equal(i.next(), value)) {
                return true;
            }
        }
        return false;
    }

    @Override
    public boolean put(K key, V value) {
        addNode(key, value, null);
        return true;
    }

    @Override
    public boolean remove(Object key, Object value) {
        Iterator<V> values = new ValueForKeyIterator(key);
        while (values.hasNext()) {
            if (Objects.equal(values.next(), value)) {
                values.remove();
                return true;
            }
        }
        return false;
    }

    @Override
    public boolean putAll(K key, Iterable<? extends V> values) {
        boolean changed = false;
        for (V value : values) {
            changed |= put(key, value);
        }
        return changed;
    }

    @Override
    public boolean putAll(Multimap<? extends K, ? extends V> multimap) {
        boolean changed = false;
        for (Map.Entry<? extends K, ? extends V> entry : multimap.entries()) {
            changed |= put(entry.getKey(), entry.getValue());
        }
        return changed;
    }

    @Override
    public List<V> replaceValues(K key, Iterable<? extends V> values) {
        List<V> oldValues = getCopy(key);
        ListIterator<V> keyValues = new ValueForKeyIterator(key);
        Iterator<? extends V> newValues = values.iterator();
        while (keyValues.hasNext() && newValues.hasNext()) {
            keyValues.next();
            keyValues.set(newValues.next());
        }
        while (keyValues.hasNext()) {
            keyValues.next();
            keyValues.remove();
        }
        while (newValues.hasNext()) {
            keyValues.add(newValues.next());
        }
        return oldValues;
    }

    private List<V> getCopy(Object key) {
        return Collections.unmodifiableList(Lists.newArrayList(new ValueForKeyIterator(key)));
    }

    @Override
    public List<V> removeAll(Object key) {
        List<V> oldValues = getCopy(key);
        removeAllNodes(key);
        return oldValues;
    }

    @Override
    public void clear() {
        this.head = null;
        this.tail = null;
        this.keyToKeyList.clear();
        this.size = 0;
        this.modCount++;
    }

    @Override
    public List<V> get(final K key) {
        return new AbstractSequentialList<V>() {
            @Override
            public int size() {
                KeyList<K, V> keyList = (KeyList) LinkedListMultimap.this.keyToKeyList.get(key);
                if (keyList == null) {
                    return 0;
                }
                return keyList.count;
            }

            @Override
            public ListIterator<V> listIterator(int index) {
                return new ValueForKeyIterator(key, index);
            }

            @Override
            public boolean removeAll(Collection<?> c) {
                return Iterators.removeAll(iterator(), c);
            }

            @Override
            public boolean retainAll(Collection<?> c) {
                return Iterators.retainAll(iterator(), c);
            }
        };
    }

    @Override
    public Set<K> keySet() {
        Set<K> result = this.keySet;
        if (result == null) {
            Set<K> result2 = new Sets.ImprovedAbstractSet<K>() {
                @Override
                public int size() {
                    return LinkedListMultimap.this.keyToKeyList.size();
                }

                @Override
                public Iterator<K> iterator() {
                    return new DistinctKeyIterator();
                }

                @Override
                public boolean contains(Object key) {
                    return LinkedListMultimap.this.containsKey(key);
                }

                @Override
                public boolean remove(Object o) {
                    return !LinkedListMultimap.this.removeAll(o).isEmpty();
                }
            };
            this.keySet = result2;
            return result2;
        }
        return result;
    }

    @Override
    public Multiset<K> keys() {
        Multiset<K> result = this.keys;
        if (result == null) {
            Multiset<K> result2 = new MultisetView();
            this.keys = result2;
            return result2;
        }
        return result;
    }

    private class MultisetView extends AbstractMultiset<K> {
        private MultisetView() {
        }

        @Override
        public int size() {
            return LinkedListMultimap.this.size;
        }

        @Override
        public int count(Object element) {
            KeyList<K, V> keyList = (KeyList) LinkedListMultimap.this.keyToKeyList.get(element);
            if (keyList == null) {
                return 0;
            }
            return keyList.count;
        }

        @Override
        Iterator<Multiset.Entry<K>> entryIterator() {
            return new TransformedIterator<K, Multiset.Entry<K>>(new DistinctKeyIterator()) {
                @Override
                Multiset.Entry<K> transform(final K key) {
                    return new Multisets.AbstractEntry<K>() {
                        @Override
                        public K getElement() {
                            return (K) key;
                        }

                        @Override
                        public int getCount() {
                            return ((KeyList) LinkedListMultimap.this.keyToKeyList.get(key)).count;
                        }
                    };
                }
            };
        }

        @Override
        int distinctElements() {
            return elementSet().size();
        }

        @Override
        public Iterator<K> iterator() {
            return new TransformedIterator<Node<K, V>, K>(new NodeIterator()) {
                @Override
                K transform(Node<K, V> node) {
                    return node.key;
                }
            };
        }

        @Override
        public int remove(Object key, int occurrences) {
            Preconditions.checkArgument(occurrences >= 0);
            int oldCount = count(key);
            Iterator<V> values = new ValueForKeyIterator(key);
            while (true) {
                int occurrences2 = occurrences;
                occurrences = occurrences2 - 1;
                if (occurrences2 <= 0 || !values.hasNext()) {
                    break;
                }
                values.next();
                values.remove();
            }
            return oldCount;
        }

        @Override
        public Set<K> elementSet() {
            return LinkedListMultimap.this.keySet();
        }
    }

    @Override
    public List<V> values() {
        List<V> result = this.valuesList;
        if (result == null) {
            List<V> result2 = new AbstractSequentialList<V>() {
                @Override
                public int size() {
                    return LinkedListMultimap.this.size;
                }

                @Override
                public ListIterator<V> listIterator(int index) {
                    final LinkedListMultimap<K, V>.NodeIterator nodes = new NodeIterator(index);
                    return new TransformedListIterator<Node<K, V>, V>(nodes) {
                        @Override
                        V transform(Node<K, V> node) {
                            return node.value;
                        }

                        @Override
                        public void set(V value) {
                            nodes.setValue(value);
                        }
                    };
                }
            };
            this.valuesList = result2;
            return result2;
        }
        return result;
    }

    private static <K, V> Map.Entry<K, V> createEntry(final Node<K, V> node) {
        return new AbstractMapEntry<K, V>() {
            @Override
            public K getKey() {
                return node.key;
            }

            @Override
            public V getValue() {
                return node.value;
            }

            @Override
            public V setValue(V value) {
                V oldValue = node.value;
                node.value = value;
                return oldValue;
            }
        };
    }

    @Override
    public List<Map.Entry<K, V>> entries() {
        List<Map.Entry<K, V>> result = this.entries;
        if (result == null) {
            List<Map.Entry<K, V>> result2 = new AbstractSequentialList<Map.Entry<K, V>>() {
                @Override
                public int size() {
                    return LinkedListMultimap.this.size;
                }

                @Override
                public ListIterator<Map.Entry<K, V>> listIterator(int index) {
                    return new TransformedListIterator<Node<K, V>, Map.Entry<K, V>>(new NodeIterator(index)) {
                        @Override
                        Map.Entry<K, V> transform(Node<K, V> node) {
                            return LinkedListMultimap.createEntry(node);
                        }
                    };
                }
            };
            this.entries = result2;
            return result2;
        }
        return result;
    }

    @Override
    public Map<K, Collection<V>> asMap() {
        Map<K, Collection<V>> result = this.map;
        if (result == null) {
            Map<K, Collection<V>> result2 = new Multimaps.AsMap<K, V>() {
                @Override
                public int size() {
                    return LinkedListMultimap.this.keyToKeyList.size();
                }

                @Override
                Multimap<K, V> multimap() {
                    return LinkedListMultimap.this;
                }

                @Override
                Iterator<Map.Entry<K, Collection<V>>> entryIterator() {
                    return new TransformedIterator<K, Map.Entry<K, Collection<V>>>(new DistinctKeyIterator()) {
                        @Override
                        Map.Entry<K, Collection<V>> transform(final K key) {
                            return new AbstractMapEntry<K, Collection<V>>() {
                                @Override
                                public K getKey() {
                                    return (K) key;
                                }

                                @Override
                                public Collection<V> getValue() {
                                    return LinkedListMultimap.this.get(key);
                                }
                            };
                        }
                    };
                }

            };
            this.map = result2;
            return result2;
        }
        return result;
    }


    @Override
    public boolean equals(Object other) {
        if (other == this) {
            return true;
        }
        if (other instanceof Multimap) {
            Multimap<?, ?> that = (Multimap) other;
            return asMap().equals(that.asMap());
        }
        return false;
    }

    @Override
    public int hashCode() {
        return asMap().hashCode();
    }

    public String toString() {
        return asMap().toString();
    }

    @GwtIncompatible("java.io.ObjectOutputStream")
    private void writeObject(ObjectOutputStream stream) throws IOException {
        stream.defaultWriteObject();
        stream.writeInt(size());
        for (Map.Entry<K, V> entry : entries()) {
            stream.writeObject(entry.getKey());
            stream.writeObject(entry.getValue());
        }
    }

    @GwtIncompatible("java.io.ObjectInputStream")
    private void readObject(ObjectInputStream stream) throws ClassNotFoundException, IOException {
        stream.defaultReadObject();
        this.keyToKeyList = Maps.newLinkedHashMap();
        int size = stream.readInt();
        for (int i = 0; i < size; i++) {
            put((K) stream.readObject(), (V) stream.readObject());
        }
    }
}
