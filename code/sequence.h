#ifndef CUSTOM_SEQUENCE_H
#define CUSTOM_SEQUENCE_H
#include <algorithm>
#include <atomic>
#include <vector>
#include <iterator>
#include <cstdint>
#include <cstring>
#include <limits>
#include <memory>
#include <mutex>
#include <set>
#include <stdexcept>
#include <shared_mutex>
#include <type_traits>
#include <utility>
template <typename RandomAccessIterator1,typename RandomAccessIterator2>
void border(RandomAccessIterator1 Begin,RandomAccessIterator1 End,RandomAccessIterator2 res)
{
	std::size_t n=End-Begin,i=1,len=0;
	if(!n) return;
	*res=0;
	while(i<n)
	{
		if(*(Begin+len)==*(Begin+i)) *(res+(i++))=++len;
		else if(len) len=*(res+len-1);
		else *(res+i++)=0;
	}
}
class PrivateSequenceContent
{
	PrivateSequenceContent()=delete;
	template <typename I,typename R>
	friend std::size_t match(I,I,R,R);
	template <typename I,typename R,typename O>
	friend O match(I,I,R,R,O);
	template <typename R>
	friend std::size_t LPS(R,R);
	template <typename R,typename F>
	friend std::pair<std::size_t,F> LPS(R,R,F);
	template <typename InputIterator,typename RandomAccessIterator,typename Emit>
	static std::size_t match_all(InputIterator first,InputIterator last,RandomAccessIterator pattern,RandomAccessIterator end,Emit emit)
	{
		std::size_t m=end-pattern,count=0,i=0,j=0;
		if(!m)
		{
			emit(0);
			for(;first!=last;++first)
				emit(++i);
			return i+1;
		}
		std::vector <std::size_t> prefix(m);
		border(pattern,end,prefix.begin());
		for(;first!=last;++first,++i)
		{
			while(j&&!(*first==*(pattern+j))) j=prefix[j-1];
			if(*first==*(pattern+j)) ++j;
			if(j==m) emit(i+1-m),++count,j=prefix[j-1];
		}
		return count;
	}
	template <typename RandomAccessIterator,typename Emit>
	static std::size_t palindrome(RandomAccessIterator Begin,RandomAccessIterator End,Emit emit)
	{
		std::size_t n=End-Begin;
		if(!n) return 0;
		if(n>std::numeric_limits<std::size_t>::max()/2) throw std::length_error("Sequence too long.");
		n<<=1;
		std::vector <std::size_t> radii(n);
		std::size_t center=0,right=0,best=0;
		for(std::size_t i=1;i<n;++i)
		{
			std::size_t r=i<right?std::min(radii[2*center-i],right-i):i&1;
			while(r+1<i&&r+1<n-i&&*(Begin+((i-r-1)>>1))==*(Begin+((i+r+1)>>1))) r+=2;
			radii[i]=r;
			if(i+r>right) center=i,right=i+r;
			if(r>best) best=r;
		}
		emit(radii,best);
		return best;
	}
};
template <typename InputIterator,typename RandomAccessIterator>
std::size_t match(InputIterator txtBegin,InputIterator txtEnd,RandomAccessIterator strBegin,RandomAccessIterator strEnd)
{
	return PrivateSequenceContent::match_all(txtBegin,txtEnd,strBegin,strEnd,[](std::size_t){});
}
template <typename InputIterator,typename RandomAccessIterator,typename OutputIterator>
OutputIterator match(InputIterator txtBegin,InputIterator txtEnd,RandomAccessIterator strBegin,RandomAccessIterator strEnd,OutputIterator res)
{
	PrivateSequenceContent::match_all(txtBegin,txtEnd,strBegin,strEnd,[&](std::size_t i){*res++=i;});
	return res;
}
template <typename KeyType,typename ValueType=void>
class dictionary
{
private:
	template <typename A,typename B>
	struct couple
	{
		A key;
		B value;
		bool operator <(const couple &rhs) const {return key<rhs.key;}
	};
	struct Node;
	using branch=couple<KeyType,Node*>;
	static constexpr bool byte=std::is_integral_v<KeyType>&&sizeof(KeyType)==1&&!std::is_const_v<KeyType>&&!std::is_volatile_v<KeyType>;
	// 单分支直接存放。第二个分支分配成功后再切换，异常时原表保持有效。
	struct byte_table
	{
		using iterator=branch*;
		branch one{};
		std::unique_ptr <std::vector<branch>> many;
		bool empty() const {return !many&&!one.value;}
		iterator begin() {return many?many->data():&one;}
		iterator end() {return many?many->data()+many->size():&one+!!one.value;}
		auto rend() {return std::reverse_iterator(begin());}
		iterator lower_bound(const branch &x) {return std::lower_bound(begin(),end(),x);}
		iterator upper_bound(const branch &x) {return std::upper_bound(begin(),end(),x);}
		iterator find(const branch &x)
		{
			if(!many) return one.value&&one.key==x.key?&one:end();
			auto p=lower_bound(x);
			return p==end()||x<*p?end():p;
		}
		iterator insert(iterator p,const branch &x)
		{
			if(empty()) {one=x;return &one;}
			auto i=p-begin();
			if(!many)
			{
				auto data=std::make_unique<std::vector<branch>>();
				data->reserve(2);
				data->push_back(one);
				many=std::move(data);
			}
			many->insert(many->begin()+i,x);
			return begin()+i;
		}
		std::pair <iterator,bool> insert(const branch &x)
		{
			auto p=lower_bound(x);
			if(p!=end()&&!(x<*p)) return {p,false};
			return {insert(p,x),true};
		}
		void erase(iterator p)
		{
			if(!many) {one.value=nullptr;return;}
			many->erase(many->begin()+(p-begin()));
			if(many->size()==1) one=many->front(),many.reset();
		}
	};
	using table=std::conditional_t<byte,byte_table,std::set<branch>>;
	struct byte_key
	{
		KeyType key{};
		std::atomic <bool> alive{true};
		byte_key() {}
		template <typename U>
		explicit byte_key(U &&x):key(std::forward<U>(x)) {}
		KeyType *load(std::memory_order order=std::memory_order_seq_cst) {return alive.load(order)?&key:nullptr;}
		KeyType *exchange(std::nullptr_t) {return alive.exchange(false)?&key:nullptr;}
	};
	struct Node
	{
		std::size_t lazy,count,size;
		std::atomic <std::size_t> monitor;
		std::conditional_t<byte,byte_key,std::atomic<KeyType*>> Kptr;
		std::atomic <ValueType*> Vptr;
		Node *fail,*father;
		table son;
		Node(ValueType *_Vptr,Node *_father):lazy(),count(),size(),monitor(1),
			Kptr(),Vptr(_Vptr),fail(),father(_father)
		{
			if constexpr(!byte) Kptr.store((KeyType*)1,std::memory_order_relaxed);
		}
		template <typename... Args>
		Node(ValueType *_Vptr,Node *_father,Args &&...args):lazy(),count(),size(),monitor(1),
			Kptr(make_key(std::forward<Args>(args)...)),Vptr(_Vptr),fail(),father(_father) {}
		template <typename... Args>
		static auto make_key(Args &&...args)
		{
			if constexpr(byte) return byte_key(std::forward<Args>(args)...);
			else return new KeyType(std::forward<Args>(args)...);
		}
	};
	static void release(Node *cur,bool k_exist)
	{
		Node *end=cur->father;
		while(cur!=end)
		{
			if(!cur->son.empty())
			{
				auto it=std::prev(cur->son.end());
				Node *child=it->value;
				cur->son.erase(it);
				cur=child;
				continue;
			}
			Node *parent=cur->father;
			auto key=cur->Kptr.exchange(nullptr);
			if constexpr(!byte) if(k_exist||parent!=end) delete key;
			ValueType *value=cur->Vptr.exchange(nullptr);
			if constexpr(!std::is_void_v<ValueType>) if((uintptr_t)value>1) delete value;
			if(cur->monitor.fetch_sub(1,std::memory_order_acq_rel)==1) delete cur;
			cur=parent;
		}
	}
	struct control_block
	{
		Node *root;
		std::vector <Node*> order;
		std::shared_mutex sync;
		control_block():root(new Node((ValueType*)1,nullptr)) {root->fail=root;}
		~control_block() {release(root,false);}
	};
	static std::ptrdiff_t rank(Node *earth,Node *cur)
	{
		if(cur==earth) return cur->size+1;
		std::ptrdiff_t ans=!cur->Vptr.load(std::memory_order_acquire);
		while(cur!=earth)
		{
			ans+=!!cur->Vptr.load(std::memory_order_acquire);
			Node *parent=cur->father;
			for(auto it=parent->son.begin(),End=parent->son.find({*cur->Kptr.load(std::memory_order_acquire),nullptr});it!=End;++it)
				ans+=it->value->size;
			cur=parent;
		}
		return ans;
	}
	struct dispose_value
	{
		void operator ()(ValueType *p) const
		{
			if constexpr(!std::is_void_v<ValueType>)
				if((uintptr_t)p>1) delete p;
		}
	};
	static void copy_tree(Node *root,Node *target)
	{
		std::vector <std::pair<Node*,Node*>> pending={{root,target}};
		while(!pending.empty())
		{
			auto [src,dst]=pending.back();
			pending.pop_back();
			dst->size=src->size;
			for(const auto &item:src->son)
			{
				Node *cur=item.value;
				Node *child=new Node(nullptr,dst,*cur->Kptr.load());
				try
				{
					ValueType *value=cur->Vptr.load();
					if constexpr(!std::is_void_v<ValueType>)
						if((uintptr_t)value>1) value=new ValueType(*value);
					child->Vptr.store(value);
					dst->son.insert(dst->son.end(),{item.key,child});
				}
				catch(...) {release(child,true);throw;}
				pending.emplace_back(cur,child);
			}
		}
	}
	std::atomic <std::shared_ptr<control_block>> state;
public:
	dictionary():state(std::make_shared<control_block>()) {}
	dictionary(const dictionary &rhs) noexcept:state(rhs.state.load()) {}
	dictionary &operator =(const dictionary &rhs) noexcept
	{
		if(this!=&rhs) state.store(rhs.state.load());
		return *this;
	}
	struct iterator
	{
		friend dictionary;
		using iterator_category=std::random_access_iterator_tag;
		using value_type=ValueType;
		using difference_type=std::ptrdiff_t;
		using pointer=ValueType*;
		using reference=std::add_lvalue_reference_t<ValueType>;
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
			if(cur&&cur->monitor.fetch_sub(1,std::memory_order_acq_rel)==1) delete cur;
		}
		iterator &operator =(const iterator &rhs)
		{
			Node *neo=rhs.pos.load(std::memory_order_acquire),*cur=pos.exchange(neo,std::memory_order_acq_rel);
			if(cur==neo) return *this;
			if(cur&&cur->monitor.fetch_sub(1,std::memory_order_acq_rel)==1) delete cur;
			cb=rhs.cb;
			if(neo) neo->monitor.fetch_add(1,std::memory_order_relaxed);
			return *this;
		}
		explicit operator bool() const
		{
			Node *cur=pos.load(std::memory_order_acquire);
			return cur&&cur->Kptr.load(std::memory_order_acquire);
		}
		iterator &operator +=(std::ptrdiff_t t)
		{
			if(!t) return *this;
			if(t<0) return *this-=t==std::numeric_limits<std::ptrdiff_t>::min()?std::numeric_limits<std::ptrdiff_t>::max():-t;
			std::shared_ptr <control_block> CB=cb.lock();
			if(!CB) return *this;
			std::shared_lock lock(CB->sync);
			Node *cur=pos.load(std::memory_order_acquire);
			if(!cur||cur==CB->root||!cur->Kptr.load(std::memory_order_acquire)) return *this;
			Node *old=cur;
			if(cur->size-!!cur->Vptr.load(std::memory_order_acquire)<t)
			{
				t-=cur->size-!!cur->Vptr.load(std::memory_order_acquire);
				bool flag=true;
				while(true)
				{
					Node *parent=cur->father;
					for(auto it=parent->son.upper_bound({*cur->Kptr.load(std::memory_order_acquire),nullptr});it!=parent->son.end();++it)
					{
						if(it->value->size<t) t-=it->value->size;
						else {flag=false;cur=it->value;t-=!!cur->Vptr.load(std::memory_order_acquire);break;}
					}
					if(!flag) break;
					cur=parent;
					if(cur==CB->root)
					{
						cur->monitor.fetch_add(1,std::memory_order_relaxed);
						pos.store(cur,std::memory_order_release);
						old->monitor.fetch_sub(1,std::memory_order_relaxed);
						return *this;
					}
				}
			}
			while(t||!cur->Vptr.load(std::memory_order_acquire))
			{
				for(const auto &i:cur->son)
				{
					if(i.value->size<t) t-=i.value->size;
					else {cur=i.value;break;}
				}
				t-=!!cur->Vptr.load(std::memory_order_acquire);
			}
			cur->monitor.fetch_add(1,std::memory_order_relaxed);
			pos.store(cur,std::memory_order_release);
			old->monitor.fetch_sub(1,std::memory_order_relaxed);
			return *this;
		}
		iterator &operator -=(std::ptrdiff_t t)
		{
			if(!t) return *this;
			if(t<0) return *this+=t==std::numeric_limits<std::ptrdiff_t>::min()?std::numeric_limits<std::ptrdiff_t>::max():-t;
			std::shared_ptr <control_block> CB=cb.lock();
			if(!CB) return *this;
			std::shared_lock lock(CB->sync);
			Node *cur=pos.load(std::memory_order_acquire);
			if(!cur||!CB->root->size||!cur->Kptr.load(std::memory_order_acquire)) return *this;
			Node *old=cur;
			if(cur==CB->root)
			{
				cur=std::prev(CB->root->son.end())->value;
				t-=cur->size;
			}
			t-=!cur->Vptr.load(std::memory_order_acquire);
			if(t<0)
			{
				cur->monitor.fetch_add(1,std::memory_order_relaxed);
				pos.store(cur,std::memory_order_release);
				old->monitor.fetch_sub(1,std::memory_order_relaxed);
				lock.unlock();
				return (*this)+=-t;
			}
			while(true)
			{
				Node *parent=cur->father;
				t-=!!cur->Vptr.load(std::memory_order_acquire);
				for(auto p=std::reverse_iterator(parent->son.find({*cur->Kptr.load(std::memory_order_acquire),nullptr}));p!=parent->son.rend();++p)
				{
					t-=p->value->size;
					if(t<0) {cur=p->value;break;}
				}
				if(t<0) break;
				cur=parent;
				if(cur==CB->root)
				{
					do
						cur=cur->son.begin()->value;
					while(!cur->Vptr.load(std::memory_order_acquire));
					cur->monitor.fetch_add(1,std::memory_order_relaxed);
					pos.store(cur,std::memory_order_release);
					old->monitor.fetch_sub(1,std::memory_order_relaxed);
					return *this;
				}
			}
			cur->monitor.fetch_add(1,std::memory_order_relaxed);
			pos.store(cur,std::memory_order_release);
			old->monitor.fetch_sub(1,std::memory_order_relaxed);
			t=-t-!!cur->Vptr.load(std::memory_order_acquire);
			lock.unlock();
			return (*this)+=t;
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
			const KeyType *p=cur?cur->Kptr.load():nullptr,*q=rcur?rcur->Kptr.load():nullptr;
			if((!CB||!p)&&(!rCB||!q)) return 0;
			if(CB!=rCB||!p||!q) return std::numeric_limits<std::ptrdiff_t>::max();

			return rank(CB->root,cur)-rank(CB->root,rcur);
		}
		bool operator !=(const iterator &rhs) const
		{
			Node *x=pos.load(std::memory_order_acquire),*y=rhs.pos.load(std::memory_order_acquire);
			if((!x||!x->Kptr.load(std::memory_order_acquire))&&(!y||!y->Kptr.load(std::memory_order_acquire))) return false;
			return x!=y;
		}
		bool operator ==(const iterator &rhs) const
		{
			Node *x=pos.load(std::memory_order_acquire),*y=rhs.pos.load(std::memory_order_acquire);
			if((!x||!x->Kptr.load(std::memory_order_acquire))&&(!y||!y->Kptr.load(std::memory_order_acquire))) return true;
			return x==y;
		}
		bool operator <(const iterator &rhs) const {return *this-rhs<0;}
		bool operator >(const iterator &rhs) const {return rhs-*this<0;}
		bool operator <=(const iterator &rhs) const {return *this-rhs<=0;}
		bool operator >=(const iterator &rhs) const {return rhs-*this<=0;}
		ValueType *operator ->() const
		{
			Node *cur=pos.load(std::memory_order_acquire);
			if(!cur||!cur->Kptr.load()) throw std::invalid_argument("Cannot dereference an invalid iterator of \"dictionary\".");
			ValueType *Vptr=cur->Vptr.load(std::memory_order_acquire);
			if(!Vptr) throw std::invalid_argument("Cannot dereference an invalid iterator of \"dictionary\".");
			if((uintptr_t)Vptr==1) throw std::invalid_argument("Cannot dereference an empty data iterator of \"dictionary\".");
			return Vptr;
		}
		reference operator *() const {return *operator ->();}
	};
	dictionary <KeyType,ValueType> operator *() const
	{
		auto CB=state.load();
		std::shared_lock lock(CB->sync);
		dictionary <KeyType,ValueType> ans;
		copy_tree(CB->root,ans.state.load()->root);
		return ans;
	}
	std::size_t size() const {auto CB=state.load();std::shared_lock lock(CB->sync);return CB->root->size;}
	bool empty() const {auto CB=state.load();std::shared_lock lock(CB->sync);return !CB->root->size;}
	iterator begin() const
	{
		auto CB=state.load();
		std::shared_lock lock(CB->sync);
		if(!CB->root->size) return iterator(CB,CB->root);
		Node *cur=CB->root;
		do
			cur=cur->son.begin()->value;
		while(!cur->Vptr.load(std::memory_order_acquire));
		return iterator(CB,cur);
	}
	iterator end() const
	{
		auto CB=state.load();
		std::shared_lock lock(CB->sync);
		return iterator(CB,CB->root);
	}
	template <typename InputIterator,typename... Args>
	iterator insert(InputIterator Begin,InputIterator End,Args &&...args)
	{
		auto CB=state.load();
		std::unique_ptr <ValueType,dispose_value> removed;
		std::lock_guard lock(CB->sync);
		if(!CB->root->Vptr.load(std::memory_order_acquire)) throw std::logic_error("Cannot call Function \"insert\" while \"dictionary\" is in working state.");
		Node *cur=CB->root;
		table *s_rem=nullptr;
		typename table::iterator p_rem;
		try
		{
			while(Begin!=End)
			{
				auto it=cur->son.find({*Begin,nullptr});
				if(it==cur->son.end())
				{
					Node *tmp=new Node(nullptr,cur,*Begin);
					try{it=cur->son.insert({*Begin,tmp}).first;}
					catch(...) {release(tmp,true);throw;}
					if(!s_rem) s_rem=&cur->son,p_rem=it;
					cur=tmp;
				}
				else cur=it->value;
				++Begin;
			}
		}
		catch(...) {if(s_rem) release(p_rem->value,true),s_rem->erase(p_rem);throw;}
		ValueType *Vptr=(ValueType*)1;
		if(cur==CB->root) return iterator(CB,cur);
		if constexpr(sizeof...(Args))
		{
			try {Vptr=new ValueType(std::forward<Args>(args)...);}
			catch(...) {if(s_rem) release(p_rem->value,true),s_rem->erase(p_rem);throw;}
		}
		Vptr=cur->Vptr.exchange(Vptr,std::memory_order_acq_rel);
		if(!Vptr) for(Node *it=cur;it;it=it->father) ++it->size;
		else removed.reset(Vptr);
		return iterator(CB,cur);
	}
	template <typename T=KeyType,typename... Args,typename=std::enable_if_t<std::is_same_v<T,char>>>
	iterator insert(const char *str,Args &&...args) {return insert(str,str+strlen(str),std::forward<Args>(args)...);}
	iterator erase(const iterator &it)
	{
		auto CB=state.load();
		std::unique_ptr <ValueType,dispose_value> removed;
		std::lock_guard lock(CB->sync);
		Node *cur=it.pos.load(std::memory_order_acquire);
		if(!cur||!cur->Kptr.load(std::memory_order_acquire)) throw std::invalid_argument("Function \"erase\" cannot read an invalid iterator of \"dictionary\".");
		if(CB!=it.cb.lock()) throw std::invalid_argument("Function \"erase\" does not match the iterator of \"dictionary\".");
		if(cur==CB->root||!cur->Vptr.load(std::memory_order_acquire)) throw std::invalid_argument("Function \"erase\" cannot read an unstable iterator of \"dictionary\".");
		if(!CB->root->Vptr.load(std::memory_order_acquire)) throw std::logic_error("Cannot call Function \"erase\" while \"dictionary\" is in working state.");
		// 比较器可能抛出异常，先确定后继和唯一需要断开的分支。
		Node *next=CB->root,*cut=nullptr;
		if(!cur->son.empty()) next=cur->son.begin()->value;
		else
		{
			cut=cur;
			while(cut->father!=CB->root&&cut->father->size==1) cut=cut->father;
			for(Node *p=cut;p!=CB->root;p=p->father)
			{
				auto &branches=p->father->son;
				auto pos=branches.upper_bound({*p->Kptr.load(),nullptr});
				if(pos!=branches.end()) {next=pos->value;break;}
			}
			auto &branches=cut->father->son;
			branches.erase(branches.find({*cut->Kptr.load(),nullptr}));
		}
		while(next!=CB->root&&!next->Vptr.load()) next=next->son.begin()->value;
		removed.reset(cur->Vptr.exchange(nullptr,std::memory_order_acq_rel));
		for(Node *p=cut?cut->father:cur;p;p=p->father)
			--p->size;
		if(cut) release(cut,true);
		return iterator(CB,next);
	}
	template <typename InputIterator>
	iterator lower_bound(InputIterator Begin,InputIterator End) const
	{
		if(Begin==End) return begin();
		auto CB=state.load();
		std::shared_lock lock(CB->sync);
		Node *cur=CB->root;
		while(Begin!=End)
		{
			auto it=cur->son.lower_bound({*Begin,nullptr});
			if(it==cur->son.end())
			{
				while(cur!=CB->root)
				{
					Node *parent=cur->father;
					auto p=parent->son.upper_bound({*cur->Kptr.load(std::memory_order_acquire),nullptr});
					if(p!=parent->son.end()) {cur=p->value;break;}
					cur=parent;
				}
				if(cur==CB->root) return iterator(CB,CB->root);
				break;
			}
			cur=it->value;
			if(*Begin<*cur->Kptr.load(std::memory_order_acquire)) break;
			++Begin;
		}
		while(!cur->Vptr.load()) cur=cur->son.begin()->value;
		return iterator(CB,cur);
	}
	template <typename T=KeyType,typename=std::enable_if_t<std::is_same_v<T,char>>>
	iterator lower_bound(const char *str) {return lower_bound(str,str+strlen(str));}
	template <typename InputIterator>
	iterator upper_bound(InputIterator Begin,InputIterator End) const
	{
		if(Begin==End) return begin();
		auto CB=state.load();
		std::shared_lock lock(CB->sync);
		Node *cur=CB->root;
		while(Begin!=End)
		{
			auto it=cur->son.lower_bound({*Begin,nullptr});
			if(it==cur->son.end())
			{
				while(cur!=CB->root)
				{
					Node *parent=cur->father;
					auto p=parent->son.upper_bound({*cur->Kptr.load(std::memory_order_acquire),nullptr});
					if(p!=parent->son.end()) {cur=p->value;break;}
					cur=parent;
				}
				if(cur==CB->root) return iterator(CB,CB->root);
				break;
			}
			cur=it->value;
			if(*Begin<*cur->Kptr.load(std::memory_order_acquire)) break;
			++Begin;
		}
		if(Begin==End&&cur->Vptr.load())
		{
			if(!cur->son.empty()) cur=cur->son.begin()->value;
			else
			{
				while(cur!=CB->root)
				{
					Node *parent=cur->father;
					auto next=parent->son.upper_bound({*cur->Kptr.load(),nullptr});
					if(next!=parent->son.end()) {cur=next->value;break;}
					cur=parent;
				}
				if(cur==CB->root) return iterator(CB,cur);
			}
		}
		while(!cur->Vptr.load()) cur=cur->son.begin()->value;
		return iterator(CB,cur);
	}
	template <typename T=KeyType,typename=std::enable_if_t<std::is_same_v<T,char>>>
	iterator upper_bound(const char *str) {return upper_bound(str,str+strlen(str));}
	template <typename OutputIterator>
	OutputIterator get(const iterator &it,OutputIterator arr) const
	{
		auto CB=state.load();
		std::shared_lock lock(CB->sync);
		Node *cur=it.pos.load(std::memory_order_acquire);
		if(!cur||!cur->Kptr.load(std::memory_order_acquire)) throw std::invalid_argument("Function \"get\" cannot read an invalid iterator of \"dictionary\".");
		if(CB!=it.cb.lock()) throw std::invalid_argument("Function \"get\" does not match the iterator of \"dictionary\".");
		if(cur==CB->root||!cur->Vptr.load(std::memory_order_acquire)) throw std::invalid_argument("Function \"get\" cannot read an unstable iterator of \"dictionary\".");
		std::size_t cnt=0;
		for(Node *p=cur;p!=CB->root;p=p->father) ++cnt;
		std::vector <Node*> tmp(cnt);
		cnt=0;
		for(Node *p=cur;p!=CB->root;p=p->father) tmp[cnt++]=p;
		while(cnt) *arr++=*tmp[--cnt]->Kptr.load(std::memory_order_acquire);
		return arr;
	}
	std::size_t query(const iterator &it) const
	{
		auto CB=state.load();
		std::shared_lock lock(CB->sync);
		Node *cur=it.pos.load(std::memory_order_acquire);
		if(!cur||!cur->Kptr.load(std::memory_order_acquire)) throw std::invalid_argument("Function \"query\" cannot read an invalid iterator of \"dictionary\".");
		if(CB!=it.cb.lock()) throw std::invalid_argument("Function \"query\" does not match the iterator of \"dictionary\".");
		if(cur==CB->root||!cur->Vptr.load(std::memory_order_acquire)) throw std::invalid_argument("Function \"query\" cannot read an unstable iterator of \"dictionary\".");
		if(CB->root->Vptr.load(std::memory_order_acquire)) throw std::logic_error("Cannot call Function \"query\" while \"dictionary\" is in standby state.");
		return cur->count;
	}
	void clear_record()
	{
		auto CB=state.load();
		std::lock_guard lock(CB->sync);
		if(!CB->root->Vptr.load(std::memory_order_acquire))
			for(Node *p:CB->order)
				p->count=p->lazy=0;
	}
	void process()
	{
		auto CB=state.load();
		std::lock_guard lock(CB->sync);
		if(!CB->root->Vptr.load(std::memory_order_acquire)) return;
		CB->order.clear();
		for(std::size_t i=0;i<=CB->order.size();++i)
		{
			Node *cur=i?CB->order[i-1]:CB->root;
			cur->count=cur->lazy=0;
			for(const auto &i:cur->son)
				CB->order.push_back(i.value);
			if(cur==CB->root) continue;
			Node *anc=cur->father;
			while(anc!=CB->root)
			{
				anc=anc->fail;
				auto p=anc->son.find({*cur->Kptr.load(std::memory_order_acquire),nullptr});
				if(p!=anc->son.end()) {anc=p->value;break;}
			}
			cur->fail=anc;
		}
		CB->root->Vptr.store(nullptr);
	}
	template <typename InputIterator>
	void transfer(InputIterator Begin,InputIterator End)
	{
		auto CB=state.load();
		std::lock_guard lock(CB->sync);
		if(CB->root->Vptr.load(std::memory_order_acquire)) throw std::logic_error("Cannot call Function \"transfer\" while \"dictionary\" is in standby state.");
		Node *cur=CB->root;
		std::size_t budget=CB->order.size();
		bool pending=false;
		try
		{
			while(Begin!=End)
			{
				auto p=cur->son.find({*Begin,nullptr});
				if(p==cur->son.end())
				{
					if(cur==CB->root) ++Begin;
					else cur=cur->fail;
				}
				else
				{
					cur=p->value;
					// 直接沿失配链计数的总工作量不超过一次全表扫描。
					Node *v=cur;
					while(budget&&v!=CB->root) ++v->count,--budget,v=v->fail;
					if(v!=CB->root) ++v->lazy,pending=true;
					++Begin;
				}
			}
		}
		catch(...)
		{
			if(pending)
				for(Node *p:CB->order)
					p->lazy=0;
			throw;
		}
		if(!pending) return;
		for(auto it=CB->order.rbegin();it!=CB->order.rend();++it)
		{
			cur=*it;
			cur->count+=cur->lazy;
			cur->fail->lazy+=cur->lazy;
			cur->lazy=0;
		}
		CB->root->lazy=0;
	}
	void terminate()
	{
		auto CB=state.load();
		std::lock_guard lock(CB->sync);
		CB->order.clear();
		CB->root->Vptr.exchange((ValueType*)1,std::memory_order_acq_rel);
	}
};
template <typename RandomAccessIterator>
std::size_t LPS(RandomAccessIterator Begin,RandomAccessIterator End)
{
	return PrivateSequenceContent::palindrome(Begin,End,[](const auto&,std::size_t){});
}
template <typename RandomAccessIterator,typename ForwardIterator>
std::pair<std::size_t,ForwardIterator> LPS(RandomAccessIterator Begin,RandomAccessIterator End,ForwardIterator res)
{
	auto emit=[&](const auto &radii,std::size_t best)
	{
		for(std::size_t i=best;i<radii.size();++i)
			if(radii[i]==best) *res++=(i-best)>>1;
	};
	return {PrivateSequenceContent::palindrome(Begin,End,emit),res};
}
template <typename ForwardIterator>
ForwardIterator MCI(ForwardIterator Begin,ForwardIterator End)
{
	if(Begin==End) return End;
	ForwardIterator i=Begin,j=Begin;
	bool Fj=false;
	while(true)
	{
		if(i==j) ++j;
		if(Fj||j==End) return i;
		ForwardIterator ni=i,nj=j;
		bool caught=false,fj=false;
		while(!(*ni<*nj||*nj<*ni))
		{
			++ni,++nj;
			if(ni==End) ni=Begin;
			if(nj==End) nj=Begin,fj=true;
			if(ni==j) caught=true;
			if(ni==i&&nj==j) return i;
		}
		if(*ni<*nj) j=nj,Fj|=fj,++j;
		else if(caught) i=ni,++i,j=i;
		else i=j;
	}
}
#endif
