#ifndef CUSTOM_MATHS_H
#define CUSTOM_MATHS_H
#ifndef floating_eps
#define floating_eps 1e-5
#endif
#include <algorithm>
#include <cmath>
#include <bit>
#include "matrix.h"
#include <numeric>
#include <random>
#include <iterator>
#include <limits>
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <vector>
constexpr unsigned int fast_pow(unsigned int base,unsigned long long exponent,unsigned int mod)
{
	if(!mod) throw std::domain_error("Zero modulus.");
	if(mod==1) return 0;
	if(!exponent) return 1;
	if(base>=mod) base%=mod;
	if(base<=1) return base;
	unsigned int ans=exponent&1?base:1;
#if defined(__SIZEOF_INT128__)&&(defined(__GNUC__)||defined(__clang__))
	if(__builtin_constant_p(mod)&&!__builtin_constant_p(exponent)&&exponent>=65536)
	{
		// 单个置位只需连续平方。
		if(!(exponent&(exponent-1)))
		{
			while(exponent>=16)
			{
				for(int i=0;i<4;++i)
					base=1ull*base*base%mod;
				exponent>>=4;
			}
			while(exponent>>=1)
				base=1ull*base*base%mod;
			return base;
		}
		// 固定模数下每次读取三位，表中保存 0 至 7 次幂。
		unsigned int powers[8]={1,base};
		for(int i=2;i<8;++i)
			powers[i]=1ull*powers[i/2]*powers[(i+1)/2]%mod;
		int shift=(std::bit_width(exponent)-1)/3*3;
		ans=powers[exponent>>shift];
		while(shift)
		{
			shift-=3;
			ans=1ull*ans*ans%mod;
			ans=1ull*ans*ans%mod;
			ans=1ull*ans*ans%mod;
			unsigned int i=(exponent>>shift)&7;
			if(i) ans=1ull*ans*powers[i]%mod;
		}
		return ans;
	}
	if(exponent>=256&&!__builtin_constant_p(mod))
	{
		// 乘积小于 2^64，向下取整后的倒数使商的误差不超过 1。
		unsigned long long inv=~0ull/mod;
		auto reduce=[=](unsigned long long value)
		{
			unsigned long long q=(__uint128_t(value)*inv)>>64;
			unsigned long long r=value-q*mod;
			return (unsigned int)(r>=mod?r-mod:r);
		};
		while(exponent>>=1)
		{
			base=reduce(1ull*base*base);
			if(exponent&1) ans=reduce(1ull*ans*base);
		}
		return ans;
	}
#endif
	while(exponent>>=1)
	{
		base=1ull*base*base%mod;
		if(exponent&1) ans=1ull*ans*base%mod;
	}
	return ans;
}
constexpr bool is_prime(unsigned int n)
{
	if(n<4) return n>=2;
	if(!(n&1)||!(n%3)) return false;
	if(n<25) return true;
	if(!(n%5)||!(n%7)||!(n%11)||!(n%13)) return false;
	if(n<289) return true;
	unsigned int count=std::countr_zero(n-1),power=(n-1)>>count;
	auto MillerRabin=[&](unsigned int base)
	{
		unsigned int value=fast_pow(base,power,n);
		if(value==1||value==n-1) return true;
		for(unsigned int i=1;i<count;++i)
		{
			value=1ull*value*value%n;
			if(value==n-1) return true;
			if(value==1) return false;
		}
		return false;
	};
	return MillerRabin(61)&&MillerRabin(2)&&MillerRabin(7);
}
template <typename T1,typename T2,typename T3=std::nullptr_t,typename T4=std::nullptr_t,typename T=std::common_type_t<T1,T2>>
constexpr T gcd(T1 a,T2 b,T3 x=nullptr,T4 y=nullptr)
{
	struct InnerContent
	{
		static constexpr T pureGCD(T a,T b)
		{
			if constexpr(std::is_integral_v<T>&&!std::is_same_v<T,bool>)
			{
				// 含负数的输入仍按原来的取余顺序决定符号。
				if(a>=0&&b>=0)
				{
					using U=std::make_unsigned_t<decltype(+a)>;
					U u=a,v=b;
					if(!u||!v) return u|v;
					if((u>>8)>=v) {u%=v;if(!u) return v;}
					else if((v>>8)>=u) {v%=u;if(!v) return u;}
					int shift=std::countr_zero(u|v);
					u>>=std::countr_zero(u);
					v>>=std::countr_zero(v);
					while(u!=v)
					{
						// 非零差及其相反数的末尾零数相同。
						U diff=u-v,low=std::min(u,v);
						u=(u<v?-diff:diff)>>std::countr_zero(diff);
						v=low;
					}
					return v<<shift;
				}
				while(b)
				{
					if constexpr(std::is_signed_v<T>) if(b==-1) return b;
					T r=a%b;
					a=b,b=r;
				}
				return a;
			}
			else return !b?a:pureGCD(b,a%b);
		}
		static constexpr T exGCD(T a,T b,T *x,T *y)
		{
			if constexpr(std::is_integral_v<T>&&!std::is_same_v<T,bool>)
			{
				T u=1,v=0,r=0,s=1;
				while(b)
				{
					// 末轮无需计算下一对系数，避免最小负数除以 -1。
					if(b==1||(std::is_signed_v<T>&&b==T(-1))) {*x=r;*y=s;return b;}
					T rem=a%b;
					if(!rem) {*x=r;*y=s;return b;}
					T q=a/b;
					if constexpr(std::is_unsigned_v<T>)
					{
						using U=std::make_unsigned_t<decltype(+a)>;
						u-=U(q)*r,v-=U(q)*s;
					}
					else u-=q*r,v-=q*s;
					std::swap(u,r),std::swap(v,s);
					a=b,b=rem;
				}
				*x=u;*y=v;
				return a;
			}
			if(b==0) {*x=1;*y=0;return a;}
			T ans=exGCD(b,a%b,x,y);
			T tmp=*x;*x=*y;*y=tmp-a/b**y;
			return ans;
		}
	};
	T X=T(),Y=T();
	T ans=x||y?InnerContent::exGCD(a,b,&X,&Y):InnerContent::pureGCD(a,b);
	if constexpr(std::is_pointer_v<T3>) if(x) *x=X;
	if constexpr(std::is_pointer_v<T4>) if(y) *y=Y;
	return ans;
}
class PrivateMathsContent
{
	PrivateMathsContent()=delete;
	friend unsigned int sieve(unsigned int);
	template <typename ForwardIterator>
	friend unsigned int sieve(unsigned int,ForwardIterator);
	template <typename ForwardIterator,typename RandomAccessIterator>
	friend unsigned int sieve(unsigned int,ForwardIterator,RandomAccessIterator);
	template <typename T,typename S,typename RandomAccessIterator>
	friend unsigned int sieve(unsigned int,S (*)(T,unsigned int),RandomAccessIterator);
	template <typename T,typename S,typename ForwardIterator,typename RandomAccessIterator>
	friend unsigned int sieve(unsigned int,ForwardIterator,S (*)(T,unsigned int),RandomAccessIterator);
	template <typename T,typename S,typename RandomAccessIterator,typename ForwardIterator>
	friend unsigned int sieve(unsigned int,S (*)(T,unsigned int),RandomAccessIterator,ForwardIterator);
	template <typename T,typename S,typename ForwardIterator,typename RandomAccessIterator1,typename RandomAccessIterator2>
	friend unsigned int sieve(unsigned int,ForwardIterator,RandomAccessIterator1,S (*)(T,unsigned int),RandomAccessIterator2);
	template <typename T,typename S,typename ForwardIterator,typename RandomAccessIterator1,typename RandomAccessIterator2>
	friend unsigned int sieve(unsigned int,ForwardIterator,S (*)(T,unsigned int),RandomAccessIterator1,RandomAccessIterator2);
	template <typename T,typename S,typename RandomAccessIterator1,typename ForwardIterator,typename RandomAccessIterator2>
	friend unsigned int sieve(unsigned int,S (*)(T,unsigned int),RandomAccessIterator1,ForwardIterator,RandomAccessIterator2);
	template <typename Primes>
	static unsigned int odd_sieve(unsigned int n,Primes prime)
	{
		if(n<=2) return 0;
		constexpr bool emit=!std::is_same_v<Primes,std::nullptr_t>;
		auto composite=std::make_unique<bool[]>(n>>1);
		std::vector <unsigned int> small;
		unsigned int total=1;
		if constexpr(emit) *prime=2,++prime;
		unsigned int i=3;
		for(;3ull*i<n;i+=2)
		{
			if(!composite[i>>1])
			{
				++total;
				if constexpr(emit) *prime=i,++prime;
				if(1ull*i*i<n) small.push_back(i);
			}
			for(unsigned int p:small)
			{
				if(1ull*i*p>=n) break;
				composite[i*p>>1]=true;
				if(!(i%p)) break;
			}
		}
		// 剩余奇数乘最小奇素数也已越界，只需读取标记。
		if constexpr(emit)
		{
			for(;i<n;i+=2)
				if(!composite[i>>1]) *prime=i,++prime,++total;
		}
		else
			for(unsigned int j=i>>1;j<n>>1;++j)
				total+=!composite[j];
		return total;
	}
	template <bool emit=true,typename Primes,typename Marks,typename Mapping,typename Values>
	static unsigned int sieve_impl(unsigned int n,Primes prime,Marks mark,Mapping mapping,Values values)
	{
		constexpr bool mapped=!std::is_same_v<Mapping,std::nullptr_t>;
		if(!n) return 0;
		std::fill_n(mark,n,false);
		*mark=true;
		if constexpr(mapped) *values=mapping(0,1);
		if(n==1) return 0;
		*(mark+1)=true;
		if constexpr(mapped) *(values+1)=mapping(1,1);
		unsigned int total=0,limit=(n-1)>>1;
		auto tail=prime;
		for(unsigned int i=2;i<n;++i)
		{
			if(!*(mark+i))
			{
				if(emit||1ull*i*i<n) *tail=i,++tail;
				++total;
				if constexpr(mapped) *(values+i)=mapping(i,1);
			}
			if(i>limit) continue;
			*(mark+2*i)=true;
			if(!(i&1))
			{
				if constexpr(mapped)
				{
					unsigned int k=std::countr_zero(i);
					*(values+2*i)=*(values+(i>>k))*mapping(2,k+1);
				}
				continue;
			}
			if constexpr(mapped) *(values+2*i)=*(values+i)*mapping(2,1);
			auto j=prime;
			if(j!=tail) ++j;
			for(;j!=tail;++j)
			{
				unsigned int p=*j;
				if(1ull*i*p>=n) break;
				*(mark+i*p)=true;
				if(!(i%p))
				{
					if constexpr(mapped)
					{
						unsigned int x=i/p,k=2;
						while(!(x%p)) x/=p,++k;
						*(values+i*p)=*(values+x)*mapping(p,k);
					}
					break;
				}
				if constexpr(mapped) *(values+i*p)=*(values+i)*mapping(p,1);
			}
		}
		return total;
	}
};
inline unsigned int sieve(unsigned int n) {return PrivateMathsContent::odd_sieve(n,nullptr);}
template <typename ForwardIterator>
unsigned int sieve(unsigned int n,ForwardIterator prime) {return PrivateMathsContent::odd_sieve(n,prime);}
template <typename ForwardIterator,typename RandomAccessIterator>
unsigned int sieve(unsigned int n,ForwardIterator prime,RandomAccessIterator mark)
{
	return PrivateMathsContent::sieve_impl(n,prime,mark,nullptr,nullptr);
}
template <typename T,typename S,typename RandomAccessIterator>
unsigned int sieve(unsigned int n,S (*mapping)(T,unsigned int),RandomAccessIterator MultiplicativeFunction)
{
	// 最小素因子不超过平方根，无需保存更大的素数。
	auto prime=std::make_unique_for_overwrite<unsigned int[]>(1u<<(std::bit_width(n)+1>>1));
	auto mark=std::make_unique_for_overwrite<bool[]>(n);
	return PrivateMathsContent::sieve_impl<false>(n,prime.get(),mark.get(),mapping,MultiplicativeFunction);
}
template <typename T,typename S,typename ForwardIterator,typename RandomAccessIterator>
unsigned int sieve(unsigned int n,ForwardIterator prime,S (*mapping)(T,unsigned int),RandomAccessIterator MultiplicativeFunction)
{
	auto storage=std::make_unique_for_overwrite<bool[]>(n);
	auto mark=storage.get();
	return PrivateMathsContent::sieve_impl(n,prime,mark,mapping,MultiplicativeFunction);
}
template <typename T,typename S,typename RandomAccessIterator,typename ForwardIterator>
unsigned int sieve(unsigned int n,S (*mapping)(T,unsigned int),RandomAccessIterator MultiplicativeFunction,ForwardIterator prime)
{
	auto storage=std::make_unique_for_overwrite<bool[]>(n);
	auto mark=storage.get();
	return PrivateMathsContent::sieve_impl(n,prime,mark,mapping,MultiplicativeFunction);
}
template <typename T,typename S,typename ForwardIterator,typename RandomAccessIterator1,typename RandomAccessIterator2>
unsigned int sieve(unsigned int n,ForwardIterator prime,RandomAccessIterator1 mark,S (*mapping)(T,unsigned int),RandomAccessIterator2 MultiplicativeFunction)
{
	return PrivateMathsContent::sieve_impl(n,prime,mark,mapping,MultiplicativeFunction);
}
template <typename T,typename S,typename ForwardIterator,typename RandomAccessIterator1,typename RandomAccessIterator2>
unsigned int sieve(unsigned int n,ForwardIterator prime,S (*mapping)(T,unsigned int),RandomAccessIterator1 MultiplicativeFunction,RandomAccessIterator2 mark)
{
	return PrivateMathsContent::sieve_impl(n,prime,mark,mapping,MultiplicativeFunction);
}
template <typename T,typename S,typename RandomAccessIterator1,typename ForwardIterator,typename RandomAccessIterator2>
unsigned int sieve(unsigned int n,S (*mapping)(T,unsigned int),RandomAccessIterator1 MultiplicativeFunction,ForwardIterator prime,RandomAccessIterator2 mark)
{
	return PrivateMathsContent::sieve_impl(n,prime,mark,mapping,MultiplicativeFunction);
}
inline unsigned int order(unsigned int a,unsigned int mod)
{
	if(!mod) throw std::domain_error("This number has no order.");
	unsigned int phi=mod,tmp=mod;
	for(unsigned int p=2;1ull*p*p<=tmp;++p)
		if(!(tmp%p))
		{
			while(!(tmp%p)) tmp/=p;
			phi=phi/p*(p-1);
		}
	if(tmp!=1) phi=phi/tmp*(tmp-1);
	if(fast_pow(a,phi,mod)!=1) throw std::domain_error("This number has no order.");
	tmp=phi;
	for(unsigned int p=2;1ull*p*p<=tmp;++p)
		if(!(tmp%p))
		{
			while(!(tmp%p)) tmp/=p;
			while(!(phi%p)&&fast_pow(a,phi/p,mod)==1) phi/=p;
		}
	return tmp!=1&&fast_pow(a,phi/tmp,mod)==1?phi/tmp:phi;
}
template <typename OutputIterator>
OutputIterator quadratic_residue(unsigned int b,unsigned int p,OutputIterator res)
{
	if(p==2||!is_prime(p)) throw std::domain_error("The modulus in \"quadratic_residue\" is not an odd prime number.");
	if(!(b%=p)) {*res++=0;return res;}
	if(fast_pow(b,p>>1,p)!=1) return res;
	std::minstd_rand generator;
	unsigned int a,i2;
	do
		a=generator()&0xffff;
	while(fast_pow(i2=(1ull*a*a+p-b)%p,p>>1,p)==1);
	unsigned int ansRe=1,ansIm=0,baseRe=a,baseIm=1;
	for(unsigned int cur=(p>>1)+1;cur;cur>>=1)
	{
		unsigned int Re,Im;
		if(cur&1)
		{
			Re=(1ull*ansRe*baseRe%p+1ull*ansIm*baseIm%p*i2)%p;
			Im=(1ull*ansRe*baseIm%p+1ull*ansIm*baseRe)%p;
			ansRe=Re,ansIm=Im;
		}
		Re=(1ull*baseRe*baseRe%p+1ull*baseIm*baseIm%p*i2)%p;
		Im=(1ull*baseRe*baseIm%p+1ull*baseIm*baseRe)%p;
		baseRe=Re,baseIm=Im;
	}
	if(ansRe<=p>>1) *res++=ansRe,*res++=p-ansRe;
	else *res++=p-ansRe,*res++=ansRe;
	return res;
}
inline unsigned int primitive_root(unsigned int n)
{
	if(n==1||n==2) return 1;
	if(n==4) return 3;
	if(!(n&3)) throw std::domain_error("This number has no primitive root.");
	const bool even=!(n&1);
	unsigned int phi=even?n>>1:n,tmp=phi,np=0;
	for(unsigned int p=3;1ull*p*p<=tmp;++p)
		if(!(tmp%p))
		{
			if(np) throw std::domain_error("This number has no primitive root.");
			np=p;phi=phi/p*(p-1);
			while(!(tmp%p)) tmp/=p;
		}
	if(tmp!=1)
	{
		if(np) throw std::domain_error("This number has no primitive root.");
		np=tmp;phi=phi/tmp*(tmp-1);
	}
	std::vector <unsigned int> prime;
	tmp=phi;
	for(unsigned int p=2;1ull*p*p<=tmp;++p)
		if(!(tmp%p))
		{
			prime.push_back(p);
			while(!(tmp%p)) tmp/=p;
		}
	if(tmp!=1) prime.push_back(tmp);
	unsigned int g;
	for(g=1;g<n;g+=1+even)
	{
		if(!(g%np)) continue;
		bool flag=true;
		for(unsigned int p:prime)
			if(fast_pow(g,phi/p,n)==1) {flag=false;break;}
		if(flag) break;
	}
	return g;
}
template <typename OutputIterator>
OutputIterator primitive_root(unsigned int n,OutputIterator res)
{
	if(n==1||n==2) {*res++=1;return res;}
	if(n==4) {*res++=3;return res;}
	if(!(n&3)) return res;
	const bool even=!(n&1);
	unsigned int phi=even?n>>1:n,tmp=phi,np=0;
	for(unsigned int p=3;1ull*p*p<=tmp;++p)
		if(!(tmp%p))
		{
			if(np) return res;
			np=p;phi=phi/p*(p-1);
			while(!(tmp%p)) tmp/=p;
		}
	if(tmp!=1)
	{
		if(np) return res;
		np=tmp;phi=phi/tmp*(tmp-1);
	}
	std::vector <unsigned int> prime;
	tmp=phi;
	for(unsigned int p=2;1ull*p*p<=tmp;++p)
		if(!(tmp%p))
		{
			prime.emplace_back(p);
			while(!(tmp%p)) tmp/=p;
		}
	if(tmp!=1) prime.emplace_back(tmp);
	unsigned int g;
	for(g=1;g<n;g+=1+even)
	{
		if(!(g%np)) continue;
		bool flag=true;
		for(unsigned int p:prime)
			if(fast_pow(g,phi/p,n)==1) {flag=false;break;}
		if(flag) break;
	}
	auto mark=std::make_unique<bool[]>(phi);
	for(unsigned int p:prime)
		for(unsigned int j=1;1ull*j*p<phi;++j)
			mark[j*p]=true;
	for(unsigned int i=1;i<phi;++i)
		if(!mark[i]) *res++=fast_pow(g,i,n);
	return res;
}
inline unsigned int NT_log(unsigned int a,unsigned int b,unsigned int mod)
{
	if(!mod) throw std::domain_error("Zero modulus.");
	unsigned int t=0;
	if((b%=mod)%gcd(a%=mod,mod)) throw std::domain_error("There is no result in NT_log.");
	while(1ull*t*t<mod) ++t;
	struct couple
	{
		unsigned int id,v;
		bool operator <(const couple &rhs) const {return v==rhs.v?id>rhs.id:v<rhs.v;}
	};
	std::vector <couple> storage(t);
	couple *mp=storage.data();
	for(unsigned int i=0,B=b;i<t;++i,B=1ull*B*a%mod)
		mp[i]={i,B};
	std::sort(mp,mp+t);
	unsigned int a1=fast_pow(a,t,mod);
	for(unsigned int i=1,A=a1;i<=t;++i,A=1ull*A*a1%mod)
		for(couple *L=std::lower_bound(mp,mp+t,couple{0xffffffff,A}),*R=std::upper_bound(mp,mp+t,couple{0,A});L!=R;++L)
		{
			unsigned long long value=1ull*i*t-L->id;
			if(fast_pow(a,value,mod)!=b) continue;
			if(value>std::numeric_limits<unsigned int>::max()) throw std::overflow_error("NT_log result out of range.");
			return (unsigned int)value;
		}
	throw std::domain_error("There is no result in NT_log.");
}
template <typename ForwardIterator>
ForwardIterator NT_sqrt(unsigned int base,unsigned int exponent,unsigned int mod,ForwardIterator res)
{
	if(!exponent) return res;
	if(!mod) throw std::domain_error("Zero modulus.");
	if(mod==1) {*res++=0;return res;}
	auto checked_size=[](unsigned int a,unsigned int b)
	{
		if(1ull*a*b>std::numeric_limits<unsigned int>::max()) throw std::length_error("NT_sqrt result too large.");
		return a*b;
	};
	unsigned int cnt=0,tmp=mod,v2_b=0;
	for(unsigned int i=2;1ull*i*i<=tmp;++i)
		if(tmp%i==0) {++cnt;while(tmp%i==0) tmp/=i;}
	if(tmp!=1) ++cnt;
	std::vector <unsigned int> p_base(cnt),p(cnt),len(cnt);
	std::vector <std::unique_ptr<unsigned int[]>> ans(cnt);
	cnt=0,tmp=mod;
	for(unsigned int i=2;1ull*i*i<=tmp;++i)
		if(tmp%i==0) {p[cnt]=1,p_base[cnt]=i;while(tmp%i==0) tmp/=i,p[cnt]*=i;++cnt;}
	if(tmp!=1) p[cnt]=p_base[cnt]=tmp,++cnt;
	if(base%=mod) for(unsigned int B=base;(B&1)==0;B>>=1) ++v2_b;
	if(p[0]%(1ull<<(3+v2_b))==0)
	{
		if(base%p[0]==0)
		{
			unsigned int x=0;
			for(unsigned int M=p[0];M>1;M>>=1) ++x;
			unsigned int base=1u<<((x+0ull+exponent-1)/exponent);
			len[0]=p[0]/base,ans[0]=std::make_unique_for_overwrite<unsigned int[]>(len[0]);
			ans[0][0]=0;
			for(unsigned int i=1;i<len[0];++i)
				ans[0][i]=ans[0][i-1]+base;
		}
		else
		{
			if(v2_b%exponent) return res;
			unsigned int B=base%p[0]>>v2_b,times=1u<<(v2_b/exponent),M=p[0]>>(2+v2_b),dis=p[0]>>v2_b;
			unsigned int x=0,y,ans_x,ans_y,session=1u<<((v2_b/exponent)*(exponent-1));
			try {y=NT_log(5,B,dis);}
			catch(const std::domain_error &) {x=1,y=NT_log(5,dis-B,dis);}
			if(exponent&1) ans_x=x;
			else {if(x) return res;ans_x=2;}
			unsigned int A=exponent,d=gcd(A,y),step;
			len[0]=gcd(A,M),step=fast_pow(5,M/len[0],dis);
			A/=d,y/=d,M/=gcd(M,d);
			if(gcd <long long> (A,M,&ans_y)>1) return res;
			ans_y=1ull*(ans_y&0xf0000000?ans_y+M:ans_y)*y%M;
			if(ans_x==2)
			{
				len[0]<<=1,ans[0]=std::make_unique_for_overwrite<unsigned int[]>(checked_size(len[0],session));
				ans[0][0]=fast_pow(5,ans_y,p[0])%dis;
				for(unsigned int i=2;i<len[0];i+=2)
					ans[0][i]=1ull*ans[0][i-2]*step%dis;
				for(unsigned int i=1;i<len[0];i+=2)
					ans[0][i]=dis-ans[0][i-1];
			}
			else
			{
				ans[0]=std::make_unique_for_overwrite<unsigned int[]>(checked_size(len[0],session));
				ans[0][0]=ans_x?dis-fast_pow(5,ans_y,dis):fast_pow(5,ans_y,dis);
				for(unsigned int i=1;i<len[0];++i)
					ans[0][i]=1ull*ans[0][i-1]*step%dis;
			}
			for(unsigned int i=len[0];i<len[0]*session;++i)
				ans[0][i]=(ans[0][i-len[0]]+dis)%p[0];
			len[0]*=session;
			for(unsigned int i=0;i<len[0];++i)
				ans[0][i]=1ull*ans[0][i]*times%p[0];
		}
	}
	for(unsigned int i=(p[0]%(1ull<<(3+v2_b))==0);i<cnt;++i)
	{
		if(base%p[i]==0)
		{
			unsigned int x=0;
			for(unsigned int M=p[i];M>1;M/=p_base[i]) ++x;
			unsigned int base=(exponent==1||x==1)?p[i]:fast_pow(p_base[i],(x+0ull+exponent-1)/exponent,p[i]);
			len[i]=p[i]/base,ans[i]=std::make_unique_for_overwrite<unsigned int[]>(len[i]);
			ans[i][0]=0;
			for(unsigned int j=1;j<len[i];++j)
				ans[i][j]=ans[i][j-1]+base;
		}
		else
		{
			unsigned int B=base%p[i],vp_b=0,M=p[i]/p_base[i]*(p_base[i]-1),dis=p[i],times=1;
			if(base%p_base[i]==0)
			{
				for(;B%p_base[i]==0;B/=p_base[i]) ++vp_b,M/=p_base[i],dis/=p_base[i];
				if(vp_b%exponent) return res;
				times=fast_pow(p_base[i],vp_b/exponent,p[i]);
			}
			unsigned int g=primitive_root(p[i]),c=NT_log(g,B,dis),A=exponent,d=gcd(exponent,c),step,inv_a,session=fast_pow(p_base[i],vp_b/exponent*(exponent-1),p[i]);
			len[i]=gcd(A,M),step=fast_pow(g,M/len[i],dis),A/=d,c/=d,M/=gcd(M,d);
			if(gcd <long long> (A,M,&inv_a)>1) return res;
			inv_a=1ull*(inv_a&0xf0000000?inv_a+M:inv_a)%M;
			ans[i]=std::make_unique_for_overwrite<unsigned int[]>(checked_size(len[i],session));
			ans[i][0]=fast_pow(g,1ull*c*inv_a%M,dis);
			for(unsigned int j=1;j<len[i];++j)
				ans[i][j]=1ull*ans[i][j-1]*step%dis;
			for(unsigned int j=len[i];j<len[i]*session;++j)
				ans[i][j]=(ans[i][j-len[i]]+dis)%p[i];
			len[i]*=session;
			for(unsigned int j=0;j<len[i];++j)
				ans[i][j]=1ull*ans[i][j]*times%p[i];
		}
	}
	unsigned int q=p[0],tot=1;
	for(unsigned int i=0;i<cnt-1;++i)
		tot=checked_size(tot,len[i]);
	std::vector <unsigned int> resT(tot);
	ForwardIterator rem=res;
	tot=len[0];
	for(unsigned int i=0;i<tot;++i)
		*res++=ans[0][i];
	ans[0].reset();
	for(unsigned int i=1;i<cnt;++i)
	{
		res=rem;
		for(unsigned int j=0;j<tot;++j)
			resT[j]=*res++;
		unsigned int next=checked_size(tot,len[i]);
		unsigned int inv,M=p[i]*q;
		gcd <long long> (p[i],q,&inv);
		inv=1ull*(inv&0xf0000000?inv+q:inv)%q+q;
		res=rem;
		for(unsigned int j=0;j<len[i];++j)
			for(unsigned int k=0;k<tot;++k)
				*res++=(1ull*(resT[k]<ans[i][j]?0ull+M+resT[k]-ans[i][j]:resT[k]-ans[i][j])%M*inv%M*p[i]+ans[i][j])%M;
		q=M,tot=next;
		ans[i].reset();
	}
	return res;
}
template <typename RandomAccessIterator>
void NTT(RandomAccessIterator a,unsigned int power,unsigned int mod,unsigned int g)
{
	if(!mod||power>=32) throw std::invalid_argument("Invalid transform parameters.");
	if(!power) return;
	auto residue=[&](auto x)->unsigned int
	{
		if constexpr(std::is_signed_v<decltype(x)>)
		{
			long long r=(long long)x%mod;
			return r<0?r+mod:r;
		}
		else return x>=mod?x%mod:x;
	};
	if(power==1)
	{
		unsigned int chk=1ull*g*g%mod;
		if(chk!=1) throw std::domain_error("The order of the cyclic group is abnormal.");
		unsigned int u=residue(a[0]),v=residue(a[1]);
		a[0]=(0ull+u+v)%mod;
		a[1]=(u+1ull*v*g)%mod;
		return;
	}
	unsigned int n=1u<<power;
	static thread_local std::vector <unsigned int> roots;
	if(roots.size()<n>>1) roots.resize(n>>1);
	auto *rot=roots.data();
	static thread_local unsigned int cachedN,cachedMod,cachedG,mul;
	if(cachedN!=n||cachedMod!=mod||cachedG!=g)
	{
		cachedN=0;
		rot[n>>2]=g;
		for(unsigned int i=n>>2;i;i>>=1)
			rot[i>>1]=1ull*rot[i]*rot[i]%mod;
		mul=rot[0];
		if(1ull*mul*mul%mod!=1) throw std::domain_error("The order of the cyclic group is abnormal.");
		rot[0]=1;
		for(unsigned int i=3;i<n>>1;++i)
			rot[i]=1ull*rot[i&i-1]*rot[i&-i]%mod;
		cachedMod=mod,cachedG=g,cachedN=n;
	}
	// 第一层的旋转因子为 1，同时把输入归一化。
	for(unsigned int i=0;i<n>>1;++i)
	{
		unsigned int u=residue(a[i]),v=residue(a[i+(n>>1)]);
		unsigned long long sum=0ull+u+v;
		a[i]=sum>=mod?sum-mod:sum;
		if(mul==mod-1) a[i+(n>>1)]=u>=v?u-v:u+mod-v;
		else a[i+(n>>1)]=(u+1ull*v*mul)%mod;
	}
	auto transform=[&]<unsigned int fixed,bool ordinary>()
	{
		const unsigned int m=fixed?fixed:mod;
		for(unsigned int i=n>>2;i;i>>=1)
			for(unsigned int j=0,r=0;j<n;j+=i<<1,++r)
			{
				unsigned int factor=rot[r];
				auto left=a+j,right=left+i;
				for(unsigned int k=0;k<i;++k)
				{
					unsigned int u=left[k],v=1ull*factor*right[k]%m;
					unsigned long long sum=0ull+u+v;
					left[k]=sum>=m?sum-m:sum;
					if constexpr(ordinary) right[k]=u>=v?u-v:u+m-v;
					else right[k]=(u+1ull*v*mul)%m;
				}
			}
	};
	if(mul!=mod-1) transform.template operator ()<0,false>();
	else if(mod==998244353) transform.template operator ()<998244353,true>();
	else transform.template operator ()<0,true>();
	// i 自增时翻转低端连续的 1 和紧邻的 0，逆序下标翻转对应的高位。
	for(unsigned int i=1,c=0;i<n;++i)
	{
		c^=n-(n>>(std::countr_zero(i)+1));
		if(i<c)
		{
			unsigned int tmp=a[i];
			a[i]=a[c],a[c]=tmp;
		}
	}
}
constexpr double integrate(double (*f)(double),double L,double R,double eps)
{
	if(!(eps>0)||L==R) return 0;
	auto solve=[&](auto &self,auto midpoint,double a,double mid,double b,double x,double y,double z,double area,double tolerance,int depth)->double
	{
		if(!std::isfinite(area)) throw std::domain_error("Non-finite integration result.");
		if(mid==a||mid==b) return area;
		double l=midpoint(a,mid),u=f(l),r=midpoint(mid,b),v=f(r);
		double left=(x+4*u+y)*(mid-a)/6,right=(y+4*v+z)*(b-mid)/6;
		double delta=left+right-area;
		if(!std::isfinite(delta)) throw std::domain_error("Non-finite integration result.");
		if(!depth||std::abs(delta)<=15*tolerance) return left+right+delta/15;
		return self(self,midpoint,a,l,mid,x,u,y,left,tolerance/2,depth-1)+
			self(self,midpoint,mid,r,b,y,v,z,right,tolerance/2,depth-1);
	};
	double x=f(L),mid=std::midpoint(L,R),y=f(mid),z=f(R);
	double area=(x+4*y+z)*(R-L)/6;
	// 子区间始终位于原区间内，普通大小的端点相加不会溢出。
	constexpr double limit=std::numeric_limits<double>::max()/2;
	if(std::abs(L)<=limit&&std::abs(R)<=limit)
		return solve(solve,[](double a,double b){return (a+b)/2;},L,mid,R,x,y,z,area,eps,40);
	return solve(solve,[](double a,double b){return std::midpoint(a,b);},L,mid,R,x,y,z,area,eps,40);
}
template <typename T>
class linear_recurrence
{
	private:
		static inline bool is_equal(T a,T b)
		{
			if constexpr(std::is_floating_point_v<T>) return -floating_eps<a-b&&a-b<floating_eps;
			else return a==b;
		}
		std::vector <T> data,rec[2];
		bool k;
		unsigned int ipos;
		T delta;
	public:
		linear_recurrence():k(),ipos() {}
		linear_recurrence(std::initializer_list <T> init):linear_recurrence(init.begin(),init.end()) {}
		template <typename InputIterator>
		linear_recurrence(InputIterator Begin,InputIterator End):k(),ipos()
		{
			if constexpr(std::random_access_iterator<InputIterator>)
				if(Begin!=End) data.reserve(End-Begin);
			while(Begin!=End) push(*Begin),++Begin;
		}
		unsigned int size() const {return data.size();}
		unsigned int length() const {return rec[k].size();}
		const T &operator [](unsigned int index) const
		{
			if(index>=data.size()) throw std::out_of_range("Memory Index Overflow in \"linear_recurrence[]\".");
			return data[index];
		}
		const T &operator ()(unsigned int index) const
		{
			if(index>=rec[k].size()) throw std::out_of_range("Memory Index Overflow in \"linear_recurrence()\".");
			return rec[k][index];
		}
		template <typename OutputIterator>
		OutputIterator get(OutputIterator p) const {return std::copy(rec[k].begin(),rec[k].end(),p);}
		void push(const T &x)
		{
			T cur=T();cur-=x;
			auto &active=rec[k];
			std::size_t j=data.size();
			for(std::size_t i=0;i<active.size();++i)
				cur+=active[i]*data[--j];
			data.emplace_back(x);
			if(is_equal(cur,T())) return;
			if(!ipos) {ipos=data.size();delta=cur;rec[k].resize(data.size());return;}
			T c=cur/delta;
			std::size_t p=data.size()-ipos,q=p+rec[k^1].size();
			if(rec[k].size()<q)
			{
				k^=1;ipos=data.size();delta=cur;
				// 从高位向低位更新，保留尚未使用的旧系数。
				rec[k].resize(q);
				for(std::size_t i=q;i>p;)
				{
					--i;
					T shifted=c*rec[k][i-p];
					rec[k][i]=i<rec[k^1].size()?rec[k^1][i]:T();
					rec[k][i]-=shifted;
				}
				std::size_t keep=std::min(p,rec[k^1].size());
				std::copy_n(rec[k^1].begin(),keep,rec[k].begin());
				std::fill(rec[k].begin()+keep,rec[k].begin()+p,T());
				rec[k][p-1]+=c;
			}
			else
			{
				for(std::size_t i=0;i<rec[k^1].size();++i)
					rec[k][i+p]-=c*rec[k^1][i];
				rec[k][p-1]+=c;
			}
		}
};
inline matrix <unsigned int> sliding_multiply(const matrix <unsigned int> &background,const matrix <unsigned int> &kernel,unsigned int mod)
{
	if(!(mod&1)||!is_prime(mod)) throw std::invalid_argument("\"mod\" must be an odd prime number in \"sliding_multiply\".");
	if(kernel.empty()||background.rows_size()<kernel.rows_size()||background.columns_size()<kernel.columns_size()) return matrix <unsigned int>();
	unsigned int alpha=0,c=mod;
	do
		c>>=1,++alpha;
	while(!(c&1));
	unsigned int powerH=std::bit_width(background.rows_size()+kernel.rows_size()-2);
	unsigned int powerW=std::bit_width(background.columns_size()+kernel.columns_size()-2);
	if(powerH>alpha||powerW>alpha) throw std::invalid_argument("The matrices are too large for \"mod\" in \"sliding_multiply\".");
	const auto h=background.rows_size(),w=background.columns_size(),a=kernel.rows_size(),b=kernel.columns_size();
	const auto rows=h-a+1,cols=w-b+1;
	struct term
	{
		std::size_t i,j;
		unsigned int value;
	};
	term terms[32];
	unsigned int count=0;
	for(std::size_t i=0;i<a&&count<=32;++i)
		for(std::size_t j=0;j<b;++j)
		{
			unsigned int value=kernel.at(i,j);
			if(!value) continue;
			if(count==32) {++count;break;}
			terms[count++]={i,j,value};
		}
	if(count<=32)
	{
		matrix <unsigned int> ans(rows,cols,0);
		if(!count) return ans;
		for(std::size_t i=0;i<rows;++i)
			for(std::size_t j=0;j<cols;++j)
			{
				unsigned int sum=0;
				for(unsigned int k=0;k<count;++k)
				{
					const auto &t=terms[k];
					sum=(sum+1ull*background.at(i+t.i,j+t.j)*t.value)%mod;
				}
				ans.at(i,j)=sum;
			}
		return ans;
	}
	if(rows<=32/cols)
	{
		matrix <unsigned int> ans(rows,cols,0);
		for(std::size_t i=0;i<rows;++i)
			for(std::size_t j=0;j<cols;++j)
			{
				unsigned int sum=0;
				for(std::size_t u=0;u<a;++u)
					for(std::size_t v=0;v<b;++v)
						sum=(sum+1ull*background.at(i+u,j+v)*kernel.at(u,v))%mod;
				ans.at(i,j)=sum;
			}
		return ans;
	}
	// 循环卷积回卷的项只落在丢弃的前 a-1 行或前 b-1 列。
	powerH=std::bit_width(h-1),powerW=std::bit_width(w-1);
	unsigned int g0=primitive_root(mod);
	unsigned int gH=fast_pow(g0,c<<alpha-powerH,mod),gW=fast_pow(g0,c<<alpha-powerW,mod);
	const std::size_t H=std::size_t(1)<<powerH,W=std::size_t(1)<<powerW;
	if(h>std::vector<unsigned int>().max_size()/W) throw std::length_error("Matrix storage overflow.");
	std::vector <unsigned int> A(h*W),B(a*W);
	for(std::size_t i=0;i<h;++i)
	{
		auto row=A.data()+i*W;
		for(std::size_t j=0;j<w;++j)
			row[j]=background.at(i,j);
		NTT(row,powerW,mod,gW);
	}
	for(std::size_t i=0;i<a;++i)
	{
		auto row=B.data()+i*W;
		for(std::size_t j=0;j<b;++j)
			row[j]=kernel.at(a-i-1,b-j-1);
		NTT(row,powerW,mod,gW);
	}
	// 逆变换使用同一张旋转因子表，从相反下标读取，最后统一缩放。
	std::vector <unsigned int> x(H),y(H);
	for(std::size_t j=0;j<W;++j)
	{
		for(std::size_t i=0;i<h;++i)
			x[i]=A[i*W+j];
		for(std::size_t i=0;i<a;++i)
			y[i]=B[i*W+j];
		std::fill(x.begin()+h,x.end(),0);
		std::fill(y.begin()+a,y.end(),0);
		NTT(x.data(),powerH,mod,gH);
		NTT(y.data(),powerH,mod,gH);
		for(std::size_t i=0;i<H;++i)
			x[i]=1ull*x[i]*y[i]%mod;
		NTT(x.data(),powerH,mod,gH);
		for(std::size_t i=a-1;i<h;++i)
			A[i*W+j]=x[(H-i)&(H-1)];
	}
	matrix <unsigned int> ans(rows,cols,0);
	unsigned int inv=fast_pow(fast_pow(2,powerH+powerW,mod),mod-2,mod);
	for(std::size_t i=a-1;i<h;++i)
	{
		auto row=A.data()+i*W;
		NTT(row,powerW,mod,gW);
		for(std::size_t j=b-1;j<w;++j)
			ans.at(i-a+1,j-b+1)=1ull*row[(W-j)&(W-1)]*inv%mod;
	}
	return ans;
}
#endif
