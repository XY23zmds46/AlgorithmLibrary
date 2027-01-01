#ifndef CUSTOM_ORDERED_ARRAY_H
#define CUSTOM_ORDERED_ARRAY_H
#include <atomic>
#include <type_traits>
#include <limits>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <shared_mutex>
template <typename T>
class ordered_array
{
private:
	struct Data;
	// 小算术值放在标志与 size 之间，独立的叶节点仍有自己的失效状态。
	static constexpr bool local=std::is_arithmetic_v<T>&&!std::is_const_v<T>&&!std::is_volatile_v<T>&&sizeof(T)<=4;
	struct empty_value {};
	static void dispose(const T *p)
	{
		if constexpr(local) std::destroy_at(p);
		else delete p;
	}
	struct Node
	{
		bool color,leaf;
		[[no_unique_address]] std::conditional_t<local,T,empty_value> value;
		std::size_t size;
		std::atomic <std::size_t> monitor;
		std::atomic <T*> Vptr;
		Node *father;
		Node **sons() {return static_cast<Data*>(this)->children;}
		Node(bool _color,bool _leaf,std::size_t _size):
			color(_color),leaf(_leaf),size(_size),monitor(1),Vptr((T*)_leaf),father() {}
		template <typename... Args>
		void init(Args &&...args)
		{
			if constexpr(local) Vptr.store(std::construct_at(&value,std::forward<Args>(args)...),std::memory_order_relaxed);
			else Vptr.store(new T(std::forward<Args>(args)...),std::memory_order_relaxed);
		}
	};
	// 叶节点保留父链接和独立的迭代器计数，不需要两个孩子指针。
	struct Data:Node
	{
		Node *children[2]{};
		template <typename... Args>
		Data(bool color,bool leaf,std::size_t size,Args &&...args):Node(color,leaf,size)
		{
			this->init(std::forward<Args>(args)...);
		}
	};
	static void destroy(Node *p)
	{
		if(p->leaf) delete p;
		else delete static_cast<Data*>(p);
	}
	static void release(Node *cur)
	{
		if(!cur) return;
		if(cur->leaf)
		{
			cur->Vptr.store(nullptr,std::memory_order_release);
			if(cur->monitor.fetch_sub(1,std::memory_order_acq_rel)==1) destroy(cur);
			return;
		}
		dispose(cur->Vptr.exchange(nullptr,std::memory_order_acq_rel));
		release(cur->sons()[0]);
		release(cur->sons()[1]);
		if(cur->monitor.fetch_sub(1,std::memory_order_acq_rel)==1) destroy(cur);
	}
	struct control_block
	{
		Node *root;
		std::shared_mutex sync;
		control_block():root(new Node(1,true,0)) {root->father=(Node*)this;}
		~control_block() {release(root);}
	};
	static Node *create(Node *cur,Node *parent)
	{
		if(!cur) return cur;
		Node *neo=cur->leaf?new Node(cur->color,true,cur->size):new Data(cur->color,false,cur->size,*cur->Vptr.load(std::memory_order_acquire));
		neo->father=parent;
		if(cur->leaf) return neo;
		try
		{
			neo->sons()[0]=create(cur->sons()[0],neo);
			neo->sons()[1]=create(cur->sons()[1],neo);
		}
		catch(...) {release(neo);throw;}
		return neo;
	}
	static std::ptrdiff_t rank(Node *earth,Node *cur,bool direction=true)
	{
		Node *parent=cur->father;
		std::ptrdiff_t ans=cur->leaf?1:direction?cur->sons()[0]->size+1:0;
		if(parent!=earth) ans+=rank(earth,parent,parent->sons()[1]==cur);
		return ans;
	}
	std::atomic <std::shared_ptr<control_block>> state;
	static inline void push_up(Node *cur) {cur->size=cur->sons()[0]->size+cur->sons()[1]->size+1;}
	inline void rotate(const std::shared_ptr <control_block> &CB,Node *cur)
	{
		Node *parent=cur->father;
		bool k=(cur==parent->sons()[1]);
		parent->sons()[k]=cur->sons()[k^1],cur->sons()[k^1]->father=parent;
		cur->father=parent->father;
		if(parent->father==(Node*)CB.get()) CB->root=cur;
		else parent->father->sons()[parent==parent->father->sons()[1]]=cur;
		parent->father=cur,cur->sons()[k^1]=parent;
		push_up(parent),push_up(cur);
	}
	void red_conflict_repair(const std::shared_ptr <control_block> &CB,Node *cur)
	{
		if(cur->color) return;
		if(cur==CB->root) {cur->color=1;return;}
		Node *parent=cur->father;
		if(parent->color) return;
		Node *grandparent=parent->father,*uncle=grandparent->sons()[grandparent->sons()[0]==parent];
		if(uncle->color)
		{
			if((grandparent->sons()[0]==parent)^(parent->sons()[0]==cur)) rotate(CB,cur),red_conflict_repair(CB,parent);
			else parent->color=1,grandparent->color=0,rotate(CB,parent);
		}
		else
		{
			parent->color=uncle->color=1;
			if(grandparent!=CB->root) grandparent->color=0,red_conflict_repair(CB,grandparent);
		}
	}
	void black_loss_repair(const std::shared_ptr <control_block> &CB,Node *cur)
	{
		if(!cur->color) {cur->color=1;return;}
		Node *parent=cur->father;
		bool k=(cur==parent->sons()[1]);
		Node *brother=parent->sons()[k^1];
		if(brother->color)
		{
			if(!brother->sons()[k^1]->color)
			{
				rotate(CB,brother);
				brother->color=parent->color,brother->sons()[0]->color=brother->sons()[1]->color=1;
			}
			else if(!brother->sons()[k]->color)
			{
				Node *cousin=brother->sons()[k];
				rotate(CB,cousin);
				brother->color=0,cousin->color=1;
				black_loss_repair(CB,cur);
			}
			else
			{
				brother->color=0;
				if(!parent->color) parent->color=1;
				else if(parent!=CB->root) black_loss_repair(CB,parent);
			}
		}
		else
		{
			rotate(CB,brother);
			brother->color=1,parent->color=0;
			black_loss_repair(CB,cur);
		}
	}
public:
	ordered_array():state(std::make_shared<control_block>()) {}
	ordered_array(const ordered_array &rhs) noexcept:state(rhs.state.load()) {}
	ordered_array &operator =(const ordered_array &rhs) noexcept
	{
		if(this!=&rhs) state.store(rhs.state.load());
		return *this;
	}
	struct iterator
	{
		friend ordered_array;
		using iterator_category=std::random_access_iterator_tag;
		using value_type=const T;
		using difference_type=std::ptrdiff_t;
		using pointer=const T*;
		using reference=const T&;
	private:
		std::weak_ptr <control_block> cb;
		std::atomic <Node*> pos;
		iterator(const std::shared_ptr <control_block> &CB,Node *_pos):cb(CB),pos(_pos)
		{
			if(_pos) _pos->monitor.fetch_add(1,std::memory_order_relaxed);
		}
	public:
		iterator():pos() {}
		iterator(const iterator &rhs):cb(rhs.cb)
		{
			Node *cur=rhs.pos.load(std::memory_order_acquire);
			pos.store(cur,std::memory_order_release);
			if(cur) cur->monitor.fetch_add(1,std::memory_order_relaxed);
		}
		~iterator()
		{
			Node *cur=pos.load(std::memory_order_acquire);
			if(cur&&cur->monitor.fetch_sub(1,std::memory_order_acq_rel)==1) destroy(cur);
		}
		iterator &operator =(const iterator &rhs)
		{
			Node *neo=rhs.pos.load(std::memory_order_acquire),*cur=pos.exchange(neo,std::memory_order_acq_rel);
			if(cur==neo) return *this;
			if(cur&&cur->monitor.fetch_sub(1,std::memory_order_acq_rel)==1) destroy(cur);
			cb=rhs.cb;
			if(neo) neo->monitor.fetch_add(1,std::memory_order_relaxed);
			return *this;
		}
		explicit operator bool() const
		{
			Node *cur=pos.load(std::memory_order_acquire);
			return cur&&cur->Vptr.load(std::memory_order_acquire);
		}
		iterator &operator +=(std::ptrdiff_t t)
		{
			if(t<0) return *this-=t==std::numeric_limits<std::ptrdiff_t>::min()?std::numeric_limits<std::ptrdiff_t>::max():-t;
			std::shared_ptr <control_block> CB=cb.lock();
			if(!CB) return *this;
			std::shared_lock lock(CB->sync);
			Node *cur=pos.load(std::memory_order_acquire);
			if(!cur||!cur->Vptr.load(std::memory_order_acquire)) return *this;
			cur->monitor.fetch_sub(1,std::memory_order_relaxed);
			std::size_t rsize=cur->leaf?0:cur->sons()[1]->size;
			while(rsize<t)
			{
				Node *parent=cur->father;
				if(parent==(Node*)CB.get())
				{
					while(!cur->leaf) cur=cur->sons()[1];
					cur->monitor.fetch_add(1,std::memory_order_relaxed);
					pos.store(cur,std::memory_order_release);
					return *this;
				}
				bool k=parent->sons()[0]==cur;
				t-=rsize+k;cur=parent;
				rsize=k?cur->sons()[1]->size:0;
			}
			if(!t)
			{
				cur->monitor.fetch_add(1,std::memory_order_relaxed);
				pos.store(cur,std::memory_order_release);
				return *this;
			}
			cur=cur->sons()[1],--t;
			while(true)
			{
				std::size_t lsize=cur->sons()[0]->size;
				if(lsize==t) break;
				if(lsize<t) t-=lsize+1,cur=cur->sons()[1];
				else cur=cur->sons()[0];
			}
			cur->monitor.fetch_add(1,std::memory_order_relaxed);
			pos.store(cur,std::memory_order_release);
			return *this;
		}
		iterator &operator -=(std::ptrdiff_t t)
		{
			if(t<0) return *this+=t==std::numeric_limits<std::ptrdiff_t>::min()?std::numeric_limits<std::ptrdiff_t>::max():-t;
			std::shared_ptr <control_block> CB=cb.lock();
			if(!CB) return *this;
			std::shared_lock lock(CB->sync);
			Node *cur=pos.load(std::memory_order_acquire);
			if(!cur||!cur->Vptr.load(std::memory_order_acquire)) return *this;
			cur->monitor.fetch_sub(1,std::memory_order_relaxed);
			std::size_t lsize=cur->leaf?0:cur->sons()[0]->size;
			while(lsize<t)
			{
				Node *parent=cur->father;
				if(parent==(Node*)CB.get())
				{
					while(!cur->leaf) cur=cur->sons()[0];
					parent=cur->father;
					if(parent!=(Node*)CB.get()) cur=parent;
					cur->monitor.fetch_add(1,std::memory_order_relaxed);
					pos.store(cur,std::memory_order_release);
					return *this;
				}
				bool k=parent->sons()[1]==cur;
				t-=lsize+k;cur=parent;
				lsize=k?cur->sons()[0]->size:0;
			}
			if(!t)
			{
				cur->monitor.fetch_add(1,std::memory_order_relaxed);
				pos.store(cur,std::memory_order_release);
				return *this;
			}
			cur=cur->sons()[0],--t;
			while(true)
			{
				std::size_t rsize=cur->sons()[1]->size;
				if(rsize==t) break;
				if(rsize<t) t-=rsize+1,cur=cur->sons()[0];
				else cur=cur->sons()[1];
			}
			cur->monitor.fetch_add(1,std::memory_order_relaxed);
			pos.store(cur,std::memory_order_release);
			return *this;
		}
		iterator &operator ++() {return *this+=1;}
		iterator operator ++(int) {iterator tmp=*this;*this+=1;return tmp;}
		iterator &operator --() {return *this-=1;}
		iterator operator --(int) {iterator tmp=*this;*this-=1;return tmp;}
		iterator operator +(std::ptrdiff_t t) const {return iterator(*this)+=t;}
		friend iterator operator +(std::ptrdiff_t t,const iterator &it) {return iterator(it)+=t;};
		iterator operator -(std::ptrdiff_t t) const {return iterator(*this)-=t;}
		std::ptrdiff_t operator -(const iterator &rhs) const
		{
			std::shared_ptr <control_block> CB=cb.lock(),rCB=rhs.cb.lock();
			Node *cur=pos.load(std::memory_order_acquire),*rcur=rhs.pos.load(std::memory_order_acquire);
			std::shared_lock <std::shared_mutex> lock;
			if(CB&&CB==rCB) lock=std::shared_lock(CB->sync);
			const T *p=cur?cur->Vptr.load():nullptr,*q=rcur?rcur->Vptr.load():nullptr;
			if((!CB||!p)&&(!rCB||!q)) return 0;
			if(CB!=rCB||!p||!q) return std::numeric_limits<std::ptrdiff_t>::max();

			return rank((Node*)CB.get(),cur)-rank((Node*)CB.get(),rcur);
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
		bool operator <(const iterator &rhs) const {return *this-rhs<0;}
		bool operator >(const iterator &rhs) const {return rhs-*this<0;}
		bool operator <=(const iterator &rhs) const {return *this-rhs<=0;}
		bool operator >=(const iterator &rhs) const {return rhs-*this<=0;}
		const T *operator ->() const
		{
			Node *cur=pos.load(std::memory_order_acquire);
			if(!cur) throw std::invalid_argument("Cannot dereference an invalid iterator of \"ordered_array\".");
			const T *p=cur->Vptr.load(std::memory_order_acquire);
			if(!p) throw std::invalid_argument("Cannot dereference an invalid iterator of \"ordered_array\".");
			if((uintptr_t)p==1) throw std::invalid_argument("Cannot dereference an unstable iterator of \"ordered_array\".");
			return p;
		}
		const T &operator *() const {return *operator ->();}
	};
	ordered_array <T> operator *() const
	{
		auto CB=state.load();
		std::shared_lock lock(CB->sync);
		ordered_array <T> ans;
		if(CB->root->leaf) return ans;
		Node *copy=create(CB->root,(Node*)ans.state.load().get());
		delete ans.state.load()->root;
		ans.state.load()->root=copy;
		return ans;
	}
	std::size_t size() const {auto CB=state.load();std::shared_lock lock(CB->sync);return CB->root->size;}
	bool empty() const {auto CB=state.load();std::shared_lock lock(CB->sync);return !CB->root->size;}
	iterator begin() const
	{
		auto CB=state.load();
		std::shared_lock lock(CB->sync);
		Node *cur=CB->root;
		while(!cur->leaf) cur=cur->sons()[0];
		if(cur!=CB->root) cur=cur->father;
		return iterator(CB,cur);
	}
	iterator end() const
	{
		auto CB=state.load();
		std::shared_lock lock(CB->sync);
		Node *cur=CB->root;
		while(!cur->leaf) cur=cur->sons()[1];
		return iterator(CB,cur);
	}
	template <typename... Args>
	iterator insert(Args &&...args)
	{
		auto CB=state.load();
		std::unique_lock lock(CB->sync);
		Node *cur=CB->root;
		Data *neo=new Data(0,false,1,std::forward<Args>(args)...);
		const T *p=neo->Vptr.load(std::memory_order_acquire);
		try {while(!cur->leaf) cur=cur->sons()[*cur->Vptr.load(std::memory_order_acquire)<*p];}
		catch(...) {lock.unlock();dispose(p);delete neo;throw;}
		Node *parent=neo->father=cur->father;
		try {neo->sons()[0]=new Node(1,true,0);}
		catch(...) {lock.unlock();dispose(p);delete neo;throw;}
		neo->sons()[1]=cur;
		if(cur==CB->root) CB->root=neo;
		else parent->sons()[parent->sons()[1]==cur]=neo;
		neo->sons()[0]->father=cur->father=neo;
		for(Node *p=parent;p!=(Node*)CB.get();p=p->father) push_up(p);
		red_conflict_repair(CB,neo);
		return iterator(CB,neo);
	}
	iterator erase(const iterator &it)
	{
		auto CB=state.load();
		std::unique_lock lock(CB->sync);
		Node *cur=it.pos.load(std::memory_order_acquire);
		if(!cur) throw std::invalid_argument("Function \"erase\" cannot read an invalid iterator of \"ordered_array\".");
		const T *p=cur->Vptr.load(std::memory_order_acquire);
		if(!p) throw std::invalid_argument("Function \"erase\" cannot read an invalid iterator of \"ordered_array\".");
		if(CB!=it.cb.lock()) throw std::invalid_argument("Function \"erase\" does not match the iterator of \"ordered_array\".");
		if(cur->leaf) throw std::invalid_argument("Function \"erase\" cannot read an unstable iterator of \"ordered_array\".");
		Node *m=cur->sons()[1];
		while(!m->leaf) m=m->sons()[0];
		if((m=m->father)==cur)
		{
			Node *x=cur;
			while(x!=CB->root&&x==x->father->sons()[1]) x=x->father;
			if(x!=CB->root) m=x->father;
			else
			{
				m=cur->sons()[cur->sons()[0]->leaf];
				while(!m->leaf) m=m->sons()[1];
			}
		}
		else if(!cur->sons()[0]->leaf)
		{
			Node *parents[2],*kids[2][2];
			parents[0]=cur->father,parents[1]=m->father;
			kids[0][0]=cur->sons()[0],kids[0][1]=cur->sons()[1],kids[1][0]=m->sons()[0],kids[1][1]=m->sons()[1];
			if(parents[1]==cur)
			{
				cur->father=m,cur->sons()[0]=kids[1][0],cur->sons()[1]=kids[1][1];
				m->father=parents[0],m->sons()[kids[0][1]==m]=cur,m->sons()[kids[0][0]==m]=kids[0][kids[0][0]==m];
				kids[0][kids[0][0]==m]->father=m,kids[1][0]->father=kids[1][1]->father=cur;
			}
			else
			{
				cur->father=parents[1],cur->sons()[0]=kids[1][0],cur->sons()[1]=kids[1][1];
				m->father=parents[0],m->sons()[0]=kids[0][0],m->sons()[1]=kids[0][1];
				kids[0][0]->father=kids[0][1]->father=m,kids[1][0]->father=kids[1][1]->father=cur;
				parents[1]->sons()[m==parents[1]->sons()[1]]=cur;
			}
			if(parents[0]==(Node*)CB.get()) CB->root=m;
			else parents[0]->sons()[cur==parents[0]->sons()[1]]=m;
			std::swap(cur->color,m->color);std::swap(cur->size,m->size);
		}
		bool k=cur->sons()[0]->leaf;
		Node *parent=cur->father,*successor=cur->sons()[k],*seconder=cur->sons()[k^1];
		if(parent==(Node*)CB.get()) (CB->root=successor)->father=parent,successor->color=1;
		else
		{
			(parent->sons()[cur==parent->sons()[1]]=successor)->father=parent;
			for(Node *p=parent;p!=(Node*)CB.get();p=p->father) push_up(p);
			if(cur->color) black_loss_repair(CB,successor);
		}
		cur->Vptr.store(nullptr,std::memory_order_release);
		if constexpr(local) dispose(p);
		if(cur->monitor.fetch_sub(1,std::memory_order_acq_rel)==1) destroy(cur);
		seconder->Vptr.store(nullptr,std::memory_order_release);
		if(seconder->monitor.fetch_sub(1,std::memory_order_acq_rel)==1) delete seconder;
		iterator next(CB,m);
		lock.unlock();
		if constexpr(!local) dispose(p);
		return next;
	}
	iterator lower_bound(const T &t) const
	{
		auto CB=state.load();
		std::shared_lock lock(CB->sync);
		Node *cur=CB->root,*ans=nullptr;
		while(!cur->leaf)
		{
			if(*cur->Vptr.load(std::memory_order_acquire)<t) cur=cur->sons()[1];
			else ans=cur,cur=cur->sons()[0];
		}
		return iterator(CB,ans?ans:cur);
	}
	iterator upper_bound(const T &t) const
	{
		auto CB=state.load();
		std::shared_lock lock(CB->sync);
		Node *cur=CB->root,*ans=nullptr;
		while(!cur->leaf)
		{
			if(t<*cur->Vptr.load(std::memory_order_acquire)) ans=cur,cur=cur->sons()[0];
			else cur=cur->sons()[1];
		}
		return iterator(CB,ans?ans:cur);
	}
	const T &operator [](std::size_t t) const
	{
		auto CB=state.load();
		std::shared_lock lock(CB->sync);
		if(t>=CB->root->size) throw std::out_of_range("Memory Index Overflow in \"ordered_array\".");
		Node *cur=CB->root;
		while(true)
		{
			std::size_t lsize=cur->sons()[0]->size;
			if(lsize==t) break;
			if(lsize<t) t-=lsize+1,cur=cur->sons()[1];
			else cur=cur->sons()[0];
		}
		return *cur->Vptr.load(std::memory_order_acquire);
	}
};
#endif
