#include "City.h"

City::City()
{

}

bool City::readPlace(const std::string& filename)
{
    std::ifstream fin(filename);
    if (!fin.is_open()) return false;
    std::vector<Place> tempPlaces;
    std::unordered_map<std::string, int> tempIDs;
    Place p; std::vector<std::string> names;
    while (fin >> p.name >> p.x >> p.y >> p.stationID)
    {
        p.id = tempPlaces.size();
        // 地点名称不能重复
        if (tempIDs.count(p.name))return false;
        names.push_back(p.name);
        tempPlaces.push_back(p);
        tempIDs[p.name] = p.id;
    }

    if (!fin.eof() || tempPlaces.empty()) return false;

    // 检查对应的公交站是否合法
    for (Place& p : tempPlaces)
    {
        if (p.stationID == 1) p.stationID = p.id;

        else if (p.stationID == 0) p.stationID = -1;
        else return false;
    }
    places = std::move(tempPlaces);
    nameToID = std::move(tempIDs);
    searcher.setData(names); IDtoName = names;
    return true;
}

bool City::readLines(const std::string& filename)
{
    std::ifstream fin(filename);
    if (!fin.is_open()) return false;

    std::vector<Line> tempLines;
    int busID; int n;
    while (fin >> busID)
    {
        if (!(fin >> n) || n < 2 || busID <= 0) return false;
        Line line;
        line.busID = busID;
        // 读取站点名称
        for (int i = 0; i < n; i++)
        {
            std::string name;
            if (!(fin >> name)) return false;
            auto it = nameToID.find(name);
            if (it == nameToID.end()) return false;//必须读到存在Places里的站点
            int id = it->second;

            // 公交线路经过的必须是公交站
            if (places[id].stationID != id) return false;
            line.station.push_back(id);
        }

        // 读取相邻站点之间的时间
        for (int i = 0; i < n - 1; i++)
        {
            int time;
            if (!(fin >> time) || time < 0) return false;
            line.time.push_back(time);
        }
        // 读取票价
        if (!(fin >> line.price) || line.price < 0)
            return false;
        tempLines.push_back(line);
    }
    if (!fin.eof() || tempLines.empty()) return false;
    lines = std::move(tempLines);
    walkTime.assign(places.size(), {});
    return true;
}

bool City::readWalk(const std::string& filename)
{
    std::ifstream fin(filename);
    if (!fin.is_open()) return false;
    std::string from, to;
    int time;
    while (fin >> from >> to >> time)
    {
        if (!nameToID.count(from) ||!nameToID.count(to)) return false;
        int u = nameToID.at(from);
        int v = nameToID.at(to);

        if (places[u].stationID != -1 || places[v].stationID != v || time < 0) return false;
        walkTime[u][v] = time;
    }
    return fin.eof();
}

int City::getWalkTime(int from, int to) const
{
    double dx = double(places[from].x) - places[to].x;
    double dy = double(places[from].y) - places[to].y;
    double distance = sqrt(dx * dx + dy * dy) * 5;//presume per pixel denote 5 meters
    return (int)(ceil(distance / 75.0));//presume the speed is 75m/min
}

void City::buildWalk()
{
    int n = places.size();
    for (int i = 0; i < n; i++)
    {
        // 只处理普通景点
        if (places[i].stationID != -1) continue;
        std::vector<std::pair<int, int>> dis;
        // 添加用户指定的步行路线
        for (auto [j, time] : walkTime[i])
        {
            map.addEdge(i, j, 0, time, 0);
            map.addEdge(j, i, 0, time, 0);
        }
        // 寻找附近的公交站
        for (int j = 0; j < n; j++)
        {
            if (places[j].stationID == -1) continue;//not station
            if (walkTime[i].count(j)) continue;//added before
            int time;
            time = getWalkTime(places[i].id, places[j].id);
            if (time <= 30) dis.push_back({ time, j });
        }
        // 按time从小到大排序
        std::sort(dis.begin(), dis.end());
        int count = walkTime[i].size();
        //补充到三个车站
        for (auto [time, j] : dis)
        {
            if (count >= 3) break;//3 stations are enough
            map.addEdge(i, j, 0, time, 0);
            map.addEdge(j, i, 0, time, 0);
            count++;
        }
    }
}

void City::buildGraph()
{
    map = Map{};
    for (Place p : places) map.addStation(p.id, 0);
    for (Line line : lines) map.addLine(line.busID, line.station, line.price, line.time);
}

int City::getID(const std::string& name) const
{
    auto it = nameToID.find(name);
    if (it == nameToID.end()) return -1;//not found
    return it->second;
}

std::string City::getName(int id) const
{
    return IDtoName[id];
}

std::vector<std::string> City::search(std::string query)
{
    return searcher.search(query);
}

Plan City::solve(std::vector<int> ids, int type, bool optimize)
{
    buildGraph(); buildWalk();
	Plan ans;
	int n = ids.size();
	std::vector<Solution> solutions;
	Route route(n, type);
	for (int i = 0; i < n; i++)
	{
		Solution solution(map.getSize());
		map.Dijkstra(ids[i], -1, type, solution);
		for (int j = 0; j < n; j++)
		{
			if (i == j) continue;
			route.setCost(i, j, solution.getInfo(ids[j]));
		}
		solutions.push_back(solution);
	}
	route.f(1, 0);
	std::vector<int> seq = route.getSequence(optimize);
	for (int i = 0; i < n-1; i++)
	{
        int from = seq[i];
        int to = seq[i + 1];
        Solution s = solutions[from];
        Info cost = s.getInfo(ids[to]);
        ans.path.push_back(s.getPath(ids[from], ids[to]));
        ans.prices.push_back(cost.price); ans.price += cost.price;
        ans.times.push_back(cost.time); ans.time += cost.time;
        ans.transfer += std::max(0, cost.transfer);
	}
    ans.success = true;
	return ans;
}

std::unordered_map<int,int> City::accessStops(int id) const
{
    if(!walkTime[id].empty())return walkTime[id];
    std::vector<std::pair<int,int>> dis;
    for(const auto& p:places)if(p.stationID!=-1)
        {
            int t=getWalkTime( id, p.id );
            if(t<=30) dis.push_back({t,p.id});
        }
    std::sort(dis.begin(),dis.end());

    std::unordered_map<int,int> stops;
    for(auto [t,u]:dis){
        if(stops.size()==3)break;
        stops[u]=t;
    }
    return stops;
}

int City::coverage(int id) const
{
    auto stops=accessStops(id);
    std::unordered_map<int,int> buses;
    for(auto& l:lines)for(int u:l.station)
            if(stops.count(u))buses[l.busID]=1;
    return buses.size();
}
