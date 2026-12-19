package java.util;

/**
 * Array-backed deque for AndroidX {@code OnBackPressedDispatcher}.
 * Resizable circular buffer; null elements are rejected.
 */
public class ArrayDeque<E> extends AbstractCollection<E> {
    private Object[] elements;
    private int head;
    private int tail;

    public ArrayDeque() {
        elements = new Object[8];
    }

    public ArrayDeque(int numElements) {
        int cap = 8;
        while (cap < numElements + 1) {
            cap <<= 1;
        }
        elements = new Object[cap];
    }

    private int mask() {
        return elements.length - 1;
    }

    private void grow() {
        int n = elements.length;
        Object[] next = new Object[n << 1];
        int size = size();
        for (int i = 0; i < size; i++) {
            next[i] = elements[(head + i) & (n - 1)];
        }
        elements = next;
        head = 0;
        tail = size;
    }

    public void addFirst(E e) {
        if (e == null) {
            throw new NullPointerException();
        }
        if (((head - 1) & mask()) == tail) {
            grow();
        }
        head = (head - 1) & mask();
        elements[head] = e;
    }

    public void addLast(E e) {
        if (e == null) {
            throw new NullPointerException();
        }
        elements[tail] = e;
        tail = (tail + 1) & mask();
        if (tail == head) {
            grow();
        }
    }

    public boolean offerFirst(E e) {
        addFirst(e);
        return true;
    }

    public boolean offerLast(E e) {
        addLast(e);
        return true;
    }

    public boolean add(E e) {
        addLast(e);
        return true;
    }

    public boolean offer(E e) {
        return offerLast(e);
    }

    public void push(E e) {
        addFirst(e);
    }

    @SuppressWarnings("unchecked")
    public E removeFirst() {
        E x = (E) elements[head];
        if (x == null) {
            throw new NoSuchElementException();
        }
        elements[head] = null;
        head = (head + 1) & mask();
        return x;
    }

    @SuppressWarnings("unchecked")
    public E removeLast() {
        int t = (tail - 1) & mask();
        E x = (E) elements[t];
        if (x == null) {
            throw new NoSuchElementException();
        }
        elements[t] = null;
        tail = t;
        return x;
    }

    public E pollFirst() {
        if (isEmpty()) {
            return null;
        }
        return removeFirst();
    }

    public E pollLast() {
        if (isEmpty()) {
            return null;
        }
        return removeLast();
    }

    public E poll() {
        return pollFirst();
    }

    public E remove() {
        return removeFirst();
    }

    public E pop() {
        return removeFirst();
    }

    @SuppressWarnings("unchecked")
    public E getFirst() {
        E x = (E) elements[head];
        if (x == null) {
            throw new NoSuchElementException();
        }
        return x;
    }

    @SuppressWarnings("unchecked")
    public E getLast() {
        E x = (E) elements[(tail - 1) & mask()];
        if (x == null) {
            throw new NoSuchElementException();
        }
        return x;
    }

    public E peekFirst() {
        return (E) elements[head];
    }

    public E peekLast() {
        if (isEmpty()) {
            return null;
        }
        return getLast();
    }

    public E peek() {
        return peekFirst();
    }

    public E element() {
        return getFirst();
    }

    public boolean isEmpty() {
        return head == tail;
    }

    public int size() {
        return (tail - head) & mask();
    }

    public void clear() {
        int h = head;
        int t = tail;
        if (h != t) {
            head = tail = 0;
            int i = h;
            int mask = mask();
            do {
                elements[i] = null;
                i = (i + 1) & mask;
            } while (i != t);
        }
    }

    public boolean contains(Object o) {
        if (o == null) {
            return false;
        }
        int mask = mask();
        int i = head;
        Object x;
        while ((x = elements[i]) != null) {
            if (o.equals(x)) {
                return true;
            }
            i = (i + 1) & mask;
        }
        return false;
    }

    public Iterator<E> iterator() {
        return new DeqIterator();
    }

    public Iterator<E> descendingIterator() {
        return new DescendingIterator();
    }

    private class DeqIterator implements Iterator<E> {
        private int cursor = head;
        private int fence = tail;
        private int lastRet = -1;

        public boolean hasNext() {
            return cursor != fence;
        }

        @SuppressWarnings("unchecked")
        public E next() {
            if (cursor == fence) {
                throw new NoSuchElementException();
            }
            E result = (E) elements[cursor];
            lastRet = cursor;
            cursor = (cursor + 1) & mask();
            return result;
        }

        public void remove() {
            if (lastRet < 0) {
                throw new IllegalStateException();
            }
            lastRet = -1;
        }
    }

    private class DescendingIterator implements Iterator<E> {
        private int cursor = tail;
        private int fence = head;
        private int lastRet = -1;

        public boolean hasNext() {
            return cursor != fence;
        }

        @SuppressWarnings("unchecked")
        public E next() {
            if (cursor == fence) {
                throw new NoSuchElementException();
            }
            cursor = (cursor - 1) & mask();
            E result = (E) elements[cursor];
            lastRet = cursor;
            return result;
        }

        public void remove() {
            if (lastRet < 0) {
                throw new IllegalStateException();
            }
            lastRet = -1;
        }
    }
}
