#ifndef CUSTOM_GRAPH_H
#define CUSTOM_GRAPH_H
#include <algorithm>
#include <atomic>
#include <map>
#include <memory_resource>
#include <type_traits>
#include <memory>
#include <mutex>
#include <queue>
#include <deque>
#include <shared_mutex>
#include <stack>
#include <stdexcept>
#include <vector>
class PrivateGraphContent;
template <typename T>
class graph
{
	friend class PrivateGraphContent;
	template <typename S>
	friend std::vector <std::vector<std::size_t>> SCC(const graph <S>&);
public:
	struct edge
	{
		friend graph;
		friend class PrivateGraphContent;
		template <typename S>
		friend std::vector <std::vector<std::size_t>> SCC(const graph <S>&);
		private:
			#ifdef erase_edge_enable
			std::atomic <bool> alive{true};
			#endif
		public:
			T information;
			const std::size_t from,to;
		private:
			#ifdef erase_edge_enable
			std::atomic <std::size_t> monitor{1};
			edge *pre=nullptr;
			#endif
			edge *suc=nullptr;
		public:
			edge(std::size_t _from,std::size_t _to,const T &_information):information(_information),from(_from),to(_to) {}
			edge(const edge&)=delete;
	};
private:
	#ifdef erase_edge_enable
	struct block;
	struct stored_edge:edge
	{
		block *owner;
		stored_edge(std::size_t from,std::size_t to,const T &value,block *p):edge(from,to,value),owner(p) {}
	};
	union cell
	{
		stored_edge value;
		struct vacant
		{
			block *owner;
			cell *next;
		} free;
		cell() {}
		~cell() {}
	};
	struct block
	{
		static constexpr int capacity=sizeof(cell)>4096?1:4096/sizeof(cell);
		cell nodes[capacity];
		std::atomic <std::size_t> refs{1};
		block *prev;
		block(block *p):prev(p) {}
		void drop()
		{
			if(refs.fetch_sub(1,std::memory_order_acq_rel)==1) delete this;
		}
	};
	#endif
	struct control_block
	{
		std::shared_mutex sync;
		std::size_t Esize;
		#ifdef inDegree_counter
		std::vector <std::size_t> in;
		#endif
		#ifdef outDegree_counter
		std::vector <std::size_t> out;
		#endif
		std::vector <edge*> head;
		control_block(std::size_t VerticesNumber):Esize()
		{
			#ifdef inDegree_counter
			in.resize(VerticesNumber);
			#endif
			#ifdef outDegree_counter
			out.resize(VerticesNumber);
			#endif
			head.resize(VerticesNumber);
		}
		#ifdef erase_edge_enable
		block *last=nullptr;
		int used=block::capacity;
		std::atomic <cell*> spare{};
		cell *ready=nullptr;
		void recycle(cell *p)
		{
			p->free.next=spare.load(std::memory_order_relaxed);
			while(!spare.compare_exchange_weak(p->free.next,p,std::memory_order_release,std::memory_order_relaxed)) {}
		}
		#else
		// 只允许头插时，已发布边的后继不再改变；双端队列扩容保持边地址稳定。
		std::deque <edge> storage;
		#endif
		edge *append(std::size_t from,std::size_t to,const T &value)
		{
			#ifdef erase_edge_enable
			if(!ready&&spare.load(std::memory_order_relaxed)) ready=spare.exchange(nullptr,std::memory_order_acquire);
			cell *p=ready;
			if(p) ready=p->free.next;
			else
			{
				if(used==block::capacity) last=new block(last),used=0;
				p=&last->nodes[used++];
				p->free={last,nullptr};
			}
			block *owner=p->free.owner;
			try {std::construct_at(&p->value,from,to,value,owner);}
			catch(...) {p->free={owner,ready},ready=p;throw;}
			owner->refs.fetch_add(1,std::memory_order_relaxed);
			return &p->value;
			#else
			return &storage.emplace_back(from,to,value);
			#endif
		}
		#ifdef erase_edge_enable
		static void destroy(edge *p,control_block *cb)
		{
			auto value=static_cast<stored_edge*>(p);
			cell *node=reinterpret_cast<cell*>(value);
			block *owner=value->owner;
			std::destroy_at(value);
			if(cb)
			{
				node->free={owner,nullptr};
				cb->recycle(node);
			}
			owner->drop();
		}
		~control_block()
		{
			for(edge *p:head)
				while(p)
				{
					edge *next=p->suc;
					p->alive.store(false,std::memory_order_release);
					if(p->monitor.fetch_sub(1,std::memory_order_acq_rel)==1) destroy(p,nullptr);
					p=next;
				}
			while(last)
			{
				block *p=last;
				last=p->prev;
				p->drop();
			}
		}
		#endif
	};
	std::atomic <std::shared_ptr<control_block>> state;
public:
	graph():state(std::make_shared<control_block>(0)) {}
	graph(const graph &rhs) noexcept:state(rhs.state.load()) {}
	graph &operator =(const graph &rhs) noexcept
	{
		if(this!=&rhs) state.store(rhs.state.load());
		return *this;
	}
	graph(std::size_t VerticesNumber):state(std::make_shared<control_block>(VerticesNumber)) {}
	struct edge_iterator
	{
		friend graph;
		using iterator_category=std::forward_iterator_tag;
		using value_type=edge;
		using difference_type=std::ptrdiff_t;
		using pointer=edge*;
		using reference=edge&;
	private:
		std::weak_ptr <control_block> cb;
		std::atomic <edge*> pos;
		static void retain(edge *p)
		{
			#ifdef erase_edge_enable
			if(p) p->monitor.fetch_add(1,std::memory_order_relaxed);
			#endif
		}
		void drop(edge *p)
		{
			#ifdef erase_edge_enable
			if(p&&p->monitor.fetch_sub(1,std::memory_order_acq_rel)==1) control_block::destroy(p,cb.lock().get());
			#endif
		}
		bool valid(edge *p) const
		{
			#ifdef erase_edge_enable
			return p&&p->alive.load(std::memory_order_acquire);
			#else
			return p&&!cb.expired();
			#endif
		}
		edge_iterator(const std::shared_ptr <control_block> &CB,edge *_pos):cb(CB),pos(_pos) {retain(_pos);}
	public:
		edge_iterator():pos() {}
		edge_iterator(const edge_iterator &rhs):cb(rhs.cb)
		{
			edge *cur=rhs.pos.load(std::memory_order_acquire);
			pos.store(cur,std::memory_order_release);
			retain(cur);
		}
		~edge_iterator()
		{
			edge *cur=pos.load(std::memory_order_acquire);
			drop(cur);
		}
		edge_iterator &operator =(const edge_iterator &rhs)
		{
			edge *neo=rhs.pos.load(std::memory_order_acquire),*cur=pos.exchange(neo,std::memory_order_acq_rel);
			retain(neo);
			drop(cur);
			cb=rhs.cb;
			return *this;
		}
		explicit operator bool() const
		{
			edge *cur=pos.load(std::memory_order_acquire);
			return valid(cur);
		}
		edge_iterator &operator ++()
		{
			std::shared_ptr <control_block> CB=cb.lock();
			if(!CB) return *this;
			#ifdef erase_edge_enable
			std::shared_lock lock(CB->sync);
			#endif
			edge *cur=pos.load(std::memory_order_acquire);
			if(!valid(cur)) return *this;
			edge *next=cur->suc;
			retain(next);
			drop(cur);
			cur=next;
			if(!cur) cb.reset();
			pos.store(cur,std::memory_order_release);
			return *this;
		}
		edge_iterator operator ++(int) {edge_iterator tmp=*this;++*this;return tmp;}
		bool operator !=(const edge_iterator &rhs) const {return !(*this==rhs);}
		bool operator ==(const edge_iterator &rhs) const
		{
			auto x=pos.load(std::memory_order_acquire),y=rhs.pos.load(std::memory_order_acquire);
			return (valid(x)?x:nullptr)==(rhs.valid(y)?y:nullptr);
		}
		edge *operator ->() const
		{
			edge *cur=pos.load(std::memory_order_acquire);
			if(!valid(cur)) throw std::invalid_argument("Cannot dereference an invalid iterator of \"graph\".");
			return cur;
		}
		edge &operator *() const {return *operator ->();}
	};
private:
	class chain
	{
		friend graph;
		private:
			edge_iterator head;
			chain(const std::shared_ptr <control_block> &CB,edge *p):head(CB,p) {}
		public:
			edge_iterator begin() {return head;}
			edge_iterator end() {return edge_iterator();}
	};
public:
	graph <T> operator *() const
	{
		auto CB=state.load();
		graph <T> ans;
		std::shared_lock lock(CB->sync);
		auto target=ans.state.load();
		target->Esize=CB->Esize;
		#ifdef inDegree_counter
		target->in=CB->in;
		#endif
		#ifdef outDegree_counter
		target->out=CB->out;
		#endif
		target->head.resize(CB->head.size());
		for(std::size_t i=0;i<CB->head.size();++i)
		{
			if(!CB->head[i]) continue;
			edge *pre=target->head[i]=target->append(CB->head[i]->from,CB->head[i]->to,CB->head[i]->information);
			for(edge *p=CB->head[i]->suc;p;p=p->suc)
			{
				edge *cur=target->append(p->from,p->to,p->information);
				#ifdef erase_edge_enable
				cur->pre=pre;
				#endif
				pre=pre->suc=cur;
			}
			pre->suc=nullptr;
		}
		return ans;
	}
	std::size_t vertices_size() const {auto CB=state.load();std::shared_lock lock(CB->sync);return CB->head.size();}
	std::size_t edges_size() const {auto CB=state.load();std::shared_lock lock(CB->sync);return CB->Esize;}
	void resize(std::size_t VerticesNumber)
	{
		auto CB=state.load();
		std::lock_guard lock(CB->sync);
		#if defined(inDegree_counter)&&defined(outDegree_counter)
		for(std::size_t i=VerticesNumber;i<CB->head.size();++i) if(CB->in[i]||CB->out[i]) throw std::out_of_range("Resizing failed due to residual edges.");
		#else
			if(VerticesNumber<CB->head.size()) throw std::out_of_range("Resizing failed due to incomplete degree counter.");
		#endif
		#if defined(inDegree_counter)||defined(outDegree_counter)
		// 全部预留成功后再修改逻辑长度，分配失败时各表保持一致。
		auto prepare=[&](auto &v)
		{
			if(VerticesNumber>v.capacity())
				v.reserve(std::max(VerticesNumber,v.capacity()<=v.max_size()/2?v.capacity()*2:VerticesNumber));
		};
		prepare(CB->head);
		#ifdef inDegree_counter
		prepare(CB->in);
		#endif
		#ifdef outDegree_counter
		prepare(CB->out);
		#endif
		#endif
		#ifdef inDegree_counter
		CB->in.resize(VerticesNumber);
		#endif
		#ifdef outDegree_counter
		CB->out.resize(VerticesNumber);
		#endif
		CB->head.resize(VerticesNumber);
	}
	edge_iterator add_edge(std::size_t from,std::size_t to,const T &information)
	{
		auto CB=state.load();
		std::lock_guard lock(CB->sync);
		if(from>=CB->head.size()||to>=CB->head.size()) throw std::out_of_range("Attempting to connect non-existent vertices in Function \"add_edge\".");
		edge *cur=CB->append(from,to,information);
		#ifdef erase_edge_enable
		if(CB->head[from]) CB->head[from]->pre=cur;
		cur->pre=nullptr;
		#endif
		cur->suc=CB->head[from];CB->head[from]=cur;++CB->Esize;
		#ifdef inDegree_counter
		++CB->in[to];
		#endif
		#ifdef outDegree_counter
		++CB->out[from];
		#endif
		return edge_iterator(CB,cur);
	}
	edge_iterator add_edge(const edge &E) {return add_edge(E.from,E.to,E.information);}
	#ifdef erase_edge_enable
	edge_iterator erase_edge(const edge_iterator &it)
	{
		auto CB=state.load();
		std::lock_guard lock(CB->sync);
		edge *cur=it.pos.load(std::memory_order_acquire);
		if(!cur||!cur->alive.load(std::memory_order_acquire)) throw std::invalid_argument("Function \"erase\" cannot read an invalid iterator of \"graph\".");
		if(CB!=it.cb.lock()) throw std::invalid_argument("Function \"erase\" does not match the iterator of \"graph\".");
		if(cur->suc) cur->suc->pre=cur->pre;
		if(cur->pre) cur->pre->suc=cur->suc;
		else CB->head[cur->from]=cur->suc;
		cur->alive.store(false,std::memory_order_release);--CB->Esize;
		#ifdef inDegree_counter
		--CB->in[cur->to];
		#endif
		#ifdef outDegree_counter
		--CB->out[cur->from];
		#endif
		edge_iterator next=cur->suc?edge_iterator(CB,cur->suc):edge_iterator();
		if(cur->monitor.fetch_sub(1,std::memory_order_acq_rel)==1) control_block::destroy(cur,CB.get());
		return next;
	}
	#endif
	chain operator [](std::size_t vertex) const
	{
		auto CB=state.load();
		std::shared_lock lock(CB->sync);
		if(vertex>=CB->head.size()) throw std::out_of_range("Memory Index Overflow in \"graph\".");
		return chain(CB,CB->head[vertex]);
	}
	#ifdef inDegree_counter
	std::size_t inDegree(std::size_t vertex) const
	{
		auto CB=state.load();
		std::shared_lock lock(CB->sync);
		if(vertex>=CB->in.size()) throw std::out_of_range("Attempting to read the in-degree of a non-existent vertex.");
		return CB->in[vertex];
	}
	#endif
	#ifdef outDegree_counter
	std::size_t outDegree(std::size_t vertex) const
	{
		auto CB=state.load();
		std::shared_lock lock(CB->sync);
		if(vertex>=CB->out.size()) throw std::out_of_range("Attempting to read the in-degree of a non-existent vertex.");
		return CB->out[vertex];
	}
	#endif
};
template <typename T,typename S=T>
S *graph_dijkstra_impl(const graph <T>&,std::size_t,S (*)(const T&),char*);
template <typename T,typename S=T>
S *SSP_Dijkstra(const graph <T> &G,std::size_t origin,S (*transformation)(const T&)=[](const T &x){return x;});
template <typename T,typename S=T>
S **ASP_Johnson(const graph <T> &G,S (*transformation)(const T&)=[](const T &x){return x;});
template <typename T,typename S=T>
graph <S> maximum_flow(const graph <T>&,std::size_t,std::size_t,S (*)(const T&)=[](const T &x){return x;});
template <typename T,typename S=T>
graph <S> bound_minimum_flow(const graph <T>&,std::size_t,std::size_t,S (*)(const T&)=[](const T &x){return x;},S (*)(const T&)=[](const T &x){return x;});
template <typename T,typename S=T>
graph <S> bound_maximum_flow(const graph <T>&,std::size_t,std::size_t,S (*)(const T&)=[](const T &x){return x;},S (*)(const T&)=[](const T &x){return x;});
class PrivateGraphContent
{
	PrivateGraphContent()=delete;
	template <typename T,typename S>
	friend S *graph_dijkstra_impl(const graph <T>&,std::size_t,S (*)(const T&),char*);
	template <typename T,typename S>
	friend S *SSP_Dijkstra(const graph <T>&,std::size_t,S (*)(const T&));
	template <typename T,typename S>
	friend S **ASP_Johnson(const graph <T>&,S (*)(const T&));
	template <typename T>
	friend std::vector <std::vector<std::size_t>> VBC(const graph <T>&);
	template <typename T>
	friend std::vector <std::vector<std::size_t>> EBC(const graph <T>&,bool);
	template <typename Graph,typename F>
	static void visit(const Graph &g,std::size_t i,F run)
	{
		for(const auto &e:g[i])
			run(e);
	}
	#ifndef erase_edge_enable
	// 默认配置只头插，已发布的后继不变。持有空间引用，回调前释放读锁。
	template <typename T,typename F>
	static void visit(const graph <T> &g,std::size_t i,F run)
	{
		auto cb=g.state.load();
		std::shared_lock lock(cb->sync);
		if(i>=cb->head.size()) throw std::out_of_range("Memory Index Overflow in \"graph\".");
		auto p=cb->head[i];
		lock.unlock();
		for(;p;p=p->suc)
			run(*p);
	}
	#endif
	template <typename Graph,typename S,typename Transform>
	static S *shortest(const Graph &G,std::size_t n,std::size_t origin,Transform transformation,char *state)
	{
		if(origin>=n) throw std::out_of_range("Using a non-existent point as the source in Function \"SSP_Dijkstra\".");
		struct Node
		{
			std::size_t id;
			S dis;
			bool operator <(const Node &rhs) const {return rhs.dis<dis;}
		};
		std::priority_queue <Node> q;
		auto dis=std::make_unique<S[]>(n);
		std::fill_n(state,n,0);
		Node cur;
		q.push({origin,dis[origin]});
		state[origin]=1;
		while(!q.empty())
		{
			cur=q.top();
			q.pop();
			if(state[cur.id]==3) continue;
			state[cur.id]=3;
			visit(G,cur.id,[&](const auto &E)
			{
				S NewValue=dis[cur.id]+transformation(E.information);
				if(!state[E.to]||NewValue<dis[E.to]) state[E.to]=1,dis[E.to]=NewValue,q.push({E.to,NewValue});
			});
		}
		return dis.release();
	}
	template <bool vertex,typename T>
	static std::vector <std::vector<std::size_t>> blocks(const graph <T> &G,bool multiple)
	{
		struct Frame
		{
			std::size_t u,parent;
			#ifdef erase_edge_enable
			std::size_t next;
			#else
			const typename graph<T>::edge *next;
			#endif
		};
		auto CB=G.state.load();
		std::shared_lock lock(CB->sync);
		#ifdef erase_edge_enable
		// 删除会改写后继，只在锁内按原顺序复制端点，不保留边指针。
		// 先在锁外预留空间，重新加锁后以当前图为准。
		auto vertices=CB->head.size(),edges=CB->Esize;
		lock.unlock();
		std::vector <std::size_t> head,to;
		head.reserve(vertices+1);
		to.reserve(edges);
		lock.lock();
		head.reserve(CB->head.size()+1);
		to.reserve(CB->Esize);
		for(auto p:CB->head)
		{
			head.push_back(to.size());
			for(;p;p=p->suc) to.push_back(p->to);
		}
		head.push_back(to.size());
		#else
		// 只头插时既有后继不变，保留控制块并在锁内仅复制表头。
		const auto head=CB->head;
		#endif
		std::size_t n=CB->head.size(),index=0;
		lock.unlock();
		std::vector <std::size_t> dfn(n),low(n),stack;
		std::vector <Frame> dfs;
		std::vector <std::vector<std::size_t>> ans;
		auto visit=[&](std::size_t u,std::size_t parent)
		{
			dfn[u]=low[u]=++index;
			stack.push_back(u);
			dfs.push_back({u,parent,head[u]});
		};
		auto emit=[&](std::size_t last)
		{
			ans.emplace_back();
			do
			{
				ans.back().push_back(stack.back());
				stack.pop_back();
			}
			while(ans.back().back()!=last);
		};
		for(std::size_t root=0;root<n;++root)
		{
			if(dfn[root]) continue;
			visit(root,n);
			while(!dfs.empty())
			{
				auto &f=dfs.back();
				auto u=f.u;
				#ifdef erase_edge_enable
				if(f.next<head[u+1])
				#else
				if(f.next)
				#endif
				{
					#ifdef erase_edge_enable
					auto v=to[f.next++];
					#else
					auto v=f.next->to;
					f.next=f.next->suc;
					#endif
					if(v==f.parent)
					{
						if(multiple) f.parent=n;
						continue;
					}
					if(!dfn[v]) visit(v,u);
					else low[u]=std::min(low[u],dfn[v]);
					continue;
				}
				dfs.pop_back();
				if(!vertex&&low[u]==dfn[u]) emit(u);
				if(!dfs.empty())
				{
					auto p=dfs.back().u;
					low[p]=std::min(low[p],low[u]);
					if(vertex&&low[u]>=dfn[p]) emit(u),ans.back().push_back(p);
				}
			}
			if(vertex)
			{
				if(index==dfn[root]) ans.push_back({root});
				stack.pop_back();
			}
		}
		return ans;
	}
	template <typename T,typename S>
	static graph <S> bounded(bool,const graph <T>&,std::size_t,std::size_t,S (*)(const T&),S (*)(const T&));
	template <typename T>
	struct edge{std::size_t nxt,to;T capacity;};
	template <typename T>
	using row=std::conditional_t<std::is_arithmetic_v<T>,std::pmr::map<std::size_t,T>,std::map<std::size_t,T>>;
	template <typename T>
	static std::size_t build_graph(std::size_t,row<T>*,std::size_t*,edge <T>*);
	template <typename T>
	static void DFS1validity(std::size_t*,edge <T>*,char*,std::size_t);
	template <typename T>
	static void DFS2validity(std::size_t*,edge <T>*,char*,std::size_t);
	template <typename T>
	static void HLPP(std::size_t,std::size_t*,edge <T>*,char*,std::size_t,std::size_t,T*);
	template <typename T>
	static std::size_t DFSsimplify(char*,std::size_t*,std::size_t*,edge <T>*,T*,std::size_t,std::size_t,T* _=nullptr);
	template <typename T,typename S>
	friend graph <S> maximum_flow(const graph <T>&,std::size_t,std::size_t,S (*)(const T&));
	template <typename T,typename S>
	friend graph <S> bound_minimum_flow(const graph <T>&,std::size_t,std::size_t,S (*)(const T&),S (*)(const T&));
	template <typename T,typename S>
	friend graph <S> bound_maximum_flow(const graph <T>&,std::size_t,std::size_t,S (*)(const T&),S (*)(const T&));
};
template <typename T,typename S>
S *graph_dijkstra_impl(const graph <T> &G,std::size_t origin,S (*transformation)(const T&),char *state)
{
	return PrivateGraphContent::shortest<graph<T>,S>(G,G.vertices_size(),origin,transformation,state);
}
template <typename T,typename S>
S *SSP_Dijkstra(const graph <T> &G,std::size_t origin,S (*transformation)(const T&))
{
	auto n=G.vertices_size();
	auto state=std::make_unique_for_overwrite<char[]>(n);
	return PrivateGraphContent::shortest<graph<T>,S>(G,n,origin,transformation,state.get());
}
template <typename T,typename S=T>
S *SSP_SPFA(const graph <T> &G,std::size_t origin,S (*transformation)(const T&)=[](const T &x){return x;})
{
	std::size_t n=G.vertices_size();
	if(origin>=n) throw std::out_of_range("Using a non-existent point as the source in Function \"SSP_SPFA\".");
	std::queue <std::size_t> q;
	auto dis=std::make_unique<S[]>(n);
	auto inqueue_storage=std::make_unique<bool[]>(n);
	auto *inqueue=inqueue_storage.get();
	auto cnt_storage=std::make_unique<std::size_t[]>(n);
	auto *cnt=cnt_storage.get();
	q.push(origin);
	inqueue[origin]=true;
	cnt[origin]=1;
	while(!q.empty())
	{
		std::size_t cur=q.front();
		q.pop();
		inqueue[cur]=false;
		for(const auto &E:G[cur])
		{
			S NewValue=dis[cur]+transformation(E.information);
			if(!cnt[E.to]||NewValue<dis[E.to])
			{
				dis[E.to]=NewValue;
				cnt[E.to]=cnt[cur]+1;
				if(cnt[E.to]>n) return nullptr;
				if(!inqueue[E.to]) q.push(E.to),inqueue[E.to]=true;
			}
		}
	}
	return dis.release();
}
template <typename T,typename S=T>
S **ASP_Floyd(const graph <T> &G,S (*transformation)(const T&)=[](const T &x){return x;})
{
	std::size_t n=G.vertices_size();
	std::vector <std::vector<unsigned char>> vis(n,std::vector<unsigned char>(n));
	std::vector <std::unique_ptr<S[]>> dis(n);
	for(std::size_t i=0;i<n;++i)
		dis[i]=std::make_unique<S[]>(n);
	for(std::size_t i=0;i<n;++i)
	{
		vis[i][i]=true;
		for(const auto &E:G[i])
		{
			S NewValue=transformation(E.information);
			if(!vis[i][E.to]) dis[i][E.to]=NewValue,vis[i][E.to]=true;
			else if(NewValue<dis[i][E.to]) dis[i][E.to]=NewValue;
			if(dis[i][i]<S()) return nullptr;
		}
	}
	for(std::size_t k=0;k<n;++k)
		for(std::size_t i=0;i<n;++i)
		{
			if(!vis[i][k]) continue;
			auto *row=dis[i].get(),*pivot=dis[k].get();
			auto *seen=vis[i].data(),*reachable=vis[k].data();
			for(std::size_t j=0;j<n;++j)
			{
				if(!reachable[j]) continue;
				S NewValue=row[k]+pivot[j];
				if(!seen[j]||NewValue<row[j])
				{
					row[j]=NewValue,seen[j]=true;
					if(i==j&&NewValue<S()) return nullptr;
				}
			}
		}
	S **result=new S*[n];
	for(std::size_t i=0;i<n;++i)
		result[i]=dis[i].release();
	return result;
}
template <typename T,typename S>
S **ASP_Johnson(const graph <T> &G,S (*transformation)(const T&))
{
	std::size_t n=G.vertices_size();
	std::unique_ptr <S[]> h;
	{
		graph <S> eG(n+1);
		for(std::size_t i=0;i<n;++i)
		{
			for(const auto &E:G[i])
				eG.add_edge(E.from,E.to,transformation(E.information));
			eG.add_edge(n,i,S());
		}
		h.reset(SSP_SPFA(eG,n));
		if(h==nullptr) return nullptr;
	}
	struct arc
	{
		std::size_t to;
		S information;
	};
	std::vector <std::vector<arc>> rows(n);
	for(std::size_t i=0;i<n;++i)
	{
		for(const auto &E:G[i])
			rows[i].push_back({E.to,transformation(E.information)+h[E.from]-h[E.to]});
		std::reverse(rows[i].begin(),rows[i].end());
	}
	std::vector <std::unique_ptr<S[]>> dis(n);
	std::vector <char> state(n);
	for(std::size_t i=0;i<n;++i)
	{
		dis[i].reset(PrivateGraphContent::shortest<decltype(rows),S>(rows,n,i,[](const S &x){return x;},state.data()));
		for(std::size_t j=0;j<n;++j)
			if(state[j]) dis[i][j]=dis[i][j]-h[i]+h[j];
	}
	S **result=new S*[n];
	for(std::size_t i=0;i<n;++i)
		result[i]=dis[i].release();
	return result;
}
template <typename T,typename S=T>
std::size_t *minimum_spanning_forest(const graph <T> &G,S (*transformation)(const T&)=[](const T &x){return x;})
{
	struct Node
	{
		std::size_t id,father;
		S v;
		bool operator <(const Node &rhs) const {return rhs.v<v;}
	};
	std::size_t n=G.vertices_size(),origin=0;
	auto parent=std::make_unique_for_overwrite<std::size_t[]>(n);
	auto v_storage=std::make_unique<S[]>(n);
	auto *v=v_storage.get();
	std::priority_queue <Node> q;
	auto state_storage=std::make_unique<char[]>(n);
	auto *state=state_storage.get();
	Node cur;
	while(true)
	{
		while(origin<n&&state[origin]) ++origin;
		if(origin==n) break;
		q.push({origin,origin,v[origin]});
		state[origin]=1;
		while(!q.empty())
		{
			cur=q.top();
			q.pop();
			if(state[cur.id]==3) continue;
			state[cur.id]=3;
			parent[cur.id]=cur.father;
			for(const auto &E:G[cur.id])
			{
				if(state[E.to]==3) continue;
				S NewValue=transformation(E.information);
				if(!state[E.to]||NewValue<v[E.to]) state[E.to]=1,v[E.to]=NewValue,q.push({E.to,cur.id,NewValue});
			}
		}
	}
	return parent.release();
}
template <typename T>
std::size_t PrivateGraphContent::build_graph(std::size_t n,row<T> *out,std::size_t *head,edge <T> *e)
{
	std::size_t cnt_edge=0;
	for(std::size_t i=0;i<n;++i)
		for(const auto &j:out[i])
		{
			auto p=out[j.first].find(i);
			if(i>j.first&&p!=out[j.first].end()) continue;
			e[cnt_edge]={head[i],j.first,j.second};
			head[i]=cnt_edge++;
			e[cnt_edge]={head[j.first],i,p==out[j.first].end()?T():p->second};
			head[j.first]=cnt_edge++;
		}
	return cnt_edge;
}
template <typename T>
void PrivateGraphContent::DFS1validity(std::size_t *head,PrivateGraphContent::edge <T> *e,char *validity,std::size_t cur)
{
	std::vector <std::size_t> stack={cur};
	validity[cur]|=1;
	while(!stack.empty())
	{
		cur=stack.back();
		stack.pop_back();
		for(std::size_t i=head[cur];~i;i=e[i].nxt)
		{
			std::size_t v=e[i].to;
			if(!(validity[v]&1)&&T()<e[i].capacity) validity[v]|=1,stack.push_back(v);
		}
	}
}
template <typename T>
void PrivateGraphContent::DFS2validity(std::size_t *head,PrivateGraphContent::edge <T> *e,char *validity,std::size_t cur)
{
	std::vector <std::size_t> stack={cur};
	validity[cur]|=2;
	while(!stack.empty())
	{
		cur=stack.back();
		stack.pop_back();
		for(std::size_t i=head[cur];~i;i=e[i].nxt)
		{
			std::size_t v=e[i].to;
			if(!(validity[v]&2)&&T()<e[i^1].capacity) validity[v]|=2,stack.push_back(v);
		}
	}
}
template <typename T>
void PrivateGraphContent::HLPP(std::size_t n,std::size_t *head,edge <T> *e,char *validity,std::size_t source,std::size_t sink,T *surplus)
{
	std::vector <std::size_t> height(n,-1);
	std::size_t ValidVertices=0;
	for(std::size_t i=0;i<n;++i) ValidVertices+=validity[i]==3;
	height[sink]=0;
	std::queue <std::size_t> q;
	q.push(sink);
	while(!q.empty())
	{
		std::size_t cur=q.front();
		q.pop();
		if(cur==source) continue;
		for(std::size_t i=head[cur];~i;i=e[i].nxt)
			if(validity[e[i].to]==3&&height[e[i].to]>height[cur]+1&&T()<e[i^1].capacity) height[e[i].to]=height[cur]+1,q.push(e[i].to);
	}
	height[source]=ValidVertices;
	std::fill_n(validity,n,0);
	validity[sink]=validity[source]=1;
	std::vector <std::size_t> gap(ValidVertices+1,-1),prev(n),next(n);
	std::size_t highest=0;
	auto add=[&](std::size_t u)
	{
		auto h=height[u];
		highest=std::max(highest,h);
		prev[u]=-1,next[u]=gap[h];
		if(~next[u]) prev[next[u]]=u;
		gap[h]=u;
	};
	for(std::size_t i=0;i<n;++i)
		if(~height[i]&&i!=source&&i!=sink) add(i);
	// 每次只取最高活跃点，断层上方不会有待处理的点。
	std::vector <std::size_t> active(2*ValidVertices+2,-1),link(n);
	std::size_t level=0;
	auto activate=[&](std::size_t u)
	{
		auto h=height[u];
		level=std::max(level,h);
		link[u]=active[h],active[h]=u,validity[u]=1;
	};
	for(std::size_t i=head[source];~i;i=e[i].nxt)
		if(~height[e[i].to]&&T()<e[i].capacity)
		{
			surplus[e[i].to]=e[i].capacity;
			e[i^1].capacity=e[i].capacity+e[i^1].capacity;
			e[i].capacity=T();
			if(e[i].to!=sink) activate(e[i].to);
		}
	while(level)
	{
		if(!~active[level]) {--level;continue;}
		std::size_t cur=active[level],MinHeight=-1;
		active[level]=link[cur];
		validity[cur]=0;
		for(std::size_t i=head[cur];~i;i=e[i].nxt)
		{
			if(T()<e[i].capacity&&height[cur]==height[e[i].to]+1)
			{
				T flow=surplus[cur]<e[i].capacity?surplus[cur]:e[i].capacity;
				e[i].capacity=e[i].capacity-flow,e[i^1].capacity=e[i^1].capacity+flow;
				surplus[cur]=surplus[cur]-flow,surplus[e[i].to]=surplus[e[i].to]+flow;
				if(!validity[e[i].to]) activate(e[i].to);
				if(!(T()<surplus[cur])) break;
			}
			if(T()<e[i].capacity&&height[e[i].to]<MinHeight) MinHeight=height[e[i].to];
		}
		if(T()<surplus[cur])
		{
			if(height[cur]<=ValidVertices)
			{
				if(~next[cur]) prev[next[cur]]=prev[cur];
				(~prev[cur]?next[prev[cur]]:gap[height[cur]])=next[cur];
				if(!~gap[height[cur]])
				{
					while(highest>height[cur])
					{
						for(std::size_t v=gap[highest];~v;v=next[v])
							height[v]=ValidVertices+1;
						gap[highest--]=-1;
					}
					height[cur]=ValidVertices+1;
				}
				else
				{
					height[cur]=MinHeight+1;
					if(height[cur]<=ValidVertices) add(cur);
				}
			}
			else height[cur]=MinHeight+1;
			activate(cur);
		}
	}
}
template <typename T>
std::size_t PrivateGraphContent::DFSsimplify(char *validity,std::size_t *depth,std::size_t *head,edge <T> *e,T *surplus,std::size_t cur,std::size_t dep,T *cut)
{
	struct Frame
	{
		std::size_t u,*link;
	};
	std::vector <Frame> path;
	auto visit=[&](std::size_t u)
	{
		validity[u]=1;
		depth[u]=dep+path.size();
		path.push_back({u,head+u});
	};
	visit(cur);
	while(!path.empty())
	{
		auto &frame=path.back();
		std::size_t i=*frame.link;
		if(!~i)
		{
			validity[frame.u]=3;
			path.pop_back();
			if(!path.empty()) path.back().link=&e[*path.back().link].nxt;
			continue;
		}
		std::size_t v=e[i].to;
		if(!validity[v])
		{
			surplus[depth[frame.u]]=e[i].capacity;
			visit(v);
		}
		else if(validity[v]==1)
		{
			T amount=e[i].capacity;
			for(std::size_t j=depth[v];j<depth[frame.u];++j)
				if(surplus[j]<amount) amount=surplus[j];
			// 逐边消环，保留起点的游标以便重新检查剩余流量。
			while(true)
			{
				auto &top=path.back();
				auto &edge=e[*top.link];
				edge.capacity=edge.capacity-amount;
				if(!(T()<edge.capacity)) *top.link=edge.nxt;
				if(top.u==v) break;
				validity[top.u]=0;
				path.pop_back();
			}
		}
		else frame.link=&e[i].nxt;
	}
	return -1;
}
template <typename T,typename S>
graph <S> maximum_flow(const graph <T> &G,std::size_t source,std::size_t sink,S (*transformation)(const T&))
{
	std::size_t n=G.vertices_size();
	if(source>=n) throw std::out_of_range("Using a non-existent point as the source in Function \"maximum_flow\".");
	if(sink>=n) throw std::out_of_range("Using a non-existent point as the sink in Function \"maximum_flow\".");
	if(source==sink) throw std::logic_error("The source and sink must be different in Function \"maximum_flow\".");
	std::pmr::monotonic_buffer_resource pool;
	std::pmr::vector <PrivateGraphContent::row<S>> out_storage(n,&pool);
	auto *out=out_storage.data();
	for(std::size_t i=0;i<n;++i)
		PrivateGraphContent::visit(G,i,[&](const auto &E)
		{
			if(E.from==E.to) return;
			S NewValue=transformation(E.information);
			if(S()<NewValue)
			{
				auto &capacity=out[E.from][E.to];
				capacity=capacity+NewValue;
			}
		});
	auto head_storage=std::make_unique_for_overwrite<std::size_t[]>(n);
	auto *head=head_storage.get();
	auto e_storage=std::make_unique_for_overwrite<PrivateGraphContent::edge <S>[]>(G.edges_size()<<1);
	auto *e=e_storage.get();
	std::fill_n(head,n,-1);
	PrivateGraphContent::build_graph(n,out,head,e);
	auto validity_storage=std::make_unique<char[]>(n);
	auto *validity=validity_storage.get();
	validity[source]=validity[sink]=3;
	PrivateGraphContent::DFS1validity(head,e,validity,source);
	PrivateGraphContent::DFS2validity(head,e,validity,sink);
	auto surplus_storage=std::make_unique<S[]>(n);
	auto *surplus=surplus_storage.get();
	PrivateGraphContent::HLPP(n,head,e,validity,source,sink,surplus);
	for(std::size_t i=0;i<n;++i)
		for(std::size_t j=head[i],r=-1;~j;j=e[j].nxt)
		{
			const auto &p=out[i].find(e[j].to);
			if(p!=out[i].end()&&e[j].capacity<p->second) e[r=j].capacity=p->second-e[j].capacity;
			else (~r?e[r].nxt:head[i])=e[j].nxt;
		}
	validity[source]=validity[sink]=0;
	surplus[source]=surplus[sink]=S();
	auto depth_storage=std::make_unique<std::size_t[]>(n);
	auto *depth=depth_storage.get();
	PrivateGraphContent::DFSsimplify(validity,depth,head,e,surplus,source,0);
	graph <S> ansG(n);
	for(std::size_t i=0;i<n;++i)
		if(validity[i])
			for(std::size_t j=head[i];~j;j=e[j].nxt)
				ansG.add_edge(i,e[j].to,e[j].capacity);
	return ansG;
}
template <typename T,typename S>
graph <S> PrivateGraphContent::bounded(bool maximum,const graph <T> &G,std::size_t source,std::size_t sink,S (*transformation_LowerBound)(const T&),S (*transformation_UpperBound)(const T&))
{
	std::size_t n=G.vertices_size();
	if(source>=n) throw std::out_of_range("Using a non-existent point as the source in Function \"maximum_flow\".");
	if(sink>=n) throw std::out_of_range("Using a non-existent point as the sink in Function \"maximum_flow\".");
	if(source==sink) throw std::logic_error(maximum?"The source and sink must be different in Function \"bound_maximum_flow\".":"The source and sink must be different in Function \"bound_minimum_flow\".");
	std::pmr::monotonic_buffer_resource pool;
	std::pmr::vector <PrivateGraphContent::row<S>> out_storage(n,&pool);
	auto *out=out_storage.data();
	auto surplus_storage=std::make_unique<S[]>(n+2);
	auto *surplus=surplus_storage.get();
	std::pmr::vector <row<S>> lower(n,&pool);
	S inSum=S();
	for(std::size_t i=0;i<n;++i)
		PrivateGraphContent::visit(G,i,[&](const auto &E)
		{
			if(E.from==E.to) return;
			S L=transformation_LowerBound(E.information),U=transformation_UpperBound(E.information);
			if(U<L||U<S()) throw std::runtime_error("There is no feasible flow.");
			if(L<S()) L=S();
			if(S()<L)
			{
				auto &value=lower[E.from][E.to];
				value=value+L;
			}
			if(L<U)
			{
				auto &capacity=out[E.from][E.to];
				capacity=capacity+(U-L);
			}
			surplus[E.from]=surplus[E.from]-L;surplus[E.to]=surplus[E.to]+L;
		});
	for(std::size_t i=0;i<n;++i) if(S()<surplus[i]) inSum=inSum+surplus[i];
	auto head_storage=std::make_unique_for_overwrite<std::size_t[]>(n+2);
	auto *head=head_storage.get();
	auto e_storage=std::make_unique_for_overwrite<PrivateGraphContent::edge <S>[]>(G.edges_size()+n+1<<1);
	auto *e=e_storage.get();
	std::fill_n(head,n+2,-1);
	std::size_t cnt_edge=PrivateGraphContent::build_graph(n,out,head,e);
	// 辅助边独立存放，不能覆盖原图中的汇到源边。
	auto original=std::vector <std::size_t>(head,head+n);
	e[cnt_edge]={head[sink],source,inSum};
	head[sink]=cnt_edge++;
	e[cnt_edge]={head[source],sink,S()};
	head[source]=cnt_edge++;
	for(std::size_t i=0;i<n;++i)
		if(S()<surplus[i])
		{
			e[cnt_edge]={head[n],i,surplus[i]};
			head[n]=cnt_edge++;
			e[cnt_edge]={head[i],n,S()};
			head[i]=cnt_edge++;
		}
		else if(surplus[i]<S())
		{
			e[cnt_edge]={head[i],n+1,S()-surplus[i]};
			head[i]=cnt_edge++;
			e[cnt_edge]={head[n+1],i,S()};
			head[n+1]=cnt_edge++;
		}
	auto validity_storage=std::make_unique<char[]>(n+2);
	auto *validity=validity_storage.get();
	if(S()<inSum)
	{
		validity[n]=validity[n+1]=3;
		DFS1validity(head,e,validity,n);
		DFS2validity(head,e,validity,n+1);
		std::fill_n(surplus,n,S());
		HLPP(n+2,head,e,validity,n,n+1,surplus);
		for(std::size_t i=head[n];~i;i=e[i].nxt)
			if(S()<e[i].capacity) throw std::runtime_error("There is no feasible flow.");
	}
	std::copy(original.begin(),original.end(),head);
	std::fill_n(validity,n,0);
	std::fill_n(surplus,n,S());
	if(!maximum) std::swap(source,sink);
	validity[source]=validity[sink]=3;
	DFS1validity(head,e,validity,source);
	DFS2validity(head,e,validity,sink);
	HLPP(n,head,e,validity,source,sink,surplus);
	graph <S> result(n);
	for(std::size_t i=0;i<n;++i)
	{
		for(std::size_t j=head[i];~j;j=e[j].nxt)
		{
			auto p=out[i].find(e[j].to);
			if(p==out[i].end()||!(e[j].capacity<p->second)) continue;
			auto &value=lower[i][e[j].to];
			value=value+(p->second-e[j].capacity);
		}
		for(const auto &item:lower[i])
			if(S()<item.second) result.add_edge(i,item.first,item.second);
	}
	return result;
}
template <typename T,typename S>
graph <S> bound_minimum_flow(const graph <T> &G,std::size_t source,std::size_t sink,S (*transformation_LowerBound)(const T&),S (*transformation_UpperBound)(const T&))
{
	return PrivateGraphContent::bounded(false,G,source,sink,transformation_LowerBound,transformation_UpperBound);
}
template <typename T,typename S>
graph <S> bound_maximum_flow(const graph <T> &G,std::size_t source,std::size_t sink,S (*transformation_LowerBound)(const T&),S (*transformation_UpperBound)(const T&))
{
	return PrivateGraphContent::bounded(true,G,source,sink,transformation_LowerBound,transformation_UpperBound);
}
template <typename T>
std::vector <std::vector<std::size_t>> SCC(const graph <T> &G)
{
	auto CB=G.state.load();
	std::shared_lock lock(CB->sync);
	std::size_t n=CB->head.size(),index=0;
	using Iterator=const typename graph<T>::edge*;
	struct Frame
	{
		std::size_t id;
		Iterator next;
	};
	std::vector <std::size_t> dfn(n),low(n),stack;
	std::vector <Frame> dfs;
	std::vector <char> active(n);
	std::vector <std::vector<std::size_t>> ans;
	auto visit=[&](std::size_t u)
	{
		dfn[u]=low[u]=++index;
		stack.push_back(u);
		active[u]=1;
		dfs.push_back({u,CB->head[u]});
	};
	for(std::size_t i=0;i<n;++i)
	{
		if(dfn[i]) continue;
		visit(i);
		while(!dfs.empty())
		{
			auto &frame=dfs.back();
			std::size_t u=frame.id;
			if(frame.next)
			{
				std::size_t v=frame.next->to;
				frame.next=frame.next->suc;
				if(!dfn[v]) visit(v);
				else if(active[v]) low[u]=std::min(low[u],dfn[v]);
				continue;
			}
			dfs.pop_back();
			if(!dfs.empty())
			{
				std::size_t parent=dfs.back().id;
				low[parent]=std::min(low[parent],low[u]);
			}
			if(low[u]!=dfn[u]) continue;
			auto &component=ans.emplace_back();
			do
			{
				component.push_back(stack.back());
				active[stack.back()]=0;
				stack.pop_back();
			}
			while(component.back()!=u);
		}
	}
	return ans;
}
template <typename T>
std::vector <std::vector<std::size_t>> VBC(const graph <T> &G)
{
	return PrivateGraphContent::blocks<true>(G,true);
}
template <typename T>
std::vector <std::vector<std::size_t>> EBC(const graph <T> &G,bool multiple_edges)
{
	return PrivateGraphContent::blocks<false>(G,multiple_edges);
}
#endif
