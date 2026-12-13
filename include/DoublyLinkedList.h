// 成员5：双向链表
#pragma once
#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

namespace weekend {
// 索引从零开始。节点由本链表独占，禁止浅拷贝。
template<class T>
class DoublyLinkedList {
    struct Node {
        T value;
        Node* prev = nullptr;
        Node* next = nullptr;
        explicit Node(T item) : value(std::move(item)) {}
    };
    Node* head = nullptr;
    Node* tail = nullptr;
    std::size_t count = 0;

    Node* locate(std::size_t i) const {
        if (i >= count) throw std::out_of_range("链表下标越界");
        if (i < count/2) {
            Node* p = head;
            for (std::size_t j=0; j<i; ++j) p=p->next;
            return p;
        }
        Node* p = tail;
        for (std::size_t j=count-1; j>i; --j) p=p->prev;
        return p;
    }
    // 从链中摘下节点，不释放它，移动时即可复用。
    void detach(Node* p) noexcept {
        if (p->prev) p->prev->next=p->next; else head=p->next;
        if (p->next) p->next->prev=p->prev; else tail=p->prev;
        --count;
    }
    void linkBefore(Node* pos, Node* p) noexcept {
        p->next=pos;
        p->prev=pos ? pos->prev : tail;
        if (p->prev) p->prev->next=p; else head=p;
        if (pos) pos->prev=p; else tail=p;
        ++count;
    }
public:
    DoublyLinkedList() = default;
    DoublyLinkedList(const DoublyLinkedList&) = delete;
    DoublyLinkedList& operator=(const DoublyLinkedList&) = delete;
    ~DoublyLinkedList() { clear(); }
    void swap(DoublyLinkedList& other) noexcept {
        std::swap(head,other.head);
        std::swap(tail,other.tail);
        std::swap(count,other.count);
    }
    bool empty() const noexcept { return count==0; }
    std::size_t size() const noexcept { return count; }
    const T& at(std::size_t i) const { return locate(i)->value; }
    void insert(std::size_t i,T item) {
        Node* pos = i==count ? nullptr : locate(i);
        linkBefore(pos,new Node(std::move(item)));
    }
    void pushBack(T item) { insert(count,std::move(item)); }
    void erase(std::size_t i) {
        Node* p=locate(i);
        detach(p);
        delete p;
    }
    // to 是移动之后的最终下标。
    void move(std::size_t from, std::size_t to) {
        if (to>=count) throw std::out_of_range("目标下标越界");
        Node* p=locate(from);
        if (from==to) return;
        detach(p);
        linkBefore(to==count ? nullptr : locate(to),p);
    }
    template<class Predicate>
    std::size_t find(Predicate match) const {
        std::size_t i=0;
        for (const Node* p=head; p; p=p->next,++i)
            if (match(p->value)) return i;
        return count;
    }
    std::vector<T> toVector(bool reverse=false) const {
        std::vector<T> v;
        v.reserve(count);
        for (const Node* p=reverse ? tail : head; p; p=reverse ? p->prev : p->next)
            v.push_back(p->value);
        return v;
    }
    void clear() noexcept {
        while (head) {
            Node* p=head;
            head=head->next;
            delete p;
        }
        tail=nullptr;
        count=0;
    }
};
} // namespace weekend
