#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#include <cassert>
#include <barrier>
#include <thread>
#include <chrono>
#include <iostream>
#include <random>
#include <graph.h>
#include <heap.h>
#include <inth.h>
#include <polynomial.h>
using Clock8=std::chrono::steady_clock;
void sample(const char *phase)
{
	PROCESS_MEMORY_COUNTERS_EX p{};
	if(!GetProcessMemoryInfo(GetCurrentProcess(),(PROCESS_MEMORY_COUNTERS*)&p,sizeof(p))) std::abort();
	std::cout<<phase<<','<<p.PrivateUsage<<','<<p.PeakPagefileUsage<<','<<p.WorkingSetSize<<','<<p.PeakWorkingSetSize<<'\n';
}
template <typename F>
void measure(const char *name,int count,F run)
{
	auto begin=Clock8::now();
	unsigned long long sum=0;
	for(int i=0;i<count;++i)
		sum=sum*31+run(i);
	std::cout<<name<<','<<std::chrono::duration<double,std::milli>(Clock8::now()-begin).count()<<','<<sum<<'\n';
}
void contention(int n)
{
	heap <int> h;
	const int ops=4000;
	LARGE_INTEGER frequency;
	if(!QueryPerformanceFrequency(&frequency)) std::abort();
	std::barrier gate(n+1);
	std::vector <long long> times(n*ops);
	std::vector <std::jthread> workers;
	for(int i=0;i<n;++i)
		workers.emplace_back([&,i]()
		{
			gate.arrive_and_wait();
			for(int j=0;j<ops;++j)
			{
				LARGE_INTEGER begin,end;
				QueryPerformanceCounter(&begin);
				auto it=h.insert(i+j);
				h.erase(it);
				QueryPerformanceCounter(&end);
				times[i*ops+j]=(end.QuadPart-begin.QuadPart)*1000000000/frequency.QuadPart;
			}
		});
	auto start=Clock8::now();
	gate.arrive_and_wait();
	workers.clear();
	double seconds=std::chrono::duration<double>(Clock8::now()-start).count();
	assert(h.empty());
	std::sort(times.begin(),times.end());
	std::cout<<n<<','<<n*ops/seconds<<','<<times[n*ops*95/100-1]<<','<<times[n*ops*99/100-1]<<'\n';
}
int main(int argc,char **argv)
{
	int seed=(argc>1?std::atoi(argv[1]):1),only=argc>2?std::atoi(argv[2]):0;
	if(only==9) {contention(seed);return 0;}
	std::mt19937 rng(seed);
	auto group=[&](int id){rng.seed(seed+id);return !only||only==id||(only==-1&&(id==1||id==4));};
	if(only>0) sample("idle");
	if(group(1))
	{
		for(int n:{8000,420})
		{
			graph <int> g(n);
			for(int i=0;i<n;++i)
				for(int j=0;j<(n==420?n:7);++j)
					g.add_edge(i,j?rng()%n:(i+1)%n,1+rng()%50);
			measure(n==420?"dense_path":"path",3,[&](int s)
			{
				std::unique_ptr <int[]> p(SSP_Dijkstra(g,s));
				return std::accumulate(p.get(),p.get()+n,0);
			});
			if(only>0) sample("built");
		}
	}
	if(group(2))
	{
		heap <int> h;
		int n=only>0?300000:30000;
		std::vector <heap<int>::iterator> handles;
		handles.reserve(n);
		measure("insert",1,[&](int)
		{
			for(int i=0;i<n;++i)
				handles.emplace_back(h.insert(int(rng())));
			return h.size();
		});
		if(only>0) sample("built");
		std::shuffle(handles.begin(),handles.end(),rng);
		measure("erase",1,[&](int)
		{
			for(auto &it:handles)
				h.erase(it);
			return h.size();
		});
		if(only>0) sample("empty");
		handles.clear();
		measure("sorted",1,[&](int)
		{
			for(int i=0;i<n;++i)
				h.insert(i);
			return h.size();
		});
		measure("merge",1,[&](int)
		{
			for(int i=0;i<8000;++i)
			{
				heap <int> b;
				b.insert(i);
				merge(b,h);
				h=b;
			}
			return h.size();
		});
		measure("mixed",1,[&](int)
		{
			for(int i=0;i<10000;++i)
			{
				h.insert(int(rng()));
				h.erase(h.peak());
			}
			return h.top();
		});
	}
	if(group(3))
	{
		auto product=[&]<typename T>(const char *name,int n,int m,int l,T unit)
		{
			matrix <T> a(n,m,unit),b(m,l,unit);
			for(int i=0;i<n;++i)
				for(int j=0;j<m;++j)
					a.at(i,j)=unit*(rng()%7);
			measure(name,2,[&](int i){return int((a*b).at(i,i));});
		};
		product("int",200,200,200,1);
		matrix <int> sparse(200,200,0);
		for(int i=0;i<200;++i)
			for(int j=0;j<200;j+=29)
				sparse.at(i,j)=rng()%16;
		measure("sparse",12,[&](int i){return (sparse*sparse).at(i,0);});
		product("double",200,200,200,1.);
		product("wide",32,256,1024,1.);
		product("narrow",1024,256,16,1);
		if(only>0) sample("built");
	}
	if(group(4))
	{
		auto low=+[](const int&){return 1;};
		auto high=+[](const int &x){return x;};
		graph <int> g(3500);
		for(int i=0;i<3499;++i)
			g.add_edge(i,i+1,3+rng()%10);
		measure("chain",3,[&](int){return maximum_flow(g,0,3499)[0].begin()->information;});
		measure("min",3,[&](int){return bound_minimum_flow(g,0,3499,low,high)[0].begin()->information;});
		measure("max",3,[&](int){return bound_maximum_flow(g,0,3499,low,high)[0].begin()->information;});
		graph <int> layers(1602);
		for(int i=1;i<=1600;++i)
		{
			if(i<=80) layers.add_edge(0,i,100);
			if(i>1520) layers.add_edge(i,1601,75);
			else for(int j=0;j<9;++j)
				layers.add_edge(i,1+80*((i-1)/80+1)+(i+j-1)%80,j?1+rng()%20:100);
		}
		measure("layered",2,[&](int)
		{
			auto result=maximum_flow(layers,0,1601);
			int sum=0;
			for(auto &e:result[0])
				sum+=e.information;
			assert(sum==6000);
			return sum;
		});
		for(int n:{160,1000})
		{
			graph <int> f(n);
			for(int i=0;i<n;++i)
				for(int j=1;j<=(n==160?n:12);++j)
					f.add_edge(i,(i+j)%n,1+rng()%20);
			measure(n==160?"dense_flow":"cyclic",2,[&](int)
			{
				auto a=maximum_flow(f,0,n-1);
				int sum=0;
				for(auto &e:a[0])
					sum+=e.information;
				return sum;
			});
		}
		if(only>0) sample("built");
	}
	if(group(5))
	{
		auto number=[&](int n)
		{
			std::string s(n,'9');
			for(int i=1;i<n;++i)
				s[i]='0'+rng()%10;
			return string_conversion(s.c_str());
		};
		auto a=number(900),b=number(430),c=number(9200),d=number(108);
		measure("multiply",180,[&](int i){return (unsigned int)((a+i)*b);});
		measure("unequal",60,[&](int i){return (unsigned int)((c+i)*d);});
		measure("divide",100,[&](int i){return (unsigned int)((a+i)/b);});
		measure("mod",100,[&](int i){return (unsigned int)((a+i)%b);});
		measure("square",5,[&](int){return (unsigned int)(c*c);});
		if(only>0) sample("built");
	}
	if(group(7))
	{
		using P=polynomial <998244353>;
		P f;
		for(int i=1;i<5000;++i)
			f[i]=rng()%1000;
		P a=f;
		a[0]=1;
		for(int n:{47,513})
		{
			int k=n==47?160:12;
			measure(n==47?"invS":"inv",k,[&](int){return inverse(a,n)[n-1];});
			measure(n==47?"logS":"log",k,[&](int){return log(a,n)[n-1];});
			measure(n==47?"expS":"exp",k,[&](int){return exp(f,n)[n-1];});
			measure(n==47?"sinS":"sin",k,[&](int){return sin(f,n)[n-1];});
			measure(n==47?"cosS":"cos",k,[&](int){return cos(f,n)[n-1];});
			measure(n==47?"tanS":"tan",k,[&](int){return tan(f,n)[n-1];});
			measure(n==47?"asinS":"asin",k,[&](int){return arcsin(f,n)[n-1];});
			measure(n==47?"atanS":"atan",k,[&](int){return arctan(f,n)[n-1];});
		}
		if(only>0) sample("built");
	}
	if(group(8))
	{
		int n=160;
		matrix <double> a(n,n,0.);
		for(int i=0;i<n;++i)
			a.at(i,i)=1.;
		for(int d=0;d<2;++d)
		{
			if(d) for(int i=0;i<n;++i)
				for(int j=0;j<n;++j)
					a.at(i,j)+=0.0001*(int(rng()%61)-30);
			measure(d?"charpoly":"diagC",4,[&](int)
			{
				std::vector <double> p;
				charpoly(a,std::back_inserter(p));
				return int(-p[n-1]*10000);
			});
			measure(d?"inverse":"diagI",3,[&](int i){return int(inverse(a).at(i,i)*100000);});
			if(d) for(int i=0;i<n;++i)
				for(int j=0;j<n;++j)
					a.at(i,j)=(i==j)+1./256;
			measure(d?"det":"diagD",4,[&](int){double x=determinant(a);assert(std::abs(x-(d?1.625:1.))<1e-8);return std::llround(x*100000);});
		}
		if(only>0) sample("built");
	}
	if(only>0) sample("released");
}

