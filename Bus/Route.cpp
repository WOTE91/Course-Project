#include "Route.h"

Info Route::f(int status, int cur)
{
    cmp compare(type);
    if (status == (1 << n) - 1)
        return { cur,0,0,0,-1 };
    if (visited[status][cur]) return dp[status][cur];
    visited[status][cur] = true;

    Info ans = { -1,INF,INF,INF,-1 };
    for (int i = 0; i < n; i++)
    {
        if (((1 << i) & status) == 0 && graph[cur][i].id != -1)
        {
            Info next = f(status | (1 << i), i); if (next.id == -1) continue;
            Info temp = next + graph[cur][i]; temp.id = cur;
            if (compare(ans,temp))
            {
                sequence[status][cur] = i;
                ans = temp;
            }
        }
    }
    dp[status][cur] = ans;
    return ans;
}

void Route::setCost(int from, int to, Info info)
{
    graph[from][to] = info;
}

std::vector<int> Route::getSequence(bool optimize)
{
    seq.clear();
    if (!optimize)
    {
        for (int i = 0; i < n; i++) seq.push_back(i);
        return seq;
    }
    int status = 1; int cur = 0;
    seq.clear();
    while (status != ((1 << n) - 1))
    {
        seq.push_back(cur);
        cur = sequence[status][cur];
        if (cur < 0 || cur >= n) return {};
        status |= (1 << cur);
    }
    seq.push_back(cur);
    return seq;
}



Route::Route(int n, int type) :n(n), type(type)
{

    for (int i = 0; i < n; i++)
    {
        for (int j = 0; j < n; j++)
        {
            graph[i][j] = { -1, INF, INF, INF, -1 };
        }
    }

    dp.resize(1 << n, std::vector<Info>(n));

    sequence.resize(1 << n, std::vector<int>(n, -1));

    visited.resize(1 << n, std::vector<bool>(n, false));
}
