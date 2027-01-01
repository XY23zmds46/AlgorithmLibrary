#define inDegree_counter
#define outDegree_counter
#define erase_edge_enable
#include <graph.h>
#include <cassert>
#include <string>
#include <sequence.h>
#include <sequence.h>
int main()
{
	graph <int> g(5);
	auto it=g.add_edge(1,3,4);
	assert(g.inDegree(3)==1&&g.outDegree(1)==1);
	auto h=*g;
	g.erase_edge(it);
	assert(!it&&g.inDegree(3)==0&&h.inDegree(3)==1);
	g.resize(2);
	std::string s=R"str(
#include <heap.h>
)str";
	assert(s.find("heap.h")!=std::string::npos);
	assert(LPS(s.begin(),s.end())>=1);
}
