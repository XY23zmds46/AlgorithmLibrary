#include <cassert>
#include <cstdlib>
#include <iostream>
#include <new>
#include <maths.h>
// 单线程故障注入，只统计本测试程序的数组分配。
static int live7=0,fail7=-1;
void *operator new[](std::size_t n)
{
	if(!fail7) throw std::bad_alloc();
	if(fail7>0) --fail7;
	void *p=std::malloc(n?n:1);
	if(!p) throw std::bad_alloc();
	++live7;
	return p;
}
void operator delete[](void *p) noexcept
{
	if(p) --live7;
	std::free(p);
}
void operator delete[](void *p,std::size_t) noexcept
{
	::operator delete[](p);
}
struct Interrupted7 {};
struct Cursor7
{
	unsigned int *ptr,*stop;
	Cursor7 operator ++(int)
	{
		Cursor7 prev=*this;
		++ptr;
		return prev;
	}
	unsigned int &operator *() const
	{
		if(ptr==stop) throw Interrupted7();
		return *ptr;
	}
};
template <typename E,typename F>
void require7(F f,int fail=-1)
{
	int before=live7;
	fail7=fail;
	try {f();assert(false);}
	catch(const E &) {}
	fail7=-1;
	assert(live7==before);
}
int main()
{
	unsigned int out[36]={};
	require7<Interrupted7>([&]{primitive_root(7,Cursor7{out,out+1});});
	require7<Interrupted7>([&]{quadratic_residue(4,7,Cursor7{out,out+1});});
	require7<Interrupted7>([&]{NT_sqrt(0,2,36,Cursor7{out,out+1});});
	require7<Interrupted7>([&]{NT_sqrt(0,2,36,Cursor7{out,out+4});});
	require7<std::bad_alloc>([&]{primitive_root(7,out);},0);
	require7<std::bad_alloc>([&]{NT_sqrt(0,2,36,out);},1);
	int before=live7;
	assert(NT_sqrt(6,2,18,out)==out);
	assert(live7==before);
	std::cout<<"Array lifetime checks passed\n";
}
