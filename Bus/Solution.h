#pragma once
#include <vector>
#include <algorithm>
extern const int INF;
struct Info
{
	int id;
	int price;
	int time;
	int transfer;
	int prev;
	Info operator+(const Info& b) const
	{
		return { id,price + b.price,time + b.time,transfer + b.transfer,prev };
	}
};
class Solution
{
private:
	std::vector<Info> best;
public:
	Solution(int n);
	void add(Info info);
	int findBest(int id);
	Info getInfo(int id) const;
	std::vector<int> getPath(int from,int to);
};
