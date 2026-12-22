#include "Search.h"
void getNext(std::string& s,std::vector<int>& next)
{
	next[0] = -1; int n = next.size();
	for (int i = 2; i < n; i++)
	{
		int cur = next[i - 1];
		while (cur != -1)
		{
			if (s[i - 1] == s[cur]) break;
			cur = next[cur];
		}
		next[i] = cur + 1;
	}
}
Search::Search()
{
}

void Search::setData(std::vector<std::string>& names)
{
	data = names; 
	level.resize(data.size());
}

//std::string Search::getString(int id)
//{
//	return data[id];
//}

bool Search::is_equal(std::string query, std::string data)
{
	return query == data;
}

bool Search::is_contain(std::string query, std::string data)
{
	int ds = data.size(); int qs = query.size();
	std::vector<int> next; next.resize(query.size(), 0);
	getNext(query, next);
	int j = 0;
	for (int i = 0; i < ds; i++)
	{
		while (j != -1)
		{
			if (query[j] == data[i]) break;
			j = next[j];
		}
		j++;
		if (j == qs) return true;
	}
	return false;
}
bool Search::is_subsequence(std::string query, std::string data)
{
	int j = 0;
	int ds = data.size(); int qs = query.size();
	for (int i = 0; i < ds; i++)
	{
		if (j < qs && data[i] == query[j]) j++;
	}
	return j == qs;
}
void Search::RateLevel(std::string query)
{
	int n = data.size();
	for (int i = 0; i < n; i++)
	{
		std::string cur = data[i];
		if (is_equal(query, cur)) level[i] = 1;
		else if (is_contain(query, cur))level[i] = 2;
		else if (is_subsequence(query, cur)) level[i] = 3;
		else level[i] = -1;
	}
}

std::vector <std::string> Search::search(std::string query)
{
	std::vector<std::string> result;
	if (query.empty()) return result;
	RateLevel(query);
	for (int k = 1; k <= 3; k++)
	{
		for (int i = 0; i < data.size(); i++)
		{
			if (level[i] == k) result.push_back(data[i]);
		}
	}
	return result;
}

