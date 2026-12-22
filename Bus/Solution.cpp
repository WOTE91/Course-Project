#include "Solution.h"


Solution::Solution(int n)
{
	best.resize(n, { -1,INF,INF,INF,-1 });
}

void Solution::add(Info info)
{
	best[info.id] = info;
}

int Solution::findBest(int id)
{
	return best[id].id == -1 ? 0 : 1;
}

Info Solution::getInfo(int id) const
{
	return best[id];
}

std::vector<int> Solution::getPath(int from,int to)
{
	std::vector<int> path;
	if (best[to].id == -1) return path;
	int cur = to;
	while (cur != best[cur].prev && cur != from)
	{
		path.push_back(cur);
		cur = best[cur].prev;
	}
	path.push_back(cur);
	std::reverse(path.begin(), path.end());
	return path;
}
