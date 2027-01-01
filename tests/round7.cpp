#include <algorithm>
#include <cassert>
#include <climits>
#include <cstdlib>
#include <iostream>
#include <thread>
#include <maths.h>
using U=unsigned int;
template <typename F>
void domain7(F run)
{
	try {run();assert(false);}
	catch(const std::domain_error &) {}
}
void check7()
{
	U out[16]={};
	assert(order(2,7)==3&&order(1,2)==1);
	domain7([]{order(1,0);});
	domain7([]{order(1,1);});
	domain7([]{order(2,4);});
	assert(primitive_root(1)==1&&primitive_root(4)==3);
	domain7([]{primitive_root(8);});
	assert(primitive_root(8,out)==out);
	assert(primitive_root(7,out)==out+2);
	assert(out[0]==3&&out[1]==5);
	domain7([&]{quadratic_residue(1,2,out);});
	assert(quadratic_residue(0,7,out)==out+1&&!out[0]);
	assert(quadratic_residue(3,7,out)==out);
	assert(quadratic_residue(4,7,out)==out+2&&out[0]==2&&out[1]==5);
	assert(NT_log(2,4,7)==2);
	domain7([]{NT_log(2,3,4);});
	domain7([]{NT_log(1,1,0);});
	out[0]=123;
	assert(NT_sqrt(1,0,0,out)==out&&out[0]==123);
	domain7([&]{NT_sqrt(1,2,0,out);});
	assert(out[0]==123);
	assert(NT_sqrt(1,2,1,out)==out+1&&!out[0]);
	assert(NT_sqrt(0,UINT_MAX,8,out)==out+4);
	assert(out[0]==0&&out[1]==2&&out[2]==4&&out[3]==6);
	assert(NT_sqrt(0,2,36,out)==out+6);
	std::sort(out,out+6);
	for(U i=0;i<6;++i)
		assert(out[i]==6*i);
}
int main()
{
	std::srand(7);
	int first=std::rand();
	std::srand(7);
	check7();
	assert(std::rand()==first);
	std::thread workers[4];
	for(auto &t:workers)
		t=std::thread([]
		{
			for(int i=0;i<100;++i)
				check7();
		});
	for(auto &t:workers)
		t.join();
	std::cout<<"Round 7 passed\n";
}
