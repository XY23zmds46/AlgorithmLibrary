#include <algorithm>
#include <atomic>
#include <barrier>
#include <cassert>
#include <climits>
#include <deque>
#include <forward_list>
#include <iostream>
#include <iterator>
#include <limits>
#include <random>
#include <sstream>
#include <thread>
#include <maths.h>
using U=unsigned int;
using Wide=unsigned long long;
static_assert(fast_pow(0,0,1)==0&&fast_pow(5,3,17)==6);
static_assert(is_prime(4294967291u)&&!is_prime(UINT_MAX));
static_assert(::gcd(-9,6)==-3&&::gcd(55,34)==1);
constexpr bool coefficients5()
{
	int x=0,y=0;
	return ::gcd(233,144,&x,&y)==1&&233*x+144*y==1;
}
static_assert(coefficients5());
static_assert(integrate([](double x){return x*x;},0,3,1e-8)==9);
U power5(U a,Wide b,U m)
{
	if(!b) return 1%m;
	U x=power5(a,b>>1,m);
	x=1ull*x*x%m;
	return b&1?1ull*x*a%m:x;
}
void transforms5(int id)
{
	std::mt19937 gen(705+id);
	for(U p:{7,1,4,2,6,3,5,8,2})
		for(U mod:{17u,998244353u,167772161u,4253024257u})
		{
			U n=1u<<p;
			if((mod-1)%n) continue;
			U g=power5(mod==4253024257u?5:3,(mod-1)/n,mod);
			for(U root:{g,1u,U(1ull*g*g%mod),g})
			{
				std::deque <long long> a(n);
				for(auto &x:a)
					x=(long long)gen()*17-30000000000ll;
				a[0]=LLONG_MIN;
				auto b=a;
				NTT(b.begin(),p,mod,root);
				U t=1;
				for(U i=0;i<n;++i)
				{
					U expected=0;
					for(U j=n;j;--j)
					{
						long long r=a[j-1]%mod;
						expected=(1ull*expected*t+(r<0?r+mod:r))%mod;
					}
					assert(b[i]==expected);
					t=1ull*t*root%mod;
				}
			}
		}
	U x[]={2,3,4,5};
	for(U p:{2,32})
		try {NTT(x,p,17,3);assert(false);}
		catch(const std::invalid_argument&) {assert(p==32);}
		catch(const std::domain_error&) {assert(p==2);}
	assert(x[0]==2&&x[3]==5);
	NTT(x,2,17,4);
	assert(x[0]==14);
	for(U p:{8,15,4,11})
	{
		U n=1u<<p,m=998244353,g=power5(3,(m-1)/n,m);
		std::vector <U> a(n);
		for(auto &v:a)
			v=gen();
		auto b=a;
		NTT(b.data(),p,m,g);
		NTT(b.data(),p,m,power5(g,m-2,m));
		for(U i=0;i<n;++i)
			assert(b[i]==1ull*a[i]*n%m);
	}
}
void windows5()
{
	std::mt19937 gen(555);
	struct Shape {int h,w,a,b;};
	for(Shape shape:{Shape{1,81,1,33},{77,1,34,1},{30,35,19,18},{17,17,8,4},{32,28,31,27},{65,71,11,3}})
		for(U m:{998244353u,167772161u,4253024257u})
			for(int density:{0,1,2})
			{
				auto [h,w,a,b]=shape;
				matrix <U> x(h,w),y(a,b);
				for(int i=0;i<h;++i)
					for(int j=0;j<w;++j)
						x.at(i,j)=gen();
				for(int i=0;i<a;++i)
					for(int j=0;j<b;++j)
						y.at(i,j)=density==2||(density&&(i*b+j)%19==0)?gen():0;
				auto z=sliding_multiply(x,y,m);
				assert(z.rows_size()==h-a+1&&z.columns_size()==w-b+1);
				for(int i=0;i<=h-a;++i)
					for(int j=0;j<=w-b;++j)
					{
						U sum=0;
						for(int u=0;u<a;++u)
							for(int v=0;v<b;++v)
								sum=(sum+1ull*x.at(i+u,j+v)*y.at(u,v))%m;
						assert(z.at(i,j)==sum);
					}
			}
	matrix <U> large(19,2,1),one(1,1,0);
	for(U m:{0,2,9,17})
		try {sliding_multiply(large,one,m);assert(false);}
		catch(const std::invalid_argument&) {}
}
std::vector <std::pair<U,U>> calls5;
U divisor5(U p,U k)
{
	calls5.emplace_back(p,k);
	return p<2?p:k+1;
}
void sieves5()
{
	const U n=100003;
	std::vector <U> expected(n),primes;
	for(U i=1;i<n;++i)
		for(U j=i;j<n;j+=i)
			++expected[j];
	for(U i=0;i<n;++i)
	{
		assert(is_prime(i)==(expected[i]==2));
		if(expected[i]==2) primes.push_back(i);
	}
	for(U len=0;len<1100;++len)
		assert(sieve(len)==std::lower_bound(primes.begin(),primes.end(),len)-primes.begin());
	assert(sieve(n)==primes.size()&&sieve(10000000)==664579);
	std::vector <std::pair<U,U>> first;
	for(int test=0;test<8;++test)
	{
		std::vector <U> p(primes.size()+1,UINT_MAX),v(n+1,UINT_MAX);
		std::vector <bool> mark(n+1,true);
		auto a=p.begin(),b=v.begin();
		auto c=mark.begin();
		calls5.clear();
		U count=0;
		switch(test)
		{
			case 0:count=sieve(n,a);break;
			case 1:count=sieve(n,a,c);break;
			case 2:count=sieve(n,divisor5,b);break;
			case 3:count=sieve(n,a,divisor5,b);break;
			case 4:count=sieve(n,divisor5,b,a);break;
			case 5:count=sieve(n,a,c,divisor5,b);break;
			case 6:count=sieve(n,a,divisor5,b,c);break;
			case 7:count=sieve(n,divisor5,b,a,c);break;
		}
		assert(count==primes.size()&&p.back()==UINT_MAX&&v.back()==UINT_MAX&&mark.back());
		if(test!=2) assert(std::equal(primes.begin(),primes.end(),p.begin()));
		if(test==1||test>=5)
			for(U i=0;i<n;++i)
				assert(mark[i]==(expected[i]!=2));
		if(test>=2)
		{
			assert(std::equal(expected.begin(),expected.end(),v.begin())&&calls5.size()==n);
			if(test==2) first=calls5;
			else assert(first==calls5);
		}
	}
	std::forward_list <U> list(primes.size());
	assert(sieve(n,list.begin())==primes.size()&&std::equal(list.begin(),list.end(),primes.begin()));
}
void calculus5()
{
	std::vector <double> terms(10000);
	for(int i=0;i<10000;++i)
		terms[i]=i%5==0;
	linear_recurrence <double> r(terms.begin(),terms.end());
	assert(r.length()==5&&r.size()==terms.size());
	std::vector <double> coeff;
	r.get(std::back_inserter(coeff));
	for(int i=5;i<10000;++i)
	{
		double sum=0;
		for(int j=0;j<5;++j)
			sum+=coeff[j]*r[i-j-1];
		assert(sum==terms[i]);
	}
	std::istringstream input("1 1 2 3 5 8 13 21");
	linear_recurrence <double> fib{std::istream_iterator<double>(input),std::istream_iterator<double>()};
	assert(fib.length()==2&&fib(0)==1&&fib(1)==1);
	auto f=+[](double x){return std::exp(x);};
	for(double right:{-3.,1.,5.})
		assert(std::abs(integrate(f,0,right,1e-10)-std::expm1(right))<1e-9);
	assert(integrate(f,1,1,1e-10)==0);
	double huge=std::numeric_limits<double>::max();
	assert(integrate([](double x){assert(std::isfinite(x));return 0.;},huge/2,huge,1e-9)==0);
	auto bad=+[](double){return std::numeric_limits<double>::infinity();};
	try {integrate(bad,0,1,1e-8);assert(false);}
	catch(const std::domain_error&) {}
}
void basic5()
{
	std::mt19937_64 gen(501);
	for(U m:{1u,2u,65536u,998244353u,UINT_MAX})
		for(U a:{0u,1u,42u,UINT_MAX})
			for(Wide b:{0ull,1ull,2ull,1ull<<63,ULLONG_MAX})
				assert(fast_pow(a,b,m)==power5(a,b,m));
	for(int i=0;i<50000;++i)
	{
		U a=gen(),m=gen()|1;
		Wide b=gen();
		assert(fast_pow(a,b,m)==power5(a,b,m));
	}
	try {fast_pow(1,0,0);assert(false);}
	catch(const std::domain_error&) {}
	for(U n:{0u,1u,2u,3u,5u,7u,61u,289u,341u,561u,3215031751u,4294967291u,UINT_MAX})
	{
		bool prime=n>=2;
		for(U j=2;1ull*j*j<=n;++j)
			if(!(n%j)) {prime=false;break;}
		assert(prime==is_prime(n));
	}
	for(int a:{INT_MIN,-123,-1,0,1,124,INT_MAX})
		for(int b:{INT_MIN,-456,-1,0,1,457,INT_MAX})
		{
			long long u=a,v=b;
			while(v)
			{
				long long r=u%v;
				u=v,v=r;
			}
			int x,y;
			assert(::gcd(a,b)==u&&::gcd(a,b,&x,&y)==u&&1ll*a*x+1ll*b*y==u);
			int t;
			assert(::gcd(a,b,&t)==u&&t==x);
			assert(::gcd(a,b,nullptr,&t)==u&&t==y);
		}
}
int main()
{
	std::barrier start(4);
	std::vector <std::jthread> workers;
	for(int i=0;i<4;++i)
		workers.emplace_back([&,i](){start.arrive_and_wait();transforms5(i);});
	workers.clear();
	windows5();
	sieves5();
	calculus5();
	basic5();
	std::cout<<"Round 5 passed\n";
}
