#ifndef CUSTOM_INTH_H
#define CUSTOM_INTH_H
#include <algorithm>
#include <bit>
#include <atomic>
#include <climits>
#include <cstdint>
#include <cstring>
#include <limits>
#include <iterator>
#include <vector>
class inth;
#include "fastio.h"
class inth
{
	friend std::size_t fread(FILE*,inth*);
	template <typename T>
	friend std::size_t fread(buffer <T>&,inth*);
	friend std::size_t fwrite(FILE*,const inth&);
	template <typename T>
	friend std::size_t fwrite(buffer <T> &buf,const inth &ready_put);
	template <typename OutputIterator>
	friend OutputIterator to_string(const inth&,OutputIterator);
	template <typename ForwardIterator>
	friend inth string_conversion(ForwardIterator,ForwardIterator);
	friend inth pow(inth,unsigned long long,inth);
	friend inth exrt(inth,unsigned int);
	template <typename RandomAccessIterator,typename OutputIterator>
	friend OutputIterator base_conversion(unsigned int,RandomAccessIterator,RandomAccessIterator,unsigned int,OutputIterator);
private:
	inline static unsigned int PreAlloc[8][1024];
	inline static std::atomic <bool> AllocFlag[2040]{};
	static constexpr unsigned int base=1000000000,mod1=2013265921,mod2=2281701377,mod3=3892314113;
	static constexpr unsigned int root1[26]={1728404513,1592366214,196396260,760005850,1721589904,397765732,1732600167,1753498361,341742893,1340477990,1282623253,298008106,1657000625,2009781145,1421947380,1286330022,1559589183,1049899240,195061667,414040701,570250684,1267047229,1003846038,1149491290,975630072,440564289};
	static constexpr unsigned int rinv1[26]={284861408,1801542727,567209306,1273220281,662200255,1856545343,1611842161,1861675199,774513262,449056851,1255670133,1976924129,106301669,1411306935,1540942033,1043440885,173207512,463443832,1021415956,1574319791,953617870,987386499,1469248932,165179394,1498740239,1713844692};
	static constexpr unsigned int root2[26]={344250126,483803410,617790083,2023592065,216937880,123697435,1639385633,1301610063,865646229,1780348903,799681555,977546242,1286750706,1294996786,2270548020,451618310,637539285,231852688,1783582410,1346120317,1057547068,1196108655,1998745818,1660948873,446737246,129140163};
	static constexpr unsigned int rinv2[26]={1937451251,582229479,1778233327,996068929,533126167,1540362740,1845123106,1922965124,1184734049,369448383,1732276489,1444283332,92283190,2059450554,114788634,1156211696,2033086166,1274602630,1845241368,656109765,1987373021,1514720319,899739090,1239438893,697881760,2059821446};
	static constexpr unsigned int root3[26]={800380159,2390276519,3020650607,1874543527,225496216,719793813,2367114032,1636781320,3701730168,2022379338,2202041008,3792555907,3621757913,3879869551,3552962881,3092565553,506888822,1294128695,742396057,3149842966,3377934438,1942970286,1647742686,690794360,233110841,1094924467};
	static constexpr unsigned int rinv3[26]={3091933954,2933961280,2416201469,1676602057,2014934607,3005703114,366020649,1421278603,1400198994,238156688,3090656911,1516762086,3584293561,2671957033,1883108759,467237863,809759965,731395045,3726947069,929313489,2842177514,775803107,1573370393,2323481580,2469874580,3531907051};
	inline static std::shared_mutex sync;
	template <typename IntType>
	static constexpr std::size_t occupation(IntType num) {return num?occupation(num/base)+1:0;}
	static constexpr inline std::size_t bit_width(std::size_t x) {return x?64-__builtin_clzll(x):0;}
	static inline unsigned short rnd()
	{
		static thread_local unsigned short seed=(uintptr_t)__builtin_frame_address(0)|1;
		seed^=seed<<7;seed^=seed>>9;return seed^=seed<<8;
	}
	static unsigned int *allocate(std::size_t power)
	{
		for(std::size_t i=power;i<8;++i)
			for(std::size_t j=0;j<8;++j)
			{
				unsigned short t=rnd()&(1<<10-i)-1;
				bool expected=false;
				if(AllocFlag[(1<<i)-1<<11-i|t].compare_exchange_strong(expected,true,std::memory_order_acq_rel)) return PreAlloc[i]+(t<<i);
			}
		return new unsigned int[1<<power];
	}
	static void deallocate(unsigned int *ptr)
	{
		std::ptrdiff_t delta=(uintptr_t)ptr-(uintptr_t)PreAlloc;
		if(0<=delta&&delta<1<<15)
		{
			std::size_t i=(delta&0xfffff000)>>12,t=(delta&0xfff)>>i+2;
			AllocFlag[(1<<i)-1<<11-i|t].store(false,std::memory_order_release);
		}
		else delete[] ptr;
	}
	static bool plain_compare(unsigned int *a,std::size_t n,unsigned int *b,std::size_t m)
	{
		if(n!=m) return n<m;
		for(std::size_t i=n-1;~i;--i)
			if(a[i]!=b[i]) return a[i]<b[i];
		return false;
	}
	static void HP_plus(unsigned int *a,std::size_t n,unsigned int *b,std::size_t m,unsigned int *&res,std::size_t &L)
	{
		if(!res) res=allocate(bit_width(n<m?m:n));
		bool c=false;
		std::size_t i=0;
		unsigned int tmp;
		while(i<n&&i<m) res[L++]=(c=(tmp=a[i]+b[i]+c)>=base)?tmp-base:tmp,++i;
		while(i<n) res[L++]=(c=(tmp=a[i++]+c)>=base)?tmp-base:tmp;
		while(i<m) res[L++]=(c=(tmp=b[i++]+c)>=base)?tmp-base:tmp;
		if(c) res[L++]=c;
	}
	static void HP_minus(unsigned int *a,std::size_t n,unsigned int *b,std::size_t m,unsigned int *&res,std::size_t &L)
	{
		if(!res) res=allocate(bit_width((n<m?m:n)-1));
		bool c=false;
		std::size_t i=0;
		unsigned int tmp;
		for(;i<n;++i)
		{
			tmp=a[i]-(i<m?b[i]:0)-c;
			c=tmp>>31;
			res[L++]=tmp+(c?base:0);
		}
		while(L&&!res[L-1]) --L;
	}
	inline static std::size_t powerR=1;
	inline static std::unique_ptr <unsigned int[]> tables;
	inline static unsigned int *rot1,*rot2,*rot3,*rat1,*rat2,*rat3;
	static void updateNTTparameter(std::size_t power)
	{
		std::lock_guard lock(sync);
		if(powerR>=power) return;
		if(power>27) throw std::overflow_error("Numerical Range Limit Exceeded in \"inth\".");
		std::size_t size=std::size_t(1)<<power-1;
		auto work=std::make_unique_for_overwrite<unsigned int[]>(6*size);
		auto extend=[&](unsigned int *&table,const unsigned int *roots,unsigned int mod,std::size_t offset)
		{
			auto dst=work.get()+offset*size;
			if(table) std::copy_n(table,1u<<powerR-1,dst);
			else dst[0]=1;
			for(std::size_t i=powerR-1;i<power-1;++i)
				dst[1u<<i]=roots[i];
			for(std::size_t i=1u<<powerR-1;i<size;++i)
				dst[i]=1ull*dst[i&i-1]*dst[i&-i]%mod;
			table=dst;
		};
		extend(rot1,root1,mod1,0);
		extend(rot2,root2,mod2,1);
		extend(rot3,root3,mod3,2);
		extend(rat1,rinv1,mod1,3);
		extend(rat2,rinv2,mod2,4);
		extend(rat3,rinv3,mod3,5);
		tables=std::move(work);
		powerR=power;
	}
	static void NTT1(unsigned int *a,std::size_t power)
	{
		std::shared_lock lock(sync);
		std::size_t n=1<<power;
		for(std::size_t i=n>>1;i;i>>=1)
			for(std::size_t j=0,cur=0;j<n;j+=i<<1,++cur)
				for(std::size_t k=0;k<i;++k)
				{
					unsigned long long v=1ull*rot1[cur]*a[j+k+i];
					a[j+k+i]=mod1-(v+mod1-a[j+k])%mod1,a[j+k]=(a[j+k]+v)%mod1;
				}
	}
	static void NTT2(unsigned int *a,std::size_t power)
	{
		std::shared_lock lock(sync);
		std::size_t n=1<<power;
		for(std::size_t i=n>>1;i;i>>=1)
			for(std::size_t j=0,cur=0;j<n;j+=i<<1,++cur)
				for(std::size_t k=0;k<i;++k)
				{
					unsigned long long v=1ull*rot2[cur]*a[j+k+i];
					a[j+k+i]=mod2-(v+mod2-a[j+k])%mod2,a[j+k]=(a[j+k]+v)%mod2;
				}
	}
	static void NTT3(unsigned int *a,std::size_t power)
	{
		std::shared_lock lock(sync);
		std::size_t n=1<<power;
		for(std::size_t i=n>>1;i;i>>=1)
			for(std::size_t j=0,cur=0;j<n;j+=i<<1,++cur)
				for(std::size_t k=0;k<i;++k)
				{
					unsigned long long v=1ull*rot3[cur]*a[j+k+i];
					a[j+k+i]=mod3-(v+mod3-a[j+k])%mod3,a[j+k]=(a[j+k]+v)%mod3;
				}
	}
	static void iNTT1(unsigned int *a,std::size_t power)
	{
		std::shared_lock lock(sync);
		std::size_t n=1<<power;
		for(std::size_t i=1;i<n;i<<=1)
			for(std::size_t j=0,cur=0;j<n;j+=i<<1,++cur)
				for(std::size_t k=0;k<i;++k)
				{
					unsigned long long v=a[j+k+i];
					a[j+k+i]=(a[j+k]-v+mod1)*rat1[cur]%mod1,a[j+k]=(a[j+k]+v)%mod1;
				}
		unsigned int inv=mod1-(mod1>>power);
		for(std::size_t i=0;i<n;++i) a[i]=1ull*a[i]*inv%mod1;
	}
	static void iNTT2(unsigned int *a,std::size_t power)
	{
		std::shared_lock lock(sync);
		std::size_t n=1<<power;
		for(std::size_t i=1;i<n;i<<=1)
			for(std::size_t j=0,cur=0;j<n;j+=i<<1,++cur)
				for(std::size_t k=0;k<i;++k)
				{
					unsigned long long v=a[j+k+i];
					a[j+k+i]=(a[j+k]-v+mod2)*rat2[cur]%mod2,a[j+k]=(a[j+k]+v)%mod2;
				}
		unsigned int inv=mod2-(mod2>>power);
		for(std::size_t i=0;i<n;++i) a[i]=1ull*a[i]*inv%mod2;
	}
	static void iNTT3(unsigned int *a,std::size_t power)
	{
		std::shared_lock lock(sync);
		std::size_t n=1<<power;
		for(std::size_t i=1;i<n;i<<=1)
			for(std::size_t j=0,cur=0;j<n;j+=i<<1,++cur)
				for(std::size_t k=0;k<i;++k)
				{
					unsigned long long v=a[j+k+i];
					a[j+k+i]=(a[j+k]-v+(a[j+k]<v?mod3:0))*rat3[cur]%mod3,a[j+k]=(a[j+k]+v)%mod3;
				}
		unsigned int inv=mod3-(mod3>>power);
		for(std::size_t i=0;i<n;++i) a[i]=1ull*a[i]*inv%mod3;
	}
	static void CRT(unsigned int a1,unsigned int a2,unsigned int a3,unsigned long long &Q,unsigned int &R,const unsigned int base=inth::base,const unsigned long long q=4593671624,const unsigned int r=212873217)
	{
		static constexpr unsigned int inv1=1140850697,inv2=718224633;
		unsigned long long b=a1+(0ull+a2-a1+mod2)*inv1%mod2*mod1;
		unsigned int c=(mod3-(b+mod3-a3)%mod3)*inv2%mod3;
		unsigned long long brc=b+1ull*r*c;
		Q=q*c+brc/base,R=brc%base;
	}
	static void HP_multiply(unsigned int *a,std::size_t n,unsigned int *b,std::size_t m,unsigned int *&res,std::size_t &L)
	{
		bool flag=!res;
		if(flag) res=allocate(bit_width(n+m-1));
		while(!*a) ++a,--n,res[L++]=0;
		while(!*b) ++b,--m,res[L++]=0;
		unsigned long long c=0;
		if(n==1)
		{
			for(std::size_t i=0;i<m;++i) c+=1ull**a*b[i],res[L++]=c%base,c/=base;
			if(c) res[L++]=c;
		}
		else if(m==1)
		{
			for(std::size_t i=0;i<n;++i) c+=1ull*a[i]**b,res[L++]=c%base,c/=base;
			if(c) res[L++]=c;
		}
		else if((std::min(n,m)<=32||n<=12288/m)&&n+m<=(1u<<25))
		{
			// 每 16 项折算一次进位，16*(base-1)^2 加余数仍在 64 位内。
			if(n>m) std::swap(n,m),std::swap(a,b);
			for(std::size_t k=0;k<n+m-1;++k)
			{
				std::size_t i=k<m?0:k-m+1,end=std::min(n,k+1);
				unsigned long long next=c/base;
				c%=base;
				while(i<end)
				{
					std::size_t stop=std::min(end,i+16);
					for(;i<stop;++i)
						c+=1ull*a[i]*b[k-i];
					next+=c/base,c%=base;
				}
				res[L++]=c,c=next;
			}
			if(c) res[L++]=c;
		}
		else if(std::min(n,m)<=8||n<=1024/m)
		{
			if(n>m) std::swap(n,m),std::swap(a,b);
			auto out=res+L;
			std::fill_n(out,m,0);
			for(std::size_t i=0;i<n;++i)
			{
				c=0;
				for(std::size_t j=0;j<m;++j)
				{
					c+=1ull*a[i]*b[j]+out[i+j];
					out[i+j]=c%base;
					c/=base;
				}
				out[i+m]=c;
			}
			L+=n+m-!c;
		}
		else
		{
			std::size_t power=bit_width(n+m-2),N=1<<power;
			try {updateNTTparameter(power);}
			catch(const std::overflow_error &err) {if(flag) deallocate(res),res=nullptr;throw;}
			bool square=a==b&&n==m;
			auto data=std::make_unique_for_overwrite<unsigned int[]>((square?3:6)*N);
			unsigned int *a1=data.get(),*a2=a1+N,*a3=a2+N,*b1=square?a1:a3+N,*b2=b1+N,*b3=b2+N;
			std::fill(std::copy_n(a,n,a1),a1+N,0);
			std::copy_n(a1,N,a2);std::copy_n(a1,N,a3);
			NTT1(a1,power);NTT2(a2,power);NTT3(a3,power);
			if(!square)
			{
				std::fill(std::copy_n(b,m,b1),b1+N,0);
				std::copy_n(b1,N,b2);std::copy_n(b1,N,b3);
				NTT1(b1,power);NTT2(b2,power);NTT3(b3,power);
			}
			for(std::size_t i=0;i<N;++i) a1[i]=1ull*a1[i]*b1[i]%mod1,a2[i]=1ull*a2[i]*b2[i]%mod2,a3[i]=1ull*a3[i]*b3[i]%mod3;
			iNTT1(a1,power);iNTT2(a2,power);iNTT3(a3,power);
			unsigned long long Q;
			unsigned int R;
			N=n+m-1;
			for(std::size_t i=0;i<N;++i)
			{
				CRT(a1[i],a2[i],a3[i],Q,R);
				c+=R;res[L++]=c%base,c/=base;c+=Q;
			}
			if(c) res[L++]=c;
		}
	}
	static bool use_long(std::size_t n,std::size_t m)
	{
		return n<=160||(n<=(1u<<25)&&(m<=32||n-m<=32));
	}
	static void long_division(unsigned int *a,std::size_t n,unsigned int *b,std::size_t m,unsigned int *&res,std::size_t &L,bool remainder=false)
	{
		if(n<m) return;
		// 归一化后除数最高块至少为 base/2，按两块估商并校正。
		auto work=std::make_unique_for_overwrite<unsigned int[]>(n+m+1);
		auto u=work.get(),v=u+n+1;
		unsigned int scale=base/(b[m-1]+1);
		auto normalize=[&](unsigned int *src,std::size_t len,unsigned int *dst)
		{
			unsigned long long c=0;
			for(std::size_t i=0;i<len;++i)
			{
				c+=1ull*src[i]*scale;
				dst[i]=c%base,c/=base;
			}
			return (unsigned int)c;
		};
		u[n]=normalize(a,n,u);
		normalize(b,m,v);
		if(!res) res=allocate(bit_width(remainder?m-1:n-m));
		for(std::size_t i=n-m;~i;--i)
		{
			unsigned long long top=1ull*u[i+m]*base+u[i+m-1];
			unsigned long long q=std::min<unsigned long long>(base-1,top/v[m-1]);
			unsigned long long rem=top-q*v[m-1];
			while(m>1&&rem<base&&q*v[m-2]>rem*base+u[i+m-2]) --q,rem+=v[m-1];
			unsigned long long borrow=0;
			for(std::size_t j=0;j<m;++j)
			{
				unsigned long long product=q*v[j]+borrow;
				unsigned int digit=product%base;
				borrow=product/base+(u[i+j]<digit);
				u[i+j]=u[i+j]<digit?u[i+j]+base-digit:u[i+j]-digit;
			}
			if(u[i+m]<borrow)
			{
				--q;
				unsigned int carry=0;
				for(std::size_t j=0;j<m;++j)
				{
					unsigned int x=u[i+j]+v[j]+carry;
					carry=x>=base;
					u[i+j]=carry?x-base:x;
				}
			}
			if(!remainder) res[i]=q;
		}
		if(!remainder) {L=n-m+(res[n-m]!=0);return;}
		unsigned long long carry=0;
		for(std::size_t i=m-1;~i;--i)
		{
			carry=carry*base+u[i];
			res[i]=carry/scale,carry%=scale;
		}
		L=m;
		while(L&&!res[L-1]) --L;
	}
	static constexpr std::size_t MaximumBound=64;
	static void HP_division(unsigned int *b,std::size_t m,unsigned int *&Barr,std::size_t &Bsize)
	{
		if(m<MaximumBound>>1)
		{
			std::size_t n=(m<<1)+1;
			unsigned int *a=allocate(bit_width(n-1));
			std::fill_n(a,n-1,0);
			a[n-1]=1;
			long_division(a,n,b,m,Barr,Bsize);
			deallocate(a);
			return;
		}
		std::size_t k=(m>>1)+2,Ysize=0;
		unsigned int *Yarr=nullptr;
		HP_division(b+(m-k),k,Yarr,Ysize);
		std::size_t tmp1size=m-k;
		unsigned int *tmp1arr=allocate(bit_width(m-k+Ysize)),C;
		std::fill_n(tmp1arr,tmp1size,0);
		HP_multiply(&(C=2),1,Yarr,Ysize,tmp1arr,tmp1size);
		std::size_t tmp2size=0;
		unsigned int *tmp2arr=nullptr;
		try {HP_multiply(Yarr,Ysize,Yarr,Ysize,tmp2arr,tmp2size);}
		catch(const std::overflow_error &err) {deallocate(Yarr);deallocate(tmp1arr);throw err;}
		deallocate(Yarr);
		std::size_t tmp3size=0;
		unsigned int *tmp3arr=nullptr;
		try {HP_multiply(b,m,tmp2arr,tmp2size,tmp3arr,tmp3size);}
		catch(const std::overflow_error &err) {deallocate(tmp1arr);deallocate(tmp2arr);throw err;}
		deallocate(tmp2arr);
		HP_minus(tmp1arr,tmp1size,tmp3arr+(k<<1),tmp3size-(k<<1),Barr,Bsize);
		deallocate(tmp1arr);
		HP_multiply(Barr,Bsize,b,m,tmp3arr,tmp3size=0);
		bool flag=tmp3size&1;
		if(flag)
		{
			flag=false;
			for(std::size_t i=0;i<m;++i) if(tmp3arr[i]) {flag=true;break;}
		}
		deallocate(tmp3arr);
		if(flag) HP_minus(Barr,Bsize,&(C=1),1,Barr,tmp1size=0),Bsize=tmp1size;
	}
	struct control_block
	{
		std::size_t size;
		unsigned int *arr;
		bool sym;
		control_block(std::size_t _size,unsigned int *_arr,bool _sym):size(_size),arr(_arr),sym(_sym) {}
		~control_block() {if(arr) deallocate(arr);}
	};
	std::shared_ptr <control_block> CB;
	inth(std::vector <char> s,bool _sym):CB(std::make_shared<control_block>((s.size()+8)/9,nullptr,_sym))
	{
		if(s.empty()) {CB->sym=false;return;}
		CB->arr=allocate(bit_width(CB->size-1));
		std::size_t FirstCut=s.size()-(CB->size-1)*9;
		CB->arr[CB->size-1]=0;
		for(std::size_t i=0;i<FirstCut;++i)
			CB->arr[CB->size-1]=CB->arr[CB->size-1]*10+s[i];
		for(std::size_t i=FirstCut,k=CB->size-2;~k;i+=9,--k)
		{
			CB->arr[k]=0;
			for(std::size_t j=i;j<i+9;++j)
				CB->arr[k]=CB->arr[k]*10+s[j];
		}
	}
public:
	inth():CB(std::make_shared<control_block>(0,nullptr,false)) {}
	inth(const bool &rhs):CB(std::make_shared<control_block>(0,nullptr,false)) {if(rhs) CB->size=1,CB->arr=allocate(0),CB->arr[0]=1;}
	template <typename IntType,typename=std::enable_if_t<std::is_integral_v<IntType>>>
	inth(const IntType &rhs):CB(std::make_shared<control_block>(0,nullptr,false))
	{
		if(!rhs) return;
		using UnsignedType=std::make_unsigned_t <IntType>;
		UnsignedType num=rhs;
		if((CB->sym=rhs<0)) num=UnsignedType(0)-num;
		unsigned int c[occupation(std::numeric_limits<UnsignedType>::max())];
		while(num) c[CB->size++]=num%base,num/=base;
		CB->arr=allocate(bit_width(CB->size-1));
		std::copy_n(c,CB->size,CB->arr);
	}
	template <typename IntType,typename=std::enable_if_t<std::is_integral_v<IntType>>>
	explicit operator IntType() const
	{
		if constexpr(std::is_same_v<IntType,bool>) return CB->size!=0;
		unsigned long long x=0;
		for(std::size_t i=CB->size-1;~i;--i) x=x*base+CB->arr[i];
		return CB->sym?-x:x;
	}
	friend bool operator <(const inth&,const inth&);
	friend bool operator !=(const inth&,const inth&);
	inth operator +() const {return *this;}
	inth operator -() const
	{
		if(!CB->size) return *this;
		inth res;
		res.CB->arr=allocate(bit_width(CB->size-1));
		std::copy_n(CB->arr,CB->size,res.CB->arr);
		res.CB->size=CB->size;
		res.CB->sym=!CB->sym;
		return res;
	}
	friend inth operator +(const inth&,const inth&);
	friend inth operator -(const inth&,const inth&);
	friend inth operator *(const inth&,const inth&);
	friend inth operator /(const inth&,const inth&);
	friend inth operator %(const inth&,const inth&);
	inth &operator +=(const inth &rhs) {return *this=*this+rhs;}
	inth &operator -=(const inth &rhs) {return *this=*this-rhs;}
	inth &operator *=(const inth &rhs) {return *this=*this*rhs;}
	inth &operator /=(const inth &rhs) {return *this=*this/rhs;}
	inth &operator %=(const inth &rhs) {return *this=*this%rhs;}
	inth &operator ++() {*this+=1;return *this;}
	inth operator ++(int) {inth tmp=*this;*this+=1;return tmp;}
	inth &operator --() {*this-=1;return *this;}
	inth operator --(int) {inth tmp=*this;*this-=1;return tmp;}
};
inline bool operator <(const inth &lhs,const inth &rhs)
{
	if(lhs.CB->sym^rhs.CB->sym) return lhs.CB->sym;
	if(lhs.CB->size!=rhs.CB->size) return lhs.CB->sym^(lhs.CB->size<rhs.CB->size);
	for(std::size_t i=lhs.CB->size-1;~i;--i)
		if(lhs.CB->arr[i]!=rhs.CB->arr[i]) return lhs.CB->sym^(lhs.CB->arr[i]<rhs.CB->arr[i]);
	return false;
}
inline bool operator >(const inth &lhs,const inth &rhs) {return rhs<lhs;}
inline bool operator <=(const inth &lhs,const inth &rhs) {return !(rhs<lhs);}
inline bool operator >=(const inth &lhs,const inth &rhs) {return !(lhs<rhs);}
inline bool operator !=(const inth &lhs,const inth &rhs)
{
	if(lhs.CB->sym^rhs.CB->sym||lhs.CB->size!=rhs.CB->size) return true;
	for(std::size_t i=0;i<lhs.CB->size;++i)
		if(lhs.CB->arr[i]!=rhs.CB->arr[i]) return true;
	return false;
}
inline bool operator ==(const inth &lhs,const inth &rhs) {return !(lhs!=rhs);}
inline inth operator +(const inth &lhs,const inth &rhs)
{
	if(!lhs.CB->size) return rhs;
	if(!rhs.CB->size) return lhs;
	inth res;
	if(lhs.CB->sym^rhs.CB->sym)
	{
		if(lhs.CB->size!=rhs.CB->size) res.CB->sym=lhs.CB->size<rhs.CB->size;
		else
		{
			for(std::size_t i=lhs.CB->size-1;~i;--i)
				if(lhs.CB->arr[i]!=rhs.CB->arr[i]) {res.CB->sym=lhs.CB->arr[i]<rhs.CB->arr[i];break;}
		}
		if(res.CB->sym) inth::HP_minus(rhs.CB->arr,rhs.CB->size,lhs.CB->arr,lhs.CB->size,res.CB->arr,res.CB->size);
		else inth::HP_minus(lhs.CB->arr,lhs.CB->size,rhs.CB->arr,rhs.CB->size,res.CB->arr,res.CB->size);
		res.CB->sym^=lhs.CB->sym;
	}
	else
	{
		inth::HP_plus(lhs.CB->arr,lhs.CB->size,rhs.CB->arr,rhs.CB->size,res.CB->arr,res.CB->size);
		res.CB->sym=lhs.CB->sym;
	}
	return res.CB->size?res:inth();
}
inline inth operator -(const inth &lhs,const inth &rhs)
{
	if(!lhs.CB->size) return -rhs;
	if(!rhs.CB->size) return lhs;
	inth res;
	if(lhs.CB->sym^rhs.CB->sym)
	{
		inth::HP_plus(lhs.CB->arr,lhs.CB->size,rhs.CB->arr,rhs.CB->size,res.CB->arr,res.CB->size);
		res.CB->sym=lhs.CB->sym;
	}
	else
	{
		if(lhs.CB->size!=rhs.CB->size) res.CB->sym=lhs.CB->size<rhs.CB->size;
		else
		{
			for(std::size_t i=lhs.CB->size-1;~i;--i)
				if(lhs.CB->arr[i]!=rhs.CB->arr[i]) {res.CB->sym=lhs.CB->arr[i]<rhs.CB->arr[i];break;}
		}
		if(res.CB->sym) inth::HP_minus(rhs.CB->arr,rhs.CB->size,lhs.CB->arr,lhs.CB->size,res.CB->arr,res.CB->size);
		else inth::HP_minus(lhs.CB->arr,lhs.CB->size,rhs.CB->arr,rhs.CB->size,res.CB->arr,res.CB->size);
		res.CB->sym^=lhs.CB->sym;
	}
	return res.CB->size?res:inth();
}
inline inth operator *(const inth &lhs,const inth &rhs)
{
	if(!lhs.CB->size||!rhs.CB->size) return inth();
	inth res;
	inth::HP_multiply(lhs.CB->arr,lhs.CB->size,rhs.CB->arr,rhs.CB->size,res.CB->arr,res.CB->size);
	res.CB->sym=lhs.CB->sym^rhs.CB->sym;
	return res;
}
inline inth operator /(const inth &lhs,const inth &rhs)
{
	std::size_t n=lhs.CB->size,m=rhs.CB->size;
	unsigned int *a=lhs.CB->arr,*b=rhs.CB->arr;
	if(!m) throw std::domain_error("Division by 0 in inth.");
	if(inth::plain_compare(a,n,b,m)) return inth();
	if(m==1)
	{
		inth result;
		result.CB->arr=inth::allocate(inth::bit_width(n-1));
		unsigned long long carry=0;
		for(std::size_t i=n-1;~i;--i)
		{
			carry=carry*inth::base+a[i];
			result.CB->arr[i]=carry/b[0];
			carry%=b[0];
		}
		result.CB->size=n-!result.CB->arr[n-1];
		result.CB->sym=lhs.CB->sym^rhs.CB->sym;
		return result;
	}
	std::size_t DeltaBound=inth::bit_width(n)>>1;
	inth res;
	if(n<m<<1) while(n<m<<1&&!*b) ++a,++b,--n,--m;
	if(inth::use_long(n,m)||m<DeltaBound||n<m+DeltaBound)
	{
		inth::long_division(a,n,b,m,res.CB->arr,res.CB->size);
		if(res.CB->size) res.CB->sym=lhs.CB->sym^rhs.CB->sym;
		else if(res.CB->arr) inth::deallocate(res.CB->arr),res.CB->arr=nullptr;
		return res;
	}
	std::size_t increment=0;
	unsigned int C=1;
	if(n>m<<1)
	{
		increment=n-(m<<1);
		unsigned int *tmp=inth::allocate(inth::bit_width(m+increment-1));
		std::copy_n(b,m,std::fill_n(tmp,increment,0));
		b=tmp;
	}
	inth::updateNTTparameter(inth::bit_width(n+m+increment));
	std::size_t Bsize=0;
	unsigned int *Barr=nullptr;
	inth::HP_division(b,m+increment,Barr,Bsize);
	std::size_t tmpsize=0;
	unsigned int *tmparr=nullptr;
	inth::HP_multiply(a,n,Barr,Bsize,tmparr,tmpsize);
	inth::deallocate(Barr);
	inth::HP_plus(tmparr+(increment?n:m<<1),tmpsize-(increment?n:m<<1),&C,1,res.CB->arr,res.CB->size);
	inth::HP_multiply(b+increment,m,res.CB->arr,res.CB->size,tmparr,tmpsize=0);
	if(increment) inth::deallocate(b);
	if(inth::plain_compare(a,n,tmparr,tmpsize)) inth::HP_minus(res.CB->arr,res.CB->size,&C,1,res.CB->arr,tmpsize=0),res.CB->size=tmpsize;
	inth::deallocate(tmparr);
	res.CB->sym=lhs.CB->sym^rhs.CB->sym;
	return res;
}
inline inth operator %(const inth &lhs,const inth &rhs)
{
	if(!rhs.CB->size) throw std::domain_error("Division by 0 in inth.");
	if(inth::plain_compare(lhs.CB->arr,lhs.CB->size,rhs.CB->arr,rhs.CB->size)) return lhs;
	if(rhs.CB->size==1)
	{
		unsigned int mod=rhs.CB->arr[0],ans=0;
		for(std::size_t i=lhs.CB->size-1;~i;--i)
			ans=(1ull*ans*inth::base+lhs.CB->arr[i])%mod;
		return lhs.CB->sym?-(long long)ans:ans;
	}
	if(inth::use_long(lhs.CB->size,rhs.CB->size))
	{
		inth res;
		inth::long_division(lhs.CB->arr,lhs.CB->size,rhs.CB->arr,rhs.CB->size,res.CB->arr,res.CB->size,true);
		if(res.CB->size) res.CB->sym=lhs.CB->sym;
		else inth::deallocate(res.CB->arr),res.CB->arr=nullptr;
		return res;
	}
	return lhs-lhs/rhs*rhs;
}
inline std::size_t fread(FILE *file,inth *ready_get)
{
	bool sym=false;
	std::vector <char> s;
	int ch=fgetc(file);
	while(ch<'0'||ch>'9'||readSeparator[(unsigned char)ch])
	{
		if(ch==EOF) return 0;
		sym=ch=='-'&&!readSeparator[(unsigned char)ch];
		ch=fgetc(file);
	}
	while(ch=='0') ch=fgetc(file);
	while('0'<=ch&&ch<='9'&&!readSeparator[(unsigned char)ch]) s.push_back(ch-'0'),ch=fgetc(file);
	ungetc(ch,file);
	*ready_get=inth(s,sym);
	return 1;
}
inline std::size_t read(inth *ready_get) {return fread(stdin,ready_get);}
template <typename T>
std::size_t fread(buffer <T> &buf,inth *ready_get)
{
	bool sym=false,over=false;
	std::vector <char> s;
	int ch;
	if(!buf.get(ch)) return 0;
	while(ch<'0'||ch>'9'||readSeparator[(unsigned char)ch])
	{
		sym=ch=='-'&&!readSeparator[(unsigned char)ch];
		if(!buf.get(ch)) return 0;
	}
	while(ch=='0') if(!buf.get(ch)) {*ready_get=inth();return 1;}
	while('0'<=ch&&ch<='9'&&!readSeparator[(unsigned char)ch])
	{
		s.push_back(ch-'0');
		if(!buf.get(ch)) {over=true;break;}
	}
	if(!over) buf.unget(ch);
	*ready_get=inth(s,sym);
	return 1;
}
inline std::size_t fwrite(FILE *file,const inth &ready_put)
{
	if(!ready_put.CB->size) {fputc('0',file);return 1;}
	std::size_t ans=0;
	if(ready_put.CB->sym) fputc('-',file),++ans;
	ans+=fprintf(file,"%u",ready_put.CB->arr[ready_put.CB->size-1]);
	for(std::size_t i=ready_put.CB->size-2;~i;--i)
		ans+=fprintf(file,"%09u",ready_put.CB->arr[i]);
	return ans;
}
inline std::size_t write(const inth &ready_put) {return fwrite(stdout,ready_put);}
template <typename T>
std::size_t fwrite(buffer <T> &buf,const inth &ready_put)
{
	auto CB=buf.state.load();
	std::lock_guard lock(CB->sync);
	if(!ready_put.CB->size) {CB->data.emplace_back('0');return 1;}
	char c[10];
	if(ready_put.CB->sym) CB->data.emplace_back('-');
	std::size_t len=sprintf(c,"%u",ready_put.CB->arr[ready_put.CB->size-1]);
	for(std::size_t i=0;i<len;++i)
		CB->data.emplace_back(c[i]);
	for(std::size_t k=ready_put.CB->size-2;~k;--k)
	{
		len+=sprintf(c,"%09u",ready_put.CB->arr[k]);
		for(std::size_t i=0;i<9;++i)
			CB->data.emplace_back(c[i]);
	}
	return len+ready_put.CB->sym;
}
template <typename OutputIterator>
OutputIterator to_string(const inth &a,OutputIterator s)
{
	if(!a.CB->size) {*s++='0';return s;}
	char c[10];
	if(a.CB->sym) *s++='-';
	std::size_t len=sprintf(c,"%u",a.CB->arr[a.CB->size-1]);
	for(std::size_t i=0;i<len;++i) *s++=c[i];
	for(std::size_t k=a.CB->size-2;~k;--k)
	{
		sprintf(c,"%09u",a.CB->arr[k]);
		for(std::size_t i=0;i<9;++i) *s++=c[i];
	}
	return s;
}
template <typename ForwardIterator>
inth string_conversion(ForwardIterator Begin,ForwardIterator End)
{
	inth res;
	if(Begin==End) return res;
	if(*Begin=='-') res.CB->sym=true,++Begin;
	while(Begin!=End&&*Begin=='0') ++Begin;
	std::size_t len=0;
	for(ForwardIterator i=Begin;i!=End;++i)
	{
		if(*i<'0'||'9'<*i) throw std::invalid_argument("Invalid Characters in \"string_conversion\".");
		++len;
	}
	if(!len) return inth();
	res.CB->size=(len+8)/9;
	res.CB->arr=inth::allocate(inth::bit_width(res.CB->size-1));
	std::size_t FirstCut=len-(res.CB->size-1)*9;
	res.CB->arr[res.CB->size-1]=0;
	while(FirstCut--) res.CB->arr[res.CB->size-1]=res.CB->arr[res.CB->size-1]*10+(*Begin-'0'),++Begin;
	for(std::size_t k=res.CB->size-2;~k;--k)
	{
		res.CB->arr[k]=0;
		for(std::size_t j=0;j<9;++j,++Begin)
			res.CB->arr[k]=res.CB->arr[k]*10+(*Begin-'0');
	}
	return res;
}
inline inth string_conversion(const char *s) {return string_conversion(s,s+strlen(s));}
inline inth pow(inth base,unsigned long long exponent,inth mod=0)
{
	inth ans=1;
	if(mod.CB->size) base%=mod,ans%=mod;
	while(exponent)
	{
		if(exponent&1)
		{
			ans*=base;
			if(mod.CB->size) ans%=mod;
		}
		if(!(exponent>>=1)) break;
		base*=base;
		if(mod.CB->size) base%=mod;
	}
	return ans;
}
inline inth exrt(inth base,unsigned int exponent)
{
	if(base.CB->sym) throw std::domain_error("Negative Base in \"exrt\".");
	if(!exponent) throw std::domain_error("Non-positive Exponent in \"exrt\".");
	if(!base.CB->size) return inth();
	if(exponent==1) return base;
	if(exponent>=30*base.CB->size) return 1;
	if(base.CB->size<=2)
	{
		unsigned long long value=base.CB->arr[0];
		if(base.CB->size==2) value+=1ull*base.CB->arr[1]*inth::base;
		unsigned int lo=1,hi=1u<<((inth::bit_width(value)+exponent-1)/exponent);
		while(lo+1<hi)
		{
			unsigned int mid=lo+hi>>1;
			unsigned long long limit=value;
			for(unsigned int i=0;i<exponent&&limit;++i)
				limit/=mid;
			if(limit) lo=mid;
			else hi=mid;
		}
		return lo;
	}
	std::size_t len=(base.CB->size+exponent-1)/exponent;
	inth::updateNTTparameter(inth::bit_width((exponent-1)*(len+1)-2));
	if(len==1)
	{
		unsigned int L=1,R=inth::base;
		while(L<R)
		{
			unsigned int mid=L+R+1>>1;
			if(pow(mid,exponent,0)>base) R=mid-1;
			else L=mid;
		}
		return L;
	}
	if(len==2)
	{
		unsigned long long L=inth::base,R=1ull*inth::base*inth::base;
		while(L<R)
		{
			unsigned long long mid=L+R+1>>1;
			if(pow(mid,exponent,0)>base) R=mid-1;
			else L=mid;
		}
		return L;
	}
	std::size_t mid=len>>1;
	inth ans;
	if(exponent*(len-mid)<base.CB->size)
	{
		inth s;
		s.CB->size=base.CB->size-exponent*(len-mid);
		s.CB->arr=inth::allocate(inth::bit_width(s.CB->size-1));
		std::copy_n(base.CB->arr+exponent*(len-mid),s.CB->size,s.CB->arr);
		ans=exrt(s,exponent)+(inth)1;
	}
	else ans=1;
	unsigned int *tmp=inth::allocate(inth::bit_width(ans.CB->size+len-mid-1));
	std::copy_n(ans.CB->arr,ans.CB->size,std::fill_n(tmp,len-mid,0));
	inth::deallocate(ans.CB->arr);
	ans.CB->arr=tmp;ans.CB->size+=len-mid;
	while(true)
	{
		inth nxt=(ans*(inth)(exponent-1)+base/pow(ans,exponent-1,0))/(inth)exponent;
		if(nxt>=ans) return ans;
		ans=nxt;
	}
}
template <typename RandomAccessIterator,typename OutputIterator>
OutputIterator base_conversion(unsigned int base1,RandomAccessIterator Begin,RandomAccessIterator End,unsigned int base2,OutputIterator res)
{
	struct InnerContent
	{
		const RandomAccessIterator &End;
		std::size_t baseLen,base,upper;
		unsigned int r,**p1,**p2,**p3;
		unsigned long long q;
		unsigned int *divide_convert(RandomAccessIterator arr,std::size_t M)
		{
			std::unique_ptr <unsigned int[],decltype(&inth::deallocate)> result(inth::allocate(baseLen+M),inth::deallocate);
			auto *ans=result.get();
			if(M<=4)
			{
				std::size_t len=0,n=std::min<std::size_t>(End-arr,1u<<M);
				std::fill_n(ans,1u<<baseLen+M,0);
				while(n)
				{
					unsigned long long carry=(unsigned int)arr[--n];
					if(carry>=upper) throw std::domain_error("Radix Overflow in \"base_conversion\".");
					for(std::size_t i=0;i<len;++i)
					{
						carry+=1ull*ans[i]*upper;
						ans[i]=carry%base,carry/=base;
					}
					while(carry) ans[len++]=carry%base,carry/=base;
				}
				return result.release();
			}
			decltype(result) low(divide_convert(arr,M-1),inth::deallocate);
			auto *Low=low.get();
			if(1<<M-1<End-arr)
			{
				auto tmp=std::make_unique_for_overwrite<unsigned int[]>(std::size_t(1)<<baseLen+M);
				decltype(result) high(divide_convert(arr+(1<<M-1),M-1),inth::deallocate);
				unsigned int *a1=high.get(),*a2=tmp.get(),*a3=a2+(std::size_t(1)<<baseLen+M-1);
				std::copy_n(a1,1<<baseLen+M-1,a2);
				std::copy_n(a1,1<<baseLen+M-1,a3);
				inth::NTT1(a1,baseLen+M-1);
				inth::NTT2(a2,baseLen+M-1);
				inth::NTT3(a3,baseLen+M-1);
				for(std::size_t i=0;i<1<<baseLen+M-1;++i) a1[i]=1ull*a1[i]*p1[M-1][i]%inth::mod1;
				for(std::size_t i=0;i<1<<baseLen+M-1;++i) a2[i]=1ull*a2[i]*p2[M-1][i]%inth::mod2;
				for(std::size_t i=0;i<1<<baseLen+M-1;++i) a3[i]=1ull*a3[i]*p3[M-1][i]%inth::mod3;
				inth::iNTT1(a1,baseLen+M-1);
				inth::iNTT2(a2,baseLen+M-1);
				inth::iNTT3(a3,baseLen+M-1);
				unsigned long long Q,c=0;
				unsigned int R;
				for(std::size_t i=0;i<1<<baseLen+M-1;++i)
				{
					inth::CRT(a1[i],a2[i],a3[i],Q,R,base,q,r);
					c=c+R+Low[i];ans[i]=c%base,c/=base;c+=Q;
				}
			}
			else std::copy_n(Low,1<<baseLen+M-1,ans);
			std::fill_n(ans+(1<<baseLen+M-1),1<<baseLen+M-1,0);
			return result.release();
		}
		InnerContent(const RandomAccessIterator &_End,std::size_t _baseLen,std::size_t _base,unsigned long long _q,unsigned int _r,std::size_t _upper,
			unsigned int **_p1,unsigned int **_p2,unsigned int **_p3):End(_End),baseLen(_baseLen),base(_base),upper(_upper),r(_r),p1(_p1),p2(_p2),p3(_p3),q(_q) {}
	};
	if(base1<2||base2<2) throw std::domain_error("Base Anomaly in \"base_conversion\".");
	while(Begin<End&&!*(End-1)) --End;
	if(End<=Begin) return res;
	if(base1==base2||(std::has_single_bit(base1)&&std::has_single_bit(base2)))
	{
		for(auto it=Begin;it!=End;++it)
			if((unsigned int)*it>=base1) throw std::domain_error("Radix Overflow in \"base_conversion\".");
		if(base1==base2)
		{
			std::vector <unsigned int> digits(Begin,End);
			return std::copy(digits.begin(),digits.end(),res);
		}
		std::vector <unsigned int> digits;
		unsigned int in=std::countr_zero(base1),out=std::countr_zero(base2),bits=0;
		std::size_t size=End-Begin;
		if(size<=(std::numeric_limits<std::size_t>::max()-out+1)/in) digits.reserve((size*in+out-1)/out);
		unsigned long long value=0;
		while(Begin!=End)
		{
			value|=(unsigned long long)*Begin++<<bits;
			bits+=Begin==End?std::bit_width((unsigned int)*(End-1)):in;
			while(bits>=out)
			{
				digits.push_back(value&(base2-1));
				value>>=out,bits-=out;
			}
		}
		if(value) digits.push_back(value);
		return std::copy(digits.begin(),digits.end(),res);
	}
	// 整次幂不超过最小变换模数。合并后两基数均大于 44000，只进入一次。
	std::size_t size=End-Begin;
	if(size>=64&&size<=(1u<<20)&&base1<=inth::mod1&&base2<=inth::mod1&&(base1<=44000||base2<=44000))
	{
		auto group=[](unsigned int base,unsigned int &width)
		{
			unsigned int power=base;
			width=1;
			while(power<=inth::mod1/base) power*=base,++width;
			return power;
		};
		unsigned int in,out;
		unsigned int source=group(base1,in),target=group(base2,out);
		std::vector <unsigned int> packed,converted;
		packed.reserve((size+in-1)/in);
		for(std::size_t i=0;i<size;i+=in)
		{
			unsigned int value=0;
			for(std::size_t j=std::min(size,i+in);j>i;)
			{
				unsigned int digit=Begin[--j];
				if(digit>=base1) throw std::domain_error("Radix Overflow in \"base_conversion\".");
				value=value*base1+digit;
			}
			packed.push_back(value);
		}
		base_conversion(source,packed.begin(),packed.end(),target,std::back_inserter(converted));
		for(std::size_t i=0;i<converted.size();++i)
		{
			unsigned int value=converted[i];
			for(unsigned int j=0;j<out&&(value||i+1<converted.size());++j)
			{
				unsigned int digit=value%base2;
				*res++=digit;
				value/=base2;
			}
		}
		return res;
	}
	std::size_t M=0;
	for(unsigned long long i=base2;i<=base1;i*=base2) ++M;
	std::size_t baseLen=inth::bit_width(M)+1;
	unsigned int *ans;
	M=inth::bit_width(End-Begin-1);
	const unsigned long long q=1ull*inth::mod1*inth::mod2/base2;
	const unsigned int r=1ull*inth::mod1*inth::mod2%base2;
	if(M>4)
	{
		try {inth::updateNTTparameter(baseLen+M-1+(baseLen+M==2));}
		catch(...) {throw std::overflow_error("Numerical Range Limit Exceeded in \"base_conversion\".");}
		using Block=std::unique_ptr<unsigned int[],decltype(&inth::deallocate)>;
		std::vector <Block> blocks;
		blocks.reserve(3*M);
		auto reserve_block=[&](std::size_t power)
		{
			return blocks.emplace_back(inth::allocate(power),inth::deallocate).get();
		};
		std::vector <unsigned int*> p1(M),p2(M),p3(M);
		p1[0]=reserve_block(baseLen);
		p2[0]=reserve_block(baseLen);
		p3[0]=reserve_block(baseLen);
		std::fill_n(p1[0],1<<baseLen,0);
		unsigned int tmp=base1;
		for(std::size_t i=0;tmp;++i) p1[0][i]=tmp%base2,tmp/=base2;
		std::copy_n(p1[0],1<<baseLen,p2[0]);
		std::copy_n(p1[0],1<<baseLen,p3[0]);
		for(std::size_t i=1;i<M;++i)
		{
			inth::NTT1(p1[i-1],baseLen+i-1);
			inth::NTT2(p2[i-1],baseLen+i-1);
			inth::NTT3(p3[i-1],baseLen+i-1);
			p1[i]=reserve_block(baseLen+i);
			p2[i]=reserve_block(baseLen+i);
			p3[i]=reserve_block(baseLen+i);
			for(std::size_t j=0;j<1<<baseLen+i-1;++j) p1[i][j]=1ull*p1[i-1][j]*p1[i-1][j]%inth::mod1;
			for(std::size_t j=0;j<1<<baseLen+i-1;++j) p2[i][j]=1ull*p2[i-1][j]*p2[i-1][j]%inth::mod2;
			for(std::size_t j=0;j<1<<baseLen+i-1;++j) p3[i][j]=1ull*p3[i-1][j]*p3[i-1][j]%inth::mod3;
			inth::iNTT1(p1[i],baseLen+i-1);
			inth::iNTT2(p2[i],baseLen+i-1);
			inth::iNTT3(p3[i],baseLen+i-1);
			unsigned long long Q,c=0;
			unsigned int R;
			for(std::size_t j=0;j<1<<baseLen+i-1;++j)
			{
				inth::CRT(p1[i][j],p2[i][j],p3[i][j],Q,R,base2,q,r);
				c+=R;p1[i][j]=c%base2,c/=base2;c+=Q;
			}
			std::fill_n(p1[i]+(1<<baseLen+i-1),1<<baseLen+i-1,0);
			std::copy_n(p1[i],1<<baseLen+i,p2[i]);
			std::copy_n(p1[i],1<<baseLen+i,p3[i]);
		}
		inth::NTT1(p1[M-1],baseLen+M-1);
		inth::NTT2(p2[M-1],baseLen+M-1);
		inth::NTT3(p3[M-1],baseLen+M-1);
		ans=InnerContent(End,baseLen,base2,q,r,base1,p1.data(),p2.data(),p3.data()).divide_convert(Begin,M);
	}
	else ans=InnerContent(End,baseLen,base2,q,r,base1,nullptr,nullptr,nullptr).divide_convert(Begin,M);
	std::size_t lim=(1<<baseLen+M-1)-1;
	std::unique_ptr <unsigned int[],decltype(&inth::deallocate)> result(ans,inth::deallocate);
	while(lim&&!ans[lim]) --lim;
	for(std::size_t i=0;i<=lim;++i)
		*res++=ans[i];
	return res;
}
#endif
