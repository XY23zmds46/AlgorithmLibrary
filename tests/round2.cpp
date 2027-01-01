#include <cassert>
#include <cmath>
#include <random>
#include <set>
#include <numeric>
#include <climits>
#include <sstream>
#include <fastio.h>
#include <inth.h>
#include <polynomial.h>
#include <graph.h>
#include <sequence.h>
#include <ordered_array.h>
#include <heap.h>
#include <display.h>
using U=unsigned int;
std::mt19937 random2(20261230);
int samples;
void check_maths()
{
	for(int i=0;i<64;++i)
		for(int j=0;j<64;++j)
		{
			int x,y;
			int g=std::gcd(i,j);
			assert(::gcd(i,j)==g&&::gcd(i,j,&x,&y)==g&&x*i+y*j==g);
			assert(::gcd(i,j,nullptr,&y)==g&&::gcd(i,j,&x,nullptr)==g);
			U value=1;
			for(U k=0;k<j;++k)
				value=value*i%37;
			assert(fast_pow(i,j,37)==value);
		}
	auto square=+[](double x){++samples;return x*x;};
	assert(std::abs(integrate(square,1,0,1e-12)+1./3)<1e-14&&samples==5);
	assert(!integrate(square,1,1,1e-12)&&!integrate(square,0,1,0)&&samples==5);
	auto bad=+[](double){return std::numeric_limits<double>::infinity();};
	try {integrate(bad,1,std::nextafter(1.,2.),1e-8);assert(false);}
	catch(const std::domain_error&) {}
	samples=0;
	double s=integrate([](double x){++samples;return std::sqrt(x);},0,1,1e-10);
	std::cerr<<"sqrt integral "<<samples<<" "<<std::abs(s-2./3)<<"\n";
	assert(std::abs(s-2./3)<1e-10);
	linear_recurrence <double> r={1,1,2};
	r.push(3),r.push(5),r.push(8);
	assert(r.length()==2&&r(0)==1&&r(1)==1);
	for(U n=0;n<=100;++n)
	{
		int p[100],v[100];
		bool m[100];
		auto f=+[](U x,U k){return int(x<2?x:k+1);};
		U count=sieve(n);
		assert(sieve(n,p)==count&&sieve(n,p,m)==count);
		assert(sieve(n,f,v)==count&&sieve(n,p,f,v)==count&&sieve(n,f,v,p)==count);
		assert(sieve(n,p,m,f,v)==count&&sieve(n,p,f,v,m)==count&&sieve(n,f,v,p,m)==count);
		U k=0;
		for(U i=0;i<n;++i)
		{
			int d=0;
			for(U j=1;j<=i;++j)
				d+=!(i%j);
			assert(v[i]==d&&m[i]==(d!=2));
			if(d==2) assert(p[k++]==int(i));
		}
		assert(k==count);
	}
	int signed_input[]={-1,0,0,0};
	NTT(signed_input,2,17,4);
	for(int x:signed_input)
		assert(x==16);
	U a4[]={0,1,2,3};
	NTT(a4,2,17,4);
	try {NTT(a4,2,17,3);assert(false);}
	catch(const std::domain_error&) {}
	NTT(a4,2,17,4);
	assert(a4[0]==0&&a4[1]==12&&a4[2]==8&&a4[3]==4);
	for(U power:{6,2,0,4,1,3,7,5})
		for(U mod:{998244353u,167772161u,4253024257u})
		{
			U n=1u<<power,g=fast_pow(mod==4253024257u?5:3,(mod-1)/n,mod);
			std::vector <U> a(n);
			for(auto &x:a)
				x=random2()%mod;
			for(U root:{g,1u,g})
			{
				auto b=a;
				NTT(b.begin(),power,mod,root);
				U t=1;
				for(U i=0;i<n;++i)
				{
					U v=0;
					for(U j=n;j;--j)
						v=(1ull*t*v+a[j-1])%mod;
					assert(b[i]==v);
					t=1ull*t*root%mod;
				}
			}
		}
	matrix <U> empty,one(1,1,1);
	assert(sliding_multiply(one,empty,17).empty()&&sliding_multiply(empty,one,17).empty());
	for(U mod:{998244353u,167772161u})
		for(int h:{1,2,7,17,34})
			for(int w:{1,5,16,33})
			{
				int a=(h+1)/2,b=(w+1)/2;
				matrix <U> x(h,w,0),y(a,b,0);
				for(int i=0;i<h;++i)
					for(int j=0;j<w;++j)
						x.at(i,j)=random2();
				for(int i=0;i<a;++i)
					for(int j=0;j<b;++j)
						y.at(i,j)=random2();
				auto z=sliding_multiply(x,y,mod);
				assert(z.rows_size()==h-a+1&&z.columns_size()==w-b+1);
				for(int i=0;i<=h-a;++i)
					for(int j=0;j<=w-b;++j)
					{
						U sum=0;
						for(int k=0;k<a;++k)
							for(int l=0;l<b;++l)
								sum=(sum+1ull*x.at(i+k,j+l)*y.at(k,l))%mod;
						assert(z.at(i,j)==sum);
					}
			}
}

void arithmetic()
{
	constexpr U mod=998244353;
	for(int n:{2,12,13,16,17,32,33,128,1000})
		for(int m:{2,12,17,32,33,65})
		{
			polynomial <mod> a,b;
			for(int i=0;i<n;++i)
				a[i]=random2()%mod;
			for(int j=0;j<m;++j)
				b[j]=random2()%mod;
			auto c=a*b;
			std::vector <U> v(n+m-1);
			for(int i=0;i<n;++i)
				for(int j=0;j<m;++j)
					v[i+j]=(v[i+j]+1ull*a[i]*b[j])%mod;
			for(int i=0;i<n+m-1;++i)
				assert(v[i]==c[i]);
		}
	for(int n:{10,18,72,81,288,297,600})
	{
		std::string digits(n,'9'),out;
		auto a=string_conversion(digits.begin(),digits.end());
		to_string(a*a,std::back_inserter(out));
		assert(out==std::string(n-1,'9')+"8"+std::string(n-1,'0')+"1");
		assert((a*a)/a==a);
	}
	matrix <double> x(12,12,0.);
	for(int i=0;i<12;++i)
		for(int j=0;j<12;++j)
			x.at(i,j)=random2()%10+(i==j?150:0);
	matrix <int> left(7,12,0),right(12,19,0);
	for(int i=0;i<12;++i)
	{
		for(int j=0;j<7;++j)
			left.at(j,i)=random2()%20;
		for(int j=0;j<19;++j)
			right.at(i,j)=random2()%20;
	}
	auto product=left*right;
	for(int i=0;i<7;++i)
		for(int j=0;j<19;++j)
		{
			int sum=0;
			for(int k=0;k<12;++k)
				sum+=left.at(i,k)*right.at(k,j);
			assert(product.at(i,j)==sum);
		}
	auto id=x*inverse(x);
	double err=0;
	for(int i=0;i<12;++i)
		for(int j=0;j<12;++j)
			err=std::max(err,std::abs(id.at(i,j)-(i==j)));
	std::cerr<<"inverse residual "<<err<<"\n";
	assert(err<1e-12);
}
void blocks()
{
	// 删除任意一个非端点后仍连通的极大点集为点双分量。删边同理。
	for(int mask=0;mask<1024;++mask)
	{
		graph <int> g(5);
		std::vector <std::pair<int,int>> edges;
		int k=0;
		for(int i=0;i<5;++i)
			for(int j=0;j<i;++j)
				if(mask>>k++&1)
				{
					g.add_edge(i,j,1);
					g.add_edge(j,i,1);
					edges.emplace_back(i,j);
				}
		for(bool vertex:{true,false})
		{
			int adjacent[5]={31,31,31,31,31};
			for(int skip=-1;skip<(vertex?5:int(edges.size()));++skip)
			{
				int reach[5]={1,2,4,8,16};
				for(int i=0;i<int(edges.size());++i)
				{
					auto [u,v]=edges[i];
					if(vertex?u==skip||v==skip:i==skip) continue;
					reach[u]|=1<<v,reach[v]|=1<<u;
				}
				for(int i=0;i<5;++i)
					for(int j=0;j<5;++j)
						if(reach[j]>>i&1) reach[j]|=reach[i];
				for(int i=0;i<5;++i)
					if(!vertex||i!=skip) adjacent[i]&=reach[i]|(vertex&&skip>=0?1<<skip:0);
			}
			std::multiset <int> expected,got;
			for(int subset=1;subset<32;++subset)
			{
				int common=31;
				for(int i=0;i<5;++i)
					if(subset>>i&1) common&=adjacent[i];
				if(common==subset) expected.insert(subset);
			}
			for(auto &group:vertex?VBC(g):EBC(g,false))
			{
				int bits=0;
				for(auto i:group)
					bits|=1<<i;
				assert(std::popcount((U)bits)==group.size());
				got.insert(bits);
			}
			assert(got==expected);
		}
	}
	graph <int> g(3);
	g.add_edge(2,2,1);
	for(int i=0;i<2;++i)
		g.add_edge(0,1,1),g.add_edge(1,0,1);
	assert(VBC(g).size()==2&&EBC(g,true).size()==2&&EBC(g,false).size()==3);
}
void chain()
{
	const int n=50000;
	graph <int> g(n);
	for(int i=1;i<n;++i)
		g.add_edge(i-1,i,1);
	auto f=maximum_flow(g,0,n-1);
	assert(f.edges_size()==n-1);
	for(int i=1;i<n;++i)
	{
		assert(f[i-1].begin()->to==i&&f[i-1].begin()->information==1);
		g.add_edge(i,i-1,1);
	}
	assert(VBC(g).size()==n-1&&EBC(g,true).size()==n);
}
void words()
{
	dictionary <char> d;
	std::vector <std::string> patterns={"a","b","aa","aba","ba","bbb","aaaaa"};
	std::vector <dictionary<char>::iterator> it;
	for(auto &p:patterns)
		it.push_back(d.insert(p.c_str()));
	d.process();
	for(int mask=1;mask<512;++mask)
	{
		std::string text;
		for(int k=mask;k>1;k>>=1)
			text+=k&1?'a':'b';
		d.clear_record();
		d.transfer(text.begin(),text.end());
		d.transfer(text.begin(),text.end());
		for(int i=0;i<int(patterns.size());++i)
		{
			int count=0;
			for(int j=0;j<int(text.size());++j)
				count+=!text.compare(j,patterns[i].size(),patterns[i]);
			assert(d.query(it[i])==2*count);
		}
	}
	d.terminate();
	assert(d.upper_bound("a")==it[2]&&d.upper_bound("bbb")==d.end());
	d.erase(it.back());
	assert(!it.back());
}
void boundaries()
{
	buffer <char> b;
	b.emplace((char)255);
	b.emplace('7');
	int x=0;
	assert(fread(b,&x)==1&&x==7&&!fread(b,&x));
	for(char c:std::string("0xFF+11!"))
		b.emplace(c);
	int y;
	char separator;
	assert(fread(b,&x,&y)==2&&x==255&&y==11&&b.get(separator)&&separator=='!');
	std::ostringstream out;
	out<<std::hex<<std::showbase<<display::font_RGB("#FF0a00")<<display::background_RGB(0,12,255)<<16;
	assert(out.str()=="\033[38;2;255;10;0m\033[48;2;0;12;255m0x10");
}
int main(int argc,char**)
{
	if(argc>1) {chain();return 0;}
	check_maths();
	arithmetic();
	blocks();
	words();
	boundaries();
	chain();
}
