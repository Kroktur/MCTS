#include "Quoridor/BFS.h"

namespace AI21::Quoridor
{
	bool BFS::BlockedDown(int x, int y, const std::bitset<64>& horizontalWalls)
	{
		if (y >= 8)
		{
			return false;
		}
		if (x <= 7 && horizontalWalls.test(y * 8 + x))
		{
			return true;
		}
		if (x >= 1 && horizontalWalls.test(y * 8 + x - 1))
		{
			return true;
		}
		return false;
	}

	bool BFS::BlockedUp(int x, int y, const std::bitset<64>& horizontalWalls)
	{
		if (y <= 0) return false;
		return BlockedDown(x, y - 1, horizontalWalls);
	}

	bool BFS::BlockedRight(int x, int y, const std::bitset<64>& verticalWalls)
	{
		if (x >= 8)
		{
			return false;
		}
		if (y <= 7 && verticalWalls.test(y * 8 + x))
		{
			return true;
		}
		if (y >= 1 && verticalWalls.test((y - 1) * 8 + x))
		{
			return true;
		}
		return false;
	}

	bool BFS::BlockedLeft(int x, int y, const std::bitset<64>& verticalWalls)
	{
		if (x <= 0) return false;
		return BlockedRight(x - 1, y, verticalWalls);
	}

	void BFS::AddNeighbor(uint8_t current, uint8_t neighbor, std::bitset<81>& visited, uint8_t grid[], uint8_t& end,
		uint8_t parent[])
	{
		if (!visited.test(neighbor))
		{
			visited.set(neighbor);
			parent[neighbor] = current;
			grid[end++] = neighbor;
		}
	}

	bool BFS::HasPath(uint8_t pawnPos, uint8_t goalY, const std::bitset<64>& horizontalWalls,
		const std::bitset<64>& verticalWalls, std::vector<uint8_t>& path)
	{
		uint8_t grid[81];
		uint8_t parent[81];
		uint8_t begin = 0;
		uint8_t end = 0;

		std::bitset<81> visited;

		for (uint8_t x = 0; x < 9; ++x)
		{
			uint8_t pos = goalY * 9 + x;
			parent[pos] = pos;
			visited.set(pos);
			grid[end++] = pos;
		}

		while (begin < end)
		{
			uint8_t current = grid[begin++];

			if (current == pawnPos)
			{
				uint8_t pos = pawnPos;

				while (parent[pos] != pos)
				{
					path.push_back(pos);
					pos = parent[pos];
				}

				path.push_back(pos);

				return true;
			}

			uint8_t x = current % 9;
			uint8_t y = current / 9;

			if (x < 8 && !BlockedRight(x, y, verticalWalls))
				AddNeighbor(current, current + 1, visited, grid, end, parent);

			if (x > 0 && !BlockedLeft(x, y, verticalWalls))
				AddNeighbor(current, current - 1, visited, grid, end, parent);

			if (y < 8 && !BlockedDown(x, y, horizontalWalls))
				AddNeighbor(current, current + 9, visited, grid, end, parent);

			if (y > 0 && !BlockedUp(x, y, horizontalWalls))
				AddNeighbor(current, current - 9, visited, grid, end, parent);
		}

		return false;
	}

	void BFS::DistanceMap(std::uint8_t goalY, const std::bitset<64>& h, const std::bitset<64>& v, std::uint8_t dist[81])
	{
		std::uint8_t file[81];
		std::uint8_t debut = 0;
		std::uint8_t fin = 0;

		for (int i = 0; i < 81; ++i)
		{
			dist[i] = 255;
		}
		for (int i = 0; i < 9; ++i)
		{
			std::uint8_t depart = goalY * 9 + i;
			dist[depart] = 0;
			file[fin++] = depart;
		}


		while (debut < fin)
		{
			std::uint8_t courant = file[debut++];
			int x = courant % 9;
			int y = courant / 9;

			if (x < 8 && !BlockedRight(x, y, v))
			{
				std::uint8_t voisin = courant + 1;
				if (dist[voisin] == 255)
				{
					dist[voisin] = dist[courant] + 1;
					file[fin++] = voisin;
				}
			}
			if (x > 0 && !BlockedLeft(x, y, v))
			{
				std::uint8_t voisin = courant - 1;
				if (dist[voisin] == 255)
				{
					dist[voisin] = dist[courant] + 1;
					file[fin++] = voisin;
				}
			}
			if (y < 8 && !BlockedDown(x, y, h))
			{
				std::uint8_t voisin = courant + 9;
				if (dist[voisin] == 255)
				{
					dist[voisin] = dist[courant] + 1;
					file[fin++] = voisin;
				}
			}
			if (y > 0 && !BlockedUp(x, y, h))
			{
				std::uint8_t voisin = courant - 9;
				if (dist[voisin] == 255)
				{
					dist[voisin] = dist[courant] + 1;
					file[fin++] = voisin;
				}
			}

		}
	}

	int BFS::DistanceToGoal(std::uint8_t pawnPos, std::uint8_t goalY, const std::bitset<64>& h,
		const std::bitset<64>& v)
	{
		std::uint8_t dist[81];
		DistanceMap(goalY, h, v, dist);
		if (dist[pawnPos] == 255)
		{
			return -1;
		}
		return dist[pawnPos];
	}
}
