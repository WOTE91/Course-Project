#pragma once
#include <iostream>
#include <vector>
#include "Map.h"
extern const int INF;
class Route
{
private:
	Info graph[15][15];
	std::vector<std::vector<Info>> dp;
	std::vector<std::vector<bool>> visited;
	std::vector<std::vector<int>> sequence;
	std::vector<int> seq;
	int n;
	int type;
public:
	Route(int n,int type);
	Info f(int status, int cur);
	void setCost(int from, int to, Info info);
	std::vector<int> getSequence(bool optimize);
};

