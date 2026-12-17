#include "Quoridor/Rules.h"

namespace AI21::Quoridor
{
	
	
	std::uint8_t QuoridorGameState::GetPlayerIdImpl() const
	{
		return m_current;
	}

	bool QuoridorGameState::IsTerminalImpl() const
	{
		return Winner() != -1;
	}

	float QuoridorGameState::GetPlayerResultImpl(std::uint8_t id) const
	{
		if (IsTerminalImpl())
		{
			if (Winner() == id)
			{
				return 1.f;
			}
			return 0.f;
		}

		std::uint8_t adv = 1 - id;
		std::uint8_t goalMe = (id == 0) ? 8 : 0;
		std::uint8_t goalAdv = (adv == 0) ? 8 : 0;

		int dMe = BFS::DistanceToGoal(m_pawn[id], goalMe, m_hWalls, m_vWalls);
		int dOpp = BFS::DistanceToGoal(m_pawn[adv], goalAdv, m_hWalls, m_vWalls);

		float score = static_cast<float>(dOpp - dMe);
		score += 0.5f * (m_wallsLeft[id] - m_wallsLeft[adv]);
		score += (m_current == id) ? 0.5f : -0.5f;

		return 1.f / (1.f + std::exp(-0.3f * score));
	}

	void QuoridorGameState::GetPawnMoves(std::vector<std::uint64_t>& v) const
	{
		uint8_t mypos = m_pawn[m_current];
		int my_x = mypos % 9;
		int my_y = mypos / 9;

		uint8_t enemypos = m_pawn[1 - m_current];
		int enemy_x = enemypos % 9;
		int enemy_y = enemypos / 9;


		// droite : 
		if (my_x < 8 && !BFS::BlockedRight(my_x, my_y, m_vWalls))
		{
			if (enemy_x == my_x + 1 && enemy_y == my_y)
			{
				if (my_x + 2 < 9 && !BFS::BlockedRight(my_x + 1, my_y, m_vWalls))
				{
					v.push_back(mypos + 2);
				}
				else
				{
					if (enemy_y > 0 && !BFS::BlockedUp(enemy_x, enemy_y, m_hWalls))
					{
						v.push_back(enemypos - 9);
					}
					if (enemy_y < 8 && !BFS::BlockedDown(enemy_x, enemy_y, m_hWalls))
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
		if (my_x > 0 && !BFS::BlockedLeft(my_x, my_y, m_vWalls))
		{
			if (enemy_x == my_x - 1 && enemy_y == my_y)
			{
				if (my_x - 2 >= 0 && !BFS::BlockedLeft(my_x - 1, my_y, m_vWalls))
				{
					v.push_back(mypos - 2);
				}
				else
				{
					if (enemy_y > 0 && !BFS::BlockedUp(enemy_x, enemy_y, m_hWalls))
					{
						v.push_back(enemypos - 9);
					}
					if (enemy_y < 8 && !BFS::BlockedDown(enemy_x, enemy_y, m_hWalls))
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
		if (my_y > 0 && !BFS::BlockedUp(my_x, my_y, m_hWalls))
		{
			if (enemy_x == my_x && enemy_y == my_y - 1)
			{
				if (my_y - 2 >= 0 && !BFS::BlockedUp(my_x, my_y - 1, m_hWalls))
				{
					v.push_back(mypos - 18);
				}
				else
				{
					if (my_x > 0 && !BFS::BlockedLeft(enemy_x, enemy_y, m_vWalls))
					{
						v.push_back(enemypos - 1);
					}

					if (my_x < 8 && !BFS::BlockedRight(enemy_x, enemy_y, m_vWalls))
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
		if (my_y < 8 && !BFS::BlockedDown(my_x, my_y, m_hWalls))
		{
			if (enemy_x == my_x && enemy_y == my_y + 1)
			{
				if (my_y + 2 < 9 && !BFS::BlockedDown(my_x, my_y + 1, m_hWalls))
				{
					v.push_back(mypos + 18);
				}
				else
				{
					if (my_x > 0 && !BFS::BlockedLeft(enemy_x, enemy_y, m_vWalls))
					{
						v.push_back(enemypos - 1);
					}

					if (my_x < 8 && !BFS::BlockedRight(enemy_x, enemy_y, m_vWalls))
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
	}

	void QuoridorGameState::PlayImpl(std::uint64_t move)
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

	void QuoridorGameState::GetLegalMovesImpl(std::vector<std::uint64_t>& v,
		KTR::Random::default_bit_gen_type& gen) const
	{
		v.clear();
		GetPawnMoves(v);

		if (m_wallsLeft[m_current] > 0)
		{
			std::bitset<64> cutH, cutV;
			MarkPathCuts(0, cutH, cutV);
			MarkPathCuts(1, cutH, cutV);

			for (uint64_t i = 0; i < 64; ++i)
			{
				// mur horizontal
				if (FitsHorizontalWall(i))
				{
					if (!cutH.test(i))
					{
						v.push_back(100 + i);
					}
					else if (IsLegalHorizontalWall(i))
					{
						v.push_back(100 + i);
					}
				}

				// mur vertical
				if (FitsVerticalWall(i))
				{
					if (!cutV.test(i))
					{
						v.push_back(200 + i);
					}
					else if (IsLegalVerticalWall(i))
					{
						v.push_back(200 + i);
					}
				}
			}
		}


	}

	void QuoridorGameState::SimulatePlayImpl(KTR::Random::default_bit_gen_type& g)
	{
		uint8_t moi = m_current;
		uint8_t adv = 1 - moi;
		uint8_t goalMoi = (moi == 0) ? 8 : 0;
		uint8_t goalAdv = (adv == 0) ? 8 : 0;

		uint8_t distMoi[81];
		BFS::DistanceMap(goalMoi, m_hWalls, m_vWalls, distMoi);
		int dMoi = distMoi[m_pawn[moi]];
		int dAdv = (m_wallsLeft[moi] > 0) ? BFS::DistanceToGoal(m_pawn[adv], goalAdv, m_hWalls, m_vWalls) : 0;

		int chanceMur = (dMoi <= dAdv) ? 5 : 40;

		if (m_wallsLeft[moi] > 0 && static_cast<int>(g() % 100) < chanceMur)
		{
			std::bitset<64> cutH, cutV;
			MarkPathCuts(adv, cutH, cutV);

			std::uint64_t candidats[128];
			int n = 0;
			for (uint64_t i = 0; i < 64; ++i)
			{
				if (cutH.test(i)) candidats[n++] = 100 + i;
				if (cutV.test(i)) candidats[n++] = 200 + i;
			}

			for (int essai = 0; essai < 4 && n > 0; ++essai)
			{
				int k = static_cast<int>(g() % n);
				std::uint64_t m = candidats[k];
				candidats[k] = candidats[--n];

				bool horizontal = (m < 200);
				uint64_t i = horizontal ? m - 100 : m - 200;
				bool rentre = horizontal ? FitsHorizontalWall(i) : FitsVerticalWall(i);
				if (!rentre) continue;

				std::bitset<64> h = m_hWalls, v = m_vWalls;
				if (horizontal) h.set(i); else v.set(i);

				int apres = BFS::DistanceToGoal(m_pawn[adv], goalAdv, h, v);
				if (apres <= dAdv) continue;

				if (BFS::DistanceToGoal(m_pawn[moi], goalMoi, h, v) < 0) continue;

				PlayImpl(m);
				return;
			}
		}
		
		coups.clear();
		GetPawnMoves(coups);
		if (coups.empty())
		{
			return;
		}

		if (g() % 100 < 10)
		{
			PlayImpl(coups[g() % coups.size()]);
			return;
		}

		uint64_t meilleur = coups[0];
		for (auto c : coups)
		{
			if (distMoi[c] < distMoi[meilleur])
			{
				meilleur = c;
			}
		}
		PlayImpl(meilleur);
	}

	float QuoridorGameState::UctBonusImpl(std::uint64_t move) const
	{
		if (move < 81)
		{
			int yAvant = m_pawn[m_current] / 9;
			int yApres = static_cast<int>(move) / 9;
			bool avance = (m_current == 0) ? (yApres > yAvant)
				              : (yApres < yAvant);
			return avance ? 0.2f : 0.05f;
		}
		return 0.f;
	}

	int QuoridorGameState::Winner() const
	{
		if (m_pawn[0] / 9 == 8)
		{
			return 0;
		}
		if (m_pawn[1] / 9 == 0)
		{
			return 1;
		}
		return -1;
	}

	bool QuoridorGameState::FitsHorizontalWall(uint64_t i) const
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
		return true;
	}

	bool QuoridorGameState::IsLegalHorizontalWall(uint64_t i) const
	{
		if (!FitsHorizontalWall(i))
		{
			return false;
		}

		QuoridorGameState test = *this; /// faire une copie du tableau pour faire le bfs pour verifier quil reste un chemin

		test.m_hWalls.set(i);

		if (!test.PlayerPath(0) || !test.PlayerPath(1)) /// tester le bfs pour les deux joueurs
		{
			return false;
		}

		return true;
	}

	bool QuoridorGameState::FitsVerticalWall(uint64_t i) const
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
		return true;
	}

	bool QuoridorGameState::IsLegalVerticalWall(uint64_t i) const
	{
		if (!FitsVerticalWall(i))
		{
			return false;
		}

		QuoridorGameState test = *this;

		test.m_vWalls.set(i);

		if (!test.PlayerPath(0) || !test.PlayerPath(1))
		{
			return false;
		}

		return true;
	}

	void QuoridorGameState::MarkPathCuts(uint8_t player, std::bitset<64>& cutH, std::bitset<64>& cutV) const
	{
			
		path.clear();
		uint8_t goal = (player == 0) ? 8 : 0;
		if (!BFS::HasPath(m_pawn[player], goal, m_hWalls, m_vWalls, path))
		{
			return;
		}

		for (size_t k = 1; k < path.size(); ++k)
		{
			int ax = path[k - 1] % 9, ay = path[k - 1] / 9;
			int bx = path[k] % 9, by = path[k] / 9;

			if (ax == bx)
			{
				int y = std::min(ay, by);
				if (ax <= 7) cutH.set(y * 8 + ax);
				if (ax >= 1) cutH.set(y * 8 + ax - 1);
			}
			else
			{
				int x = std::min(ax, bx);
				if (ay <= 7) cutV.set(ay * 8 + x);
				if (ay >= 1) cutV.set((ay - 1) * 8 + x);
			}
		}
	}

	bool QuoridorGameState::PlayerPath(uint8_t player) const
	{
			
		path.clear();
		uint8_t goalY = (player == 0) ? 8 : 0;

		return BFS::HasPath(
			m_pawn[player],
			goalY,
			m_hWalls,
			m_vWalls,
			path
		);
	}
}
