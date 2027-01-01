#include <sequence.h>
#include <cassert>
#include <forward_list>
#include <iterator>
#include <string>
#include <vector>
void check(const std::string &s)
{
	std::size_t first=0;
	auto best=s;
	for(std::size_t i=1;i<s.size();++i)
	{
		auto cur=s.substr(i)+s.substr(0,i);
		if(cur<best) best=cur,first=i;
	}
	std::forward_list <char> a(s.begin(),s.end());
	assert(MCI(a.begin(),a.end())==std::next(a.begin(),first));
	assert(MCI(s.begin(),s.end())==s.begin()+first);
}
void enumerate(std::string &s)
{
	check(s);
	if(s.size()==9) return;
	for(char c='a';c<='c';++c)
	{
		s.push_back(c);
		enumerate(s);
		s.pop_back();
	}
}
int main()
{
	std::string s;
	enumerate(s);
	std::vector <int> a(100000,1);
	a.back()=-1;
	assert(MCI(a.begin(),a.end())==a.end()-1);
}
