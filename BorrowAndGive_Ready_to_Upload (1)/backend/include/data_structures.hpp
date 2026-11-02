#pragma once
#include <string>
#include <vector>
#include <functional>
#include <utility>

// Manual singly linked list.
template<class T> class LinkedList {
    struct Node { T value; Node* next; Node(const T& v):value(v),next(nullptr){} };
    Node* head=nullptr;
public:
    ~LinkedList(){clear();}
    void clear(){while(head){Node*n=head;head=head->next;delete n;}}
    void pushFront(const T& v){Node*n=new Node(v);n->next=head;head=n;}
    template<class F> void each(F f){for(Node*n=head;n;n=n->next)f(n->value);}
};

// Manual hash table using separate chaining.
class ItemHashTable {
    struct Node{std::string key;Node*next;Node(std::string k):key(std::move(k)),next(nullptr){}};
    static constexpr int N=101; Node* buckets[N]{};
    unsigned hash(const std::string&s)const{unsigned h=0;for(unsigned char c:s)h=(h*31+c)%N;return h;}
public:
    ~ItemHashTable(){clear();}
    void clear(){for(auto&b:buckets)while(b){Node*n=b;b=b->next;delete n;}}
    void insert(const std::string&k){erase(k);unsigned i=hash(k);Node*n=new Node(k);n->next=buckets[i];buckets[i]=n;}
    bool contains(const std::string&k)const{for(Node*n=buckets[hash(k)];n;n=n->next)if(n->key==k)return true;return false;}
    void erase(const std::string&k){unsigned i=hash(k);Node*c=buckets[i],*p=nullptr;while(c){if(c->key==k){if(p)p->next=c->next;else buckets[i]=c->next;delete c;return;}p=c;c=c->next;}}
};

// Manual FIFO linked queue.
template<class T> class LinkedQueue {
    struct Node{T value;Node*next;Node(const T&v):value(v),next(nullptr){}};
    Node *front=nullptr,*rear=nullptr;
public:
    ~LinkedQueue(){while(front){Node*n=front;front=front->next;delete n;}}
    bool empty()const{return !front;}
    void enqueue(const T&v){Node*n=new Node(v);if(rear)rear->next=n;else front=n;rear=n;}
    bool dequeue(T&v){if(!front)return false;Node*n=front;v=n->value;front=front->next;if(!front)rear=nullptr;delete n;return true;}
};

// Manual fixed-capacity LIFO stack.
template<class T,int N> class ArrayStack {
    T a[N];int top=-1;
public:
    bool push(const T&v){if(top==N-1)return false;a[++top]=v;return true;}
    bool pop(T&v){if(top<0)return false;v=a[top--];return true;}
};

// Manual BST for paid listing price order.
class PriceBST {
    struct Node{double price;std::string id;Node*l=nullptr,*r=nullptr;Node(double p,std::string s):price(p),id(std::move(s)){}};
    Node*root=nullptr;
    void add(Node*&n,double p,const std::string&id){if(!n)n=new Node(p,id);else if(p<n->price||(p==n->price&&id<n->id))add(n->l,p,id);else add(n->r,p,id);}
    void walk(Node*n,std::vector<std::string>&out)const{if(!n)return;walk(n->l,out);out.push_back(n->id);walk(n->r,out);}
    void destroy(Node*n){if(n){destroy(n->l);destroy(n->r);delete n;}}
public:
    ~PriceBST(){destroy(root);}
    void insert(double p,const std::string&id){add(root,p,id);}
    std::vector<std::string> ascendingIds()const{std::vector<std::string>v;walk(root,v);return v;}
};

// Merge sort for a list of item prices (manual algorithm).
template<class T,class Less> void mergeSort(std::vector<T>&a,Less less){
    if(a.size()<2)return;std::vector<T>tmp(a.size());
    std::function<void(int,int)>go=[&](int l,int r){if(r-l<2)return;int m=(l+r)/2;go(l,m);go(m,r);int i=l,j=m,k=l;while(i<m&&j<r)tmp[k++]=less(a[j],a[i])?a[j++]:a[i++];while(i<m)tmp[k++]=a[i++];while(j<r)tmp[k++]=a[j++];for(k=l;k<r;k++)a[k]=tmp[k];};
    go(0,(int)a.size());
}
