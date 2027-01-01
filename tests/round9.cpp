#include <algorithm>
#include <cassert>
#include <atomic>
#include <iostream>
#include <random>
#include <sstream>
#include <thread>
#include <map>
#include <numeric>
#include <display.h>
#include <graph.h>
#include <inth.h>
#include <polynomial.h>
#include <sequence.h>
#include <ordered_array.h>
using U9=unsigned int;
using Digits9=std::vector <U9>;
void radix9()
{
	std::mt19937 rng(962);
	for(U9 a:{2u,3u,10u,37u,256u,44000u,44001u,65536u,99991u,1000000000u})
		for(U9 b:{2u,3u,10u,16u,127u,44000u,65536u,1000000000u})
			for(int n:{63,64,65,97,255,257,513})
			{
				Digits9 x(n),y,z;
				for(auto &v:x)
					v=rng()%a;
				x.back()=a-1;
				for(auto i=x.rbegin();i!=x.rend();++i)
				{
					unsigned long long carry=*i;
					for(auto &d:z)
					{
						carry+=1ull*d*a;
						d=carry%b,carry/=b;
					}
					while(carry) z.push_back(carry%b),carry/=b;
				}
				base_conversion(a,x.begin(),x.end(),b,std::back_inserter(y));
				assert(y==z);
			}
	Digits9 data(512,9),out={17};
	data[63]=10;
	try {base_conversion(10,data.begin(),data.end(),2,std::back_inserter(out));assert(false);}
	catch(const std::domain_error&) {}
	assert(out==Digits9({17}));
	data[63]=9;
	base_conversion(10,data.begin(),data.end(),2,std::back_inserter(data));
	base_conversion(2,data.begin()+512,data.end(),10,std::back_inserter(data));
	assert(std::equal(data.begin(),data.begin()+512,data.end()-512));
}
template <U9 mod>
void poly9()
{
	std::mt19937 rng(917);
	for(int n:{129,257,299,512,513,1025})
	{
		polynomial <mod> f;
		for(int i=0;i<n;++i)
			f[i]=rng()%mod;
		f[n-1]=7;
		for(int m:{9,33,128,129,256,n,n+17})
		{
			Digits9 x(m);
			for(int i=0;i<m;++i)
				x[i]=i%13?i:0;
			auto y=x;
			multipoint_evaluation(f,y.begin(),y.end());
			for(int i=0;i<m;++i)
				assert(y[i]==f(x[i]));
		}
		Digits9 x(n),y;
		std::iota(x.begin(),x.end(),0u);
		std::shuffle(x.begin(),x.end(),rng);
		for(auto &v:x)
		{
			v+=mod;
			y.push_back(f(v));
		}
		assert(interpolate<mod>(x.begin(),x.end(),y.begin(),y.end())==f);
		x.back()=x.front();
		try {interpolate<mod>(x.begin(),x.end(),y.begin(),y.end());assert(false);}
		catch(const std::invalid_argument&) {}
	}
}
void blocks9()
{
	std::mt19937 rng(900);
	for(int trial=0;trial<300;++trial)
	{
		int n=1+rng()%8;
		graph <int> g(n);
		std::vector <std::pair<int,int>> edges;
		for(int i=0;i<trial%21;++i)
		{
			int u=rng()%n,v=rng()%n;
			edges.emplace_back(u,v);
			g.add_edge(u,v,0);
			g.add_edge(v,u,0);
		}
		for(bool vertex:{false,true})
		{
			bool same[8][8];
			for(auto &row:same)
				std::fill_n(row,8,true);
			int limit=vertex?n:edges.size();
			for(int drop=-1;drop<limit;++drop)
			{
				bool reach[8][8]={};
				for(int i=0;i<n;++i)
					reach[i][i]=true;
				for(int i=0;i<edges.size();++i)
				{
					auto [u,v]=edges[i];
					if(vertex?u==drop||v==drop:i==drop) continue;
					reach[u][v]=reach[v][u]=true;
				}
				for(int k=0;k<n;++k)
					for(int i=0;i<n;++i)
						for(int j=0;j<n;++j)
							reach[i][j]|=reach[i][k]&&reach[k][j];
				for(int i=0;i<n;++i)
					for(int j=0;j<n;++j)
						if(!vertex||(i!=drop&&j!=drop)) same[i][j]&=reach[i][j];
			}
			auto groups=vertex?VBC(g):EBC(g,true);
			bool seen[8][8]={};
			for(const auto &group:groups)
			{
				assert(group.size());
				for(auto i:group)
					for(auto j:group)
					{
						if(i!=j||!vertex) assert(!seen[i][j]);
						seen[i][j]=true;
					}
			}
			for(int i=0;i<n;++i)
				for(int j=0;j<n;++j)
					assert(seen[i][j]==same[i][j]);
		}
	}
}
struct Value9
{
	int value;
	explicit Value9(int x):value(x) {if(x<0) throw x;}
};
void storage9()
{
	dictionary <char,Value9> probe;
	auto first=probe.insert("a",1);
	try {probe.insert("bcd",-1);assert(false);}
	catch(int x) {assert(x==-1);}
	assert(probe.size()==1&&first->value==1&&probe.begin()==first);
	auto second=probe.insert("b",2);
	probe.erase(first);
	assert(!first&&probe.size()==1&&probe.begin()==second);
	probe.erase(second);
	assert(!second&&probe.empty());
	dictionary <char,int> d;
	std::map <std::string,int> ref;
	std::mt19937 rng(901);
	for(int i=0;i<4000;++i)
	{
		auto key=std::to_string(rng()%500);
		if(ref.count(key)&&rng()%2)
		{
			auto it=d.lower_bound(key.c_str());
			d.erase(it);
			ref.erase(key);
		}
		else d.insert(key.c_str(),i),ref[key]=i;
		if(!(i%100))
		{
			auto copy=*d;
			assert(copy.size()==ref.size());
			auto it=copy.begin();
			for(const auto &[s,x]:ref)
			{
				std::string value;
				copy.get(it,std::back_inserter(value));
				assert(value==s&&*it==x);
				++it;
			}
			assert(it==copy.end());
			for(auto p=ref.rbegin();p!=ref.rend();++p)
				assert(*--it==p->second);
		}
	}
	ordered_array <int> a;
	auto zero=a.insert();
	assert(*zero==0);
	auto saved=a.end();
	for(int i=0;i<3000;++i)
		a.insert(i);
	auto copy=*a;
	a.erase(zero);
	assert(!zero&&copy.size()==3001&&a.size()==3000);
	for(int i=0;i<3000;++i)
		assert(a[i]==i);
	a=ordered_array<int>();
	assert(!saved);
	ordered_array <double> decimals;
	auto half=decimals.insert(0.5);
	auto other=*decimals;
	decimals.erase(half);
	assert(!half&&other[0]==0.5);
	dictionary <char,int> words;
	std::vector <std::jthread> jobs;
	for(int i=0;i<8;++i)
		jobs.emplace_back([&,i]()
		{
			for(int j=0;j<500;++j)
			{
				auto h=a.insert(i+j);
				auto k=words.insert(std::to_string(i+8*j).c_str(),j);
				a.erase(h);
				words.erase(k);
				assert(!h);
			}
		});
	jobs.clear();
	assert(a.empty()&&words.empty());
}
#ifdef erase_edge_enable
void concurrent_blocks9()
{
	graph <int> g(256);
	for(int i=0;i<256;++i)
	{
		g.add_edge(i,(i+1)%256,1);
		g.add_edge((i+1)%256,i,1);
	}
	const auto a=VBC(g),b=EBC(g,true);
	std::atomic <bool> ready{};
	std::jthread writer([&]()
	{
		ready.wait(false);
		for(int i=0;i<4096;++i)
		{
			auto x=g.add_edge(i%256,i%256,1);
			auto y=g.add_edge(i%256,i%256,1);
			g.erase_edge(x);
			g.erase_edge(y);
		}
	});
	ready.store(true);
	ready.notify_one();
	for(int i=0;i<128;++i)
	{
		assert(VBC(g)==a);
		assert(EBC(g,true)==b);
	}
	writer.join();
	assert(g.edges_size()==512);
}
#endif
int main()
{
	#ifdef erase_edge_enable
	concurrent_blocks9();
	#endif
	std::ostringstream os;
	os<<display::font_RGB(1,2,3);
	assert(os.str()=="\033[38;2;1;2;3m");
	assert(sieve(100)==25);
	const char *p="ababa";
	assert(match(p,p+5,p,p+3)==2&&LPS(p,p+5)==5);
	buffer <char> b;
	b.emplace('7');
	int x=0;
	assert(fread(b,&x)==1&&x==7);
	radix9();
	blocks9();
	storage9();
	std::jthread t(poly9<998244353>),u(poly9<469762049>);
	poly9<998244353>();
	t.join();
	u.join();
	std::cout<<"Round 9 passed\n";
}
