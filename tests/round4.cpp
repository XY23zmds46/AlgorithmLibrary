#define erase_edge_enable
#define inDegree_counter
#define outDegree_counter
#include <cassert>
#include <array>
#include <random>
#include <thread>
#include <barrier>
#include <chrono>
#include <condition_variable>
#include <sstream>
#include <set>
#include <heap.h>
#include <graph.h>
#include <sequence.h>
#include <ordered_array.h>
#include <inth.h>
#include <polynomial.h>
#include <display.h>
std::mt19937 rng4(431);
struct Key4
{
	int x;
	static inline int budget=-1;
	bool operator <(const Key4 &rhs) const
	{
		if(!budget) throw 42;
		if(budget>0) --budget;
		return x<rhs.x;
	}
};
void containers4()
{
	heap <Key4> a,b;
	std::vector <heap<Key4>::iterator> handles;
	std::multiset <int> ref;
	for(int i=0;i<1023;++i)
	{
		int x=rng4()%40;
		handles.push_back(a.insert(x));
		ref.insert(x);
	}
	auto extra=b.insert(-1);
	for(int i=0;i<9;++i)
	{
		Key4::budget=i;
		try {merge(a,b);assert(false);}
		catch(int) {}
		Key4::budget=i;
		try {a.insert(-2);assert(false);}
		catch(int) {}
		assert(b.size()==1&&a.size()==1023);
	}
	Key4::budget=0;
	try {a.erase(handles[0]);assert(false);}
	catch(int) {}
	Key4::budget=-1;
	assert(handles[0]&&a.size()==1023);
	merge(a,b);
	b.erase(extra);
	std::shuffle(handles.begin(),handles.end(),rng4);
	for(auto it:handles)
	{
		assert(a.top().x==*ref.begin());
		ref.erase(ref.find(it->x));
		b.erase(it);
		assert(!it&&a.size()==ref.size());
	}
	assert(a.empty());
	dictionary <Key4,int> d;
	Key4 word[]={{1},{2},{3}};
	auto saved=d.insert(word,word+3,1);
	d.insert(word+1,word+3,2);
	Key4::budget=0;
	try {d.erase(saved);assert(false);}
	catch(int) {}
	Key4::budget=-1;
	assert(d.size()==2&&saved);
	d.erase(saved);
	assert(!saved&&d.size()==1);
	ordered_array <int> tree;
	assert(tree.begin()==tree.end());
	for(int i=0;i<2000;++i)
		tree.insert(i/3);
	auto copy=*tree;
	for(int n=2000;n;--n)
	{
		int k=rng4()%n;
		auto it=tree.begin()+k;
		assert(tree.end()-it==n-k&&*it==tree[k]);
		auto next=tree.erase(it);
		assert(!it&&next==tree.begin()+k);
	}
	assert(tree.empty()&&copy.size()==2000);
}
void graph4()
{
	graph <int>::edge_iterator expired;
	{
		graph <int> g(2);
		expired=g.add_edge(0,0,1);
		g.add_edge(0,0,2);
		try {g.resize(std::size_t(-1));assert(false);}
		catch(const std::length_error&) {}
		assert(g.vertices_size()==2&&g.inDegree(0)==2&&g.outDegree(0)==2);
		auto copy=*g;
		assert(copy[0].begin()->information==2);
		std::barrier start(3);
		auto reader=[&,it=expired]() mutable
		{
			start.arrive_and_wait();
			for(int i=0;i<10000;++i)
			{
				auto p=it;
				++p;
				assert(!p);
			}
		};
		std::jthread x(reader),y(reader);
		start.arrive_and_wait();
		g.erase_edge(expired);
		for(int i=0;i<20000;++i)
			g.erase_edge(g.add_edge(0,1,i));
		assert(!expired&&g.edges_size()==1);
		expired=g[0].begin();
	}
	assert(!expired);
	for(int test=0;test<350;++test)
	{
		const int n=7;
		graph <int> g(n);
		int cap[n][n]={},balance[n]={};
		for(int j=0;j<test%90;++j)
		{
			int u=rng4()%n,v=rng4()%n,w=rng4()%10;
			cap[u][v]+=w;
			g.add_edge(u,v,w);
		}
		int best=100000;
		for(int mask=1;mask<1<<(n-1);mask+=2)
		{
			int cut=0;
			for(int i=0;i<n;++i)
				for(int j=0;j<n;++j)
					if((mask>>i&1)&&!(mask>>j&1)) cut+=cap[i][j];
			best=std::min(best,cut);
		}
		auto f=maximum_flow(g,0,n-1);
		for(int i=0;i<n;++i)
			for(auto &e:f[i])
			{
				assert(e.information>=0&&(cap[i][e.to]-=e.information)>=0);
				balance[i]-=e.information,balance[e.to]+=e.information;
			}
		assert(balance[0]==-best&&balance[n-1]==best);
		for(int i=1;i<n-1;++i)
			assert(!balance[i]);
		auto a=ASP_Floyd(g),b=ASP_Johnson(g);
		for(int i=0;i<n;++i)
		{
			auto c=SSP_SPFA(g,i);
			for(int j=0;j<n;++j)
				assert(a[i][j]==b[i][j]&&c[j]==a[i][j]);
			delete[] c;delete[] a[i];delete[] b[i];
		}
		delete[] a;delete[] b;
	}
	graph <int> g(3);
	g.add_edge(0,1,-2);
	g.add_edge(1,0,1);
	assert(!ASP_Floyd(g)&&!ASP_Johnson(g)&&!SSP_SPFA(g,0));
}
template <unsigned int mod>
void series4()
{
	using P=polynomial <mod>;
	for(int n:{15,32,33,63,65,129})
	{
		P p,x={0,1};
		for(int i=0;i<n;++i)
			p[i]=rng4()%100;
		P q=p*p;
		for(int i=0;i<n*2-1;++i)
		{
			unsigned int sum=0;
			for(int j=std::max(0,i-n+1);j<=std::min(i,n-1);++j)
				sum+=p[j]*p[i-j];
			assert(q[i]==sum);
		}
		auto s=sin(x,n),t=tan(x,n),e=exp(x,n);
		assert(arcsin(s,n)==x&&arctan(t,n)==x);
		for(int i=1;i<n;++i)
			assert(1ull*i*e[i]%mod==e[i-1]);
		x[50000]=1;
		assert(arcsin(x,n)==arcsin(P({0,1}),n)&&arctan(x,n)==arctan(P({0,1}),n));
	}
}
void boundaries4()
{
	dictionary <unsigned char,int> d;
	for(int i=255;~i;--i)
	{
		unsigned char key=i;
		d.insert(&key,&key+1,i);
	}
	auto copy=*d;
	auto it=copy.begin();
	for(int i=0;i<256;++i)
	{
		assert(*it==i);
		it=copy.erase(it);
	}
	assert(copy.empty()&&d.size()==256);
	auto last=d.end();
	for(int i=255;~i;--i)
		assert(*--last==i);
	graph <int> forest(5);
	for(auto [u,v,w]:{std::array<int,3>{0,1,5},{1,2,1},{0,2,3},{3,4,-2}})
	{
		forest.add_edge(u,v,w);
		forest.add_edge(v,u,w);
	}
	auto parent=minimum_spanning_forest(forest);
	assert(parent[0]==0&&parent[1]==2&&parent[2]==0&&parent[3]==3&&parent[4]==3);
	delete[] parent;
	matrix <double> ill={{1.,1.},{1.,1.0001}};
	assert(rank(ill)==2&&std::abs(determinant(ill)-0.0001)<1e-12);
	auto id=ill*inverse(ill);
	for(int i=0;i<2;++i)
		for(int j=0;j<2;++j)
			assert(std::abs(id.at(i,j)-(i==j))<1e-9);
	polynomial <17> p={1,1};
	p[18]=1;
	try {p*=p;assert(false);}
	catch(const std::overflow_error&) {}
}
int main()
{
	std::jthread timeout([](std::stop_token stop)
	{
		std::condition_variable_any event;
		std::mutex sync;
		std::unique_lock lock(sync);
		event.wait_for(lock,stop,std::chrono::seconds(120),[](){return false;});
		if(!stop.stop_requested()) std::abort();
	});
	boundaries4();
	containers4();
	graph4();
	series4<998244353>();
	series4<469762049>();
	for(int n:{288,289,576,999,4097})
	{
		auto a=string_conversion(std::string(n,'9').c_str());
		std::string result;
		to_string(a*a,std::back_inserter(result));
		assert(result==std::string(n-1,'9')+"8"+std::string(n-1,'0')+"1");
		buffer <char> b;
		assert(fwrite(b,a)==std::size_t(n));
		inth x;
		assert(fread(b,&x)&&x==a);
	}
	buffer <char> b;
	b.emplace(char(255));
	for(char c:std::string("1e4294967296 2e-4294967296"))
		b.emplace(c);
	double x,y;
	assert(fread(b,&x,&y)==2&&std::isinf(x)&&!y&&!fread(b,&x));
	assert(!integrate([](double v){return v;},0,1,NAN));
	std::ostringstream out;
	out<<std::hex<<display::font_RGB("#ff1020")<<31;
	assert(out.str()=="\033[38;2;255;16;32m1f");
}
