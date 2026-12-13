// 成员5：链栈
#pragma once
#include <stdexcept>
#include <utility>
#include <cstddef>
namespace weekend {
// 栈顶就是链表头，入栈出栈只需更改头指针。
template<class T>
class LinkedStack {
    struct Node {
        T value;
        Node* next;
        Node(T&& v,Node* p) : value(std::move(v)),next(p) {}
    };
    Node* head=nullptr;
    std::size_t count=0;
public:
    LinkedStack()=default;
    LinkedStack(const LinkedStack&)=delete;
    LinkedStack& operator=(const LinkedStack&)=delete;
    ~LinkedStack() { clear(); }
    bool empty() const noexcept { return !head; }
    std::size_t size() const noexcept { return count; }
    void push(T value) {
        head=new Node(std::move(value),head);
        ++count;
    }
    const T& top() const {
        if (!head) throw std::out_of_range("栈为空");
        return head->value;
    }
    void pop() {
        if (!head) throw std::out_of_range("栈为空");
        Node* p=head;
        head=head->next;
        delete p;
        --count;
    }
    void clear() noexcept { while (head) pop(); }
};
} // namespace weekend
