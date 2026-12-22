#pragma once
#include <iostream>
#include <vector>
#include <string>
class Search
{
private:
	std::vector<std::string> data;
	std::vector<int> level;
public:
	Search();
	void setData(std::vector<std::string>& names);//joint
	std::string getString(int id);
	bool is_equal(std::string query, std::string data);
	bool is_contain(std::string query, std::string data);
	bool is_subsequence(std::string query, std::string data);
	void RateLevel(std::string query);
	std::vector<std::string> search(std::string query);//joint return id of each place
};

