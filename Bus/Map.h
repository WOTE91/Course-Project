#pragma once
#include <utility>
#include <vector>
#include <queue>
#include "Solution.h"
enum Type
{
	PRICE = 1,
	TIME,
	TRANSFER
};
struct cmp
{
	int type;
	cmp(int type):type(type){}
	bool operator()(const Info& a, const Info& b) const
	{
		if (type == PRICE)
		{
			if (a.price != b.price) return a.price > b.price;
			else if (a.time != b.time) return a.time > b.time;
			else return a.transfer > b.transfer;
		}
		else if(type == TIME)
		{
			if (a.time != b.time) return a.time > b.time;
			else if (a.price != b.price) return a.price > b.price;
			else return a.transfer > b.transfer;
		}
		else
		{
			if (a.transfer != b.transfer) return a.transfer > b.transfer;
			else if (a.price != b.price) return a.price > b.price;
			else return a.time > b.time;
		}
	}
};
struct Station
{
	int id;
	int busID;
	int first;
};
struct Edge
{
	int to;
	int price;
	int time;
	int transfer;
	int next;
};

class Map
{
private:
	std::vector<Station> head;
	std::vector<Edge> next;
public:
	int addStation(int id, int busID);
	void addEdge(int from, int to, int price, int time, int transfer);//按照公交路线顺序建图
	void addLine(int busID, const std::vector<int>& line, int price, const std::vector<int>& time);
	void Dijkstra(int from, int to, int type, Solution& solution);//1-price 2-time 3-fransfer
	int getSize()const;
	Station getStation(int id)const;
};

