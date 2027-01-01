#ifndef CUSTOM_HEAP_H
#define CUSTOM_HEAP_H
#include <atomic>
#include <type_traits>
#include <memory>
#include <limits>
#include <mutex>
#include <stdexcept>
#include <shared_mutex>
template <typename T>
class heap
{
	template <typename S>
	friend void merge(const heap <S> &,const heap <S> &);
private:
	struct Node
	{
		static constexpr bool local=std::is_arithmetic_v<T>&&sizeof(T)<=sizeof(void*);
		struct local_value
		{
			T value;
			std::atomic <bool> alive{true};
			template <typename... Args>
			explicit local_value(Args &&...args):value(std::forward<Args>(args)...) {}
			T *load(std::memory_order order) {return alive.load(order)?&value:nullptr;}
			T *exchange(std::nullptr_t,std::memory_order order) {return alive.exchange(false,order)?&value:nullptr;}
		};
		struct external_value:std::atomic<T*>
		{
			template <typename... Args>
			explicit external_value(Args &&...args):std::atomic<T*>(new T(std::forward<Args>(args)...)) {}
		};
		static void dispose(T *p)
		{
			if constexpr(local) std::destroy_at(p);
			else delete p;
		}
		std::size_t degree;
		std::atomic <std::size_t> monitor;
		std::conditional_t<local,local_value,external_value> Vptr;
		Node *father,*pre,*nxt,*son;
		template <typename... Args>
		Node(std::size_t _degree,Node *_father,Node *_pre,Args &&...args):degree(_degree),monitor(1),
			Vptr(std::forward<Args>(args)...),father(_father),pre(_pre),nxt(),son() {}
	};
	static void release(Node *cur)
	{
		Node::dispose(cur->Vptr.exchange(nullptr,std::memory_order_acq_rel));
		if(cur->son) release(cur->son);
		if(cur->nxt) release(cur->nxt);
		if(cur->monitor.fetch_sub(1,std::memory_order_acq_rel)==1) delete cur;
	}
	// 迭代器只保留归属标记，不延长堆或元素的生命周期。
	struct membership
	{
		std::atomic <std::shared_ptr<membership>> parent;
	};
	struct control_block
	{
		std::size_t size,rank=0;
		std::shared_ptr <membership> group=std::make_shared<membership>();
		std::shared_ptr <control_block> ancestor;
		Node *root;
		std::shared_mutex sync;
		control_block():size(),ancestor(),root() {}
		~control_block() {if(root) release(root);}
	};
	static Node *create(Node *cur,Node *pre,Node *parent)
	{
		if(!cur) return nullptr;
		Node *neo=new Node(cur->degree,parent,pre,*cur->Vptr.load(std::memory_order_acquire));
		try
		{
			if(cur->nxt) neo->nxt=create(cur->nxt,neo,parent);
			if(cur->son) neo->son=create(cur->son,nullptr,neo);
		}
		catch(...) {release(neo);throw;}
		return neo;
	}
	template <typename Lock>
	static auto acquire(std::shared_ptr <control_block> cur)
	{
		while(true)
		{
			Lock lock(cur->sync);
			if(!cur->ancestor) return std::make_pair(cur,std::move(lock));
			auto parent=cur->ancestor;
			lock.unlock();
			cur=std::move(parent);
		}
	}
	static Node *minimum(Node *cur)
	{
		if(!cur) return nullptr;
		T *p=cur->Vptr.load(std::memory_order_acquire);
		for(Node *i=cur->nxt;i;i=i->nxt)
		{
			T *q=i->Vptr.load(std::memory_order_acquire);
			if(*q<*p) cur=i,p=q;
		}
		return cur;
	}
	// 先模拟进位，所有比较成功后才改写父子和兄弟链接。
	struct plan
	{
		static constexpr int bits=std::numeric_limits<std::size_t>::digits;
		Node *roots[bits],*winner[bits],*loser[bits];
		int count=0,links=0;
		Node *tail=nullptr;
		void prepare(Node *x,Node *y,Node *removed=nullptr)
		{
			Node *child=nullptr,*top=removed;
			if(top)
			{
				while(top->father) child=top,top=top->father;
				y=top->son;
				if(y) while(y->nxt) y=y->nxt;
			}
			Node *carry=nullptr;
			for(std::size_t d=0;x||y||carry;++d)
			{
				if(!removed&&!carry&&(!x||!y)) {tail=x?x:y;break;}
				if(x&&x==top) x=x->nxt;
				Node *a[3];
				int n=0;
				if(carry) a[n++]=carry,carry=nullptr;
				if(y&&y->degree==d) a[n++]=y==child?top:y,y=removed?y->pre:y->nxt;
				if(x&&x->degree==d) a[n++]=x,x=x->nxt;
				if(n&1) roots[count++]=a[0];
				if(n<2) continue;
				Node *p=a[n-2],*q=a[n-1];
				if(!(*p->Vptr.load(std::memory_order_acquire)<*q->Vptr.load(std::memory_order_acquire))) std::swap(p,q);
				winner[links]=carry=p,loser[links++]=q;
			}
		}
		Node *commit()
		{
			for(int i=0;i<links;++i)
			{
				Node *p=winner[i],*q=loser[i];
				q->father=p,q->pre=nullptr,q->nxt=p->son;
				if(p->son) p->son->pre=q;
				p->son=q,++p->degree;
			}
			for(int i=0;i<count;++i)
			{
				Node *p=roots[i];
				p->father=nullptr;
				p->pre=i?roots[i-1]:nullptr;
				p->nxt=i+1<count?roots[i+1]:tail;
			}
			if(tail) tail->pre=count?roots[count-1]:nullptr;
			return count?roots[0]:tail;
		}
	};
	static Node *combine(Node *x,Node *y)
	{
		if(!x) return y;
		if(!y) return x;
		if(x->degree&&!y->degree&&!y->nxt)
		{
			y->nxt=x,x->pre=y;
			return y;
		}
		plan work;
		work.prepare(x,y);
		return work.commit();
	}
	std::atomic <std::shared_ptr<control_block>> state;
public:
	heap():state(std::make_shared<control_block>()) {}
	heap(const heap &rhs) noexcept:state(rhs.state.load()) {}
	heap &operator =(const heap &rhs) noexcept
	{
		if(this!=&rhs) state.store(rhs.state.load());
		return *this;
	}
	struct iterator
	{
		friend heap;
		using iterator_category=void;
		using value_type=const T;
		using difference_type=void;
		using pointer=const T*;
		using reference=const T&;
	private:
		std::atomic <Node*> pos;
		std::shared_ptr <membership> group;
		iterator(Node *_pos,const std::shared_ptr <membership> &owner):pos(_pos),group(owner) {_pos->monitor.fetch_add(1,std::memory_order_relaxed);}
	public:
		iterator():pos() {}
		iterator(const iterator &rhs):group(rhs.group)
		{
			Node *cur=rhs.pos.load(std::memory_order_acquire);
			pos.store(cur,std::memory_order_release);
			if(cur) cur->monitor.fetch_add(1,std::memory_order_relaxed);
		}
		~iterator()
		{
			Node *cur=pos.load(std::memory_order_acquire);
			if(cur&&cur->monitor.fetch_sub(1,std::memory_order_acq_rel)==1) delete cur;
		}
		iterator &operator =(const iterator &rhs)
		{
			Node *neo=rhs.pos.load(std::memory_order_acquire),*cur=pos.exchange(neo,std::memory_order_acq_rel);
			if(cur==neo) return *this;
			group=rhs.group;
			if(cur&&cur->monitor.fetch_sub(1,std::memory_order_acq_rel)==1) delete cur;
			if(neo) neo->monitor.fetch_add(1,std::memory_order_relaxed);
			return *this;
		}
		explicit operator bool() const
		{
			Node *cur=pos.load(std::memory_order_acquire);
			return cur&&cur->Vptr.load(std::memory_order_acquire);
		}
		bool operator !=(const iterator &rhs) const
		{
			Node *x=pos.load(std::memory_order_acquire),*y=rhs.pos.load(std::memory_order_acquire);
			if((!x||!x->Vptr.load(std::memory_order_acquire))&&(!y||!y->Vptr.load(std::memory_order_acquire))) return false;
			return x!=y;
		}
		bool operator ==(const iterator &rhs) const
		{
			Node *x=pos.load(std::memory_order_acquire),*y=rhs.pos.load(std::memory_order_acquire);
			if((!x||!x->Vptr.load(std::memory_order_acquire))&&(!y||!y->Vptr.load(std::memory_order_acquire))) return true;
			return x==y;
		}
		const T *operator ->() const
		{
			Node *cur=pos.load(std::memory_order_acquire);
			if(!cur) throw std::invalid_argument("Cannot dereference an invalid iterator of \"heap\".");
			const T *p=cur->Vptr.load(std::memory_order_acquire);
			if(!p) throw std::invalid_argument("Cannot dereference an invalid iterator of \"heap\".");
			return p;
		}
		const T &operator *() const {return *operator ->();}
	};
	heap <T> operator *() const
	{
		auto [fCB,lock]=acquire<std::shared_lock<std::shared_mutex>>(state.load());
		heap <T> ans;
		ans.state.load()->root=create(fCB->root,nullptr,nullptr);
		ans.state.load()->size=fCB->size;
		return ans;
	}
	std::size_t size() const
	{
		auto [fCB,lock]=acquire<std::shared_lock<std::shared_mutex>>(state.load());
		return fCB->size;
	}
	bool empty() const
	{
		auto [fCB,lock]=acquire<std::shared_lock<std::shared_mutex>>(state.load());
		return !fCB->size;
	}
	iterator peak() const
	{
		auto [fCB,lock]=acquire<std::shared_lock<std::shared_mutex>>(state.load());
		Node *cur=minimum(fCB->root);
		return cur?iterator(cur,fCB->group):iterator();
	}
	const T &top() const
	{
		auto [fCB,lock]=acquire<std::shared_lock<std::shared_mutex>>(state.load());
		Node *cur=minimum(fCB->root);
		if(!cur) throw std::out_of_range("Memory Index Overflow in \"heap\".");
		return *cur->Vptr.load(std::memory_order_acquire);
	}
	template <typename... Args>
	iterator insert(Args &&...args)
	{
		auto [fCB,lock]=acquire<std::unique_lock<std::shared_mutex>>(state.load());
		Node *cur=new Node(0,nullptr,nullptr,std::forward<Args>(args)...);
		try {fCB->root=combine(fCB->root,cur);}
		catch(...) {lock.unlock();release(cur);throw;}
		++fCB->size;
		return iterator(cur,fCB->group);
	}
	void erase(iterator it)
	{
		auto [fCB,lock]=acquire<std::unique_lock<std::shared_mutex>>(state.load());
		Node *cur=it.pos.load(std::memory_order_acquire);
		if(!cur||!cur->Vptr.load(std::memory_order_acquire)) throw std::invalid_argument("Function \"erase\" cannot read an invalid iterator of \"heap\".");
		if(it.group!=fCB->group)
		{
			auto group=it.group->parent.load();
			while(group&&group!=fCB->group) group=group->parent.load();
			if(!group) throw std::invalid_argument("Function \"erase\" does not match the iterator of \"heap\".");
		}
		plan work;
		work.prepare(fCB->root,nullptr,cur);
		Node *parent;
		while(parent=cur->father)
		{
			Node *grandparent=parent->father,*pre=cur->pre,*nxt=cur->nxt,*child=cur->son;
			if(grandparent&&grandparent->son==parent) grandparent->son=cur;
			cur->father=grandparent,cur->pre=parent->pre,cur->nxt=parent->nxt,cur->son=parent->son==cur?parent:parent->son;
			if(parent->pre) parent->pre->nxt=cur;
			if(parent->nxt) parent->nxt->pre=cur;
			parent->father=cur,parent->pre=pre,parent->nxt=nxt,parent->son=child;
			if(pre) pre->nxt=parent;
			if(nxt) nxt->pre=parent;
			std::swap(parent->degree,cur->degree);
			for(Node *i=child;i;i=i->nxt)
				i->father=parent;
			for(Node *i=cur->son;i;i=i->nxt)
				i->father=cur;
		}
		fCB->root=work.commit();
		T *removed=cur->Vptr.exchange(nullptr,std::memory_order_acq_rel);
		--fCB->size;
		lock.unlock();
		Node::dispose(removed);
		if(cur->monitor.fetch_sub(1,std::memory_order_acq_rel)==1) delete cur;
	}
};
template <typename T>
void merge(const heap <T> &A,const heap <T> &B)
{
	auto a=A.state.load(),b=B.state.load();
	while(a!=b)
	{
		auto left=a,right=b;
		std::scoped_lock lock(left->sync,right->sync);
		if(a->ancestor||b->ancestor)
		{
			if(a->ancestor) a=a->ancestor;
			if(b->ancestor) b=b->ancestor;
			continue;
		}
		if(a->rank<b->rank||(a->rank==b->rank&&a->size<b->size)) std::swap(a,b);
		a->root=heap <T>::combine(a->root,b->root);
		a->size+=b->size;
		if(a->rank==b->rank) ++a->rank;
		b->group->parent.store(a->group);
		b->root=nullptr,b->ancestor=a;
		return;
	}
}
#endif
