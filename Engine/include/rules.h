#pragma once
#include <bitset>
#include <vector>
#include "BFS.h"
#include "IGameState.h"





struct QuoridorGameState : public mcts::IGameState<2, QuoridorGameState>
{
public:
	static constexpr std::uint8_t playerCountImpl()
	{
		return 2;
	}
	std::uint8_t GetPlayerIdImpl() const override
	{
		return m_current;
	}
	bool IsTerminalImpl() const override
	{
		return winner() != -1;
	}
	float GetPlayerResultImpl(std::uint8_t id) const
	{
		if (!IsTerminalImpl())
		{
			return 0.5f;
		}
		if (winner() == id)
		{
			return 1;
		}
		else
		{
			return 0;
		}
	}
	void PlayImpl(std::uint64_t move) override 
	{
		/// le uint64 permet d'avoir tout les coups et leur position :
		// 0 à 80 deplacement pion, 100 à 163 mur horizontal,  200 à 263 mur vertical
		if (move >= 100 && move < 164) 
		{
			m_hWalls.set(move - 100); // créer les murs horizontaux position stocker entre 100 et 164
			--m_wallsLeft[m_current];
		}
		else if (move >= 200 && move < 264)
		{
			m_vWalls.set(move - 200); // créer les murs verticaux position stocker entre 200 et 264
			--m_wallsLeft[m_current];
		}
		else
		{
			m_pawn[m_current] = static_cast<uint8_t>(move); // aucune perte d'info 80 < 255
		}

		m_current = 1 - m_current; // changer le joueur

	}
	/// TODO : changer le getLegalMovesImpl car il est horrible!
	void GetLegalMovesImpl(std::vector<std::uint64_t>& v, KTR::Random::default_bit_gen_type& gen) const override
	{
		v.clear();

		uint8_t mypos = m_pawn[m_current];
		int my_x = mypos % 9;
		int my_y = mypos / 9;

		uint8_t enemypos = m_pawn[1 - m_current];
		int enemy_x = enemypos % 9;
		int enemy_y = enemypos / 9;


		// droite : 
		if (my_x < 8 && !blockedRight(my_x, my_y, m_vWalls))
		{
			if (enemy_x == my_x + 1 && enemy_y == my_y)
			{
				if (my_x + 2 < 9 && !blockedRight(my_x + 1, my_y, m_vWalls))
				{
					v.push_back(mypos + 2);
				}
				else
				{
					if (enemy_y > 0 && !blockedUp(enemy_x, enemy_y, m_hWalls))
					{
						v.push_back(enemypos - 9);
					}
					if (enemy_y < 8 && !blockedDown(enemy_x, enemy_y, m_hWalls))
					{
						v.push_back(enemypos + 9);
					}
				}
			}
			else
			{
				v.push_back(mypos + 1);
			}
		}
		// gauche : 
		if (my_x > 0 && !blockedLeft(my_x, my_y, m_vWalls))
		{
			if (enemy_x == my_x - 1 && enemy_y == my_y)
			{
				if (my_x - 2 >= 0 && !blockedLeft(my_x - 1, my_y, m_vWalls))
				{
					v.push_back(mypos - 2);
				}
				else
				{
					if (enemy_y > 0 && !blockedUp(enemy_x, enemy_y, m_hWalls))
					{
						v.push_back(enemypos - 9);
					}
					if (enemy_y < 8 && !blockedDown(enemy_x, enemy_y, m_hWalls))
					{
						v.push_back(enemypos + 9);
					}
				}
			}
			else
			{
				v.push_back(mypos - 1);
			}
		}
		// haut : 
		if (my_y > 0 && !blockedUp(my_x, my_y , m_hWalls))
		{
			if (enemy_x == my_x && enemy_y == my_y - 1)
			{
				if (my_y - 2 >= 0 && !blockedUp(my_x, my_y - 1, m_hWalls))
				{
					v.push_back(mypos - 18);
				}
				else
				{
					if (my_x > 0 && !blockedLeft(enemy_x, enemy_y, m_vWalls))
					{
						v.push_back(enemypos - 1);
					}

					if (my_x < 8 && !blockedRight(enemy_x, enemy_y, m_vWalls))
					{
						v.push_back(enemypos + 1);
					}
				}
			}
			else
			{
				v.push_back(mypos - 9);
			}

		}
		// bas : 
		if (my_y < 8 && !blockedDown(my_x, my_y, m_hWalls))
		{
			if (enemy_x == my_x && enemy_y == my_y + 1)
			{
				if (my_y + 2 < 9 && !blockedDown(my_x, my_y + 1, m_hWalls))
				{
					v.push_back(mypos + 18);
				}
				else
				{
					if (my_x > 0 && !blockedLeft(enemy_x, enemy_y, m_vWalls))
					{
						v.push_back(enemypos - 1);
					}

					if (my_x < 8 && !blockedRight(enemy_x, enemy_y, m_vWalls))
					{
						v.push_back(enemypos + 1);
					}
				}
			}
			else
			{
				v.push_back(mypos + 9);
			}
		}

		if (m_wallsLeft[m_current] > 0)
		{
			for (uint64_t i = 0; i < 64; ++i)
			{
				if (isLegalHorizontalWall(i))
				{
					v.push_back(100 + i);
				}
				if (isLegalVerticalWall(i))
				{
					v.push_back(200 + i);
				}
			}
		}


	}
	void SimulatePlayImpl(KTR::Random::default_bit_gen_type& g) override 
	{
		std::vector<uint64_t> moves;
		GetLegalMovesImpl(moves, g);
		if (!moves.empty())
		{
			PlayImpl(moves[g()%moves.size()]);
		}

	}

	//float UctBonusImpl(std::uint64_t) const override {}

public:
	int winner() const
	{
		if(m_pawn[0]/9 == 8)
		{
			return 0;
		}
		if (m_pawn[1] / 9 == 0)
		{
			return 1;
		}
		return -1;
	}
	bool isLegalHorizontalWall(uint64_t i) const 
	{
		if (m_hWalls.test(i)) /// si y a un mur horizontal
		{
			return false;
		}
		if (m_vWalls.test(i)) /// si y a un mur vertical
		{
			return false;
		}

		int x = i % 8;
		if (x > 0 && m_hWalls.test(i - 1)) /// on regarde si chevauchement a gauche
		{
			return false;
		}
		if (x < 7 && m_hWalls.test(i + 1)) /// on regarde si chevauchement a droite
		{
			return false;
		}

		QuoridorGameState test = *this; /// faire une copie du tableau pour faire le bfs pour verifier quil reste un chemin

		test.m_hWalls.set(i);

		if (!test.playerPath(0) || !test.playerPath(1)) /// tester le bfs pour les deux joueurs
		{
			return false;
		}

		return true;
	}
	bool isLegalVerticalWall(uint64_t i) const 
	{
		if (m_vWalls.test(i))
		{
			return false;
		}
		if (m_hWalls.test(i))
		{
			return false;
		}

		int y = i / 8;
		if (y > 0 && m_vWalls.test(i - 8)) /// on regarde si chevauchement au dessu
		{
			return false;
		}
		if (y < 7 && m_vWalls.test(i + 8)) /// on regarde si chevauchement en dessou
		{
			return false;
		}

		QuoridorGameState test = *this; 

		test.m_vWalls.set(i);

		if (!test.playerPath(0) || !test.playerPath(1))
		{
			return false;
		}

		return true;
	}

	bool playerPath(uint8_t player) const
	{
		std::vector<uint8_t> path;

		uint8_t goalY = (player == 0) ? 8 : 0;

		return hasPath(
			m_pawn[player],
			goalY,
			m_hWalls,
			m_vWalls,
			path
		);
	}


	uint8_t m_pawn[2] = { 4, 76 };
	uint8_t m_wallsLeft[2] = { 10, 10 };
	uint8_t m_current = 0;


	std::bitset<64> m_hWalls;
	std::bitset<64> m_vWalls;
};


