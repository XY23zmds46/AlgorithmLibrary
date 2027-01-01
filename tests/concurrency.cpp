#define erase_edge_enable
#define inDegree_counter
#define outDegree_counter
#include <cassert>
#include <thread>
#include <vector>
#include <string>
#include <graph.h>
#include <heap.h>
#include <ordered_array.h>
#include <sequence.h>
#include <fastio.h>
template <typename F>
void parallel(F run)
{
	std::vector <std::jthread> workers;
	std::atomic <int> ready=0;
	for(int id=0;id<4;++id)
		workers.emplace_back([&,id]()
		{
			++ready;
			while(ready.load()<4) std::this_thread::yield();
			run(id);
		});
	workers.clear();
}
int main()
{
	heap <int> h[4];
	graph <int> g(2);
	ordered_array <int> a;
	buffer <int> b;
	dictionary <char> d;
	auto first=d.insert("a"),second=d.insert("aa");
	d.process();
	constexpr int rounds=2000;
	parallel([&](int id)
	{
		std::string text="aaaa";
		for(int i=0;i<rounds;++i)
		{
			h[id].insert(i);
			merge(h[id],h[id^1]);
			merge(h[id^2],h[id]);
			auto it=a.insert(i);
			auto copy=it;
			a.erase(it);
			assert(!copy);
			auto e=g.add_edge(0,1,i);
			g.erase_edge(e);
			assert(!e);
			d.transfer(text.begin(),text.end());
			b.emplace(i);
		}
	});
	assert(a.empty()&&!g.edges_size()&&!g.inDegree(1)&&!g.outDegree(0));
	auto anchor=g.add_edge(0,1,7);
	parallel([&](int id)
	{
		for(int i=0;i<rounds;++i)
			if(id&1)
			{
				auto p=g.add_edge(0,1,i);
				g.erase_edge(p);
			}
			else
			{
				auto snapshot=*g;
				assert(snapshot.edges_size()==snapshot.inDegree(1));
				assert(snapshot.edges_size()==snapshot.outDegree(0));
				auto p=anchor;
				++p;
				assert(!p);
				assert(SCC(g).size()==2);
			}
	});
	g.erase_edge(anchor);
	g.resize(0);
	assert(!anchor&&!g.vertices_size());
	g.resize(2);
	assert(d.query(first)==16*rounds&&d.query(second)==12*rounds);
	for(auto &x:h)
		assert(x.size()==4*rounds&&x.top()==0);
	int v,count=0;
	while(b.get(v)) ++count;
	assert(count==4*rounds);
	heap <int> shared;
	graph <int> current(2);
	dictionary <char> words;
	ordered_array <int> array;
	buffer <int> data;
	parallel([&](int id)
	{
		for(int i=0;i<rounds;++i)
			if(id&1)
			{
				shared=heap<int>();
				current=graph<int>(2);
				words=dictionary<char>();
				array=ordered_array<int>();
				data=buffer<int>();
			}
			else
			{
				auto p=shared.insert(i);
				auto q=current.add_edge(0,1,i);
				auto r=words.insert("x");
				auto s=array.insert(i);
				data.emplace(i);
				auto t=shared;
				(void)t.size();
			}
	});
	buffer <char> stream;
	for(int i=0;i<rounds;++i)
		for(char c:std::string("12345 "))
			stream.emplace(c);
	std::atomic <int> read_count=0;
	parallel([&](int)
	{
		int x;
		while(fread(stream,&x))
		{
			assert(x==12345);
			++read_count;
		}
	});
	assert(read_count==rounds);
	parallel([&](int id)
	{
		for(int i=0;i<rounds;++i)
			assert(fwrite(stream,111111+id*111111)==6);
	});
	for(int i=0;i<4*rounds;++i)
	{
		char first,c;
		assert(stream.get(first));
		for(int j=1;j<6;++j)
			assert(stream.get(c)&&c==first);
	}
	ordered_array <int>::iterator saved;
	{
		ordered_array <int> tmp;
		saved=tmp.insert(1);
		assert(tmp.end()+std::numeric_limits<std::ptrdiff_t>::min()==tmp.begin());
	}
	assert(!saved);
}
