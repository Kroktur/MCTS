#ifndef QUORIDORGAMESTATE_f
#define QUORIDORGAMESTATE_f

#pragma once
#include "GameState.h"
#include <array>
#include "KTR/Tools/KTR_Random.h"


// Quoridor : etat de jeu en bitboards, interface CRTP identique a la tienne.
//
//   g++ -std=c++20 -O2 -DQUORIDOR_TEST -x c++ quoridor_state.hpp -o test   (tests integres)
//
// Plateau : cases 0..80, cell = ligne*9 + colonne.
//   Joueur 0 part en e1 (case 4)  et vise la ligne 8 (en bas).
//   Joueur 1 part en e9 (case 76) et vise la ligne 0 (en haut).
// Murs : ancre (r,c), r,c dans 0..7, un bit r*8+c par orientation.
//   horizontal (r,c) : bloque le passage entre les lignes r et r+1, colonnes c et c+1
//   vertical   (r,c) : bloque le passage entre les colonnes c et c+1, lignes r et r+1
// Coup (uint64_t, seuls les 10 bits bas servent) :
//   pion  : case d'arrivee 0..80
//   mur   : 0x100 | (vertical ? 0x80 : 0) | (r*8 + c)
//   passe : 0x200 (cas rarissime : pion bloque par l'autre pion, plus de murs)
#pragma once

#include <array>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <vector>




struct Quoridor : public AI21::mcts::GameState<Quoridor>
{
public:
	Quoridor() = default;
	Quoridor(const Quoridor&) = default;
	Quoridor(Quoridor&&) noexcept = default;
	Quoridor& operator=(const Quoridor&) = default;
	Quoridor& operator=(Quoridor&&) noexcept = default;
	~Quoridor() = default;

public:
	// ---- constantes et encodage des coups ----
	static constexpr std::uint64_t kWallFlag = 0x100;
	static constexpr std::uint64_t kVertFlag = 0x80;
	static constexpr std::uint64_t kPass = 0x200;
	static constexpr int kMaxMoves = 5 + 128 + 1;          // pion (<=5) + murs + passe
	static constexpr int kDelta[4] = { -9, 9, -1, 1 };     // haut, bas, gauche, droite

	static constexpr std::uint64_t MakePawnMove(int cell) { return static_cast<std::uint64_t>(cell); }
	static constexpr std::uint64_t MakeWallMove(bool vertical, int r, int c)
	{
		return kWallFlag | (vertical ? kVertFlag : 0) | static_cast<std::uint64_t>(r * 8 + c);
	}
	static constexpr bool IsWallMove(std::uint64_t m) { return (m & kWallFlag) != 0; }
	static constexpr bool IsVertical(std::uint64_t m) { return (m & kVertFlag) != 0; }

	// Construit une position arbitraire (tests, puzzles, chargement). Les murs ne sont pas verifies.
	static Quoridor Make(std::uint64_t hWalls, std::uint64_t vWalls, int pawn0, int pawn1,
		std::uint8_t current, std::uint8_t walls0 = 10, std::uint8_t walls1 = 10)
	{
		Quoridor q;
		q.m_hWalls = hWalls; q.m_vWalls = vWalls;
		q.m_pawn[0] = static_cast<std::uint8_t>(pawn0);
		q.m_pawn[1] = static_cast<std::uint8_t>(pawn1);
		q.m_wallsLeft[0] = walls0; q.m_wallsLeft[1] = walls1;
		q.m_current = current;
		return q;
	}

public:





	





	//TODO start obligatory
	static constexpr std::uint8_t playerCountImpl()
	{
		return 2;
	}
	std::uint8_t GetPlayerIdImpl() const
	{
		return m_current;
	}
	// 0 lost 1 victory 0.5 equality
	float GetPlayerResultImpl(std::uint8_t id) const
	{
		if (!IsTerminalImpl()) return 0.5f;
		return Winner() == id ? 1.0f : 0.0f;
	}
	void PlayImpl(std::uint64_t move)
	{
		if (move == kPass)
		{
			// rien
		}
		else if (IsWallMove(move))
		{
			const unsigned idx = static_cast<unsigned>(move & 0x3F);
			(IsVertical(move) ? m_vWalls : m_hWalls) |= (1ull << idx);
			--m_wallsLeft[m_current];
		}
		else
			m_pawn[m_current] = static_cast<std::uint8_t>(move);
		m_current = static_cast<std::uint8_t>(1 - m_current);
	}
	bool IsTerminalImpl() const
	{
		return m_pawn[0] / 9 == 8 || m_pawn[1] / 9 == 0;
	}   
	void GetLegalMovesImpl(std::vector<std::uint64_t>& v,KTR::Random::default_bit_gen_type& gen) const
	{
		v.clear();
		if (IsTerminalImpl()) return;
		v.reserve(kMaxMoves);

		std::uint64_t pm[8];
		const int np = PawnMoves(pm);
		for (int i = 0; i < np; ++i) v.push_back(pm[i]);

		if (m_wallsLeft[m_current] > 0)
			for (int vert = 0; vert < 2; ++vert)
				for (int r = 0; r < 8; ++r)
					for (int c = 0; c < 8; ++c)
						if (WallLegal(vert != 0, r, c))
							v.push_back(MakeWallMove(vert != 0, r, c));

		if (v.empty()) v.push_back(kPass);
	}
	
	
	// TODO end obligatory









public:
	// ---- acces ----
	int Winner() const
	{
		if (m_pawn[0] / 9 == 8) return 0;
		if (m_pawn[1] / 9 == 0) return 1;
		return -1;
	}
	int PawnCell(int p) const { return m_pawn[p]; }
	int WallsLeft(int p) const { return m_wallsLeft[p]; }

	bool HW(int r, int c) const { return (unsigned)r < 8u && (unsigned)c < 8u && ((m_hWalls >> (r * 8 + c)) & 1u); }
	bool VW(int r, int c) const { return (unsigned)r < 8u && (unsigned)c < 8u && ((m_vWalls >> (r * 8 + c)) & 1u); }

	// Le passage depuis 'cell' dans la direction d (0 haut, 1 bas, 2 gauche, 3 droite) est-il bloque ?
	bool Blocked(int cell, int d) const
	{
		const int r = cell / 9, c = cell % 9;
		switch (d)
		{
		case 0:  return r == 0 || HW(r - 1, c) || HW(r - 1, c - 1);
		case 1:  return r == 8 || HW(r, c) || HW(r, c - 1);
		case 2:  return c == 0 || VW(r, c - 1) || VW(r - 1, c - 1);
		default: return c == 8 || VW(r, c) || VW(r - 1, c);
		}
	}

	// Deplacements du pion du joueur courant : pas, saut droit, ou diagonales si le saut est bloque.
	// 'out' doit contenir au moins 5 elements. Renvoie leur nombre.
	int PawnMoves(std::uint64_t* out) const
	{
		int n = 0;
		const int me = m_pawn[m_current], opp = m_pawn[1 - m_current];
		for (int d = 0; d < 4; ++d)
		{
			if (Blocked(me, d)) continue;
			const int nb = me + kDelta[d];
			if (nb != opp)
				out[n++] = MakePawnMove(nb);
			else if (!Blocked(opp, d))
				out[n++] = MakePawnMove(opp + kDelta[d]);          // saut droit
			else
			{
				const int e0 = (d < 2) ? 2 : 0;                    // saut bloque : diagonales
				for (int e = e0; e < e0 + 2; ++e)
					if (!Blocked(opp, e))
						out[n++] = MakePawnMove(opp + kDelta[e]);
			}
		}
		return n;
	}

	// Pas de chevauchement ni de croisement avec un mur existant
	bool WallFree(bool vertical, int r, int c) const
	{
		if (!vertical) return !(HW(r, c) || HW(r, c - 1) || HW(r, c + 1) || VW(r, c));
		return !(VW(r, c) || VW(r - 1, c) || VW(r + 1, c) || HW(r, c));
	}

	// Mur jouable par le joueur courant : il lui en reste, pas de conflit, et les deux joueurs gardent un chemin
	bool WallLegal(bool vertical, int r, int c) const
	{
		if (m_wallsLeft[m_current] == 0 || !WallFree(vertical, r, c)) return false;
		Quoridor t = *this;
		(vertical ? t.m_vWalls : t.m_hWalls) |= (1ull << (r * 8 + c));
		std::uint8_t dist[81];
		return t.ComputeDist(0, dist, true) >= 0 && t.ComputeDist(1, dist, true) >= 0;
	}

	// BFS multi-sources depuis la ligne d'arrivee de 'player' (les pions sont ignores).
	// dist[cell] = pas restants (255 = inaccessible). Renvoie la distance du pion, ou -1 si aucun chemin.
	// stopAtPawn : s'arrete des que le pion est atteint (suffisant pour tester l'existence d'un chemin).
	int ComputeDist(int player, std::uint8_t(&dist)[81], bool stopAtPawn = false) const
	{
		std::memset(dist, 255, sizeof(dist));
		std::uint8_t queue[81];
		int head = 0, tail = 0;
		const int goalRow = (player == 0) ? 8 : 0;
		for (int c = 0; c < 9; ++c)
		{
			const int cell = goalRow * 9 + c;
			dist[cell] = 0;
			queue[tail++] = static_cast<std::uint8_t>(cell);
		}
		const int target = m_pawn[player];
		while (head < tail)
		{
			const int cell = queue[head++];
			if (stopAtPawn && cell == target) return dist[cell];
			for (int d = 0; d < 4; ++d)
			{
				if (Blocked(cell, d)) continue;
				const int n = cell + kDelta[d];
				if (dist[n] == 255)
				{
					dist[n] = static_cast<std::uint8_t>(dist[cell] + 1);
					queue[tail++] = static_cast<std::uint8_t>(n);
				}
			}
		}
		return dist[target] == 255 ? -1 : dist[target];
	}

	int Distance(int player) const { std::uint8_t d[81]; return ComputeDist(player, d); }

	void Print() const
	{
		std::cout << "    a   b   c   d   e   f   g   h   i\n";
		for (int r = 0; r < 9; ++r)
		{
			std::cout << ' ' << (r + 1) << ' ';
			for (int c = 0; c < 9; ++c)
			{
				const int cell = r * 9 + c;
				char ch = '.';
				if (m_pawn[0] == cell) ch = 'X';
				else if (m_pawn[1] == cell) ch = 'O';
				std::cout << ' ' << ch << ' ';
				if (c < 8) std::cout << ((VW(r, c) || VW(r - 1, c)) ? '|' : ' ');
			}
			std::cout << '\n';
			if (r < 8)
			{
				std::cout << "   ";
				for (int c = 0; c < 9; ++c)
				{
					std::cout << ((HW(r, c) || HW(r, c - 1)) ? "---" : "   ");
					if (c < 8) std::cout << (VW(r, c) ? '|' : (HW(r, c) ? '-' : ' '));
				}
				std::cout << '\n';
			}
		}
		std::cout << "Murs restants : X=" << int(m_wallsLeft[0]) << "  O=" << int(m_wallsLeft[1]) << "\n\n";
	}

	bool operator==(const Quoridor& o) const
	{
		return m_hWalls == o.m_hWalls && m_vWalls == o.m_vWalls && m_pawn[0] == o.m_pawn[0] && m_pawn[1] == o.m_pawn[1]
			&& m_wallsLeft[0] == o.m_wallsLeft[0] && m_wallsLeft[1] == o.m_wallsLeft[1] && m_current == o.m_current;
	}
	
	std::uint64_t PickUniformMove(KTR::Random::default_bit_gen_type& g) const
	{
		if (IsTerminalImpl())
			return std::numeric_limits<std::uint64_t>::max();

		std::uint64_t m[kMaxMoves];
		int n = PawnMoves(m);
		if (m_wallsLeft[m_current] > 0)
			for (int v = 0; v < 2; ++v)
				for (int r = 0; r < 8; ++r)
					for (int c = 0; c < 8; ++c)
						if (WallFree(v != 0, r, c))
							m[n++] = MakeWallMove(v != 0, r, c);

		while (n > 0)
		{
			std::uniform_int_distribution<int> dist(0, n - 1);   // pas de biais du modulo
			const int k = dist(g);
			if (!IsWallMove(m[k]) ||
				WallLegal(IsVertical(m[k]), static_cast<int>((m[k] & 0x3F) / 8), static_cast<int>(m[k] & 7)))
				return m[k];
			m[k] = m[--n];
		}
		return kPass;   // cohérent avec GetLegalMovesImpl
	}

	void SimulatePlayImpl(KTR::Random::default_bit_gen_type& g)
	{
		const std::uint64_t mv = PickUniformMove(g);
		if (mv != std::numeric_limits<std::uint64_t>::max())
			PlayImpl(mv);
	}

	std::uint64_t SimulateBiasPlayImpl(KTR::Random::default_bit_gen_type& gen) const
	{
		return PickUniformMove(gen);   // plus de vector static, donc thread-safe
	}

	float UctBonusImpl(std::uint64_t) const { return 0.0f; }



private:
	std::uint64_t m_hWalls = 0;                 // bit r*8+c : mur horizontal ancre en (r,c)
	std::uint64_t m_vWalls = 0;                 // bit r*8+c : mur vertical ancre en (r,c)
	std::uint8_t  m_pawn[2] = { 4, 76 };        // cases 0..80
	std::uint8_t  m_wallsLeft[2] = { 10, 10 };
	std::uint8_t  m_current = 0;                // joueur qui doit jouer
	// 3 octets de padding : la taille reste 24
};
static_assert(sizeof(Quoridor) == 24);





class TicTacToeGameState final : public AI21::mcts::GameState<TicTacToeGameState>
{
public:
	using info_t = AI21::mcts::GameStateInfo;
	using move_t = info_t::move_t;
	using player_id_t = info_t::player_id_t;
	using random_t = KTR::Random::default_bit_gen_type;

	static constexpr player_id_t playerCountImpl()
	{
		return 2;
	}

	TicTacToeGameState() = default;

	[[nodiscard]] player_id_t GetPlayerIdImpl() const
	{
		return m_currentPlayer;
	}

	[[nodiscard]] bool IsTerminalImpl() const
	{
		return m_winner != info_t::invalidPlayerId
			|| m_boardFull;
	}

	[[nodiscard]] float GetPlayerResultImpl(player_id_t id) const
	{
		if (!IsTerminalImpl())
			return info_t::invalidFt;

		if (m_winner == info_t::invalidPlayerId)
			return 0.0f; // Draw

		return id == m_winner ? 1.0f : -1.0f;
	}

	void PlayImpl(move_t move)
	{
		if (IsTerminalImpl() || move >= 9)
			return;

		const auto cell = static_cast<std::uint8_t>(move);

		if (m_board[cell] != Empty)
			return;

		m_board[cell] = m_currentPlayer;
		UpdateTerminalState(cell);

		if (!IsTerminalImpl())
			m_currentPlayer = 1 - m_currentPlayer;
	}

	void GetLegalMovesImpl(
		std::vector<move_t>& moves,
		random_t& /*gen*/) const
	{
		moves.clear();

		if (IsTerminalImpl())
			return;

		for (move_t i = 0; i < 9; ++i)
		{
			if (m_board[i] == Empty)
				moves.push_back(i);
		}
	}

	void SimulatePlayImpl(random_t& gen)
	{
		while (!IsTerminalImpl())
		{
			std::vector<move_t> moves;
			GetLegalMovesImpl(moves, gen);

			if (moves.empty())
				break;

			std::uniform_int_distribution<std::size_t> dist(
				0, moves.size() - 1);

			PlayImpl(moves[dist(gen)]);
		}
	}

	[[nodiscard]] move_t SimulateBiasPlayImpl(random_t& gen) const
	{
		std::vector<move_t> moves;
		GetLegalMovesImpl(moves, gen);

		if (moves.empty())
			return info_t::invalidMove;

		std::uniform_int_distribution<std::size_t> dist(
			0, moves.size() - 1);

		return moves[dist(gen)];
	}

	[[nodiscard]] const std::array<std::uint8_t, 9>& GetBoard() const
	{
		return m_board;
	}

private:
	static constexpr std::uint8_t Empty = 2;

	std::array<std::uint8_t, 9> m_board =
	{
		Empty, Empty, Empty,
		Empty, Empty, Empty,
		Empty, Empty, Empty
	};

	player_id_t m_currentPlayer = 0;
	player_id_t m_winner = info_t::invalidPlayerId;
	bool m_boardFull = false;

	void UpdateTerminalState(std::uint8_t cell)
	{
		constexpr std::array<std::array<std::uint8_t, 3>, 8> lines =
		{ {
			{{0, 1, 2}},
			{{3, 4, 5}},
			{{6, 7, 8}},
			{{0, 3, 6}},
			{{1, 4, 7}},
			{{2, 5, 8}},
			{{0, 4, 8}},
			{{2, 4, 6}}
		} };

		const auto player = m_board[cell];

		for (const auto& line : lines)
		{
			if (m_board[line[0]] == player
				&& m_board[line[1]] == player
				&& m_board[line[2]] == player)
			{
				m_winner = player;
				return;
			}
		}

		m_boardFull = std::ranges::none_of(
			m_board,
			[](std::uint8_t value) { return value == Empty; });
	}
};



class ConnectFourGameState final
	: public AI21::mcts::GameState<ConnectFourGameState>
{
public:
	using info_t = AI21::mcts::GameStateInfo;
	using move_t = info_t::move_t;
	using player_id_t = info_t::player_id_t;
	using random_t = KTR::Random::default_bit_gen_type;

	static constexpr int Width = 7;
	static constexpr int Height = 6;
	static constexpr int CellCount = Width * Height;

	static constexpr player_id_t playerCountImpl()
	{
		return 2;
	}

	ConnectFourGameState() = default;

	[[nodiscard]] player_id_t GetPlayerIdImpl() const
	{
		return m_currentPlayer;
	}

	[[nodiscard]] bool IsTerminalImpl() const
	{
		return m_winner != info_t::invalidPlayerId
			|| m_moveCount == CellCount;
	}

	[[nodiscard]] float GetPlayerResultImpl(player_id_t id) const
	{
		if (!IsTerminalImpl())
			return info_t::invalidFt;

		// Match nul
		if (m_winner == info_t::invalidPlayerId)
			return 0.5f;

		// Victoire / défaite
		return id == m_winner ? 1.0f : 0.0f;
	}

	void PlayImpl(move_t move)
	{
		if (IsTerminalImpl() || move >= Width)
			return;

		const int col = static_cast<int>(move);

		// Trouver la case libre la plus basse
		for (int row = 0; row < Height; ++row)
		{
			const int index = Index(row, col);

			if (m_board[index] != Empty)
				continue;

			m_board[index] = m_currentPlayer;
			++m_moveCount;

			if (IsWinningMove(row, col, m_currentPlayer))
			{
				m_winner = m_currentPlayer;
				return;
			}

			if (m_moveCount < CellCount)
				m_currentPlayer = 1 - m_currentPlayer;

			return;
		}

		// Colonne pleine : coup ignoré
	}

	void GetLegalMovesImpl(
		std::vector<move_t>& moves,
		random_t& /*gen*/) const
	{
		moves.clear();

		if (IsTerminalImpl())
			return;

		for (move_t col = 0; col < Width; ++col)
		{
			// La case du haut doit être libre
			if (m_board[Index(Height - 1, static_cast<int>(col))]
				== Empty)
			{
				moves.push_back(col);
			}
		}
	}

	void SimulatePlayImpl(random_t& gen)
	{
		while (!IsTerminalImpl())
		{
			std::vector<move_t> moves;
			GetLegalMovesImpl(moves, gen);

			if (moves.empty())
				break;

			std::uniform_int_distribution<std::size_t> dist(
				0, moves.size() - 1);

			PlayImpl(moves[dist(gen)]);
		}
	}

	[[nodiscard]] move_t SimulateBiasPlayImpl(
		random_t& gen) const
	{
		std::vector<move_t> moves;
		GetLegalMovesImpl(moves, gen);

		if (moves.empty())
			return info_t::invalidMove;

		std::uniform_int_distribution<std::size_t> dist(
			0, moves.size() - 1);

		return moves[dist(gen)];
	}

	[[nodiscard]] const std::array<std::uint8_t, CellCount>&
		GetBoard() const
	{
		return m_board;
	}

	[[nodiscard]] player_id_t GetWinner() const
	{
		return m_winner;
	}

	[[nodiscard]] int GetMoveCount() const
	{
		return m_moveCount;
	}

private:
	static constexpr std::uint8_t Empty = 2;

	// row 0 = bas du plateau
	// row 5 = haut du plateau
	std::array<std::uint8_t, CellCount> m_board = []
		{
			std::array<std::uint8_t, CellCount> board{};
			board.fill(Empty);
			return board;
		}();

	player_id_t m_currentPlayer = 0;
	player_id_t m_winner = info_t::invalidPlayerId;

	int m_moveCount = 0;

	[[nodiscard]] static constexpr int Index(
		int row,
		int col)
	{
		return row * Width + col;
	}

	[[nodiscard]] bool IsInside(
		int row,
		int col) const
	{
		return row >= 0 && row < Height
			&& col >= 0 && col < Width;
	}

	[[nodiscard]] int CountDirection(
		int row,
		int col,
		int dr,
		int dc,
		player_id_t player) const
	{
		int count = 0;

		row += dr;
		col += dc;

		while (IsInside(row, col)
			&& m_board[Index(row, col)] == player)
		{
			++count;
			row += dr;
			col += dc;
		}

		return count;
	}

	[[nodiscard]] bool IsWinningMove(
		int row,
		int col,
		player_id_t player) const
	{
		// Horizontal, vertical, diagonale /
		// et diagonale 
            constexpr std::array<std::array<int, 2>, 4> directions =
		{
			{
				{ { 0, 1 } },
				{ {1, 0} },
				{ {1, 1} },
				{ {1, -1} }
			}
		};

		for (const auto& direction : directions)
		{
			const int dr = direction[0];
			const int dc = direction[1];

			const int count =
				1
				+ CountDirection(row, col, dr, dc, player)
				+ CountDirection(row, col, -dr, -dc, player);

			if (count >= 4)
				return true;
		}

		return false;
	}
};
#endif
