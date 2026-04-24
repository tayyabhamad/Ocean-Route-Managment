#pragma once
#include <iostream>
#include <stdexcept>
#include <initializer_list>

using namespace std;

// ==========================================
// NODES
// ==========================================
template <typename T>
struct Node
{
    T data;
    Node* next;
    Node(T val) : data(val), next(nullptr) {}
};

template <typename T>
struct DNode
{
    T data;
    DNode* next;
    DNode* prev;
    DNode(T val) : data(val), next(nullptr), prev(nullptr) {}
};

// ==========================================
// VECTOR (MOVED TO TOP - CRITICAL FIX)
// ==========================================
template <typename T>
class Vector
{
    T* arr;
    int currentSize;
    int capacity;

    void resize(int newCapacity)
    {
        T* newArr = new T[newCapacity];
        for (int i = 0; i < currentSize; i++)
            newArr[i] = move(arr[i]);
        delete[] arr;
        arr = newArr;
        capacity = newCapacity;
    }

public:
    using value_type = T;
    using size_type = size_t;
    using difference_type = ptrdiff_t;
    using reference = T&;
    using const_reference = const T&;
    using iterator = T*;
    using const_iterator = const T*;

    Vector() {
        capacity = 2;
        currentSize = 0;
        arr = new T[capacity];
    }

    Vector(initializer_list<T> list) {
        capacity = list.size();
        currentSize = list.size();
        arr = new T[capacity];
        int i = 0;
        for (auto element : list) arr[i++] = element;
    }

    // Deep Copy Constructor
    Vector(const Vector& other) {
        capacity = other.capacity;
        currentSize = other.currentSize;
        arr = new T[capacity];
        for (int i = 0; i < currentSize; i++) arr[i] = other.arr[i];
    }

    Vector(Vector&& other) noexcept {
        capacity = other.capacity;
        currentSize = other.currentSize;
        arr = other.arr;
        other.arr = nullptr;
        other.currentSize = 0;
        other.capacity = 0;
    }

    Vector& operator=(const Vector& other) {
        if (this != &other) {
            delete[] arr;
            capacity = other.capacity;
            currentSize = other.currentSize;
            arr = new T[capacity];
            for (int i = 0; i < currentSize; i++) arr[i] = other.arr[i];
        }
        return *this;
    }

    Vector& operator=(Vector&& other) noexcept {
        if (this != &other) {
            delete[] arr;
            arr = other.arr;
            currentSize = other.currentSize;
            capacity = other.capacity;
            other.arr = nullptr;
            other.currentSize = 0;
            other.capacity = 0;
        }
        return *this;
    }

    // Comparison Operators (Fixes binary '!=' error)
    bool operator==(const Vector& other) const {
        if (currentSize != other.currentSize) return false;
        for (int i = 0; i < currentSize; i++) {
            if (arr[i] != other.arr[i]) return false;
        }
        return true;
    }

    bool operator!=(const Vector& other) const { return !(*this == other); }

    ~Vector() { delete[] arr; }
    // Add this inside public: of class Vector
    void erase(int index)
    {
        if (index < 0 || index >= currentSize)
            throw out_of_range("Index error");
        for (int i = index; i < currentSize - 1; i++)
            arr[i] = arr[i + 1];
        currentSize--;
    }
    // Accessors
    T* begin() { return arr; }
    T* end() { return arr + currentSize; }
    const T* begin() const { return arr; }
    const T* end() const { return arr + currentSize; }
    T& front() { return arr[0]; }
    T& back() { return arr[currentSize - 1]; }
    const T& front() const { return arr[0]; }
    const T& back() const { return arr[currentSize - 1]; }

    void push_back(T val) {
        if (currentSize == capacity) resize(capacity * 2);
        arr[currentSize++] = val;
    }

    void pop_back() {
        if (currentSize > 0) currentSize--;
    }

    T& operator[](int index) { return arr[index]; }
    const T& operator[](int index) const { return arr[index]; }

    void clear() { currentSize = 0; }
    int size() const { return currentSize; }
    bool empty() const { return currentSize == 0; }
};

// ==========================================
// LINKED LIST (Singly)
// ==========================================
template <typename T>
class LinkedList
{
    Node<T>* head;
    Node<T>* tail;
    int count;

public:
    LinkedList() : head(nullptr), tail(nullptr), count(0) {}

    // Deep Copy
    LinkedList(const LinkedList& other) : head(nullptr), tail(nullptr), count(0) {
        Node<T>* curr = other.head;
        while (curr) {
            push_back(curr->data);
            curr = curr->next;
        }
    }

    LinkedList& operator=(const LinkedList& other) {
        if (this != &other) {
            clear();
            Node<T>* curr = other.head;
            while (curr) {
                push_back(curr->data);
                curr = curr->next;
            }
        }
        return *this;
    }

    ~LinkedList() { clear(); }

    void push_front(T val)
    {
        Node<T>* newNode = new Node<T>(val);
        if (!head) { head = tail = newNode; }
        else { newNode->next = head; head = newNode; }
        count++;
    }

    void push_back(T val)
    {
        Node<T>* newNode = new Node<T>(val);
        if (!head) { head = tail = newNode; }
        else { tail->next = newNode; tail = newNode; }
        count++;
    }

    void insert_at(int index, T val)
    {
        if (index < 0 || index > count) throw out_of_range("Index out of bounds");
        if (index == 0) return push_front(val);
        if (index == count) return push_back(val);

        Node<T>* newNode = new Node<T>(val);
        Node<T>* curr = head;
        for (int i = 0; i < index - 1; i++) curr = curr->next;

        newNode->next = curr->next;
        curr->next = newNode;
        count++;
    }

    void pop_front()
    {
        if (!head) return;
        Node<T>* temp = head;
        head = head->next;
        if (!head) tail = nullptr;
        delete temp;
        count--;
    }

    void pop_back()
    {
        if (!head) return;
        if (head == tail) { delete head; head = tail = nullptr; }
        else {
            Node<T>* curr = head;
            while (curr->next != tail) curr = curr->next;
            delete tail;
            tail = curr;
            tail->next = nullptr;
        }
        count--;
    }

    void remove_at(int index)
    {
        if (index < 0 || index >= count) throw out_of_range("Index out of bounds");
        if (index == 0) return pop_front();
        if (index == count - 1) return pop_back();

        Node<T>* curr = head;
        for (int i = 0; i < index - 1; i++) curr = curr->next;
        Node<T>* toDelete = curr->next;
        curr->next = toDelete->next;
        delete toDelete;
        count--;
    }

    T get(int index)
    {
        if (index < 0 || index >= count) throw out_of_range("Index out of bounds");
        Node<T>* curr = head;
        for (int i = 0; i < index; i++) curr = curr->next;
        return curr->data;
    }

    int size() const { return count; }
    bool is_empty() const { return count == 0; }

    void clear() { while (!is_empty()) pop_front(); }

    bool contains(T val) {
        Node<T>* curr = head;
        while (curr) { if (curr->data == val) return true; curr = curr->next; }
        return false;
    }
};

// ==========================================
// DOUBLY LINKED LIST
// ==========================================
template <typename T>
class DoublyLinkedList
{
    DNode<T>* head;
    DNode<T>* tail;
    int count;

public:
    DoublyLinkedList() : head(nullptr), tail(nullptr), count(0) {}
    ~DoublyLinkedList() { clear(); }

    void push_back(T val) {
        DNode<T>* newNode = new DNode<T>(val);
        if (!head) { head = tail = newNode; }
        else { tail->next = newNode; newNode->prev = tail; tail = newNode; }
        count++;
    }

    void pop_front() {
        if (!head) return;
        DNode<T>* temp = head;
        if (head == tail) { head = tail = nullptr; }
        else { head = head->next; head->prev = nullptr; }
        delete temp;
        count--;
    }

    bool is_empty() const { return count == 0; }
    void clear() { while (!is_empty()) pop_front(); }
};

// ==========================================
// STACK
// ==========================================
template <typename T>
class Stack
{
    Node<T>* topNode;
    int count;

public:
    Stack() : topNode(nullptr), count(0) {}

    // Deep Copy using Vector (Now Vector is defined!)
    Stack(const Stack& other) : topNode(nullptr), count(0) {
        if (!other.topNode) return;
        Node<T>* curr = other.topNode;
        Vector<T> temp;
        while (curr) { temp.push_back(curr->data); curr = curr->next; }
        for (int i = temp.size() - 1; i >= 0; i--) push(temp[i]);
    }

    ~Stack() { clear(); }

    void push(T val) {
        Node<T>* newNode = new Node<T>(val);
        newNode->next = topNode;
        topNode = newNode;
        count++;
    }

    void pop() {
        if (is_empty()) return;
        Node<T>* temp = topNode;
        topNode = topNode->next;
        delete temp;
        count--;
    }

    T top() {
        if (is_empty()) throw runtime_error("Stack is empty");
        return topNode->data;
    }

    bool is_empty() const { return topNode == nullptr; }
    void clear() { while (!is_empty()) pop(); }
};

// ==========================================
// QUEUE
// ==========================================
template <typename T>
class Queue
{
    Node<T>* qFront;
    Node<T>* qRear;
    int count;

public:
    Queue() : qFront(nullptr), qRear(nullptr), count(0) {}

    // Deep Copy
    Queue(const Queue& other) : qFront(nullptr), qRear(nullptr), count(0) {
        Node<T>* curr = other.qFront;
        while (curr) {
            enqueue(curr->data);
            curr = curr->next;
        }
    }

    Queue& operator=(const Queue& other) {
        if (this != &other) {
            clear();
            Node<T>* curr = other.qFront;
            while (curr) {
                enqueue(curr->data);
                curr = curr->next;
            }
        }
        return *this;
    }

    ~Queue() { clear(); }

    void enqueue(T val)
    {
        Node<T>* newNode = new Node<T>(val);
        if (!qRear) { qFront = qRear = newNode; }
        else { qRear->next = newNode; qRear = newNode; }
        count++;
    }

    void dequeue()
    {
        if (is_empty()) return;
        Node<T>* temp = qFront;
        qFront = qFront->next;
        if (!qFront) qRear = nullptr;
        delete temp;
        count--;
    }

    T front() {
        if (is_empty()) throw runtime_error("Queue Empty");
        return qFront->data;
    }

    bool is_empty() const { return qFront == nullptr; }
    int size() const { return count; }
    void clear() { while (!is_empty()) dequeue(); }
};