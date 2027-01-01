#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#include <algorithm>
#include <cassert>
#include <chrono>
#include <iostream>
#include <numeric>
#include <random>
#include <graph.h>
#ifndef GRAPH_ONLY9
#include <inth.h>
#include <ordered_array.h>
#include <sequence.h>
#include <polynomial.h>
#endif
using Clock9=std::chrono::steady_clock;
void memory9(const char *phase)
{
	PROCESS_MEMORY_COUNTERS_EX p{};
	if(!GetProcessMemoryInfo(GetCurrentProcess(),(PROCESS_MEMORY_COUNTERS*)&p,sizeof(p))) std::abort();
	std::cout<<phase<<','<<p.PrivateUsage<<','<<p.PeakPagefileUsage<<'\n';
}
template <typename F>
void measure9(const char *name,int count,F run)
{
	auto start=Clock9::now();
	unsigned long long sum=0;
	for(int i=0;i<count;++i)
		sum=sum*31+run(i);
	std::cout<<name<<','<<std::chrono::duration<double,std::milli>(Clock9::now()-start).count()<<','<<sum<<'\n';
}
int main(int argc,char **argv)
{
	std::mt19937 rng((argc>1?std::atoi(argv[1]):1));
	int mode=argc>2?std::atoi(argv[2]):0;
	if(mode) memory9("idle");
	if(!mode||mode==1)
	{
		const int n=20000;
		graph <int> g(n);
		auto add=[&](int i,int j)
		{
			g.add_edge(i,j,1);
			g.add_edge(j,i,1);
		};
		auto hash=[](const auto &groups)
		{
			unsigned long long h=groups.size();
			for(const auto &a:groups)
			{
				h=h*31+a.size();
				for(auto x:a)
					h=h*31+x;
			}
			return h;
		};
		for(int i=1;i<n;++i)
			add(i-1,i);
		measure9("VBCchain",1,[&](int){return hash(VBC(g));});
		measure9("EBCchain",1,[&](int){return hash(EBC(g,false));});
		for(int i=0;i<n*2;++i)
			add(rng()%n,rng()%n);
		measure9("VBC",1,[&](int){return hash(VBC(g));});
		measure9("EBC",1,[&](int){return hash(EBC(g,true));});
		if(mode) memory9("built");
	}
	#ifndef GRAPH_ONLY9
	if(!mode||mode==2)
	{
		using V=std::vector <unsigned int>;
		auto convert=[&](const char *name,unsigned from,unsigned to,int size)
		{
			V x(size);
			for(auto &d:x)
				d=rng()%from;
			measure9(name,size<1000?20:1,[&](int)
			{
				V out;
				base_conversion(from,x.begin(),x.end(),to,std::back_inserter(out));
				unsigned long long h=out.size();
				for(auto d:out)
					h=h*31+d;
				return h;
			});
		};
		convert("decimal256",10,2,256);
		convert("decimal4096",10,2,4096);
		convert("decimal16384",10,2,16384);
		convert("binary",2,10,8192);
		convert("mixed",37,13,2048);
		convert("power2",256,2,65536);
		if(mode) memory9("built");
	}
	if(!mode||mode==3)
	{
		using P=polynomial <998244353>;
		P p;
		for(int i=0;i<8192;++i)
			p[i]=rng()%998244353;
		for(int m:{16,128,512,8192})
		{
			std::vector <unsigned int> x(m);
			for(auto &v:x)
				v=rng()%998244353;
			measure9(m==16?"eval16":m==128?"eval128":m==512?"eval512":"eval8192",1,[&](int)
			{
				auto y=x;
				multipoint_evaluation(p,y.begin(),y.end());
				return std::accumulate(y.begin(),y.end(),0ull);
			});
		}
		for(int n:{257,4096})
		{
			std::vector <unsigned int> x(n),y(n);
			std::iota(x.begin(),x.end(),0u);
			for(auto &v:y)
				v=rng()%998244353;
			measure9(n==257?"interp257":"interp4096",n==257?4:1,[&](int)
			{
				auto f=interpolate<998244353>(x.begin(),x.end(),y.begin(),y.end());
				return f(123456);
			});
		}
		if(mode) memory9("built");
	}
	if(!mode||mode==4)
	{
		ordered_array <int> a;
		int n=mode?300000:40000;
		std::vector <int> v(n);
		for(auto &x:v)
			x=rng()%5000;
		measure9("insert",1,[&](int)
		{
			for(int x:v)
				a.insert(x);
			return a.size();
		});
		if(mode) memory9("built");
		measure9("lookup",1,[&](int)
		{
			unsigned long long sum=0;
			for(int x:v)
				sum+=*a.lower_bound(x);
			return sum;
		});
		measure9("erase",1,[&](int)
		{
			for(int x:v)
				a.erase(a.lower_bound(x));
			return a.size();
		});
		if(mode) memory9("empty");
	}
	if(!mode||mode==5)
	{
		dictionary <char> d;
		std::string s(mode?500000:100000,'a');
		auto it=d.insert("a");
		measure9("long_key",1,[&](int)
		{
			d.insert(s.c_str());
			return d.size();
		});
		if(mode) memory9("built");
		measure9("branches",1,[&](int)
		{
			for(int i=0;i<15000;++i)
				d.insert(("x"+std::to_string(i)+"abc").c_str());
			return d.size();
		});
		measure9("process",1,[&](int){d.process();return d.size();});
		measure9("transfer",1,[&](int){d.transfer(s.begin(),s.end());return d.query(it);});
		d.terminate();
		measure9("release",1,[&](int){d=dictionary<char>();return d.size();});
		if(mode) memory9("empty");
	}
	#endif
	if(mode) memory9("released");
}
