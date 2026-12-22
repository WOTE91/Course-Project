#include "Map.h"
const int INF = 0x3f3f3f3f;


int Map::addStation(int id, int busID)
{
	head.push_back({ id, busID, -1 });
	return head.size() - 1;
}

void Map::addEdge(int from, int to, int price, int time, int transfer)
{
	next.push_back({ to, price, time, transfer, head[from].first });
	head[from].first = next.size() - 1;
}

void Map::addLine(int busID, const std::vector<int>& line,int price,const std::vector<int>& time)
{
	int n = line.size(); int last = -1;
	for (int i = 0; i < n; i++)
	{
		int station = line[i];
		int id = addStation(station, busID);
		addEdge(station, id, price, 0, 0);
		addEdge(id, station, 0, 0, 1);
		if (last != -1)
		{
			addEdge(last, id, 0, time[i - 1], 0);
			addEdge(id, last, 0, time[i - 1], 0);
		}
		last = id;
	}
}

void Map::Dijkstra(int from, int to, int type, Solution& solution)
{
	cmp compare(type);
	std::priority_queue <Info, std::vector<Info>, cmp> q(cmp{ type });
	std::vector<Info> info; info.resize(head.size(), { -1,INF,INF,INF,-1 });
	q.push({ from,0,0,-1,from }); info[from] = { from,0,0,-1,from };
	Info cur;
	while (!q.empty())
	{
		cur = q.top(); q.pop(); 
		if (solution.findBest(cur.id)) continue;
		solution.add(cur); 
		if (cur.id == to) break;
		int edgeID = head[cur.id].first;
		while (edgeID != -1)
		{
			Edge edge = next[edgeID];
			Info temp = { edge.to,edge.price + cur.price,edge.time + cur.time,edge.transfer + cur.transfer,cur.id };
			if (compare(info[temp.id],temp)) { q.push(temp); info[temp.id] = temp; }
			edgeID = edge.next;
		}
	}
}

int Map::getSize() const
{
	return (int)head.size();
}

Station Map::getStation(int id) const
{
	return head[id];
}
